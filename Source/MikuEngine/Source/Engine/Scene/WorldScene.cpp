#include "mikupch.h"
#include "World.h"
#include <cmath>
#include <unordered_set>

namespace MIKU
{
    static InstanceFrame SampleParticles(const MeshComponent& mesh, double time)
    {
        const auto& emitter = *mesh.particleEmitter;
        InstanceFrame frame;
        frame.vectorName = ParticleEmitter::StateInput;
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

    void World::ClearPrimitives()
    {
        players.clear();
        worldTimeSeconds = 0.0;
        scene.Reset();
        primitives.clear();
        sceneNodes.clear();
        postProcessVolumes.clear();
        lastEnvironment = {};
        renderResourcesDirty = true;
    }

    World::PosedMesh* World::GetPose(SceneEntity entity, const MeshAsset& asset) const
    {
        const SkeletalMeshComponent* component = GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        if (!asset.skin || !component) { return nullptr; }
        const AnimationPlayer* player = ResolvePlayer(entity);
        if (!player && component->boneRotations.empty()) { return nullptr; }
        const std::shared_ptr<const CompiledAnimation> clip = player ? player->clip : nullptr;
        const float seconds = player ? player->seconds : 0.f;
        std::unique_ptr<PosedMesh>& cached = primitives[entity].pose;
        if (!cached || cached->asset != &asset) { cached = std::make_unique<PosedMesh>(); }
        if (cached->asset == &asset && cached->rotations == component->boneRotations &&
            cached->sampledClip == clip && cached->sampleTime == seconds) { return cached.get(); }
        std::vector<BonePose> sampled;
        if (clip && !cached->sampler.Sample(*clip, seconds, sampled)) { return nullptr; }
        std::vector<BonePose> next = asset.skin->ComposePose(sampled, component->boneRotations,
                                                            clip && clip->HasBakedConstraints());
        cached->asset = &asset;
        std::vector<std::uint32_t> changed;
        asset.skin->UpdateLocalPose(cached->localPose, next, cached->vertices, cached->blockBounds, changed, &cached->modelTransforms);
        cached->localPose = std::move(next);
        cached->sampledClip = clip;
        cached->sampleTime = seconds;
        cached->rotations = component->boneRotations;
        if (cached->sectionBounds.empty())
        {
            cached->sectionBounds.reserve(asset.sections.size());
            for (const MeshSection& section : asset.sections)
            { cached->sectionBounds.emplace_back(section.boundsMin, section.boundsMax); }
        }
        if (changed.empty()) { return cached.get(); }
        const MeshSkinning::VertexBlock& first = asset.skin->blocks[changed.front()];
        const MeshSkinning::VertexBlock& last = asset.skin->blocks[changed.back()];
        ++cached->revision;
        cached->pendingUpload.Include(changed);
        for (size_t i = 0; i < asset.sections.size(); ++i)
        {
            const auto& section = asset.sections[i];
            if (section.firstVertex >= last.first + last.count || section.firstVertex + section.vertexCount <= first.first) { continue; }
            const MeshSkinning::Bounds box = asset.skin->GetBounds(section.firstVertex, section.vertexCount,
                                                                   cached->vertices, cached->blockBounds);
            cached->sectionBounds[i] = {box.minimum, box.maximum};
        }
        return cached.get();
    }

    SkeletonPoseView World::GetSkeletonPose(SceneEntity entity) const
    {
        const SkeletalMeshComponent* component = GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        if (!component) { return {}; }
        const MeshAssetMap::const_iterator asset = sceneAssets.meshes.find(component->asset);
        if (asset == sceneAssets.meshes.end() || !asset->second.skin) { return {}; }
        const MeshSkinning& skin = *asset->second.skin;
        const PosedMesh* pose = GetPose(entity, asset->second);
        return {&skin.skeleton.bones, pose ? &pose->modelTransforms : &skin.referenceGlobals};
    }

    bool World::UploadPose(PosedMesh& pose) const
    {
        if (pose.pendingUpload.Empty()) { return true; }
        if (!sceneAssets.UpdatePose(pose.geometry, pose.vertices, pose.pendingUpload.GetRanges(pose.asset->skin->blocks))) { return false; }
        pose.pendingUpload.Clear();
        return true;
    }

    void World::BuildMeshBatches(PrimitiveSceneProxy& proxy, const MeshAsset& asset, const MeshComponent& mesh,
                                 const PosedMesh* pose, bool allowGpuParticles) const
    {
        const bool whole = mesh.sectionIndex == MeshComponent::AllSections;
        const size_t first = whole ? 0 : mesh.sectionIndex;
        const size_t end = whole ? asset.sections.size() : first + 1;
        proxy.meshBatches.clear();
        proxy.meshBatches.reserve(end - first);
        proxy.instances.clear();
        proxy.gpuEmitter.reset();
        if (mesh.particleEmitter && !mesh.particleEmitter->IsValid(mesh.InstanceCount())) { return; }
        proxy.cameraFacing = mesh.particleEmitter && mesh.particleEmitter->faceCamera;
        proxy.preserveParticleOrder = mesh.particleEmitter && mesh.particleEmitter->preserveParticleOrder;
        for (size_t i = first; i < end; ++i)
        {
            const MeshSlotOverrides* override = asset.FindOverride(mesh, i);
            if (!asset.IsVisibleSection(mesh, i, override)) { continue; }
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
            batch.surface = sceneAssets.BindSurface(asset, i, override);
        }
        proxy.meshTint = mesh.meshTint;
        proxy.castsShadow = mesh.castsShadow && !proxy.cameraFacing;
        proxy.occlusionCapsules = proxy.cameraFacing ? std::vector<OcclusionCapsule>{} : mesh.occlusionCapsules;
        proxy.isSky = mesh.isSky;
        proxy.shadowOnly = mesh.shadowOnly;
        if (allowGpuParticles && mesh.particleEmitter && proxy.SupportsGpuParticles())
        {
            const auto& emitter = *mesh.particleEmitter;
            proxy.gpuEmitter = ParticleEmitterProxy{emitter, emitter.Cycles(worldTimeSeconds)};
        }
        const bool cpuParticles = mesh.particleEmitter && !proxy.gpuEmitter;
        const auto copies = cpuParticles ? mesh.particleEmitter->particlesPerSource : 1u;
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
        { batch.BindInputs(asset.sections[batch.sectionIndex].attributes, mesh.primitiveData, instanceData); }
        if (cpuParticles) { proxy.ApplyInstanceFrame(SampleParticles(mesh, worldTimeSeconds)); }
    }

    bool World::BuildMeshPreviewProxy(SceneEntity entity, PrimitiveSceneProxy& proxy) const
    {
        proxy.meshBatches.clear();
        const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
        if (!mesh) { return false; }
        const MeshAssetMap::const_iterator asset = sceneAssets.meshes.find(mesh->asset);
        if (asset == sceneAssets.meshes.end() || (mesh->sectionIndex != MeshComponent::AllSections &&
                                      mesh->sectionIndex >= asset->second.sections.size())) { return false; }
        PosedMesh* pose = GetPose(entity, asset->second);
        if (pose && !UploadPose(*pose)) { return false; }
        BuildMeshBatches(proxy, asset->second, *mesh, pose);
        proxy.localToWorld = glm::mat4(1.0f);
        proxy.visible = true;
        return true;
    }

    void World::CollectPrimitiveUpdate(SceneUpdateBatch& updates, SceneEntity entity, PrimitiveRegistration& previous,
                                       const MeshAsset& asset, const MeshComponent& mesh, const glm::mat4& localToWorld,
                                       bool visible, PosedMesh* pose)
    {
        const PrimitiveId id = entt::to_integral(entity);
        if (pose && visible && !UploadPose(*pose)) { visible = false; pose = nullptr; }
        const uint64 poseBuffer = pose && pose->geometry ? pose->geometry->id : 0;
        const uint64 poseRevision = poseBuffer ? pose->revision : 0;
        if (renderResourcesDirty || previous.meshAsset != &asset || !previous.mesh.HasSameRenderState(mesh) ||
            previous.poseBuffer != poseBuffer || sceneAssets.SurfaceBindingsChanged(asset, mesh))
        {
            PrimitiveSceneInfo info{id, {}};
            BuildMeshBatches(info.proxy, asset, mesh, pose);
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
            if (poseBuffer && previous.poseRevision != poseRevision)
            { updates.dynamicData.push_back({id, pose->geometry, pose->sectionBounds}); }
        }
        previous.lastSeen = collectionIndex;
        previous.localToWorld = localToWorld;
        previous.visible = visible;
        previous.poseBuffer = poseBuffer;
        previous.poseRevision = poseRevision;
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
            if (!p.visible || !mesh.particleEmitter || !mesh.particleEmitter->IsValid(mesh.InstanceCount())) { continue; }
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
                    BuildMeshBatches(proxy, *p.meshAsset, mesh, p.poseBuffer ? p.pose.get() : nullptr, useGpu);
                    proxy.localToWorld = p.localToWorld;
                    proxy.visible = true;
                    p.gpuEmitter = proxy.gpuEmitter.has_value();
                    p.sampledParticleTime = worldTimeSeconds;
                }
            }
            if (mesh.particleEmitter->playbackRate <= 0.f || p.sampledParticleTime == worldTimeSeconds) { continue; }
            if (p.gpuEmitter) { updates.emitterTimes.push_back({id, mesh.particleEmitter->Cycles(worldTimeSeconds)}); }
            else { updates.instanceUpdates.push_back({id, SampleParticles(mesh, worldTimeSeconds)}); }
            p.sampledParticleTime = worldTimeSeconds;
        }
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
        // Direct registry writes are legal. Compare local inputs once and propagate ancestor changes
        // in parent-first order, independent of actor order and without recursive hierarchy walks.
        const auto& registry = GetEntityRegistry();
        std::vector<SceneEntity> pending;
        for (SceneEntity entity : persistentLevel.GetActors())
        {
            for (auto next = entity; next != NullSceneEntity; next = registry.GetParent(next))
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
                auto parent = registry.GetParent(current);
                if (parent != NullSceneEntity && sceneNodes.at(parent).resolved != collectionIndex)
                { parent = NullSceneEntity; } // Invalid direct hierarchy edit. Break the cycle for this sync.
                const auto* ancestor = parent == NullSceneEntity ? nullptr : &sceneNodes.at(parent);
                const auto& local = *registry.TryGet<TransformComponent>(current);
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
            const bool visible = registry.TryGet<VisibilityComponent>(entity)->visible;
            const bool changed = node.visible != visible || node.changed == collectionIndex;
            node.visible = visible;
            lightsDirty |= UpdateComponent(node.directional, registry.TryGet<DirectionalLightComponent>(entity));
            lightsDirty |= UpdateComponent(node.point, registry.TryGet<PointLightComponent>(entity));
            lightsDirty |= UpdateComponent(node.spot, registry.TryGet<SpotLightComponent>(entity));
            lightsDirty |= changed && node.HasLight();
            volumesDirty |= UpdateComponent(node.volume, registry.TryGet<PostProcessVolumeComponent>(entity));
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
        const auto* lightLayout = sceneAssets.GetLightParameterLayout(settings.sceneLighting.shader);
        auto setResponse = [lightLayout](LightSceneProxy& light, const auto& component) {
            light.diffuseScale = component.diffuseScale;
            light.specularScale = component.specularScale;
            if (!lightLayout) { return; }
            if (!ValidateLightParameters(lightLayout, component.parameters))
            { Log::Error("Invalid light parameters"); return; }
            light.SetParameters(*lightLayout, component.parameters);
        };
        std::vector<LightSceneProxy> lights;
        for (SceneEntity entity : persistentLevel.GetActors())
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
        SceneUpdateBatch updates;
        const auto& registry = GetEntityRegistry();
        const auto& settings = registry.GetRenderSettings();
        if (renderResourcesDirty || !(settings == lastEnvironment) ||
            sceneAssets.BindingsChanged(settings.shadingMask.shader, settings.shadingMask.parameters) ||
            sceneAssets.BindingsChanged(settings.sceneLighting.shader, settings.sceneLighting.parameters))
        {
            lastEnvironment = settings;
            updates.environment = sceneAssets.ResolveEnvironment(settings);
        }

        ++collectionIndex;
        bool lightsDirty = renderResourcesDirty || updates.environment.has_value();
        bool volumesDirty = renderResourcesDirty;
        UpdateSceneNodes(lightsDirty, volumesDirty);
        if (lightsDirty) { CollectLighting(updates, settings); }
        if (volumesDirty) { UpdatePostProcessVolumes(); }
        for (SceneEntity entity : persistentLevel.GetActors())
        {
            const auto& node = sceneNodes.at(entity);
            const auto& localToWorld = node.world;
            const bool visible = node.visible;
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh) { continue; }
            const MeshAssetMap::const_iterator asset = sceneAssets.meshes.find(mesh->asset);
            if (asset == sceneAssets.meshes.end()) { continue; }
            if (mesh->sectionIndex != MeshComponent::AllSections && mesh->sectionIndex >= asset->second.sections.size()) { continue; }
            PrimitiveRegistration& primitive = primitives[entity];
            if (registry.TryGet<SkeletalMeshComponent>(entity) && !asset->second.skin) { continue; }
            PosedMesh* pose = visible ? GetPose(entity, asset->second) : nullptr;
            if (!pose && primitive.pose && (primitive.pose->asset != &asset->second || !registry.TryGet<SkeletalMeshComponent>(entity)))
            { primitive.pose.reset(); }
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
        sceneAssets.ClearChanges();
        renderResourcesDirty = false;
        return updates;
    }

    const Scene& World::SyncScene()
    {
        // Synchronous today. Both the main viewport and scene captures consume the same persistent scene.
        scene.ApplyUpdates(CollectSceneUpdates());
        return scene;
    }
}
