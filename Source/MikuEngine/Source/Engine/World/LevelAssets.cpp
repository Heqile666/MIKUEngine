#include "mikupch.h"
#include "World.h"
#include "Engine/Components/SceneShaderReferences.h"
#include "Engine/Animation/SkeletalMeshPose.h"
#include <algorithm>
#include <map>
#include <cmath>

namespace MIKU
{
    bool World::ValidateMeshInstance(const EntityRegistry& registry, SceneEntity entity,
                                     const MeshAsset& asset, std::string* error) const
    {
        const auto& mesh = *registry.GetMesh(entity);
        const auto& entityName = registry.TryGet<NameComponent>(entity)->name;
        const auto* emitter = registry.TryGet<ParticleEmitterComponent>(entity);
        if (emitter && !emitter->IsValid(mesh.InstanceCount()))
        { return Log::Error("Invalid particle emitter on " + entityName, error); }
        if (mesh.sectionIndex != MeshComponent::AllSections && mesh.sectionIndex >= asset.sections.size())
        { return Log::Error("Invalid mesh section on " + entityName + ": " + std::to_string(mesh.sectionIndex), error); }
        for (const auto& [slot, edits] : mesh.slotOverrides)
        {
            if (!asset.info.FindSlot(slot))
            { return Log::Error("Unknown mesh slot on " + entityName + ": " + slot, error); }
            if (!edits.materialAsset.empty())
            {
                const auto* material = assetManager.FindMaterial(edits.materialAsset);
                if (!material || material->domain != MaterialDomain::Surface)
                { return Log::Error("Expected a surface material on " + entityName + "/" + slot + ": " + edits.materialAsset, error); }
            }
            for (int i = 0; i < 4; ++i)
            {
                if (!(edits.tint[i] >= 0 && edits.tint[i] <= 1))
                { return Log::Error("Invalid tint on " + entityName + "/" + slot, error); }
            }
        }
        if (const auto* rig = registry.TryGet<SkeletalMeshComponent>(entity))
        {
            if (!asset.skin) { return Log::Error("Skeletal mesh has no rig: " + entityName, error); }
            if (!rig->animationClip.empty() && !BindClip(asset, rig->animationClip, error)) { return false; }
            const auto& names = asset.info.boneNames;
            for (const auto& [bone, rotation] : rig->boneRotations)
            {
                if (std::find(names.begin(), names.end(), bone) == names.end() ||
                    !std::isfinite(rotation.x) || !std::isfinite(rotation.y) || !std::isfinite(rotation.z))
                { return Log::Error("Invalid bone pose on " + entityName + ": " + bone, error); }
            }
        }
        return true;
    }

    bool World::ValidateLevelAssets(const EntityRegistry& candidate, std::string* error) const
    {
        if (error) { error->clear(); }
        const auto* lightLayout = assetManager.GetLightParameterLayout(candidate.GetRenderSettings().GetLightingShader());
        const auto validLight = [&](const auto* light) { return !light || ValidateLightParameters(lightLayout, light->parameters); };
        for (const auto entity : candidate.GetEntities())
        {
            const auto& name = candidate.TryGet<NameComponent>(entity)->name;
            if (const auto* source = candidate.TryGet<AudioSourceComponent>(entity); source && !source->IsValid())
            { return Log::Error("Invalid audio source on " + name, error); }
            if (const auto* volume = candidate.TryGet<PostProcessVolumeComponent>(entity))
            {
                for (const auto& entry : volume->settings.postProcessMaterials)
                {
                    const auto* material = assetManager.FindMaterial(entry.material);
                    if (!material || material->domain != MaterialDomain::PostProcess ||
                        !(entry.blendWeight >= 0.f && entry.blendWeight <= 1.f))
                    { return Log::Error("Invalid post-process material on " + name + ": " + entry.material, error); }
                }
            }
            if (const auto* environment = candidate.TryGet<WorldEnvironmentComponent>(entity);
                environment && !assetManager.ValidateEnvironment(environment->settings, error)) { return false; }
            if (!VisitEntityShaders(candidate, entity, [&](ShaderTarget target, const std::string& shader, const ShaderParameterValues& values) {
                if (!shader.empty() && !assetManager.HasShaderAsset(shader, target))
                { return Log::Error(std::string("Unknown ") + ShaderTargetName(target) + " shader on " + name + ": " + shader, error); }
                // A component can inherit its program from the material on the mesh.
                return assetManager.ValidateResourceReferences(values, error) &&
                    (target == ShaderTarget::Surface || shader.empty() || assetManager.ValidateShaderValues(shader, values, error));
            })) { return false; }
            if (!validLight(candidate.TryGet<DirectionalLightComponent>(entity)) || !validLight(candidate.TryGet<PointLightComponent>(entity)) ||
                !validLight(candidate.TryGet<SpotLightComponent>(entity))) { return Log::Error("Invalid light parameters on " + name, error); }
            const auto* mesh = candidate.GetMesh(entity);
            if (!mesh)
            {
                if (candidate.TryGet<ParticleEmitterComponent>(entity))
                { return Log::Error("Particle emitter requires a mesh on " + name, error); }
                continue;
            }
            const auto asset = assetManager.GetMeshes().find(mesh->asset);
            if (asset == assetManager.GetMeshes().end()) { return Log::Error("Unknown mesh asset on " + name + ": " + mesh->asset, error); }
            if (!ValidateMeshInstance(candidate, entity, asset->second, error)) { return false; }
        }
        return true;
    }

    bool World::ReplaceMeshAsset(const std::string& key, const SceneAsset& asset, std::string* error)
    {
        if (error) { error->clear(); }
        const auto found = assetManager.GetMeshes().find(key);
        if (found == assetManager.GetMeshes().end()) { return Log::Error("Mesh is not registered: " + key, error); }
        MeshAsset replacement;
        if (!assetManager.PrepareMeshAsset(asset, replacement, error)) { return false; }
        const auto& registry = GetEntityRegistry();
        for (const auto entity : registry.GetEntities())
        {
            const auto* mesh = registry.GetMesh(entity);
            if (mesh && mesh->asset == key && !ValidateMeshInstance(registry, entity, replacement, error)) { return false; }
        }
        if (!assetManager.RegisterModelShaderResources(asset, replacement.info, error)) { return false; }

        // Mesh storage keeps its address. Drop poses for the old skeleton and replace proxies in place.
        for (const auto entity : registry.GetEntities())
        {
            const auto* mesh = registry.TryGet<SkeletalMeshComponent>(entity);
            if (mesh && mesh->asset == key) { ResetSecondaryMotion(entity); }
        }
        for (auto it = poses.begin(); it != poses.end();)
        {
            if (it->second->asset == &found->second) { it = poses.erase(it); }
            else { ++it; }
        }
        for (std::map<SceneEntity, AnimationPlayer>::iterator it = players.begin(); it != players.end();)
        {
            if (it->second.meshKey == key) { it = players.erase(it); }
            else { ++it; }
        }
        const MeshAssetInfo oldInfo = assetManager.PublishMesh(key, std::move(replacement));
        SyncScene();
        DiscardUnusedModelShaderResources(oldInfo);
        return true;
    }

    void World::DiscardUnusedMeshAsset(const std::string& key, bool discardDependencies)
    {
        if (key.empty() || !assetManager.GetMeshes().count(key)) { return; }
        for (SceneEntity entity : GetEntityRegistry().GetEntities())
        {
            const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
            if (!mesh) { continue; }
            if (mesh->asset == key) { return; }
        }
        // Synchronize removals or rebindings before releasing the backing GPU resources.
        SyncScene();
        const MeshAssetInfo oldInfo = assetManager.ReleaseMesh(key);
        if (discardDependencies) { DiscardUnusedModelShaderResources(oldInfo); }
        else
        {
            for (const auto& slot : oldInfo.slots) { DiscardUnusedMaterial(slot.material.asset); }
        }
    }

    void World::DiscardUnusedMaterial(const std::string& key)
    {
        if (key.empty() || !assetManager.FindMaterial(key)) { return; }
        for (const auto& item : assetManager.GetMeshes())
        {
            for (const auto& slot : item.second.info.slots) { if (slot.material.asset == key) { return; } }
        }
        const auto& registry = GetEntityRegistry();
        for (const auto entity : registry.GetEntities())
        {
            if (const auto* volume = registry.TryGet<PostProcessVolumeComponent>(entity))
            {
                for (const auto& entry : volume->settings.postProcessMaterials)
                { if (entry.material == key) { return; } }
            }
            const auto* mesh = registry.GetMesh(entity);
            if (!mesh) { continue; }
            for (const auto& item : mesh->slotOverrides) { if (item.second.materialAsset == key) { return; } }
        }
        auto removed = assetManager.materials.extract(key);
        const auto& material = removed.mapped();
        if (!material.shader.empty()) { DiscardUnusedShaderAsset(material.shader); }
        for (const auto& item : material.parameters)
        {
            if (IsShaderResourceParameter(item.second.type)) { DiscardUnusedShaderResource(item.second.resourceKey); }
        }
    }

    void World::DiscardUnusedShaderResource(const std::string& key)
    {
        if (BuiltinShaderResourceType(key) || !assetManager.HasShaderResource(key)) { return; }
        const auto usesResource = [&key](const ShaderParameterValues& values) {
            return std::any_of(values.begin(), values.end(), [&key](const ShaderParameterValues::value_type& entry) {
                return IsShaderResourceParameter(entry.second.type) && entry.second.resourceKey == key;
            });
        };
        for (const MeshAssetMap::value_type& entry : assetManager.GetMeshes())
        {
            for (const MeshSlot& defaults : entry.second.info.slots)
            { if (usesResource(defaults.material.parameters)) { return; } }
        }
        for (const auto& entry : assetManager.materials)
        { if (usesResource(entry.second.parameters)) { return; } }
        const auto& registry = GetEntityRegistry();
        for (const auto entity : registry.GetEntities())
        {
            if (const auto* environment = registry.TryGet<WorldEnvironmentComponent>(entity))
            {
                const auto& settings = environment->settings;
                if (usesResource(settings.shadowParameters) || usesResource(settings.lightingParameters)) { return; }
            }
            if (!VisitEntityShaders(registry, entity, [&](ShaderTarget, const auto&, const auto& values) {
                return !usesResource(values);
            })) { return; }
        }
        assetManager.ReleaseResource(key);
    }

    void World::DiscardUnusedModelShaderResources(const MeshAssetInfo& info)
    {
        for (const MeshSlot& defaults : info.slots)
        {
            DiscardUnusedMaterial(defaults.material.asset);
            if (!defaults.material.shader.empty()) { DiscardUnusedShaderAsset(defaults.material.shader); }
            for (const auto& entry : defaults.material.parameters)
            {
                if (IsShaderResourceParameter(entry.second.type)) { DiscardUnusedShaderResource(entry.second.resourceKey); }
            }
        }
    }

    void World::DiscardUnusedShaderAsset(const std::string& key)
    {
        if (!assetManager.HasShaderAsset(key)) { return; }
        for (const auto& entry : assetManager.materials)
        { if (entry.second.shader == key) { return; } }
        for (const MeshAssetMap::value_type& entry : assetManager.GetMeshes())
        {
            for (const MeshSlot& defaults : entry.second.info.slots)
            { if (defaults.material.shader == key) { return; } }
        }
        const auto& registry = GetEntityRegistry();
        for (const auto entity : registry.GetEntities())
        {
            if (const auto* environment = registry.TryGet<WorldEnvironmentComponent>(entity))
            {
                const auto& settings = environment->settings;
                if (settings.GetShadowShader() == key || settings.GetLightingShader() == key) { return; }
            }
            if (!VisitEntityShaders(registry, entity, [&](ShaderTarget, const auto& shader, const auto&) {
                return shader != key;
            })) { return; }
        }
        assetManager.ReleaseShader(key);
    }
}
