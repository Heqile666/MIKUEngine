#include "EditorSceneDocument.h"
#include "Editor/Animation/MmdMotionImport.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"
#include "Engine/Scene/World.h"
#include "Engine/Scene/SceneWorldFile.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include "Foundation/Log/Log.h"
#include "Foundation/Mathematics/MathUtility.h"

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        std::optional<std::size_t> FindMaterialSlot(const MeshComponent& mesh, const MeshAssetInfo* info,
                                                    const std::string& name)
        {
            if (!info) { return std::nullopt; }
            const std::vector<std::string>::const_iterator found = std::find(info->materialSlots.begin(), info->materialSlots.end(), name);
            if (found == info->materialSlots.end()) { return std::nullopt; }
            const std::size_t index = static_cast<std::size_t>(found - info->materialSlots.begin());
            if (mesh.sectionIndex != MeshComponent::AllSections &&
                (mesh.sectionIndex >= info->sectionMaterialSlots.size() || info->sectionMaterialSlots[mesh.sectionIndex] != index))
            { return std::nullopt; }
            return index;
        }
    }

    EditorSceneDocument::EditorSceneDocument(World& world, RuntimeAssetDatabase& database, fs::path contentRoot,
                                             fs::path projectStartupMesh, fs::path motionImporter, fs::path projectRoot)
        : world(world), database(database), projectStartupMesh(std::move(projectStartupMesh)),
          motionImporter(std::move(motionImporter)), projectRoot(std::move(projectRoot))
    {
        std::error_code ec;
        root = fs::canonical(contentRoot, ec);
        if (ec) { Log::Error("Cannot resolve content directory: " + contentRoot.u8string(), &error); }
    }

    bool EditorSceneDocument::IsWorldFile(const fs::path& file)
    {
        return AssetFileExtensions::IsScene(file.extension().u8string());
    }

    fs::path EditorSceneDocument::ResolveContentFile(const fs::path& file)
    {
        std::error_code ec;
        const fs::path resolved = root.empty() ? fs::path{} : fs::canonical(AssetFileExtensions::ResolveForRead(file.is_absolute() ? file : root / file), ec);
        const fs::path relative = resolved.lexically_relative(root);
        if (ec || relative.empty() || !IsValidMeshAssetKey(relative.generic_u8string()) || !fs::is_regular_file(resolved, ec))
        {
            Log::Error("Expected a file inside the project content directory: " + file.u8string(), &error);
            return {};
        }
        return resolved;
    }

    bool EditorSceneDocument::RegisterModel(const fs::path& file, const fs::path& primary, std::string& key,
                                            NewlyRegisteredAssets* newAssets, AssetLoadProgress* progress)
    {
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        std::error_code ec;
        if (!primary.empty() && fs::equivalent(resolved, primary, ec)) { key.clear(); return true; }
        key = resolved.lexically_relative(root).generic_u8string();
        if (world.FindMeshAsset(key)) { return true; }
        if (progress && !progress->Continue(&error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::ImportModel, key); }
        const SceneAsset* asset = database.ImportAsset(resolved, &error);
        if (!asset || !world.RegisterMeshAsset(key, *asset, &error, newAssets ? &newAssets->shaders : nullptr,
                                               newAssets ? &newAssets->textures : nullptr, progress)) { return false; }
        if (newAssets) { newAssets->models.push_back(key); }
        return true;
    }

    bool EditorSceneDocument::OpenModel(const fs::path& file, AssetLoadProgress* progress)
    {
        error.clear();
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        if (progress && !progress->Continue(&error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::ImportModel, resolved.filename().u8string()); }
        const SceneAsset* model = database.ImportAsset(resolved, &error);
        if (!model) { return false; }
        fs::path sidecar = resolved;
        sidecar.replace_extension(AssetFileExtensions::Scene);
        std::error_code ec;
        bool hasSidecar = fs::exists(sidecar, ec);
        if (!hasSidecar && !ec)
        {
            fs::path legacy = resolved;
            legacy.replace_extension(AssetFileExtensions::LegacyScene);
            if (fs::exists(legacy, ec)) { sidecar = std::move(legacy); hasSidecar = true; }
        }
        if (ec) { return Log::Error("Cannot inspect scene sidecar: " + sidecar.u8string(), &error); }
        EntityRegistry pending;
        NewlyRegisteredAssets newAssets;
        if (hasSidecar && (sidecar = ResolveContentFile(sidecar)).empty()) { return false; }
        if ((hasSidecar && !ReadWorld(sidecar, pending, resolved, newAssets, progress)) ||
            !world.Load(*model, &error, hasSidecar ? &pending : nullptr, progress))
        {
            DiscardNewAssets(newAssets);
            return false;
        }
        primaryMesh = resolved;
        worldPath = std::move(sidecar);
        saved = hasSidecar;
        return true;
    }

    fs::path EditorSceneDocument::FindLegacyMesh(const fs::path& worldFile, const fs::path& primary)
    {
        fs::path match;
        bool ambiguous = false;
        for (const char* extension : {".gltf", ".glb", ".json"})
        {
            fs::path candidate = worldFile;
            candidate.replace_extension(extension);
            std::error_code ec;
            if (!fs::is_regular_file(candidate, ec)) { continue; }
            if (candidate == primary || candidate == projectStartupMesh) { return candidate; }
            ambiguous |= !match.empty();
            match = candidate;
        }
        if (ambiguous) { Log::Error("Multiple models match the legacy scene: " + worldFile.u8string(), &error); return {}; }
        if (!match.empty()) { return match; }
        if (!projectStartupMesh.empty()) { return projectStartupMesh; }
        if (!primary.empty()) { return primary; }
        Log::Error("Legacy scene has no source model: " + worldFile.u8string(), &error);
        return {};
    }

    bool EditorSceneDocument::RegisterShader(std::string& key, std::vector<std::string>& newAssets, AssetLoadProgress* progress)
    {
        if (key.empty()) { return true; }
        const fs::path file = ResolveContentFile(fs::u8path(key));
        if (file.empty()) { return false; }
        if (AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::ShaderSource))
        { key = file.lexically_relative(root).generic_u8string(); }
        if (world.HasShaderAsset(key)) { return true; }
        if (!world.RegisterShaderAsset(root, key, &error, false, progress)) { return false; }
        newAssets.push_back(key);
        return true;
    }

    bool EditorSceneDocument::RegisterParameterTextures(const ShaderParameterValues& values, std::vector<std::string>& newTextures,
                                                        AssetLoadProgress* progress)
    {
        for (const ShaderParameterValues::value_type& entry : values)
        {
            const ShaderParameterValue& value = entry.second;
            if (!IsShaderResourceParameter(value.type) || value.texture == ShaderDefaultWhiteTexture ||
                world.HasShaderResource(value.texture)) { continue; }
            if (progress && !progress->Continue(&error)) { return false; }
            if (progress) { progress->Report(AssetLoadStage::UploadResource, value.texture); }
            if (!world.RegisterShaderResource(root, value.texture, &error)) { return false; }
            newTextures.push_back(value.texture);
            if (progress) { progress->ResourceLoaded(); }
        }
        return true;
    }

    bool EditorSceneDocument::ReadWorld(const fs::path& file, EntityRegistry& pending, const fs::path& primary,
                                        NewlyRegisteredAssets& newAssets, AssetLoadProgress* progress)
    {
        if (progress && !progress->Continue(&error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::ReadScene, file.filename().u8string()); }
        if (!LoadSceneWorld(file, pending, StaticMeshComponent::AllSections, &error)) { return false; }
        std::set<std::string> modelKeys;
        for (const SceneEntity entity : pending.GetEntities())
        { if (const MeshComponent* mesh = pending.GetMesh(entity)) { modelKeys.insert(mesh->asset); } }
        if (progress) { progress->SetModelCount(0, modelKeys.size()); }
        SceneRenderSettings& renderSettings = pending.GetRenderSettings();
        if (!RegisterShader(renderSettings.postProcessShader, newAssets.shaders, progress) ||
            !RegisterParameterTextures(renderSettings.postProcessParameters, newAssets.textures, progress) ||
            !RegisterShader(renderSettings.shadingMaskShader, newAssets.shaders, progress) ||
            !RegisterParameterTextures(renderSettings.shadingMaskParameters, newAssets.textures, progress) ||
            !RegisterShader(renderSettings.lightingShader, newAssets.shaders, progress) ||
            !RegisterParameterTextures(renderSettings.lightingParameters, newAssets.textures, progress)) { return false; }
        using ModelKeys = std::map<std::string, std::string>;
        ModelKeys registered;
        for (const SceneEntity entity : pending.GetEntities())
        {
            if (progress && !progress->Continue(&error)) { return false; }
            MeshComponent* mesh = pending.GetMesh(entity);
            if (!mesh) { continue; }
            if (!RegisterShader(mesh->shaderAsset, newAssets.shaders, progress) ||
                !RegisterParameterTextures(mesh->shaderParameters, newAssets.textures, progress)) { return false; }
            for (std::pair<const std::string, MeshMaterialOverride>& slot : mesh->materialOverrides)
            {
                if (!RegisterShader(slot.second.shaderAsset, newAssets.shaders, progress) ||
                    !RegisterParameterTextures(slot.second.shaderParameters, newAssets.textures, progress)) { return false; }
                for (const std::pair<const MeshTextureChannel, std::string>& texture : slot.second.textures)
                {
                    const std::string& key = texture.second;
                    if (key.empty() || world.HasModelTexture(key)) { continue; }
                    if (!world.RegisterModelTexture(root, key, &error)) { return false; }
                    newAssets.modelTextures.push_back(key);
                }
            }
            const std::pair<ModelKeys::iterator, bool> insertion = registered.try_emplace(mesh->asset);
            std::string& key = insertion.first->second;
            if (insertion.second)
            {
                const fs::path source = mesh->asset.empty() ? FindLegacyMesh(file, primary) : fs::u8path(mesh->asset);
                if (source.empty() || !RegisterModel(source, primary, key, &newAssets, progress)) { return false; }
                if (progress) { progress->SetModelCount(registered.size(), modelKeys.size()); }
            }
            mesh->asset = key;
            const SkeletalMeshComponent* rig = pending.TryGet<SkeletalMeshComponent>(entity);
            if (rig && !rig->animationClip.empty() && !world.HasAnimationClip(rig->animationClip))
            {
                const fs::path clip = ResolveContentFile(fs::u8path(rig->animationClip));
                if (clip.empty() || !world.LoadAnimationClip(clip, rig->animationClip, &error)) { return false; }
                newAssets.animations.push_back(rig->animationClip);
            }
            // The startup model is committed only after the complete sidecar has validated.
            if (key.empty() && !world.FindMeshAsset("") && mesh->sectionIndex != StaticMeshComponent::AllSections)
            {
                const SceneAsset* asset = database.ImportAsset(primary, &error);
                if (!asset) { return false; }
                if (mesh->sectionIndex >= asset->sections.size())
                { return Log::Error("Invalid startup mesh section: " + std::to_string(mesh->sectionIndex), &error); }
            }
            else if (!key.empty() && mesh->sectionIndex != StaticMeshComponent::AllSections &&
                     mesh->sectionIndex >= world.FindMeshAsset(key)->sectionNames.size())
            { return Log::Error("Invalid mesh section for " + key, &error); }
        }
        return true;
    }

    void EditorSceneDocument::DiscardNewAssets(const NewlyRegisteredAssets& assets)
    {
        for (const std::string& key : assets.models) { world.DiscardUnusedMeshAsset(key, false); }
        for (const std::string& key : assets.shaders) { world.DiscardUnusedShaderAsset(key); }
        for (const std::string& key : assets.textures) { world.DiscardUnusedShaderTexture(key); }
        for (const std::string& key : assets.modelTextures) { world.DiscardUnusedModelTexture(key); }
        for (const std::string& key : assets.animations) { world.DiscardUnusedAnimationClip(key); }
    }

    std::vector<fs::path> EditorSceneDocument::ReferencedFiles() const
    {
        std::vector<fs::path> files;
        for (const std::string& key : world.GetMeshAssetKeys())
        {
            const fs::path path = key.empty() ? primaryMesh : root / fs::u8path(key);
            if (!path.empty()) { files.push_back(path); }
        }
        // Undo can restore an override after the live entity has been cleared or deleted.
        for (const std::string& key : world.GetShaderAssetKeys()) { files.push_back(root / fs::u8path(key)); }
        for (const std::string& key : world.GetAnimationClipKeys()) { files.push_back(root / fs::u8path(key)); }
        for (const std::string& key : world.GetShaderTextureKeys()) { files.push_back(root / fs::u8path(key)); }
        for (const std::string& key : world.GetModelTextureKeys())
        {
            if (!world.HasShaderResource(key)) { files.push_back(root / fs::u8path(key)); }
        }
        if (!worldPath.empty()) { files.push_back(worldPath); }
        if (!projectStartupMesh.empty()) { files.push_back(projectStartupMesh); }
        return files;
    }

    bool EditorSceneDocument::Reimport(const fs::path& model)
    {
        error.clear();
        const fs::path file = ResolveContentFile(model);
        if (file.empty()) { return false; }
        const std::string relative = file.lexically_relative(root).generic_u8string();
        if (IsValidShaderAssetKey(relative)) { return world.RegisterShaderAsset(root, relative, &error, true); }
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
        const std::string key = file == primaryMesh ? std::string{} : file.lexically_relative(root).generic_u8string();
        if (world.FindMeshAsset(key) && !world.ReplaceMeshAsset(key, *asset, &error)) { return false; }
        database.ReplaceCachedAsset(file, std::move(*asset));
        return true;
    }

    bool EditorSceneDocument::ReimportTexture(const fs::path& file)
    {
        error.clear();
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        const std::string key = resolved.lexically_relative(root).generic_u8string();
        return world.ReloadTexture(root, key, &error);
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
        if (!RegisterModel(targetModel, primaryMesh, meshKey, &temporary))
        { DiscardNewAssets(temporary); return false; }
        const MeshAssetInfo* mesh = world.FindMeshAsset(meshKey);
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
        if (!world.ReplaceWorld(EntityRegistry{}, &error)) { return false; }
        // Cached startup meshes can still be selected in Details. Keep their source key for a portable save.
        worldPath.clear();
        saved = false;
        return true;
    }

    bool EditorSceneDocument::OpenWorld(const fs::path& file, AssetLoadProgress* progress)
    {
        error.clear();
        if (!IsWorldFile(file)) { return Log::Error("Expected a .scene file: " + file.u8string(), &error); }
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty() || !ReplaceFromFile(resolved, progress)) { return false; }
        worldPath = resolved;
        saved = true;
        return true;
    }

    bool EditorSceneDocument::ReplaceFromFile(const fs::path& file, AssetLoadProgress* progress)
    {
        EntityRegistry pending;
        NewlyRegisteredAssets newAssets;
        if (!ReadWorld(file, pending, primaryMesh, newAssets, progress))
        { DiscardNewAssets(newAssets); return false; }
        if (progress) { progress->Report(AssetLoadStage::CommitWorld, file.filename().u8string()); }
        if ((progress && !progress->Continue(&error)) || !world.ReplaceWorld(std::move(pending), &error))
        {
            DiscardNewAssets(newAssets);
            return false;
        }
        return true;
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
        if (!RegisterModel(file, primaryMesh, key, &newAssets)) { return NullSceneEntity; }
        EntityRegistry& registry = world.GetEntityRegistry();
        const SceneEntity entity = registry.CreateEntity(file.stem().u8string());
        if (entity == NullSceneEntity)
        {
            DiscardNewAssets(newAssets);
            Log::Error("Cannot create a mesh entity", &error);
            return NullSceneEntity;
        }
        registry.TryGet<TransformComponent>(entity)->position = position;
        registry.SetMeshType(entity, !world.FindMeshAsset(key)->boneNames.empty());
        registry.GetMesh(entity)->SetModel(key);
        return entity;
    }

    bool EditorSceneDocument::AssignModel(const fs::path& file, const std::vector<SceneEntity>& targets)
    {
        error.clear();
        EntityRegistry& registry = world.GetEntityRegistry();
        if (targets.empty() || std::any_of(targets.begin(), targets.end(), [&](SceneEntity entity) { return !registry.IsValid(entity); }))
        { return Log::Error("Select live entities to assign a model", &error); }
        std::string key;
        if (file.empty())
        {
            if (!world.FindMeshAsset("")) { return Log::Error("The document has no startup mesh", &error); }
        }
        else if (!RegisterModel(file, primaryMesh, key)) { return false; }
        for (SceneEntity entity : targets)
        {
            registry.SetMeshType(entity, !world.FindMeshAsset(key)->boneNames.empty());
            MeshComponent& mesh = *registry.GetMesh(entity);
            if (mesh.asset != key)
            {
                if (SkeletalMeshComponent* skeletal = registry.TryGet<SkeletalMeshComponent>(entity))
                {
                    skeletal->boneRotations.clear();
                    skeletal->animationClip.clear();
                    world.ClearAnimationPreview(entity);
                }
            }
            mesh.SetModel(key);
        }
        return true;
    }

    bool EditorSceneDocument::AssignShader(const fs::path& file, const std::vector<SceneEntity>& targets, bool* changed)
    {
        return ApplyShader(file, targets, {}, changed);
    }

    bool EditorSceneDocument::AssignMaterialSlotShader(const fs::path& file, const std::vector<SceneEntity>& targets,
                                                      const std::string& slot, bool* changed)
    {
        if (slot.empty())
        {
            if (changed) { *changed = false; }
            return Log::Error("Choose a material slot to assign a shader", &error);
        }
        return ApplyShader(file, targets, slot, changed);
    }

    bool EditorSceneDocument::ApplyShader(const fs::path& file, const std::vector<SceneEntity>& targets,
                                         const std::string& slot, bool* changed)
    {
        error.clear();
        if (changed) { *changed = false; }
        EntityRegistry& registry = world.GetEntityRegistry();
        if (targets.empty()) { return Log::Error("Select a mesh to assign a shader", &error); }
        for (SceneEntity entity : targets)
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh) { return Log::Error("Shader target is not a live mesh", &error); }
            if (slot.empty()) { continue; }
            if (!FindMaterialSlot(*mesh, world.FindMeshAsset(mesh->asset), slot))
            { return Log::Error("The selected mesh does not use slot " + slot, &error); }
        }
        std::string key;
        if (!file.empty())
        {
            const fs::path resolved = ResolveContentFile(file);
            if (resolved.empty()) { return false; }
            key = resolved.lexically_relative(root).generic_u8string();
            if (!world.RegisterShaderAsset(root, key, &error)) { return false; }
        }
        for (SceneEntity entity : targets)
        {
            MeshComponent& mesh = *registry.GetMesh(entity);
            if (slot.empty())
            {
                if (mesh.shaderAsset == key) { continue; }
                mesh.shaderAsset = key;
            }
            else
            {
                const std::map<std::string, MeshMaterialOverride>::iterator previous = mesh.materialOverrides.find(slot);
                if (previous == mesh.materialOverrides.end() && key.empty()) { continue; }
                if (previous != mesh.materialOverrides.end() && previous->second.shaderAsset == key) { continue; }
                MeshMaterialOverride& value = mesh.materialOverrides[slot];
                value.shaderAsset = key;
                if (value.IsDefault()) { mesh.materialOverrides.erase(slot); }
            }
            if (changed) { *changed = true; }
        }
        return true;
    }

    bool EditorSceneDocument::SetMaterialSlotTexture(const std::vector<SceneEntity>& targets, const std::string& slot,
        MeshTextureChannel channel, std::optional<std::string> texture, bool& changed)
    {
        error.clear();
        changed = false;
        if (targets.empty() || slot.empty()) { return Log::Error("Select a mesh material slot to edit its texture", &error); }
        EntityRegistry& registry = world.GetEntityRegistry();
        for (const SceneEntity entity : targets)
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh || !FindMaterialSlot(*mesh, world.FindMeshAsset(mesh->asset), slot))
            { return Log::Error("The selected mesh does not use slot " + slot, &error); }
        }
        if (texture && !texture->empty())
        {
            const fs::path path = ResolveContentFile(fs::u8path(*texture));
            if (path.empty()) { return false; }
            *texture = path.lexically_relative(root).generic_u8string();
            if (!world.RegisterModelTexture(root, *texture, &error)) { return false; }
        }
        for (const SceneEntity entity : targets)
        {
            MeshComponent& mesh = *registry.GetMesh(entity);
            if (!texture && !mesh.materialOverrides.count(slot)) { continue; }
            MeshMaterialOverride& material = mesh.materialOverrides[slot];
            if (texture)
            {
                const std::map<MeshTextureChannel, std::string>::const_iterator existing = material.textures.find(channel);
                if (existing != material.textures.end() && existing->second == *texture) { continue; }
                material.textures.insert_or_assign(channel, *texture);
            }
            else
            {
                if (!material.textures.erase(channel)) { continue; }
                if (material.IsDefault()) { mesh.materialOverrides.erase(slot); }
            }
            changed = true;
        }
        return true;
    }

    bool EditorSceneDocument::SetShaderParameter(const std::vector<SceneEntity>& targets, const std::string& slot,
        const std::string& shader, const std::string& name, std::optional<ShaderParameterValue> value, bool& changed)
    {
        error.clear();
        changed = false;
        const ShaderParameterLayout* layout = world.GetShaderParameterLayout(shader);
        const ShaderParameter* parameter = layout ? layout->Find(name) : nullptr;
        if (!parameter || targets.empty()) { return Log::Error("Shader parameter is unavailable: " + name, &error); }
        EntityRegistry& registry = world.GetEntityRegistry();
        for (const SceneEntity entity : targets)
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh) { return Log::Error("Select live meshes to edit a shader parameter", &error); }
            std::string effective = mesh->shaderAsset;
            if (!slot.empty())
            {
                const MeshAssetInfo* info = world.FindMeshAsset(mesh->asset);
                const std::optional<std::size_t> index = FindMaterialSlot(*mesh, info, slot);
                if (!index)
                { return Log::Error("The selected mesh no longer uses slot " + slot, &error); }
                const std::map<std::string, MeshMaterialOverride>::const_iterator override = mesh->materialOverrides.find(slot);
                if (override != mesh->materialOverrides.end() && !override->second.shaderAsset.empty()) { effective = override->second.shaderAsset; }
                else if (effective.empty() && *index < info->defaultShaders.size()) { effective = info->defaultShaders[*index]; }
            }
            if (effective != shader) { return Log::Error("The selected shader changed before the parameter edit", &error); }
        }
        if (value)
        {
            if (value->type != parameter->defaultValue.type) { return Log::Error("Parameter type changed: " + name, &error); }
            if (IsShaderResourceParameter(value->type))
            {
                if (value->texture != ShaderDefaultWhiteTexture)
                {
                    const fs::path path = ResolveContentFile(fs::u8path(value->texture));
                    if (path.empty()) { return false; }
                    value->texture = path.lexically_relative(root).generic_u8string();
                    if (!world.RegisterShaderResource(root, value->texture, &error)) { return false; }
                }
            }
            else
            {
                for (std::uint32_t i = 0; i < ShaderParameterComponents(value->type); ++i)
                {
                    if (!std::isfinite(value->numbers[i])) { return Log::Error("Invalid shader parameter number: " + name, &error); }
                }
            }
        }
        for (const SceneEntity entity : targets)
        {
            MeshComponent& mesh = *registry.GetMesh(entity);
            if (!slot.empty() && !value && mesh.materialOverrides.count(slot) == 0) { continue; }
            ShaderParameterValues& values = slot.empty() ? mesh.shaderParameters : mesh.materialOverrides[slot].shaderParameters;
            const ShaderParameterValues::iterator previous = values.find(name);
            if (value)
            {
                if (previous != values.end() && previous->second == *value) { continue; }
                values.insert_or_assign(name, *value);
            }
            else
            {
                if (previous == values.end()) { continue; }
                values.erase(previous);
                if (!slot.empty() && mesh.materialOverrides[slot].IsDefault()) { mesh.materialOverrides.erase(slot); }
            }
            changed = true;
        }
        return true;
    }

    bool EditorSceneDocument::Save()
    {
        error.clear();
        if (worldPath.empty()) { return Log::Error("Choose a scene filename before saving.", &error); }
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
        { Log::Error("Choose a scene filename.", &error); return {}; }
        fs::path target = file.is_absolute() ? file : root / file;
        if (!target.has_extension()) { target += AssetFileExtensions::Scene; }
        std::error_code ec;
        const fs::path destination = fs::weakly_canonical(target, ec);
        const fs::path relative = destination.lexically_relative(root);
        if (ec || root.empty() || !IsWorldFile(target) || !IsWorldFile(destination) || relative.empty() ||
            !IsValidMeshAssetKey(relative.generic_u8string()))
        { Log::Error("Choose a .scene file inside project content: " + file.u8string(), &error); return {}; }
        return destination;
    }

    bool EditorSceneDocument::WriteScene(const fs::path& destination)
    {
        const std::string defaultKey = primaryMesh.empty() ? std::string{} : primaryMesh.lexically_relative(root).generic_u8string();
        return world.ValidateMeshReferences(world.GetEntityRegistry(), &error) &&
               SaveSceneWorld(destination, world.GetEntityRegistry(), defaultKey, &error);
    }

    bool EditorSceneDocument::WriteRecoveryCopy(const fs::path& backup)
    {
        error.clear();
        if (!backup.is_absolute()) { return Log::Error("Expected an absolute autosave path", &error); }
        return WriteScene(backup);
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
        if (!ReplaceFromFile(backup)) { return false; }
        worldPath = std::move(destination);
        saved = exists;
        return true;
    }
}
