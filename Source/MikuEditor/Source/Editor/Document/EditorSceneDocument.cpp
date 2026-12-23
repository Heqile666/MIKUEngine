#include "EditorSceneDocument.h"
#include "Editor/Import/MmdMotionImport.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"
#include "Engine/World/World.h"
#include "Engine/Serialization/MapFile.h"
#include "Engine/Components/SceneShaderReferences.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include "Foundation/Log/Log.h"
#include "Foundation/Mathematics/MathUtility.h"

namespace MIKU
{
    namespace fs = std::filesystem;

    EditorSceneDocument::EditorSceneDocument(World& world, RuntimeAssetDatabase& database, fs::path contentRoot,
                                             fs::path motionImporter, fs::path projectRoot)
        : world(world), database(database),
          motionImporter(std::move(motionImporter)), projectRoot(std::move(projectRoot))
    {
        std::error_code ec;
        root = fs::canonical(contentRoot, ec);
        if (ec) { Log::Error("Cannot resolve content directory: " + contentRoot.u8string(), &error); }
        else { world.SetAudioContentRoot(root); }
    }

    bool EditorSceneDocument::IsWorldFile(const fs::path& file)
    {
        return AssetFileExtensions::IsMap(file.extension().u8string());
    }

    fs::path EditorSceneDocument::ResolveContentFile(const fs::path& file)
    {
        const fs::path resolved = ResolveAssetFile(root, file);
        if (resolved.empty())
        {
            Log::Error("Expected a file inside the project content directory: " + file.u8string(), &error);
            return {};
        }
        return resolved;
    }

    bool EditorSceneDocument::RegisterModel(const fs::path& file, std::string& key,
                                            NewlyRegisteredAssets* newAssets, AssetLoadProgress* progress)
    {
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        key = resolved.lexically_relative(root).generic_u8string();
        if (world.GetAssetManager().FindMeshAsset(key)) { return true; }
        if (progress && !progress->Continue(&error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::ImportModel, key); }
        const SceneAsset* asset = database.ImportAsset(resolved, &error);
        if (!asset || !world.GetAssetManager().RegisterMeshAsset(key, *asset, &error, newAssets ? &newAssets->shaders : nullptr,
                                               newAssets ? &newAssets->resources : nullptr, progress)) { return false; }
        if (newAssets) { newAssets->models.push_back(key); }
        return true;
    }

    bool EditorSceneDocument::OpenModel(const fs::path& file, AssetLoadProgress* progress)
    {
        error.clear();
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        fs::path map = resolved;
        map.replace_extension(AssetFileExtensions::Map);
        std::error_code ec;
        if (fs::exists(map, ec)) { return OpenWorld(map, progress); }
        if (ec) { return Log::Error("Cannot inspect model map: " + map.u8string(), &error); }
        if (progress && !progress->Continue(&error)) { return false; }
        const auto key = resolved.lexically_relative(root).generic_u8string();
        if (progress) { progress->BeginPreparation(1, 0); }
        if (progress) { progress->Report(AssetLoadStage::ImportModel, key); }
        const SceneAsset* model = database.ImportAsset(resolved, &error);
        if (!model || !world.LoadModel(key, *model, &error, progress)) { return false; }
        if (progress) { progress->ModelPrepared(); }
        worldPath = std::move(map);
        saved = false;
        if (progress) { progress->Report(AssetLoadStage::Complete, resolved.filename().u8string()); }
        return true;
    }

    bool EditorSceneDocument::RegisterShader(ShaderTarget target, std::string& key, std::vector<std::string>& newAssets, AssetLoadProgress* progress)
    {
        if (key.empty()) { return true; }
        const fs::path file = ResolveContentFile(fs::u8path(key));
        if (file.empty()) { return false; }
        if (AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::ShaderSource))
        { key = file.lexically_relative(root).generic_u8string(); }
        if (world.GetAssetManager().HasShaderAsset(key, target)) { return true; }
        if (!world.GetAssetManager().RegisterShaderAsset(root, key, &error, false, progress, target)) { return false; }
        newAssets.push_back(key);
        return true;
    }

    bool EditorSceneDocument::PrepareAssets(EntityRegistry& pending,
                                        NewlyRegisteredAssets& newAssets, AssetLoadProgress* progress)
    {
        if (progress && !progress->Continue(&error)) { return false; }
        std::map<std::string, std::string> models;
        for (const SceneEntity entity : pending.GetEntities())
        {
            if (const auto* mesh = pending.GetMesh(entity)) { models.try_emplace(mesh->asset); }
        }
        if (progress) { progress->BeginPreparation(models.size(), pending.GetEntities().size()); }
        for (auto& [key, resolved] : models)
        {
            if (!RegisterModel(fs::u8path(key), resolved, &newAssets, progress)) { return false; }
            if (progress) { progress->ModelPrepared(); }
        }
        auto& assets = world.GetAssetManager();
        const auto prepareMaterial = [&](const std::string& key, MaterialDomain domain) {
            const bool existing = assets.FindMaterial(key) != nullptr;
            if (!assets.RegisterMaterial(root, key, &error, false, progress, domain)) { return false; }
            if (!existing) { newAssets.materials.push_back(key); }
            return true;
        };
        for (const SceneEntity entity : pending.GetEntities())
        {
            if (progress && !progress->Continue(&error)) { return false; }
            if (!VisitEntityShaders(pending, entity, [&](ShaderTarget target, std::string& shader, ShaderParameterValues& values) {
                return RegisterShader(target, shader, newAssets.shaders, progress) &&
                       world.GetAssetManager().PrepareShaderResources(root, values, newAssets.resources, &error, progress);
            })) { return false; }
            if (auto* env = pending.TryGet<WorldEnvironmentComponent>(entity);
                env && !assets.PrepareEnvironment(root, env->settings, newAssets.resources, &error, progress)) { return false; }
            if (const auto* volume = pending.TryGet<PostProcessVolumeComponent>(entity))
            {
                for (const auto& entry : volume->settings.postProcessMaterials)
                {
                    if (!prepareMaterial(entry.material, MaterialDomain::PostProcess)) { return false; }
                }
            }
            MeshComponent* mesh = pending.GetMesh(entity);
            if (!mesh)
            {
                if (progress) { progress->EntityPrepared(); }
                continue;
            }
            for (const auto& slot : mesh->slotOverrides)
            {
                const auto& material = slot.second.materialAsset;
                if (!material.empty() && !prepareMaterial(material, MaterialDomain::Surface)) { return false; }
            }
            mesh->asset = models.at(mesh->asset);
            const SkeletalMeshComponent* rig = pending.TryGet<SkeletalMeshComponent>(entity);
            if (rig && !rig->animationClip.empty() && !world.HasAnimationClip(rig->animationClip))
            {
                const fs::path clip = ResolveContentFile(fs::u8path(rig->animationClip));
                if (clip.empty() || !world.LoadAnimationClip(clip, rig->animationClip, &error)) { return false; }
                newAssets.animations.push_back(rig->animationClip);
            }
            if (progress) { progress->EntityPrepared(); }
        }
        return true;
    }

    void EditorSceneDocument::DiscardNewAssets(const NewlyRegisteredAssets& assets)
    {
        for (const std::string& key : assets.models) { world.DiscardUnusedMeshAsset(key, false); }
        for (const auto& key : assets.materials) { world.DiscardUnusedMaterial(key); }
        for (const std::string& key : assets.shaders) { world.DiscardUnusedShaderAsset(key); }
        for (const std::string& key : assets.resources) { world.DiscardUnusedShaderResource(key); }
        for (const std::string& key : assets.animations) { world.DiscardUnusedAnimationClip(key); }
    }

    std::vector<fs::path> EditorSceneDocument::ReferencedFiles() const
    {
        std::vector<fs::path> files;
        for (const auto& key : world.GetAssetManager().GetMeshAssetKeys()) { files.push_back(root / fs::u8path(key)); }
        for (const auto& key : world.GetAssetManager().GetMaterialKeys()) { files.push_back(root / fs::u8path(key)); }
        // Undo can restore an override after the live entity has been cleared or deleted.
        for (const std::string& key : world.GetAssetManager().GetShaderAssetKeys()) { files.push_back(root / fs::u8path(key)); }
        for (const std::string& key : world.GetAudioAssetKeys()) { files.push_back(root / fs::u8path(key)); }
        for (const std::string& key : world.GetAnimationClipKeys()) { files.push_back(root / fs::u8path(key)); }
        const auto& registry = world.GetEntityRegistry();
        std::set<std::string> presets;
        for (SceneEntity entity : registry.GetEntities())
        {
            const auto* rig = registry.TryGet<SkeletalMeshComponent>(entity);
            if (!rig) { continue; }
            if (!rig->secondaryMotion.asset.empty()) { presets.insert(rig->secondaryMotion.asset); }
            for (const auto& entry : rig->sectionPhysics)
            {
                const auto& key = entry.second.settings.asset;
                if (!key.empty()) { presets.insert(key); }
            }
        }
        for (const auto& key : presets) { files.push_back(root / fs::u8path(key)); }
        for (const std::string& key : world.GetAssetManager().GetShaderResourceKeys()) { files.push_back(root / fs::u8path(key)); }
        for (const auto& level : world.GetStreamingLevels()) { files.push_back(root / fs::u8path(level.map)); }
        if (!worldPath.empty()) { files.push_back(worldPath); }
        return files;
    }

    bool EditorSceneDocument::Reimport(const fs::path& model)
    {
        error.clear();
        const fs::path file = ResolveContentFile(model);
        if (file.empty()) { return false; }
        const std::string relative = file.lexically_relative(root).generic_u8string();
        if (IsValidMaterialAssetKey(relative)) { return world.GetAssetManager().RegisterMaterial(root, relative, &error, true, nullptr, std::nullopt); }
        if (IsValidShaderAssetKey(relative)) { return world.GetAssetManager().RegisterShaderAsset(root, relative, &error, true, nullptr, std::nullopt); }
        if (IsValidAnimationAssetKey(relative))
        {
            std::optional<fs::file_time_type> original, current;
            AnimationClip savedClip;
            if (!ReadAnimationFileTime(file, original, error) || !savedClip.Load(file, &error)) { return false; }
            if (!savedClip.importSource)
            { return Log::Error("This clip has no import source. Use ReloadSavedAnimation to reload its saved keys.", &error); }
            if (motionImporter.empty() || projectRoot.empty())
            { return Log::Error("Source reimport requires the project's root directory and MMD importer executable.", &error); }
            MmdImportRequest request;
            if (!ResolveMmdReimport(savedClip, projectRoot, root, request, error)) { MIKU_CORE_ERROR("{}", error); return false; }
            const std::atomic_bool cancelled{false};
            MmdImportResult baked = ImportMmdMotion(motionImporter, request, cancelled);
            if (!baked.error.empty()) { return Log::Error(std::move(baked.error), &error); }
            if (!ReadAnimationFileTime(file, current, error)) { return false; }
            if (current != original) { return Log::Error("The animation changed during reimport: " + file.u8string(), &error); }
            return SaveBakedMotion(file, request.targetMesh, baked.clip, savedClip.skeletonAsset);
        }
        std::optional<SceneAsset> asset = SceneAsset::Load(file, &error);
        if (!asset) { return false; }
        if (world.GetAssetManager().FindMeshAsset(relative) && !world.ReplaceMeshAsset(relative, *asset, &error)) { return false; }
        database.ReplaceCachedAsset(file, std::move(*asset));
        return true;
    }

    bool EditorSceneDocument::ReimportResource(const fs::path& file)
    {
        error.clear();
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        const std::string key = resolved.lexically_relative(root).generic_u8string();
        return world.GetAssetManager().ReloadResource(root, key, &error);
    }

    bool EditorSceneDocument::ReloadSavedAnimation(const fs::path& path)
    {
        error.clear();
        const fs::path file = ResolveContentFile(path);
        return !file.empty() && world.ReloadAnimationClip(file, file.lexically_relative(root).generic_u8string(), &error);
    }

    bool EditorSceneDocument::SaveBakedMotion(const fs::path& destination, const fs::path& targetModel,
                                             AnimationClip& clip, const std::string& previousSkeleton)
    {
        error.clear();
        const std::string clipKey = destination.lexically_relative(root).generic_u8string();
        if (!IsValidAnimationAssetKey(clipKey)) { return Log::Error("Expected a .anim destination inside project content", &error); }
        std::string meshKey;
        NewlyRegisteredAssets temporary;
        if (!RegisterModel(targetModel, meshKey, &temporary))
        { DiscardNewAssets(temporary); return false; }
        const MeshAssetInfo* mesh = world.GetAssetManager().FindMeshAsset(meshKey);
        if (mesh && clip.skeletonAsset.empty()) { clip.skeletonAsset = mesh->skeletonAsset; }
        AnimationClip previousRig;
        previousRig.skeletonAsset = previousSkeleton;
        const bool compatible = previousSkeleton.empty() || world.IsAnimationCompatible(meshKey, previousRig, &error);
        const bool savedClip = compatible && world.SaveAnimationClip(destination, meshKey, clipKey, clip, &error);
        DiscardNewAssets(temporary);
        return savedClip;
    }

    bool EditorSceneDocument::NewWorld()
    {
        error.clear();
        world.NewMap();
        worldPath.clear();
        saved = false;
        return true;
    }

    bool EditorSceneDocument::OpenWorld(const fs::path& file, AssetLoadProgress* progress)
    {
        error.clear();
        if (!IsWorldFile(file)) { return Log::Error("Expected a .map file: " + file.u8string(), &error); }
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty() || !ReplaceFromFile(resolved, progress)) { return false; }
        worldPath = resolved;
        saved = true;
        if (progress) { progress->Report(AssetLoadStage::Complete, resolved.filename().u8string()); }
        return true;
    }

    bool EditorSceneDocument::ReplaceFromFile(const fs::path& file, AssetLoadProgress* progress, bool recovery)
    {
        if (progress && !progress->Continue(&error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::ReadScene, file.filename().u8string()); }
        NewlyRegisteredAssets assets;
        const bool opened = world.OpenMap(file, root, &error, [&](EntityRegistry& pending) {
            if (!PrepareAssets(pending, assets, progress)) { return false; }
            if (progress) { progress->Report(AssetLoadStage::CommitWorld, file.filename().u8string()); }
            return !progress || progress->Continue(&error);
        }, recovery);
        if (!opened) { DiscardNewAssets(assets); }
        return opened;
    }

    bool EditorSceneDocument::AddLevel(const fs::path& file, bool alwaysLoaded)
    {
        error.clear();
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        if (!worldPath.empty() && resolved == worldPath)
        { return Log::Error("Cannot add the current map as its own sublevel", &error); }
        LevelStreaming entry;
        entry.map = resolved.lexically_relative(root).generic_u8string();
        entry.loaded = entry.visible = true;
        entry.alwaysLoaded = alwaysLoaded;
        NewlyRegisteredAssets assets;
        const bool added = world.AddStreamingLevel(std::move(entry), root, &error, [&](EntityRegistry& pending) {
            return PrepareAssets(pending, assets);
        });
        if (!added) { DiscardNewAssets(assets); }
        return added;
    }

    bool EditorSceneDocument::RemoveLevel(LevelId id)
    {
        error.clear();
        return IsLevelSaved(world.GetEntityRegistry(), id, &error) && world.RemoveStreamingLevel(id, &error);
    }

    bool EditorSceneDocument::SetLevelLoaded(LevelId id, bool loaded)
    {
        error.clear();
        if (!loaded) { return IsLevelSaved(world.GetEntityRegistry(), id, &error) && world.UnloadStreamLevel(id, &error); }
        NewlyRegisteredAssets assets;
        const bool ok = world.LoadStreamLevel(id, root, &error, [&](EntityRegistry& pending) {
            return PrepareAssets(pending, assets);
        });
        if (!ok) { DiscardNewAssets(assets); }
        return ok;
    }

    bool EditorSceneDocument::UpdateLevelStreaming(const glm::vec3& viewpoint)
    {
        error.clear();
        NewlyRegisteredAssets assets;
        const bool ok = world.UpdateLevelStreaming(viewpoint, root, &error, [&](EntityRegistry& pending) {
            return PrepareAssets(pending, assets);
        });
        if (!ok) { DiscardNewAssets(assets); }
        return ok;
    }

    bool EditorSceneDocument::SetLevelVisible(LevelId id, bool visible)
    {
        error.clear();
        return world.SetLevelVisible(id, visible, &error);
    }

    bool EditorSceneDocument::SetLevelAlwaysLoaded(LevelId id, bool alwaysLoaded)
    {
        error.clear();
        if (alwaysLoaded && !world.GetLevel(id) && !SetLevelLoaded(id, true)) { return false; }
        return world.SetLevelAlwaysLoaded(id, alwaysLoaded, &error);
    }

    bool EditorSceneDocument::SetLevelVolumes(LevelId id, const std::vector<LevelStreamingVolume>& volumes)
    {
        error.clear();
        return world.SetLevelVolumes(id, volumes, &error);
    }

    bool EditorSceneDocument::SetCurrentLevel(LevelId id)
    {
        error.clear();
        return world.SetCurrentLevel(id) || Log::Error("Select a loaded, visible level", &error);
    }

    bool EditorSceneDocument::MoveEntitiesToLevel(const std::vector<SceneEntity>& entities, LevelId id)
    {
        error.clear();
        return world.MoveEntitiesToLevel(entities, id, &error);
    }

    SceneEntity EditorSceneDocument::AddModel(const fs::path& file, glm::vec3 position)
    {
        error.clear();
        if (!glm::all(glm::isfinite(position)))
        {
            Log::Error("Invalid model placement position", &error);
            return NullSceneEntity;
        }
        std::string key;
        NewlyRegisteredAssets newAssets;
        if (!RegisterModel(file, key, &newAssets)) { return NullSceneEntity; }
        auto& registry = world.GetEntityRegistry();
        const SceneEntity entity = registry.CreateEntity(file.stem().u8string());
        if (entity == NullSceneEntity)
        {
            DiscardNewAssets(newAssets);
            Log::Error("Cannot create a mesh entity", &error);
            return NullSceneEntity;
        }
        registry.TryGet<TransformComponent>(entity)->position = position;
        if (world.GetAssetManager().FindMeshAsset(key)->boneNames.empty()) { registry.Add<StaticMeshComponent>(entity).SetModel(key); }
        else { registry.Add<SkeletalMeshComponent>(entity).SetModel(key); }
        return entity;
    }

    bool EditorSceneDocument::AssignModel(const fs::path& file, const std::vector<SceneEntity>& targets)
    {
        error.clear();
        EntityRegistry& registry = world.GetEntityRegistry();
        if (targets.empty() || std::any_of(targets.begin(), targets.end(), [&](SceneEntity entity) { return !registry.IsValid(entity); }))
        { return Log::Error("Select live entities to assign a model", &error); }
        std::string key;
        if (!RegisterModel(file, key)) { return false; }
        for (SceneEntity entity : targets)
        {
            registry.SetMeshType(entity, !world.GetAssetManager().FindMeshAsset(key)->boneNames.empty());
            MeshComponent& mesh = *registry.GetMesh(entity);
            if (mesh.asset != key)
            {
                if (SkeletalMeshComponent* skeletal = registry.TryGet<SkeletalMeshComponent>(entity))
                {
                    skeletal->boneRotations.clear();
                    skeletal->boneRotationInputs.clear();
                    skeletal->bonePositionInputs.clear();
                    skeletal->animationClip.clear();
                    skeletal->secondaryMotion = {};
                    skeletal->sectionPhysics.clear();
                    skeletal->animationOnlySections.clear();
                    skeletal->sectionMotionWeights.clear();
                    world.ClearAnimationPreview(entity);
                }
            }
            mesh.SetModel(key);
        }
        return true;
    }

    bool EditorSceneDocument::Save()
    {
        error.clear();
        if (worldPath.empty()) { return Log::Error("Choose a map filename before saving.", &error); }
        return SaveAs(worldPath);
    }

    bool EditorSceneDocument::SaveAs(const fs::path& file)
    {
        error.clear();
        const fs::path destination = ResolveScenePath(file);
        if (destination.empty() || !WriteScene(destination)) { return false; }
        worldPath = destination;
        saved = true;
        return true;
    }

    fs::path EditorSceneDocument::ResolveScenePath(const fs::path& file)
    {
        if (file.empty() || !file.has_filename())
        { Log::Error("Choose a map filename.", &error); return {}; }
        fs::path target = file.is_absolute() ? file : root / file;
        if (!target.has_extension()) { target += AssetFileExtensions::Map; }
        std::error_code ec;
        const fs::path destination = fs::weakly_canonical(target, ec);
        const fs::path relative = destination.lexically_relative(root);
        if (ec || root.empty() || !IsWorldFile(target) || !IsWorldFile(destination) || relative.empty() ||
            !IsValidAssetKey(relative.generic_u8string()))
        { Log::Error("Choose a .map file inside project content: " + file.u8string(), &error); return {}; }
        return destination;
    }

    bool EditorSceneDocument::WriteScene(const fs::path& destination, bool recovery)
    {
        return world.SaveWorld(destination, root, &error, recovery);
    }

    bool EditorSceneDocument::WriteRecoveryCopy(const fs::path& backup)
    {
        error.clear();
        if (!backup.is_absolute()) { return Log::Error("Expected an absolute autosave path", &error); }
        return WriteScene(backup, true);
    }

    bool EditorSceneDocument::RestoreRecoveryCopy(const fs::path& backup, const fs::path& original)
    {
        error.clear();
        if (!backup.is_absolute()) { return Log::Error("Expected an absolute autosave path", &error); }
        fs::path destination;
        bool exists = false;
        if (!original.empty())
        {
            destination = ResolveScenePath(original);
            if (destination.empty()) { return false; }
            std::error_code ec;
            exists = fs::exists(destination, ec);
            if (ec || (exists && !fs::is_regular_file(destination, ec)))
            { return Log::Error("Invalid original scene location: " + destination.u8string(), &error); }
        }
        if (!ReplaceFromFile(backup, nullptr, true)) { return false; }
        worldPath = std::move(destination);
        saved = exists;
        return true;
    }
}
