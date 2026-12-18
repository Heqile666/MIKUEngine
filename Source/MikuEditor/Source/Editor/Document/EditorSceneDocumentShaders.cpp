#include "EditorSceneDocument.h"
#include "Editor/AssetTools/ContentReferences.h"
#include "Editor/AssetTools/ProjectContent.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/World/World.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/Log/Log.h"
#include "Foundation/Text/Unicode.h"
#include <algorithm>
#include <cmath>

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        const MeshSlot* FindMeshSlot(const MeshComponent& mesh, const MeshAssetInfo* info, const std::string& name)
        {
            if (!info || name.empty()) { return nullptr; }
            const auto index = info->FindSlot(name);
            return index && mesh.UsesSlot(*info, *index) ? &info->slots[*index] : nullptr;
        }
    }

    bool EditorSceneDocument::AssignShaderToAllSlots(const fs::path& file, const std::vector<SceneEntity>& targets, bool* changed)
    {
        return ApplySurface(false, file, targets, {}, changed);
    }

    bool EditorSceneDocument::AssignSlotShader(const fs::path& file, const std::vector<SceneEntity>& targets,
                                                      const std::string& slot, bool* changed)
    {
        if (slot.empty())
        {
            if (changed) { *changed = false; }
            return Log::Error("Choose a mesh slot to assign a shader", &error);
        }
        return ApplySurface(false, file, targets, slot, changed);
    }

    bool EditorSceneDocument::SaveShaderSource(const fs::path& file, const std::string& expectedSource,
                                               const std::string& source, bool& sourceSaved)
    {
        error.clear();
        sourceSaved = false;
        const fs::path resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        if (!IsValidShaderAssetKey(resolved.lexically_relative(root).generic_u8string()))
        { return Log::Error("Expected a .hlsl file: " + file.u8string(), &error); }
        if (!IsValidUTF8(source) || source.find('\0') != std::string::npos)
        { return Log::Error("Shader source must be UTF-8 text.", &error); }

        std::string current;
        if (!ContentReferences::ReadOriginalBytes(resolved, current, error)) { return false; }
        if (current != expectedSource)
        { return Log::Error("Shader changed on disk. Reload it before saving: " + file.u8string(), &error); }
        if (current != source && !WriteTextFileAtomically(resolved, source, &error)) { return false; }
        sourceSaved = true;
        // Recompile even when only an include changed. Reimport publishes the new program only on success.
        return Reimport(resolved);
    }

    bool EditorSceneDocument::SaveSlotMaterialAs(const fs::path& file, SceneEntity entity, const std::string& slot)
    {
        const auto& assets = world.GetAssetManager();
        const auto* mesh = world.GetEntityRegistry().GetMesh(entity);
        const auto* defaults = mesh ? FindMeshSlot(*mesh, assets.FindMeshAsset(mesh->asset), slot) : nullptr;
        if (!defaults) { return Log::Error("Choose a live mesh section to save its material", &error); }
        const auto* edits = mesh->FindSlotOverride(slot);
        Material value = assets.ResolveMaterial(*defaults, edits);
        if (edits)
        {
            if (!edits->shaderAsset.empty() && edits->shaderAsset != value.shader)
            {
                value.shader = edits->shaderAsset;
                value.parameters.clear();
            }
            for (const auto& [name, parameter] : edits->shaderParameters) { value.parameters[name] = parameter; }
            value.baseColorFactor *= edits->tint;
        }
        return ProjectContent(root).CreateMaterial(file, value, error) && AssignSlotMaterial(file, {entity}, slot);
    }

    bool EditorSceneDocument::AssignSlotMaterial(const fs::path& file, const std::vector<SceneEntity>& targets,
                                                  const std::string& slot, bool* changed)
    {
        if (slot.empty())
        {
            if (changed) { *changed = false; }
            return Log::Error("Choose a mesh slot to assign a material", &error);
        }
        return ApplySurface(true, file, targets, slot, changed);
    }

    bool EditorSceneDocument::ApplySurface(bool material, const fs::path& file, const std::vector<SceneEntity>& targets,
                                         const std::string& slot, bool* changed)
    {
        error.clear();
        if (changed) { *changed = false; }
        EntityRegistry& registry = world.GetEntityRegistry();
        if (targets.empty()) { return Log::Error("Select a mesh to assign a shader", &error); }
        // Resolve the entire selection before editing any slot. Each used slot is written once.
        std::vector<std::pair<MeshComponent*, const MeshSlot*>> destinations;
        for (SceneEntity entity : targets)
        {
            MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh) { return Log::Error("Shader target is not a live mesh", &error); }
            const auto* info = world.GetAssetManager().FindMeshAsset(mesh->asset);
            if (!info) { return Log::Error("Missing mesh asset: " + mesh->asset, &error); }
            if (!slot.empty())
            {
                const auto* target = FindMeshSlot(*mesh, info, slot);
                if (!target) { return Log::Error("The selected mesh does not use slot " + slot, &error); }
                destinations.emplace_back(mesh, target);
                continue;
            }
            const auto previous = destinations.size();
            for (size_t i = 0; i < info->slots.size(); ++i)
            {
                if (mesh->UsesSlot(*info, i)) { destinations.emplace_back(mesh, &info->slots[i]); }
            }
            if (destinations.size() == previous) { return Log::Error("The selected mesh has no active slots", &error); }
        }
        std::string key;
        if (!file.empty())
        {
            const fs::path resolved = ResolveContentFile(file);
            if (resolved.empty()) { return false; }
            key = resolved.lexically_relative(root).generic_u8string();
            auto& assets = world.GetAssetManager();
            if (material ? !assets.RegisterMaterial(root, key, &error) : !assets.RegisterShaderAsset(root, key, &error))
            { return false; }
        }
        bool edited = false;
        for (const auto& [mesh, destination] : destinations)
        {
            edited |= material ? mesh->SetSlotMaterial(destination->name, key) : mesh->SetSlotShader(destination->name, key);
        }
        if (changed) { *changed = edited; }
        return true;
    }

    bool EditorSceneDocument::AssignPostProcessMaterial(const fs::path& file, const std::vector<SceneEntity>& targets,
                                                        std::optional<size_t> index, bool& changed)
    {
        error.clear();
        changed = false;
        if (targets.empty()) { return Log::Error("Select a post process volume", &error); }
        std::vector<PostProcessSettings*> destinations;
        for (const auto entity : targets)
        {
            auto* volume = world.GetEntityRegistry().TryGet<PostProcessVolumeComponent>(entity);
            if (!volume || (index && *index >= volume->settings.postProcessMaterials.size()))
            { return Log::Error("The post process material destination is no longer available", &error); }
            if (std::find(destinations.begin(), destinations.end(), &volume->settings) == destinations.end())
            { destinations.push_back(&volume->settings); }
        }
        const auto resolved = ResolveContentFile(file);
        if (resolved.empty()) { return false; }
        const auto key = resolved.lexically_relative(root).generic_u8string();
        if (!world.GetAssetManager().RegisterMaterial(root, key, &error, false, nullptr, MaterialDomain::PostProcess))
        { return false; }
        for (auto* settings : destinations)
        {
            auto& entries = settings->postProcessMaterials;
            if (index)
            {
                if (entries[*index].material == key) { continue; }
                entries[*index].material = key;
            }
            else { entries.push_back({key}); }
            changed = true;
        }
        return true;
    }

    bool EditorSceneDocument::SavePostProcessMaterialAs(const fs::path& file, const std::vector<SceneEntity>& targets,
                                                        size_t index, Material material)
    {
        error.clear();
        auto& assets = world.GetAssetManager();
        const auto* original = assets.FindMaterial(material.asset);
        if (targets.empty() || material.domain != MaterialDomain::PostProcess || !original ||
            original->domain != material.domain || original->shader != material.shader)
        { return Log::Error("Select a post process material to edit", &error); }
        for (const auto entity : targets)
        {
            const auto* volume = world.GetEntityRegistry().TryGet<PostProcessVolumeComponent>(entity);
            if (!volume || index >= volume->settings.postProcessMaterials.size() ||
                volume->settings.postProcessMaterials[index].material != material.asset)
            { return Log::Error("The post process material changed before saving", &error); }
        }
        const auto* layout = assets.GetShaderLayout(material.shader);
        if (!layout || (layout->RequiresReplacingTonemapper() && material.stage != PostProcessStage::ReplacingTonemapper))
        { return Log::Error("This shader requires the Replace tone mapper stage", &error); }
        NewlyRegisteredAssets added;
        bool changed = false;
        if (!assets.PrepareShaderResources(root, material.parameters, added.resources, &error, nullptr) ||
            !assets.ValidateShaderValues(material.shader, material.parameters, &error) ||
            !ProjectContent(root).CreateMaterial(file, material, error) ||
            !AssignPostProcessMaterial(file, targets, index, changed))
        { DiscardNewAssets(added); return false; }
        return true;
    }

    bool EditorSceneDocument::SetLightingModel(LightingModel model, const std::vector<SceneEntity>& targets, bool& changed)
    {
        error.clear();
        changed = false;
        auto& registry = world.GetEntityRegistry();
        if (targets.empty()) { return Log::Error("Select a world environment", &error); }
        std::vector<WorldEnvironmentSettings*> destinations;
        for (const auto entity : targets)
        {
            auto* environment = registry.TryGet<WorldEnvironmentComponent>(entity);
            if (!environment) { return Log::Error("The world environment is no longer available", &error); }
            if (environment->settings.lightingModel != model) { destinations.push_back(&environment->settings); }
        }
        if (destinations.empty()) { return true; }
        NewlyRegisteredAssets added;
        auto candidate = *destinations.front();
        candidate.SetLightingModel(model);
        auto& assets = world.GetAssetManager();
        if (!assets.PrepareEnvironment(root, candidate, added.resources, &error, nullptr))
        { DiscardNewAssets(added); return false; }
        const auto* layout = assets.GetLightParameterLayout(candidate.GetLightingShader());
        for (const auto entity : registry.GetEntities())
        {
            const auto valid = [&](const auto* light) { return !light || ValidateLightParameters(layout, light->parameters); };
            if (!valid(registry.TryGet<DirectionalLightComponent>(entity)) || !valid(registry.TryGet<PointLightComponent>(entity)) ||
                !valid(registry.TryGet<SpotLightComponent>(entity)))
            {
                DiscardNewAssets(added);
                return Log::Error("The lighting model is incompatible with the current light parameters", &error);
            }
        }
        for (auto* settings : destinations) { settings->SetLightingModel(model); }
        changed = true;
        return true;
    }

    bool EditorSceneDocument::SetShaderParameter(const std::vector<SceneEntity>& targets, const std::string& slot,
        const std::string& shader, const std::string& name, std::optional<ShaderParameterValue> value, bool& changed, ShaderTarget target)
    {
        error.clear();
        changed = false;
        // Only surface slots resolve an empty shader key to the built-in Lit layout.
        const auto* layout = shader.empty() && target != ShaderTarget::Surface ? nullptr : world.GetAssetManager().GetShaderLayout(shader);
        const ShaderParameter* parameter = layout ? layout->Find(name) : nullptr;
        if (!parameter || (target == ShaderTarget::Surface && targets.empty())) { return Log::Error("Shader parameter is unavailable: " + name, &error); }
        EntityRegistry& registry = world.GetEntityRegistry();
        std::vector<ShaderParameterValues*> bindings;
        if (target != ShaderTarget::Surface)
        {
            if (targets.empty() || (target != ShaderTarget::SceneLighting && target != ShaderTarget::ShadingMask))
            { return Log::Error("Invalid environment parameter destination", &error); }
            const bool lighting = target == ShaderTarget::SceneLighting;
            for (const auto entity : targets)
            {
                auto* environment = registry.TryGet<WorldEnvironmentComponent>(entity);
                if (!environment) { return Log::Error("Select a world environment", &error); }
                auto& settings = environment->settings;
                if ((lighting ? settings.GetLightingShader() : settings.GetShadowShader()) != shader)
                { return Log::Error("The lighting model changed before the edit", &error); }
                bindings.push_back(lighting ? &settings.lightingParameters : &settings.shadowParameters);
            }
        }
        else for (const SceneEntity entity : targets)
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh) { return Log::Error("Select live meshes to edit a shader parameter", &error); }
            const auto* defaults = FindMeshSlot(*mesh, world.GetAssetManager().FindMeshAsset(mesh->asset), slot);
            if (!defaults) { return Log::Error("Select a valid mesh slot to edit shader parameters", &error); }
            const auto* edits = mesh->FindSlotOverride(slot);
            const auto& effective = ResolveSurfaceShader(world.GetAssetManager().ResolveMaterial(*defaults, edits), edits);
            if (effective != shader) { return Log::Error("The selected shader changed before the parameter edit", &error); }
        }
        if (value)
        {
            if (value->type != parameter->defaultValue.type) { return Log::Error("Parameter type changed: " + name, &error); }
            if (IsShaderResourceParameter(value->type))
            {
                if (value->embeddedImage)
                { return Log::Error("Reset the slot to inherit embedded textures, or choose a project texture", &error); }
                if (value->resourceKey != DefaultShaderResource(value->type))
                {
                    const fs::path path = ResolveContentFile(fs::u8path(value->resourceKey));
                    if (path.empty()) { return false; }
                    value->resourceKey = path.lexically_relative(root).generic_u8string();
                }
                const bool existing = world.GetAssetManager().HasShaderResource(value->resourceKey);
                if (!world.GetAssetManager().PrepareShaderResource(root, *value, &error)) { return false; }
                if (!world.GetAssetManager().ValidateShaderResource(*parameter, value->resourceKey, &error))
                {
                    if (!existing) { world.DiscardUnusedShaderResource(value->resourceKey); }
                    return false;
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
        const auto update = [&](ShaderParameterValues& values) {
            if (!value) { return values.erase(name) != 0; }
            const auto previous = values.find(name);
            if (previous != values.end() && previous->second == *value) { return false; }
            values.insert_or_assign(name, *value);
            return true;
        };
        if (target != ShaderTarget::Surface)
        {
            for (auto* binding : bindings) { changed |= update(*binding); }
            return true;
        }
        for (const SceneEntity entity : targets)
        {
            auto& slots = registry.GetMesh(entity)->slotOverrides;
            if (!value && !slots.count(slot)) { continue; }
            auto& entry = slots[slot];
            changed |= update(entry.shaderParameters);
            if (entry.IsDefault()) { slots.erase(slot); }
        }
        return true;
    }
}
