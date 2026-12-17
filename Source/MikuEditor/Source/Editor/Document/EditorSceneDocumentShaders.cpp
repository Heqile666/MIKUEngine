#include "EditorSceneDocument.h"
#include "Engine/World/World.h"
#include "Foundation/Log/Log.h"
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
        return ApplyShader(file, targets, {}, changed);
    }

    bool EditorSceneDocument::AssignSlotShader(const fs::path& file, const std::vector<SceneEntity>& targets,
                                                      const std::string& slot, bool* changed)
    {
        if (slot.empty())
        {
            if (changed) { *changed = false; }
            return Log::Error("Choose a mesh slot to assign a shader", &error);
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
            if (!world.GetAssetManager().RegisterShaderAsset(root, key, &error)) { return false; }
        }
        bool edited = false;
        for (const auto& [mesh, destination] : destinations)
        {
            edited |= mesh->SetSlotShader(destination->name, key);
        }
        if (changed) { *changed = edited; }
        return true;
    }

    bool EditorSceneDocument::SetBaseColorTexture(const std::vector<SceneEntity>& targets, const std::string& slot,
        std::optional<std::string> texture, bool& changed)
    {
        error.clear();
        changed = false;
        if (targets.empty() || slot.empty()) { return Log::Error("Select a mesh slot to edit its texture", &error); }
        EntityRegistry& registry = world.GetEntityRegistry();
        for (const SceneEntity entity : targets)
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh || !FindMeshSlot(*mesh, world.GetAssetManager().FindMeshAsset(mesh->asset), slot))
            { return Log::Error("The selected mesh does not use slot " + slot, &error); }
        }
        if (texture && !texture->empty())
        {
            const fs::path path = ResolveContentFile(fs::u8path(*texture));
            if (path.empty()) { return false; }
            *texture = path.lexically_relative(root).generic_u8string();
            if (!world.GetAssetManager().RegisterModelTexture(root, *texture, &error)) { return false; }
        }
        for (const SceneEntity entity : targets)
        {
            MeshComponent& mesh = *registry.GetMesh(entity);
            if (!texture && !mesh.slotOverrides.count(slot)) { continue; }
            MeshSlotOverrides& overrides = mesh.slotOverrides[slot];
            if (overrides.baseColorTexture == texture) { continue; }
            overrides.baseColorTexture = texture;
            if (overrides.IsDefault()) { mesh.slotOverrides.erase(slot); }
            changed = true;
        }
        return true;
    }

    namespace
    {
        struct PassBinding
        {
            std::string& shader;
            ShaderParameterValues& parameters;
            PostProcessSettings* volume = nullptr;
        };

        bool GetPassBindings(EntityRegistry& registry, ShaderTarget target, const std::vector<SceneEntity>& entities,
                             std::vector<PassBinding>& bindings)
        {
            switch (target)
            {
            case ShaderTarget::SceneLighting:
            case ShaderTarget::ShadingMask:
                for (auto entity : entities)
                {
                    auto* environment = registry.TryGet<WorldEnvironmentComponent>(entity);
                    if (!environment) { return false; }
                    auto& settings = environment->settings;
                    auto& pass = target == ShaderTarget::SceneLighting ? settings.sceneLighting : settings.shadingMask;
                    bindings.push_back({pass.shader, pass.parameters});
                }
                break;
            case ShaderTarget::PostProcess:
                for (auto entity : entities)
                {
                    auto* volume = registry.TryGet<PostProcessVolumeComponent>(entity);
                    if (!volume) { return false; }
                    auto& settings = volume->settings;
                    bindings.push_back({settings.postProcessShader, settings.postProcessParameters, &settings});
                }
                break;
            default: return false;
            }
            return !bindings.empty();
        }
    }

    bool EditorSceneDocument::AssignPassShader(ShaderTarget target, const fs::path& file,
                                               const std::vector<SceneEntity>& targets, bool& changed)
    {
        error.clear();
        changed = false;
        auto& registry = world.GetEntityRegistry();
        std::vector<PassBinding> bindings;
        if (!GetPassBindings(registry, target, targets, bindings)) { return Log::Error("Invalid shader destination", &error); }
        std::string key;
        NewlyRegisteredAssets added;
        if (!file.empty())
        {
            const auto resolved = ResolveContentFile(file);
            if (resolved.empty()) { return false; }
            key = resolved.lexically_relative(root).generic_u8string();
            if (!RegisterShader(target, key, added.shaders)) { DiscardNewAssets(added); return false; }
        }
        if (target == ShaderTarget::SceneLighting)
        {
            const auto* layout = world.GetAssetManager().GetLightParameterLayout(key);
            for (auto entity : registry.GetEntities())
            {
                auto valid = [&](const auto* light) { return !light || ValidateLightParameters(layout, light->parameters); };
                if (!valid(registry.TryGet<DirectionalLightComponent>(entity)) || !valid(registry.TryGet<PointLightComponent>(entity)) ||
                    !valid(registry.TryGet<SpotLightComponent>(entity)))
                {
                    DiscardNewAssets(added);
                    return Log::Error("The selected lighting shader is incompatible with the current light parameters", &error);
                }
            }
        }
        for (auto& binding : bindings)
        {
            if (binding.volume)
            {
                const auto bit = PostProcessSettings::FieldBit(&PostProcessSettings::postProcessShader);
                if (!(binding.volume->OverrideMask() & bit)) { changed = true; }
                binding.volume->explicitOverrides |= bit;
            }
            if (binding.shader == key) { continue; }
            binding.shader = key;
            binding.parameters.clear();
            changed = true;
        }
        return true;
    }

    bool EditorSceneDocument::SetShaderParameter(const std::vector<SceneEntity>& targets, const std::string& slot,
        const std::string& shader, const std::string& name, std::optional<ShaderParameterValue> value, bool& changed, ShaderTarget target)
    {
        error.clear();
        changed = false;
        const ShaderParameterLayout* layout = world.GetAssetManager().GetShaderLayout(shader);
        const ShaderParameter* parameter = layout ? layout->Find(name) : nullptr;
        if (!parameter || (target == ShaderTarget::Surface && targets.empty())) { return Log::Error("Shader parameter is unavailable: " + name, &error); }
        EntityRegistry& registry = world.GetEntityRegistry();
        std::vector<PassBinding> bindings;
        if (target != ShaderTarget::Surface)
        {
            if (!GetPassBindings(registry, target, targets, bindings)) { return Log::Error("Invalid shader destination", &error); }
            for (const auto& binding : bindings)
            {
                if (binding.shader != shader) { return Log::Error("The selected pass shader changed before the edit", &error); }
            }
        }
        else for (const SceneEntity entity : targets)
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh) { return Log::Error("Select live meshes to edit a shader parameter", &error); }
            const auto* defaults = FindMeshSlot(*mesh, world.GetAssetManager().FindMeshAsset(mesh->asset), slot);
            if (!defaults) { return Log::Error("Select a valid mesh slot to edit shader parameters", &error); }
            const auto& effective = ResolveSurfaceShader(*defaults, mesh->FindSlotOverride(slot));
            if (effective != shader) { return Log::Error("The selected shader changed before the parameter edit", &error); }
        }
        if (value)
        {
            if (value->type != parameter->defaultValue.type) { return Log::Error("Parameter type changed: " + name, &error); }
            if (IsShaderResourceParameter(value->type))
            {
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
            for (auto& binding : bindings) { changed |= update(binding.parameters); }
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
