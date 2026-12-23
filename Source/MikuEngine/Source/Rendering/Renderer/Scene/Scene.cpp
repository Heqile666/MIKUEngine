#include "mikupch.h"
#include "Scene.h"
#include <algorithm>

namespace MIKU
{
    bool PrimitiveSceneProxy::SupportsGpuParticles() const
    {
        // Shadow bounds, capsule occlusion and interleaved alpha sorting need CPU instance positions.
        if (castsShadow || meshBatches.empty()) { return false; }
        for (const auto& batch : meshBatches)
        {
            if (!batch.surface) { return false; }
            const auto& state = batch.surface->renderState;
            if (!preserveParticleOrder && state.alphaMode == SurfaceBlendMode::Blend && !state.IsOrderIndependentAdditive()) { return false; }
        }
        return true;
    }

    void Scene::Reset()
    {
        frameResources.reset();
        primitives.clear();
        byId.clear();
        registered.clear();
        lights.clear();
        environment = {};
        ++generation;
        ++revision;
    }

    std::shared_ptr<const Scene::FrameResources> Scene::GetFrameResources() const
    {
        if (frameResources) { return frameResources; }
        auto refs = std::make_shared<FrameResources>();
        auto retain = [&](const ShaderBindings& bindings) {
            if (bindings.shader) { refs->push_back(bindings.shader); }
            for (const auto& t : bindings.textures) { refs->push_back(t.owner); }
            for (const auto& b : bindings.buffers) { refs->push_back(b.owner); }
        };
        retain(environment.shadingMask);
        retain(environment.lighting);
        for (const auto* primitive : primitives)
        {
            for (const auto& batch : primitive->meshBatches)
            {
                refs->push_back(batch.geometry);
                retain(batch.meshInputs);
                if (batch.deformation) { refs->push_back(batch.deformation); }
                refs->push_back(batch.surface);
            }
        }
        frameResources = std::move(refs);
        return frameResources;
    }

    void Scene::ApplyUpdates(SceneUpdateBatch&& updates)
    {
        if (updates.IsEmpty()) { return; }
        const bool registrationChanged = !updates.removed.empty() || !updates.addedOrChanged.empty() || !updates.visibility.empty();
        if (registrationChanged || !updates.dynamicData.empty() || updates.environment) { frameResources.reset(); }
        for (const PrimitiveId id : updates.removed)
        {
            const auto it = byId.find(id);
            if (it == byId.end()) { continue; }
            registered.erase(it->second);
            byId.erase(it);
        }
        for (auto& info : updates.addedOrChanged)
        {
            auto [it, added] = byId.try_emplace(info.id);
            if (added) { it->second = registered.insert(registered.end(), std::move(info)); }
            else { *it->second = std::move(info); }
            it->second->proxy.registration = ++primitiveBuildCount;
        }
        for (const auto& change : updates.transforms)
        { byId.at(change.id)->proxy.localToWorld = change.localToWorld; }
        for (const auto& change : updates.visibility)
        { byId.at(change.id)->proxy.visible = change.visible; }
        for (auto& change : updates.instanceUpdates)
        { byId.at(change.id)->proxy.ApplyInstanceFrame(std::move(change.frame)); }
        for (const auto& change : updates.emitterTimes)
        { byId.at(change.id)->proxy.gpuEmitter->cycles = change.cycles; }
        if (registrationChanged)
        {
            primitives.clear();
            primitives.reserve(registered.size());
            for (const auto& info : registered)
            {
                if (info.proxy.visible && !info.proxy.meshBatches.empty()) { primitives.push_back(&info.proxy); }
            }
        }
        for (const auto& change : updates.dynamicData)
        {
            auto& proxy = byId.at(change.id)->proxy;
            ++proxy.poseRevision;
            for (MeshBatch& batch : proxy.meshBatches)
            {
                const auto& bounds = change.sectionBounds.at(batch.sectionIndex);
                batch.deformation = change.deformation;
                batch.localCenter = (bounds.first + bounds.second) * 0.5f;
                batch.localExtent = (bounds.second - bounds.first) * 0.5f;
                const auto it = change.sectionPrimitiveVectors.find(batch.sectionIndex);
                const auto& vectors = it == change.sectionPrimitiveVectors.end() ? change.primitiveVectors : it->second;
                for (const auto& [input, value] : vectors) { batch.UpdatePrimitiveVector(input, value); }
            }
        }
        if (updates.lights)
        {
            lights = std::move(*updates.lights);
            std::stable_partition(lights.begin(), lights.end(), [](const LightSceneProxy& value) {
                return value.type == RenderLightType::Directional;
            });
        }
        if (updates.environment) { environment = std::move(*updates.environment); }
        ++revision;
    }

    bool Scene::HasShadowLights() const
    {
        return std::any_of(lights.begin(), lights.end(), [](const LightSceneProxy& entry) {
            return entry.castsShadow && entry.intensity > 0.f && entry.shadow.strength > 0.f;
        });
    }
}
