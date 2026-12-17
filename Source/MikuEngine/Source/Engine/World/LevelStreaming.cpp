#include "mikupch.h"
#include "EntityRegistry.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include <algorithm>
#include <unordered_set>

namespace MIKU
{
    void EntityRegistry::Bind(const std::shared_ptr<ActorContext>& context)
    {
        persistentLevel.context = context;
        for (auto& entry : streamingLevels) { if (entry.level) { entry.level->context = context; } }
    }

    const LevelStreaming* EntityRegistry::FindStreamingLevel(LevelId id) const
    {
        for (const auto& entry : streamingLevels) { if (entry.id == id) { return &entry; } }
        return nullptr;
    }

    LevelStreaming* EntityRegistry::StreamingLevel(LevelId id)
    {
        return const_cast<LevelStreaming*>(std::as_const(*this).FindStreamingLevel(id));
    }

    const Level* EntityRegistry::GetLevel(LevelId id) const
    {
        if (id == PersistentLevelId) { return &persistentLevel; }
        const auto* entry = FindStreamingLevel(id);
        return entry ? entry->GetLoadedLevel() : nullptr;
    }

    Level* EntityRegistry::LoadedLevel(LevelId id)
    {
        return const_cast<Level*>(std::as_const(*this).GetLevel(id));
    }

    LevelId EntityRegistry::GetLevelId(SceneEntity entity) const
    {
        const auto* membership = TryGet<Membership>(entity);
        return membership ? membership->level : PersistentLevelId;
    }

    bool EntityRegistry::IsLevelVisible(LevelId id) const
    {
        if (id == PersistentLevelId) { return true; }
        const auto* entry = FindStreamingLevel(id);
        if (!entry || !entry->loaded) { return false; }
        if (previewViewpoint && !entry->alwaysLoaded && !entry->volumes.empty()) { return entry->Contains(*previewViewpoint); }
        return entry->visible;
    }

    bool EntityRegistry::IsVisible(SceneEntity entity) const
    {
        const auto* actor = TryGet<VisibilityComponent>(entity);
        return actor && actor->visible && IsLevelVisible(GetLevelId(entity));
    }

    bool EntityRegistry::SetCurrentLevel(LevelId id)
    {
        if (!IsLevelVisible(id)) { return false; }
        currentLevel = id;
        return true;
    }

    void EntityRegistry::ClearCamera(SceneEntity entity)
    {
        auto& camera = LoadedLevel(GetLevelId(entity))->settings.activeCamera;
        if (camera == entity) { camera = NullSceneEntity; }
    }

    bool EntityRegistry::AddLevelReference(LevelStreaming entry, const EntityRegistry* source, std::string* error)
    {
        if (!IsValidAssetKey(entry.map) || !AssetFileExtensions::IsMap(std::filesystem::u8path(entry.map).extension().u8string()))
        { return Log::Error("Invalid streaming map path: " + entry.map, error); }
        for (const auto& other : streamingLevels)
        {
            if (std::equal(other.map.begin(), other.map.end(), entry.map.begin(), entry.map.end(),
                [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }))
            { return Log::Error("Duplicate streaming level: " + entry.map, error); }
        }
        if (!source && (entry.visible || entry.alwaysLoaded || entry.loaded))
        { return Log::Error("An unloaded level cannot be visible or always loaded", error); }
        entry.id = nextLevel;
        entry.level.reset();
        entry.loaded = false;
        streamingLevels.push_back(std::move(entry));
        if (source && !LoadLevelActors(nextLevel, *source, error))
        {
            streamingLevels.pop_back();
            return false;
        }
        ++nextLevel;
        return true;
    }

    bool EntityRegistry::LoadLevelActors(LevelId id, const EntityRegistry& source, std::string* error)
    {
        auto* entry = StreamingLevel(id);
        if (!entry || entry->loaded || !source.streamingLevels.empty() || &source == this)
        { return Log::Error("Expected one unloaded level and a standalone sublevel map", error); }
        entry->level = std::make_unique<Level>();
        entry->level->id = id;
        entry->level->context = persistentLevel.context;
        entry->loaded = true;
        const LevelId previous = currentLevel;
        currentLevel = id;
        const auto copies = source.CopyEntitiesTo(source.entities, *this);
        currentLevel = previous;
        if (copies.size() != source.entities.size())
        {
            entry->level.reset();
            entry->loaded = false;
            return Log::Error("Could not instantiate " + entry->map, error);
        }
        entry->level->userData = source.persistentLevel.userData;
        entry->level->revision = source.persistentLevel.revision;
        const auto camera = source.GetActiveCamera();
        if (camera != NullSceneEntity)
        {
            const auto it = std::find(source.entities.begin(), source.entities.end(), camera);
            entry->level->settings.activeCamera = copies[it - source.entities.begin()];
        }
        return true;
    }

    void EntityRegistry::RebuildActorOrder()
    {
        entities.assign(persistentLevel.actors.begin(), persistentLevel.actors.end());
        for (const auto& entry : streamingLevels)
        {
            if (entry.level) { entities.insert(entities.end(), entry.level->actors.begin(), entry.level->actors.end()); }
        }
    }

    void EntityRegistry::UnloadLevel(LevelStreaming& entry)
    {
        if (currentLevel == entry.id) { currentLevel = PersistentLevelId; }
        // A hierarchy cannot straddle two packages. No child outside this package needs detaching.
        if (!entry.level) { return; }
        for (auto entity : entry.level->actors) { registry.destroy(entity); }
        entry.level.reset();
        entry.loaded = entry.visible = false;
        RebuildActorOrder();
    }

    bool EntityRegistry::MoveActorsToLevel(const std::vector<SceneEntity>& actors, LevelId target, std::string* error)
    {
        if (actors.empty() || !IsLevelVisible(target)) { return Log::Error("Select actors and a visible target level", error); }
        std::unordered_set<SceneEntity> moving(actors.begin(), actors.end());
        for (auto entity : moving)
        {
            if (!IsValid(entity)) { return Log::Error("The selection contains an expired actor", error); }
        }
        for (auto entity : entities)
        {
            const auto parent = GetParent(entity);
            if (parent != NullSceneEntity && moving.count(parent) != moving.count(entity) && GetLevelId(entity) != target)
            { return Log::Error("Move the complete attachment hierarchy together", error); }
        }
        Level& destination = *LoadedLevel(target);
        destination.actors.reserve(destination.actors.size() + moving.size());
        for (auto entity : entities)
        {
            if (!moving.count(entity) || GetLevelId(entity) == target) { continue; }
            auto& source = *LoadedLevel(GetLevelId(entity));
            if (source.settings.activeCamera == entity)
            {
                if (destination.settings.activeCamera == NullSceneEntity) { destination.settings.activeCamera = entity; }
                source.settings.activeCamera = NullSceneEntity;
            }
            source.actors.erase(std::find(source.actors.begin(), source.actors.end(), entity));
            destination.actors.push_back(entity);
            registry.get<Membership>(entity).level = target;
        }
        RebuildActorOrder();
        return true;
    }
}
