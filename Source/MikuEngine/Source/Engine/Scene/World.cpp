#include "mikupch.h"
#include "World.h"
#include "Assets/SceneShaderReferences.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include <map>
#include <cmath>

namespace MIKU
{
    World::World(const std::string& name, std::filesystem::path cacheDirectory)
        : name(name), animationCacheDirectory(std::move(cacheDirectory)) {}

    World::World(const std::string& name, RenderResources& resources, std::filesystem::path cacheDirectory)
        : name(name), animationCacheDirectory(std::move(cacheDirectory)), sceneAssets(resources) {}

    World::~World() = default;

    const MeshAssetInfo* World::FindMeshAsset(const std::string& key) const
    {
        const MeshAssetMap::const_iterator found = sceneAssets.meshes.find(key);
        return found == sceneAssets.meshes.end() ? nullptr : &found->second.info;
    }

    std::vector<std::string> World::GetMeshAssetKeys() const
    {
        std::vector<std::string> keys;
        keys.reserve(sceneAssets.meshes.size());
        for (const MeshAssetMap::value_type& entry : sceneAssets.meshes) { keys.push_back(entry.first); }
        return keys;
    }

    bool World::GetMeshBounds(const MeshComponent& mesh, glm::vec3& minimum, glm::vec3& maximum) const
    {
        const MeshAssetMap::const_iterator found = sceneAssets.meshes.find(mesh.asset);
        if (found == sceneAssets.meshes.end()) { return false; }
        return GetBounds(mesh, found->second, nullptr, minimum, maximum);
    }

    bool World::GetEntityMeshBounds(SceneEntity entity, glm::vec3& minimum, glm::vec3& maximum) const
    {
        const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
        if (!mesh) { return false; }
        const MeshAssetMap::const_iterator found = sceneAssets.meshes.find(mesh->asset);
        if (found == sceneAssets.meshes.end()) { return false; }
        if (GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity) && !found->second.skin) { return false; }
        return GetBounds(*mesh, found->second, GetPose(entity, found->second), minimum, maximum);
    }

    bool World::GetBounds(const MeshComponent& mesh, const MeshAsset& asset, const PosedMesh* pose,
                          glm::vec3& minimum, glm::vec3& maximum) const
    {
        const bool whole = mesh.sectionIndex == MeshComponent::AllSections;
        const size_t first = whole ? 0 : mesh.sectionIndex;
        if (first >= asset.sections.size()) { return false; }
        const size_t end = whole ? asset.sections.size() : first + 1;
        bool visible = false;
        for (size_t i = first; i < end; ++i)
        {
            if (!asset.IsVisibleSection(mesh, i, asset.FindOverride(mesh, i))) { continue; }
            const MeshSection& section = asset.sections[i];
            const glm::vec3& low = pose ? pose->sectionBounds[i].first : section.boundsMin;
            const glm::vec3& high = pose ? pose->sectionBounds[i].second : section.boundsMax;
            const auto include = [&](const glm::vec3& a, const glm::vec3& b) {
                minimum = visible ? glm::min(minimum, a) : a;
                maximum = visible ? glm::max(maximum, b) : b;
                visible = true;
            };
            if (mesh.particleEmitter && mesh.particleEmitter->IsValid(mesh.InstanceCount()))
            {
                // Conservative bounds for all spawn points, rotations and times, including camera-facing planes.
                const auto& emitter = *mesh.particleEmitter;
                const float t = emitter.lifetime;
                const auto travel = emitter.spawnExtent + (glm::abs(emitter.velocity) + emitter.velocitySpread) * t +
                                    glm::abs(emitter.acceleration) * (.5f * t * t);
                const auto corner = glm::max(glm::abs(low), glm::abs(high)) * glm::max(emitter.startScale, emitter.endScale);
                const auto includeSource = [&](const TransformComponent& source) {
                    const auto radius = travel + glm::length(corner * source.scale);
                    include(source.position - radius, source.position + radius);
                };
                if (mesh.instances.empty()) { includeSource({}); }
                for (const auto& source : mesh.instances) { includeSource(source.transform); }
                continue;
            }
            if (mesh.instances.empty()) { include(low, high); continue; }
            const glm::vec3 extent = (high - low) * .5f;
            for (const auto& instance : mesh.instances)
            {
                const auto matrix = instance.transform.GetRelativeTransform();
                const glm::vec3 center(matrix * glm::vec4((low + high) * .5f, 1.f));
                const glm::vec3 radius = glm::abs(glm::vec3(matrix[0])) * extent.x +
                    glm::abs(glm::vec3(matrix[1])) * extent.y + glm::abs(glm::vec3(matrix[2])) * extent.z;
                include(center - radius, center + radius);
            }
        }
        return visible;
    }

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
            if (edits.baseColorTexture && !sceneAssets.HasModelTexture(*edits.baseColorTexture))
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
        const auto* lightLayout = sceneAssets.GetLightParameterLayout(candidate.GetRenderSettings().sceneLighting.shader);
        const auto validLight = [&](const auto* light) { return !light || ValidateLightParameters(lightLayout, light->parameters); };
        for (const auto entity : candidate.GetEntities())
        {
            const auto& name = candidate.TryGet<NameComponent>(entity)->name;
            if (!VisitActorShaders(candidate, entity, [&](ShaderTarget target, const std::string& shader, const ShaderParameterValues& values) {
                if (!shader.empty() && !sceneAssets.HasShaderAsset(shader, target))
                { return Log::Error(std::string("Unknown ") + ShaderTargetName(target) + " shader on " + name + ": " + shader, error); }
                // Slot overrides can become inactive after changing the mesh program.
                return sceneAssets.ValidateResourceReferences(values, error) &&
                    (target == ShaderTarget::Surface || sceneAssets.ValidateShaderValues(shader, values, error));
            })) { return false; }
            if (!validLight(candidate.TryGet<DirectionalLightComponent>(entity)) || !validLight(candidate.TryGet<PointLightComponent>(entity)) ||
                !validLight(candidate.TryGet<SpotLightComponent>(entity))) { return Log::Error("Invalid light parameters on " + name, error); }
            const auto* mesh = candidate.GetMesh(entity);
            if (!mesh) { continue; }
            const auto asset = sceneAssets.meshes.find(mesh->asset);
            if (asset == sceneAssets.meshes.end()) { return Log::Error("Unknown mesh asset on " + name + ": " + mesh->asset, error); }
            if (!ValidateMeshInstance(candidate, entity, asset->second, error)) { return false; }
        }
        return true;
    }

    void World::Tick(float deltaSeconds)
    {
        if (std::isfinite(deltaSeconds) && deltaSeconds > 0.f) { worldTimeSeconds += deltaSeconds; }
        AdvanceAnimations(deltaSeconds);
    }

    bool World::ReplacePersistentLevel(EntityRegistry replacement, std::string* error)
    {
        if (!ValidateLevelAssets(replacement, error)) { return false; }
        ClearPrimitives();
        persistentLevel.Replace(std::move(replacement));
        return true;
    }

    bool World::RegisterMeshAsset(const std::string& assetKey, const SceneAsset& asset, std::string* error,
                                  std::vector<std::string>* addedShaders, std::vector<std::string>* addedResources,
                                  AssetLoadProgress* progress)
    {
        if (error) { error->clear(); }
        if (assetKey.empty() || !IsValidAssetKey(assetKey))
        { return Log::Error("Expected a project-relative mesh asset key: " + assetKey, error); }
        if (sceneAssets.meshes.find(assetKey) != sceneAssets.meshes.end()) { return true; }
        if (progress && !progress->Continue(error)) { return false; }
        if (progress) { progress->Report(AssetLoadStage::UploadMesh, assetKey); }
        MeshAsset prepared;
        if (!sceneAssets.PrepareMeshAsset(asset, prepared, error)) { return false; }
        if (!sceneAssets.RegisterModelShaderResources(asset, prepared.info, error, addedShaders, addedResources, progress)) { return false; }
        sceneAssets.meshes.emplace(assetKey, std::move(prepared));
        return true;
    }

    bool World::ReplaceMeshAsset(const std::string& key, const SceneAsset& asset, std::string* error)
    {
        if (error) { error->clear(); }
        MeshAssetMap::iterator found = sceneAssets.meshes.find(key);
        if (found == sceneAssets.meshes.end()) { return Log::Error("Mesh is not registered: " + key, error); }
        MeshAsset replacement;
        if (!sceneAssets.PrepareMeshAsset(asset, replacement, error)) { return false; }
        const auto& registry = GetEntityRegistry();
        for (const auto entity : registry.GetEntities())
        {
            const auto* mesh = registry.GetMesh(entity);
            if (mesh && mesh->asset == key && !ValidateMeshInstance(registry, entity, replacement, error)) { return false; }
        }
        if (!sceneAssets.RegisterModelShaderResources(asset, replacement.info, error)) { return false; }

        // Mesh storage keeps its address. Drop poses for the old skeleton and replace proxies in place.
        for (auto& [entity, primitive] : primitives)
        {
            if (primitive.pose && primitive.pose->asset == &found->second) { primitive.pose.reset(); }
        }
        const MeshAssetInfo oldInfo = std::move(found->second.info);
        for (std::map<SceneEntity, AnimationPlayer>::iterator it = players.begin(); it != players.end();)
        {
            if (it->second.meshKey == key) { it = players.erase(it); }
            else { ++it; }
        }
        found->second = std::move(replacement);
        sceneAssets.MarkChanged(key);
        SyncScene();
        DiscardUnusedModelShaderResources(oldInfo);
        return true;
    }

    void World::DiscardUnusedMeshAsset(const std::string& key, bool discardDependencies)
    {
        if (key.empty()) { return; }
        const MeshAssetMap::iterator asset = sceneAssets.meshes.find(key);
        if (asset == sceneAssets.meshes.end()) { return; }
        for (SceneEntity entity : GetEntityRegistry().GetEntities())
        {
            const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
            if (!mesh) { continue; }
            if (mesh->asset == key) { return; }
        }
        // Synchronize removals or rebindings before releasing the backing GPU resources.
        SyncScene();
        const MeshAssetInfo oldInfo = std::move(asset->second.info);
        sceneAssets.meshes.erase(asset);
        if (discardDependencies) { DiscardUnusedModelShaderResources(oldInfo); }
    }

    bool World::LoadModel(const std::string& key, const SceneAsset& asset, std::string* error, AssetLoadProgress* progress)
    {
        if (FindMeshAsset(key)) { return Log::Error("Model is already registered: " + key, error); }
        if (!RegisterMeshAsset(key, asset, error, nullptr, nullptr, progress)) { return false; }
        const Actor model = SpawnActor(asset.name.empty() ? name : asset.name);
        const Actor light = model.IsValid() ? SpawnActor("Directional Light") : Actor{};
        if (!light.IsValid())
        {
            if (model.IsValid()) { DestroyActor(model); }
            DiscardUnusedMeshAsset(key);
            return Log::Error("Cannot create model scene for " + key, error);
        }
        auto& registry = GetEntityRegistry();
        registry.SetMeshType(model.GetId(), !FindMeshAsset(key)->boneNames.empty());
        registry.GetMesh(model.GetId())->SetModel(key);
        light.AddComponent<DirectionalLightComponent>();
        SyncScene();
        return true;
    }

    void World::DiscardUnusedModelTexture(const std::string& key)
    {
        if (key.empty() || !sceneAssets.HasModelTexture(key)) { return; }
        for (SceneEntity entity : GetEntityRegistry().GetEntities())
        {
            const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
            if (!mesh) { continue; }
            for (const std::pair<const std::string, MeshSlotOverrides>& slot : mesh->slotOverrides)
            {
                if (slot.second.baseColorTexture == key) { return; }
            }
        }
        sceneAssets.ReleaseModelTexture(key);
    }

    void World::DiscardUnusedShaderResource(const std::string& key)
    {
        if (BuiltinShaderResourceType(key) || !sceneAssets.HasShaderResource(key)) { return; }
        const auto usesResource = [&key](const ShaderParameterValues& values) {
            return std::any_of(values.begin(), values.end(), [&key](const ShaderParameterValues::value_type& entry) {
                return IsShaderResourceParameter(entry.second.type) && entry.second.resourceKey == key;
            });
        };
        for (const MeshAssetMap::value_type& entry : sceneAssets.meshes)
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
        sceneAssets.ReleaseResource(key);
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
        if (!sceneAssets.HasShaderAsset(key)) { return; }
        for (const MeshAssetMap::value_type& entry : sceneAssets.meshes)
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
        sceneAssets.ReleaseShader(key);
    }
}
