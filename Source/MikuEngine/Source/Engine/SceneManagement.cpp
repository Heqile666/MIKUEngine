#include "mikupch.h"
#include "Engine/World/World.h"
#include "Engine/Animation/SkeletalMeshPose.h"
#include "Engine/Materials/MaterialBindings.h"
#include <cmath>
#include <unordered_set>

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

    static InstanceFrame SampleParticles(const MeshComponent& mesh, const ParticleEmitterComponent& emitter, double time)
    {
        InstanceFrame frame;
        frame.vectorName = ParticleEmitterComponent::StateInput;
        const size_t count = mesh.InstanceCount() * emitter.particlesPerSource;
        frame.transforms.reserve(count);
        frame.values.reserve(count);
        for (uint32 i = 0; i < count; ++i)
        {
            TransformComponent transform;
            if (!mesh.instances.empty()) { transform = mesh.instances[i / emitter.particlesPerSource].transform; }
            const auto sample = emitter.Sample(time, i);
            transform.position += sample.offset;
            transform.scale *= sample.scale;
            if (emitter.faceCamera) { transform.rotationDegrees.x = transform.rotationDegrees.y = 0.f; }
            transform.rotationDegrees.z += sample.rotationDegrees;
            frame.transforms.push_back(transform.GetRelativeTransform());
            frame.values.push_back(sample.state);
        }
        return frame;
    }

    bool World::UploadPose(SkeletalMeshPose& pose) const
    {
        if (pose.pendingUpload.Empty()) { return true; }
        auto* resources = assetManager.GetRenderResources();
        const auto ranges = pose.pendingUpload.GetRanges(pose.asset->skin->blocks);
        const bool initial = !pose.geometry;
        if (!resources || !resources->UpdateDynamicGeometry(pose.geometry, pose.vertices, ranges)) { return false; }
        pose.uploadBytes = initial ? pose.vertices.size() * sizeof(SceneVertex) : 0;
        if (!initial)
        {
            for (const auto& range : ranges) { pose.uploadBytes += range.count * sizeof(SceneVertex); }
        }
        pose.pendingUpload.Clear();
        return true;
    }

    void World::BuildMeshBatches(PrimitiveSceneProxy& proxy, const MeshAsset& asset, const MeshComponent& mesh,
                                 const SkeletalMeshPose* pose, const ParticleEmitterComponent* emitter,
                                 bool allowGpuParticles) const
    {
        const bool whole = mesh.sectionIndex == MeshComponent::AllSections;
        const size_t first = whole ? 0 : mesh.sectionIndex;
        const size_t end = whole ? asset.sections.size() : first + 1;
        proxy.meshBatches.clear();
        proxy.meshBatches.reserve(end - first);
        proxy.instances.clear();
        proxy.gpuEmitter.reset();
        proxy.cameraFacing = emitter && emitter->faceCamera;
        proxy.preserveParticleOrder = emitter && emitter->preserveParticleOrder;
        if (emitter && !emitter->IsValid(mesh.InstanceCount())) { return; }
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
        }
        proxy.meshTint = mesh.meshTint;
        proxy.castsShadow = mesh.castsShadow && !proxy.cameraFacing;
        proxy.occlusionCapsules = proxy.cameraFacing ? std::vector<OcclusionCapsule>{} : mesh.occlusionCapsules;
        proxy.isSky = mesh.isSky;
        proxy.shadowOnly = mesh.shadowOnly;
        if (allowGpuParticles && emitter && proxy.SupportsGpuParticles())
        {
            proxy.gpuEmitter = ParticleEmitterProxy{*emitter, emitter->Cycles(worldTimeSeconds)};
        }
        const bool cpuParticles = emitter && !proxy.gpuEmitter;
        const auto copies = cpuParticles ? emitter->particlesPerSource : 1u;
        std::vector<const ShaderParameterValues*> instanceData;
        if (cpuParticles) { proxy.instances.resize(mesh.InstanceCount() * copies); }
        else { proxy.instances.reserve(mesh.instances.size()); }
        instanceData.reserve(mesh.instances.size() * copies);
        for (const auto& source : mesh.instances)
        {
            if (!cpuParticles)
            {
                auto transform = source.transform;
                if (proxy.cameraFacing) { transform.rotationDegrees.x = transform.rotationDegrees.y = 0.f; }
                proxy.instances.push_back(transform.GetRelativeTransform());
            }
            instanceData.insert(instanceData.end(), copies, &source.customData);
        }
        if (cpuParticles && mesh.instances.empty()) { instanceData.resize(copies, nullptr); }
        for (auto& batch : proxy.meshBatches)
        {
            batch.BindInputs(asset.sections[batch.sectionIndex].attributes, mesh.primitiveData, instanceData);
            if (pose)
            {
                for (const auto& [input, value] : pose->PrimitiveVectorsForSection(batch.sectionIndex))
                { batch.UpdatePrimitiveVector(input, value); }
            }
        }
        if (cpuParticles) { proxy.ApplyInstanceFrame(SampleParticles(mesh, *emitter, worldTimeSeconds)); }
    }

    void World::CollectPrimitiveUpdate(SceneUpdateBatch& updates, SceneEntity entity, PrimitiveRegistration& previous,
                                       const MeshAsset& asset, const MeshComponent& mesh, const glm::mat4& localToWorld,
                                       bool visible, SkeletalMeshPose* pose)
    {
        const PrimitiveId id = entt::to_integral(entity);
        if (pose && visible && !UploadPose(*pose)) { visible = false; pose = nullptr; }
        const uint64 poseBuffer = pose && pose->geometry ? pose->geometry->id : 0;
        const uint64 poseInputLayout = pose ? pose->inputLayout : 0;
        const uint64 poseRevision = poseBuffer || poseInputLayout ? pose->revision : 0;
        // A seek or teleport starts a new velocity history, including on follower meshes.
        const uint64 motionEpoch = pose ? pose->motionEpoch : 0;
        const bool emitterChanged = UpdateComponent(previous.emitter, registry.TryGet<ParticleEmitterComponent>(entity));
        if (renderResourcesDirty || previous.meshAsset != &asset || emitterChanged || !previous.mesh.HasSameRenderState(mesh) ||
            previous.poseBuffer != poseBuffer || previous.poseInputLayout != poseInputLayout || previous.motionEpoch != motionEpoch ||
            MaterialBindings::SurfaceBindingsChanged(assetManager, asset, mesh))
        {
            PrimitiveSceneInfo info{id, {}};
            BuildMeshBatches(info.proxy, asset, mesh, pose, previous.emitter.get());
            info.proxy.localToWorld = localToWorld;
            info.proxy.visible = visible;
            previous.gpuEmitter = info.proxy.gpuEmitter.has_value();
            previous.sortedGroups.clear();
            previous.particleGroups.clear();
            for (const auto& batch : info.proxy.meshBatches)
            {
                if (!batch.surface) { continue; }
                const auto& state = batch.surface->renderState;
                if (mesh.shadowOnly || state.alphaMode != SurfaceBlendMode::Blend) { continue; }
                const auto group = state.TranslucencySortGroup(info.proxy.isSky);
                if (!state.IsOrderIndependentAdditive()) { previous.sortedGroups.push_back(group); }
                else if (previous.gpuEmitter && !info.proxy.preserveParticleOrder) { previous.particleGroups.push_back(group); }
            }
            updates.addedOrChanged.push_back(std::move(info));
            previous.mesh = mesh;
            previous.meshAsset = &asset;
            previous.sampledParticleTime = worldTimeSeconds;
        }
        else
        {
            if (previous.localToWorld != localToWorld) { updates.transforms.push_back({id, localToWorld}); }
            if (previous.visible != visible) { updates.visibility.push_back({id, visible}); }
            if (pose && previous.poseRevision != poseRevision)
            {
                updates.dynamicData.push_back({id, pose->geometry, pose->sectionBounds, pose->primitiveVectors,
                                               pose->sectionPrimitiveVectors});
            }
        }
        previous.lastSeen = collectionIndex;
        previous.localToWorld = localToWorld;
        previous.visible = visible;
        previous.poseBuffer = poseBuffer;
        previous.poseInputLayout = poseInputLayout;
        previous.poseRevision = poseRevision;
        previous.motionEpoch = motionEpoch;
    }

    void World::CollectParticleUpdates(SceneUpdateBatch& updates)
    {
        // Additive particles only commute with other additive draws. Reconsider
        // the affected groups after all visibility and material edits are known.
        const bool orderChanged = !updates.addedOrChanged.empty() || !updates.removed.empty() || !updates.visibility.empty();
        std::unordered_set<uint64> sorted;
        if (orderChanged)
        {
            for (const auto& [entity, p] : primitives)
            { if (p.visible) { sorted.insert(p.sortedGroups.begin(), p.sortedGroups.end()); } }
        }
        for (auto& [entity, p] : primitives)
        {
            const auto& mesh = p.mesh;
            if (!p.visible || !p.emitter || !p.emitter->IsValid(mesh.InstanceCount())) { continue; }
            const PrimitiveId id = entt::to_integral(entity);
            if (orderChanged && !p.particleGroups.empty())
            {
                const bool useGpu = std::none_of(p.particleGroups.begin(), p.particleGroups.end(),
                                                [&](uint64 group) { return sorted.count(group); });
                if (p.gpuEmitter != useGpu)
                {
                    auto& changes = updates.addedOrChanged;
                    auto it = std::find_if(changes.begin(), changes.end(), [id](const auto& info) { return info.id == id; });
                    auto& proxy = it == changes.end() ? changes.emplace_back(PrimitiveSceneInfo{id, {}}).proxy : it->proxy;
                    const auto* pose = p.poseBuffer || p.poseInputLayout ? GetPose(entity, *p.meshAsset) : nullptr;
                    BuildMeshBatches(proxy, *p.meshAsset, mesh, pose, p.emitter.get(), useGpu);
                    proxy.localToWorld = p.localToWorld;
                    proxy.visible = true;
                    p.gpuEmitter = proxy.gpuEmitter.has_value();
                    p.sampledParticleTime = worldTimeSeconds;
                }
            }
            if (p.emitter->playbackRate <= 0.f || p.sampledParticleTime == worldTimeSeconds) { continue; }
            if (p.gpuEmitter) { updates.emitterTimes.push_back({id, p.emitter->Cycles(worldTimeSeconds)}); }
            else { updates.instanceUpdates.push_back({id, SampleParticles(mesh, *p.emitter, worldTimeSeconds)}); }
            p.sampledParticleTime = worldTimeSeconds;
        }
    }

    void World::UpdateSceneNodes(bool& lightsDirty, bool& volumesDirty)
    {
        const auto& components = GetEntityRegistry();
        // Direct registry writes are legal. Compare local inputs once and propagate ancestor changes
        // in parent-first order, independent of entity order and without recursive hierarchy walks.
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
                // Resolve visibility in the same parent-first walk, including children listed before their parent.
                const bool visible = components.TryGet<VisibilityComponent>(current)->visible &&
                    (ancestor ? ancestor->visible : components.IsLevelVisible(components.GetLevelId(current)));
                if (node.visible != visible) { node.visible = visible; node.changed = collectionIndex; }
                node.resolved = collectionIndex;
            }
            auto& node = sceneNodes.at(entity);
            const bool changed = node.changed == collectionIndex;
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
        const auto* lightLayout = assetManager.GetLightParameterLayout(settings.GetLightingShader());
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
                        // The light participates in the entity hierarchy, including its parent transform.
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
                light.softSourceRadius = point->softSourceRadius;
                light.sourceTangent = node.rotation * (point->sourceTangent == glm::vec3(0.f)
                    ? glm::vec3(1, 0, 0) : point->sourceTangent);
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
                    light.softSourceRadius = spot->softSourceRadius;
                    light.sourceTangent = node.rotation * spot->sourceTangent;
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
            MaterialBindings::BindingsChanged(assetManager, settings.GetShadowShader(), settings.shadowParameters) ||
            MaterialBindings::BindingsChanged(assetManager, settings.GetLightingShader(), settings.lightingParameters))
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
        CollectParticleUpdates(updates);
        assetManager.ClearChanges();
        renderResourcesDirty = false;
        return updates;
    }
}
