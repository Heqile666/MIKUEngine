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
        if (mesh.particleEmitter && !mesh.particleEmitter->IsValid(mesh.InstanceCount()))
        { return Log::Error("Invalid particle emitter on " + entityName, error); }
        if (mesh.sectionIndex != MeshComponent::AllSections && mesh.sectionIndex >= asset.sections.size())
        { return Log::Error("Invalid mesh section on " + entityName + ": " + std::to_string(mesh.sectionIndex), error); }
        for (const auto& [slot, edits] : mesh.slotOverrides)
        {
            if (!asset.info.FindSlot(slot))
            { return Log::Error("Unknown mesh slot on " + entityName + ": " + slot, error); }
            if (edits.baseColorTexture && !assetManager.HasModelTexture(*edits.baseColorTexture))
            { return Log::Error("Unknown base color texture on " + entityName + "/" + slot, error); }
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
        const auto* lightLayout = assetManager.GetLightParameterLayout(candidate.GetRenderSettings().sceneLighting.shader);
        const auto validLight = [&](const auto* light) { return !light || ValidateLightParameters(lightLayout, light->parameters); };
        for (const auto entity : candidate.GetEntities())
        {
            const auto& name = candidate.TryGet<NameComponent>(entity)->name;
            if (!VisitActorShaders(candidate, entity, [&](ShaderTarget target, const std::string& shader, const ShaderParameterValues& values) {
                if (!shader.empty() && !assetManager.HasShaderAsset(shader, target))
                { return Log::Error(std::string("Unknown ") + ShaderTargetName(target) + " shader on " + name + ": " + shader, error); }
                // Slot overrides can become inactive after changing the mesh program.
                return assetManager.ValidateResourceReferences(values, error) &&
                    (target == ShaderTarget::Surface || assetManager.ValidateShaderValues(shader, values, error));
            })) { return false; }
            if (!validLight(candidate.TryGet<DirectionalLightComponent>(entity)) || !validLight(candidate.TryGet<PointLightComponent>(entity)) ||
                !validLight(candidate.TryGet<SpotLightComponent>(entity))) { return Log::Error("Invalid light parameters on " + name, error); }
            const auto* mesh = candidate.GetMesh(entity);
            if (!mesh) { continue; }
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
    }

    void World::DiscardUnusedModelTexture(const std::string& key)
    {
        if (key.empty() || !assetManager.HasModelTexture(key)) { return; }
        for (SceneEntity entity : GetEntityRegistry().GetEntities())
        {
            const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
            if (!mesh) { continue; }
            for (const std::pair<const std::string, MeshSlotOverrides>& slot : mesh->slotOverrides)
            {
                if (slot.second.baseColorTexture == key) { return; }
            }
        }
        assetManager.ReleaseModelTexture(key);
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
            { if (usesResource(defaults.shaderParameters)) { return; } }
        }
        const auto& registry = GetEntityRegistry();
        for (const auto entity : registry.GetEntities())
        {
            if (!VisitActorShaders(registry, entity, [&](ShaderTarget, const auto&, const auto& values) {
                return !usesResource(values);
            })) { return; }
        }
        assetManager.ReleaseResource(key);
    }

    void World::DiscardUnusedModelShaderResources(const MeshAssetInfo& info)
    {
        for (const MeshSlot& defaults : info.slots)
        {
            if (!defaults.defaultShader.empty()) { DiscardUnusedShaderAsset(defaults.defaultShader); }
            for (const auto& entry : defaults.shaderParameters)
            {
                if (IsShaderResourceParameter(entry.second.type)) { DiscardUnusedShaderResource(entry.second.resourceKey); }
            }
        }
    }

    void World::DiscardUnusedShaderAsset(const std::string& key)
    {
        if (!assetManager.HasShaderAsset(key)) { return; }
        for (const MeshAssetMap::value_type& entry : assetManager.GetMeshes())
        {
            for (const MeshSlot& defaults : entry.second.info.slots)
            { if (defaults.defaultShader == key) { return; } }
        }
        const auto& registry = GetEntityRegistry();
        for (const auto entity : registry.GetEntities())
        {
            if (!VisitActorShaders(registry, entity, [&](ShaderTarget, const auto& shader, const auto&) {
                return shader != key;
            })) { return; }
        }
        assetManager.ReleaseShader(key);
    }
}
