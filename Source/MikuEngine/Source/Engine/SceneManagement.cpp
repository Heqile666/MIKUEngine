#include "mikupch.h"
#include "Engine/World/World.h"
#include "Engine/Animation/SkeletalMeshPose.h"
#include "Engine/Materials/MaterialBindings.h"
#include <cmath>

namespace MIKU
{
    const PrimitiveSceneProxy* World::FindPrimitiveSceneProxy(SceneEntity entity) const
    {
        // The inspector can run after a model replacement but before the next SyncScene.
        const auto it = primitives.find(entity);
        if (it == primitives.end()) { return nullptr; }
        const auto* mesh = registry.GetMesh(entity);
        if (!mesh || mesh->asset != it->second.mesh.asset || mesh->sectionIndex != it->second.mesh.sectionIndex ||
            assetManager.HasChanged(mesh->asset)) { return nullptr; }
        return scene.FindPrimitive(entt::to_integral(entity));
    }

    bool World::UploadPose(SkeletalMeshPose& pose) const
    {
        if (pose.pendingUpload.Empty()) { return true; }
        auto* resources = assetManager.GetRenderResources();
        if (!resources || !resources->UpdateDynamicGeometry(pose.geometry, pose.vertices,
                pose.pendingUpload.GetRanges(pose.asset->skin->blocks))) { return false; }
        pose.pendingUpload.Clear();
        return true;
    }

    void World::BuildMeshBatches(PrimitiveSceneProxy& proxy, const MeshAsset& asset, const MeshComponent& mesh,
                                 const SkeletalMeshPose* pose) const
    {
        const bool whole = mesh.sectionIndex == MeshComponent::AllSections;
        const size_t first = whole ? 0 : mesh.sectionIndex;
        const size_t end = whole ? asset.sections.size() : first + 1;
        proxy.meshBatches.clear();
        proxy.meshBatches.reserve(end - first);
        proxy.instances.clear();
        proxy.instances.reserve(mesh.instances.size());
        std::vector<const ShaderParameterValues*> instanceData;
        instanceData.reserve(mesh.instances.size());
        for (const auto& instance : mesh.instances)
        {
            proxy.instances.push_back(instance.transform.GetRelativeTransform());
            instanceData.push_back(&instance.customData);
        }
        for (size_t i = first; i < end; ++i)
        {
            const MeshSlotOverrides* override = mesh.FindSectionOverride(asset, i);
            if (!mesh.IsVisibleSection(asset, i, override)) { continue; }
            const auto& section = asset.sections[i];
            auto& batch = proxy.meshBatches.emplace_back();
            batch.sectionIndex = static_cast<uint32>(i);
            batch.geometry = asset.geometry;
            batch.firstVertex = section.firstVertex;
            batch.vertexCount = section.vertexCount;
            if (pose) { batch.deformation = pose->geometry; }
            const auto& minimum = batch.deformation ? pose->sectionBounds[i].first : section.boundsMin;
            const auto& maximum = batch.deformation ? pose->sectionBounds[i].second : section.boundsMax;
            batch.localCenter = (minimum + maximum) * .5f;
            batch.localExtent = (maximum - minimum) * .5f;
            batch.surface = MaterialBindings::BindSurface(assetManager, asset, i, override);
            batch.BindInputs(section.attributes, mesh.primitiveData, instanceData);
        }
        proxy.meshTint = mesh.meshTint;
        proxy.castsShadow = mesh.castsShadow;
        proxy.occlusionCapsules = mesh.occlusionCapsules;
        proxy.isSky = mesh.isSky;
    }

    void World::CollectPrimitiveUpdate(SceneUpdateBatch& updates, SceneEntity entity, PrimitiveRegistration& previous,
                                       const MeshAsset& asset, const MeshComponent& mesh, const glm::mat4& localToWorld,
                                       bool visible, SkeletalMeshPose* pose)
    {
        const PrimitiveId id = entt::to_integral(entity);
        if (pose && visible && !UploadPose(*pose)) { visible = false; pose = nullptr; }
        const uint64 poseBuffer = pose && pose->geometry ? pose->geometry->id : 0;
        const uint64 poseRevision = poseBuffer ? pose->revision : 0;
        if (renderResourcesDirty || previous.meshAsset != &asset || !previous.mesh.HasSameRenderState(mesh) ||
            previous.poseBuffer != poseBuffer || MaterialBindings::SurfaceBindingsChanged(assetManager, asset, mesh))
        {
            PrimitiveSceneInfo info{id, {}};
            BuildMeshBatches(info.proxy, asset, mesh, pose);
            info.proxy.localToWorld = localToWorld;
            info.proxy.visible = visible;
            updates.addedOrChanged.push_back(std::move(info));
            previous.mesh = mesh;
            previous.meshAsset = &asset;
        }
        else
        {
            if (previous.localToWorld != localToWorld) { updates.transforms.push_back({id, localToWorld}); }
            if (previous.visible != visible) { updates.visibility.push_back({id, visible}); }
            if (poseBuffer && previous.poseRevision != poseRevision)
            { updates.dynamicData.push_back({id, pose->geometry, pose->sectionBounds}); }
        }
        previous.lastSeen = collectionIndex;
        previous.localToWorld = localToWorld;
        previous.visible = visible;
        previous.poseBuffer = poseBuffer;
        previous.poseRevision = poseRevision;
    }

    template<class T>
    static bool UpdateComponent(std::unique_ptr<T>& previous, const T* current)
    {
        if (!current && !previous) { return false; }
        if (!current) { previous.reset(); return true; }
        if (previous && *previous == *current) { return false; }
        if (previous) { *previous = *current; }
        else { previous = std::make_unique<T>(*current); }
        return true;
    }

    void World::UpdateSceneNodes(bool& lightsDirty, bool& volumesDirty)
    {
        const auto& components = GetEntityRegistry();
        // Direct registry writes are legal. Compare local inputs once and propagate ancestor changes
        // in parent-first order, independent of actor order and without recursive hierarchy walks.
        std::vector<SceneEntity> pending;
        for (SceneEntity entity : components.GetEntities())
        {
            for (auto next = entity; next != NullSceneEntity; next = components.GetParent(next))
            {
                auto& node = sceneNodes[next];
                if (node.visited == collectionIndex) { break; }
                node.visited = collectionIndex;
                pending.push_back(next);
            }
            while (!pending.empty())
            {
                const auto current = pending.back();
                pending.pop_back();
                auto& node = sceneNodes.at(current);
                auto parent = components.GetParent(current);
                if (parent != NullSceneEntity && sceneNodes.at(parent).resolved != collectionIndex)
                { parent = NullSceneEntity; } // Invalid direct hierarchy edit. Break the cycle for this sync.
                const auto* ancestor = parent == NullSceneEntity ? nullptr : &sceneNodes.at(parent);
                const auto& local = *components.TryGet<TransformComponent>(current);
                if (!node.resolved || node.parent != parent || !(node.local == local) ||
                    (ancestor && ancestor->changed == collectionIndex))
                {
                    node.local = local;
                    node.parent = parent;
                    node.world = local.GetRelativeTransform();
                    node.rotation = glm::quat(glm::radians(local.rotationDegrees));
                    if (ancestor)
                    {
                        node.world = ancestor->world * node.world;
                        node.rotation = ancestor->rotation * node.rotation;
                    }
                    node.changed = collectionIndex;
                }
                node.resolved = collectionIndex;
            }
            auto& node = sceneNodes.at(entity);
            const bool visible = components.IsVisible(entity);
            const bool changed = node.visible != visible || node.changed == collectionIndex;
            node.visible = visible;
            lightsDirty |= UpdateComponent(node.directional, components.TryGet<DirectionalLightComponent>(entity));
            lightsDirty |= UpdateComponent(node.point, components.TryGet<PointLightComponent>(entity));
            lightsDirty |= UpdateComponent(node.spot, components.TryGet<SpotLightComponent>(entity));
            lightsDirty |= changed && node.HasLight();
            volumesDirty |= UpdateComponent(node.volume, components.TryGet<PostProcessVolumeComponent>(entity));
            volumesDirty |= changed && node.volume != nullptr;
        }
        for (auto it = sceneNodes.begin(); it != sceneNodes.end();)
        {
            if (it->second.visited == collectionIndex) { ++it; continue; }
            lightsDirty |= it->second.HasLight();
            volumesDirty |= it->second.volume != nullptr;
            it = sceneNodes.erase(it);
        }
    }

    void World::CollectLighting(SceneUpdateBatch& updates, const WorldEnvironmentSettings& settings)
    {
        const auto* lightLayout = assetManager.GetLightParameterLayout(settings.sceneLighting.shader);
        auto setResponse = [lightLayout](LightSceneProxy& light, const auto& component) {
            light.diffuseScale = component.diffuseScale;
            light.specularScale = component.specularScale;
            if (!lightLayout) { return; }
            if (!ValidateLightParameters(lightLayout, component.parameters))
            { Log::Error("Invalid light parameters"); return; }
            light.SetParameters(*lightLayout, component.parameters);
        };
        std::vector<LightSceneProxy> lights;
        for (SceneEntity entity : registry.GetEntities())
        {
            const auto& node = sceneNodes.at(entity);
            if (!node.visible || !node.HasLight()) { continue; }
            const auto& localToWorld = node.world;
            const DirectionalLightComponent* component = node.directional.get();
            if (component)
            {
                const glm::vec3 direction = node.rotation * component->direction;
                const float lengthSquared = glm::dot(direction, direction);
                if (lengthSquared > 0.0f && std::isfinite(lengthSquared))
                {
                    LightSceneProxy light{RenderLightType::Directional, {}, glm::normalize(direction), glm::max(component->color, glm::vec3(0)),
                                      (std::max)(0.0f, component->intensity), 0, 0};
                    setResponse(light, *component);
                    light.castsShadow = component->castsShadow;
                    light.shadow = component->shadow;
                    if (light.shadow.projection)
                    {
                        // The light participates in the normal actor hierarchy, including its parent transform.
                        if (std::abs(glm::determinant(localToWorld)) <= 1e-12f) { light.shadow.projection.reset(); }
                        else
                        {
                            auto& projection = *light.shadow.projection;
                            projection.matrix *= glm::inverse(localToWorld);
                            if (projection.referenceDirection)
                            { projection.referenceDirection = node.rotation * *projection.referenceDirection; }
                        }
                    }
                    light.shadowBias = component->shadowBias;
                    lights.push_back(light);
                }
            }

            if (const PointLightComponent* point = node.point.get())
            {
                LightSceneProxy light{RenderLightType::Point, glm::vec3(localToWorld[3]),
                                  node.rotation * glm::vec3(0, 0, 1), point->color,
                                  point->intensity, point->range, 0};
                light.sourceRadius = point->sourceRadius;
                light.sourceLength = point->sourceLength;
                light.falloffExponent = point->falloffExponent;
                light.inverseSquaredFalloff = point->inverseSquaredFalloff;
                setResponse(light, *point);
                light.castsShadow = point->castsShadow;
                light.shadow = point->shadow;
                lights.push_back(light);
            }
            if (const SpotLightComponent* spot = node.spot.get())
            {
                const glm::vec3 direction = node.rotation * spot->direction;
                if (glm::dot(direction, direction) > 0)
                {
                    LightSceneProxy light{RenderLightType::Spot, glm::vec3(localToWorld[3]), glm::normalize(direction),
                                      spot->color, spot->intensity, spot->range, glm::cos(glm::radians(spot->angleDegrees))};
                    light.innerConeCosine = glm::cos(glm::radians(spot->innerAngleDegrees));
                    light.sourceRadius = spot->sourceRadius;
                    light.sourceLength = spot->sourceLength;
                    light.falloffExponent = spot->falloffExponent;
                    light.inverseSquaredFalloff = spot->inverseSquaredFalloff;
                    setResponse(light, *spot);
                    light.castsShadow = spot->castsShadow;
                    light.shadow = spot->shadow;
                    lights.push_back(light);
                }
            }
        }
        updates.lights = std::move(lights);
    }

    SceneUpdateBatch World::CollectSceneUpdates()
    {
        const auto& components = GetEntityRegistry();
        SceneUpdateBatch updates;
        const auto& settings = components.GetRenderSettings();
        if (renderResourcesDirty || !(settings == lastEnvironment) ||
            MaterialBindings::BindingsChanged(assetManager, settings.shadingMask.shader, settings.shadingMask.parameters) ||
            MaterialBindings::BindingsChanged(assetManager, settings.sceneLighting.shader, settings.sceneLighting.parameters))
        {
            lastEnvironment = settings;
            updates.environment = MaterialBindings::ResolveEnvironment(assetManager, settings);
        }

        ++collectionIndex;
        bool lightsDirty = renderResourcesDirty || updates.environment.has_value();
        bool volumesDirty = renderResourcesDirty;
        UpdateSceneNodes(lightsDirty, volumesDirty);
        if (lightsDirty) { CollectLighting(updates, settings); }
        if (volumesDirty) { UpdatePostProcessVolumes(); }
        for (SceneEntity entity : components.GetEntities())
        {
            const auto& node = sceneNodes.at(entity);
            const auto& localToWorld = node.world;
            const bool visible = node.visible;
            const MeshComponent* mesh = components.GetMesh(entity);
            if (!mesh) { continue; }
            const MeshAssetMap::const_iterator asset = assetManager.GetMeshes().find(mesh->asset);
            if (asset == assetManager.GetMeshes().end()) { continue; }
            if (mesh->sectionIndex != MeshComponent::AllSections && mesh->sectionIndex >= asset->second.sections.size()) { continue; }
            PrimitiveRegistration& primitive = primitives[entity];
            if (components.TryGet<SkeletalMeshComponent>(entity) && !asset->second.skin) { continue; }
            SkeletalMeshPose* pose = visible ? GetPose(entity, asset->second) : nullptr;
            CollectPrimitiveUpdate(updates, entity, primitive, asset->second, *mesh, localToWorld, visible, pose);
        }
        for (PrimitiveMap::iterator it = primitives.begin(); it != primitives.end();)
        {
            PrimitiveRegistration& primitive = it->second;
            if (primitive.lastSeen == collectionIndex)
            {
                ++it;
            }
            else
            {
                if (primitive.meshAsset) { updates.removed.push_back(entt::to_integral(it->first)); }
                it = primitives.erase(it);
            }
        }
        assetManager.ClearChanges();
        renderResourcesDirty = false;
        return updates;
    }
}
