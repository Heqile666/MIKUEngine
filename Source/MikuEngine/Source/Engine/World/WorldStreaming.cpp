#include "mikupch.h"
#include "World.h"
#include "Engine/Animation/SkeletalMeshPose.h"
#include "Engine/Serialization/MapFile.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include <algorithm>

namespace MIKU
{
    namespace fs = std::filesystem;

    bool World::OpenMap(const fs::path& file, const fs::path& root, std::string* error, const PrepareLevelAssets& prepare, bool recovery)
    {
        EntityRegistry pending;
        if (!LoadMap(file, pending, error, root, recovery) || (prepare && !prepare(pending))) { return false; }
        if (!ReplacePersistentLevel(std::move(pending), error)) { return false; }
        mapPath = recovery ? fs::path{} : file;
        SetAudioContentRoot(root);
        return true;
    }

    bool World::SaveWorld(const fs::path& file, const fs::path& root, std::string* error, bool recovery)
    {
        if (!ValidateLevelAssets(registry, error) || !SaveWorldMap(file, registry, root, error, recovery)) { return false; }
        if (!recovery) { mapPath = file; SetAudioContentRoot(root); }
        return true;
    }

    static bool ReadSublevel(const fs::path& root, const std::string& key, EntityRegistry& pending,
                             const World::PrepareLevelAssets& prepare, std::string* error)
    {
        if (!IsValidAssetKey(key)) { return Log::Error("Invalid sublevel path: " + key, error); }
        const auto file = ResolveAssetFile(root, fs::u8path(key));
        if (file.empty()) { return Log::Error("Cannot find streaming level: " + key, error); }
        return LoadMap(file, pending, error) && (!prepare || prepare(pending));
    }

    bool World::AddStreamingLevel(LevelStreaming entry, const fs::path& root, std::string* error, const PrepareLevelAssets& prepare)
    {
        const bool load = entry.loaded || entry.alwaysLoaded;
        if (!IsValidAssetKey(entry.map)) { return Log::Error("Invalid streaming map path", error); }
        const auto file = ResolveAssetFile(root, fs::u8path(entry.map));
        std::error_code ec;
        if (file.empty() || (!mapPath.empty() && fs::equivalent(file, mapPath, ec)))
        { return Log::Error("Choose another map inside Content: " + entry.map, error); }
        for (const auto& level : GetStreamingLevels())
        {
            if (fs::equivalent(file, root / fs::u8path(level.map), ec))
            { return Log::Error("This map is already in the world", error); }
        }
        for (const auto& volume : entry.volumes)
        { if (!volume.IsValid()) { return Log::Error("Invalid level streaming volume", error); } }
        EntityRegistry pending;
        if (!ReadSublevel(root, entry.map, pending, load ? prepare : PrepareLevelAssets{}, error)) { return false; }
        if (load && !ValidateLevelAssets(pending, error)) { return false; }
        if (entry.alwaysLoaded && !entry.loaded) { entry.visible = true; }
        if (!registry.AddLevelReference(std::move(entry), load ? &pending : nullptr, error)) { return false; }
        if (ValidateLevelAssets(registry, error)) { SetAudioContentRoot(root); return true; }
        registry.UnloadLevel(registry.streamingLevels.back());
        registry.streamingLevels.pop_back();
        return false;
    }

    bool World::LoadStreamLevel(LevelId id, const fs::path& root, std::string* error, const PrepareLevelAssets& prepare)
    {
        auto* entry = registry.StreamingLevel(id);
        if (!entry) { return Log::Error("Unknown streaming level", error); }
        if (entry->loaded) { return true; }
        EntityRegistry pending;
        if (!ReadSublevel(root, entry->map, pending, prepare, error) || !ValidateLevelAssets(pending, error) ||
            !registry.LoadLevelEntities(id, pending, error)) { return false; }
        entry->visible = true;
        if (ValidateLevelAssets(registry, error)) { SetAudioContentRoot(root); return true; }
        registry.UnloadLevel(*entry);
        return false;
    }

    void World::ReleaseLevelEntities(LevelStreaming& entry)
    {
        if (!entry.loaded) { return; }
        for (const auto entity : entry.GetLoadedLevel()->GetEntities())
        {
            players.erase(entity);
            poses.erase(entity);
        }
        registry.UnloadLevel(entry);
    }

    bool World::UnloadStreamLevel(LevelId id, std::string* error)
    {
        auto* entry = registry.StreamingLevel(id);
        if (!entry || entry->alwaysLoaded) { return Log::Error("Only dynamic levels can be unloaded", error); }
        ReleaseLevelEntities(*entry);
        return true;
    }

    bool World::RemoveStreamingLevel(LevelId id, std::string* error)
    {
        auto& levels = registry.streamingLevels;
        const auto it = std::find_if(levels.begin(), levels.end(), [id](const auto& level) { return level.id == id; });
        if (it == levels.end()) { return Log::Error("Cannot remove this level", error); }
        ReleaseLevelEntities(*it);
        levels.erase(it);
        return true;
    }

    bool World::SetLevelVisible(LevelId id, bool visible, std::string* error)
    {
        auto* entry = registry.StreamingLevel(id);
        if (!entry || !entry->loaded) { return Log::Error("Choose a loaded sublevel", error); }
        const bool previous = entry->visible;
        entry->visible = visible;
        if (!ValidateLevelAssets(registry, error)) { entry->visible = previous; return false; }
        if (!visible && registry.GetCurrentLevelId() == id) { SetCurrentLevel(PersistentLevelId); }
        return true;
    }

    bool World::SetLevelAlwaysLoaded(LevelId id, bool alwaysLoaded, std::string* error)
    {
        auto* entry = registry.StreamingLevel(id);
        if (!entry || (alwaysLoaded && !entry->loaded)) { return Log::Error("Load the sublevel first", error); }
        entry->alwaysLoaded = alwaysLoaded;
        return true;
    }

    bool World::SetLevelVolumes(LevelId id, const std::vector<LevelStreamingVolume>& volumes, std::string* error)
    {
        auto* entry = registry.StreamingLevel(id);
        if (!entry) { return Log::Error("Choose a streaming level", error); }
        for (const auto& volume : volumes)
        { if (!volume.IsValid()) { return Log::Error("Streaming volumes need finite centers and positive extents", error); } }
        entry->volumes = volumes;
        return true;
    }

    bool World::UpdateLevelStreaming(const glm::vec3& viewpoint, const fs::path& root,
                                     std::string* error, const PrepareLevelAssets& prepare)
    {
        if (!std::isfinite(viewpoint.x) || !std::isfinite(viewpoint.y) || !std::isfinite(viewpoint.z))
        { return Log::Error("Invalid streaming viewpoint", error); }
        // Bring the destination into the world before releasing the previous region.
        std::vector<LevelId> additions;
        for (const auto& entry : GetStreamingLevels())
        {
            if (entry.alwaysLoaded || entry.volumes.empty() || !entry.Contains(viewpoint) || entry.loaded) { continue; }
            if (!LoadStreamLevel(entry.id, root, error, prepare))
            {
                for (auto id : additions) { UnloadStreamLevel(id); }
                return false;
            }
            additions.push_back(entry.id);
        }
        for (auto& entry : registry.streamingLevels)
        {
            if (entry.alwaysLoaded || entry.volumes.empty()) { continue; }
            if (entry.Contains(viewpoint)) { entry.visible = true; }
            else { ReleaseLevelEntities(entry); }
        }
        return true;
    }

    void World::PreviewLevelStreaming(const glm::vec3& viewpoint)
    {
        registry.previewViewpoint = viewpoint;
        if (!registry.IsLevelVisible(registry.GetCurrentLevelId())) { SetCurrentLevel(PersistentLevelId); }
    }

    void World::EndLevelStreamingPreview()
    {
        if (!registry.previewViewpoint) { return; }
        registry.previewViewpoint.reset();
        if (!registry.IsLevelVisible(registry.GetCurrentLevelId())) { SetCurrentLevel(PersistentLevelId); }
    }
}
