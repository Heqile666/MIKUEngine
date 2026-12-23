#include "mikupch.h"
#include "PreviewScene.h"
#include "Engine/World/World.h"
#include <cmath>

namespace MIKU
{
    bool World::BuildMeshPreviewProxy(SceneEntity entity, PrimitiveSceneProxy& proxy) const
    {
        proxy.meshBatches.clear();
        const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
        if (!mesh) { return false; }
        const MeshAssetMap::const_iterator asset = assetManager.GetMeshes().find(mesh->asset);
        if (asset == assetManager.GetMeshes().end() || (mesh->sectionIndex != MeshComponent::AllSections &&
                                      mesh->sectionIndex >= asset->second.sections.size())) { return false; }
        SkeletalMeshPose* pose = GetPose(entity, asset->second);
        if (pose && !UploadPose(*pose)) { return false; }
        BuildMeshBatches(proxy, asset->second, *mesh, pose, registry.TryGet<ParticleEmitterComponent>(entity));
        proxy.localToWorld = glm::mat4(1.0f);
        proxy.visible = true;
        return true;
    }

    PreviewScene::PreviewScene()
    {
        const DirectionalLightComponent key;
        SceneUpdateBatch setup;
        setup.lights = std::vector<LightSceneProxy>{
            {RenderLightType::Directional, {}, key.direction, key.color, key.intensity, 0, 0}
        };
        scene.ApplyUpdates(std::move(setup));
    }

    static SurfaceRef MakeBatchPreviewSurface(const SurfaceRef& source, SceneViewMode mode, bool isSky)
    {
        const auto& original = source->renderState;
        auto state = original;
        if (mode != SceneViewMode::Lit)
        {
            // Diagnostic modes keep the source vertex program but don't depend on the material's
            // color pass (for example a distortion shader with no directly visible color).
            state = {};
            state.doubleSided = original.doubleSided || mode == SceneViewMode::Wireframe;
            if (mode == SceneViewMode::Unlit)
            {
                state.alphaMode = original.alphaMode;
                state.alphaCutoff = original.alphaCutoff;
            }
        }
        else
        {
            // Other sections won't fill the depth or stencil buffers. Keep the shader, pass,
            // blending and stencil writes, but let this section establish its own coverage.
            const auto isolateDepth = [](SurfaceDepthStencil& depth) {
                depth.stencilCompare = SurfaceCompareOp::Always;
                if (depth.depthCompareFunction != SurfaceCompareOp::Always)
                { depth.depthCompareFunction = SurfaceCompareOp::GreaterOrEqual; }
            };
            if (state.depthStencil) { isolateDepth(*state.depthStencil); }
            if (state.prepassDepthStencil) { isolateDepth(*state.prepassDepthStencil); }
            if (state.customDepth) { isolateDepth(state.customDepth->depthStencil); }
            if (state.isolatedLayer && !isSky)
            {
                // Layer shaders (including their G-buffer entry) still run in the cartoon pass.
                // Its composite needs matching scene and layer depth, but not another draw's stencil.
                state.layerStencilMask = 0;
                state.depthPrepass = true;
                if (state.prepassDepthStencil) { state.prepassDepthStencil->depthWriteEnable = true; }
                if (state.depthStencil) { state.depthStencil->depthWriteEnable = true; }
                else if (state.alphaMode == SurfaceBlendMode::Blend)
                {
                    // The isolated color pass has its own empty depth buffer.
                    state.depthStencil.emplace().depthWriteEnable = true;
                }
            }
        }
        if (state == original) { return source; }
        auto preview = std::make_shared<SurfaceBinding>();
        preview->baseColorFactor = source->baseColorFactor;
        preview->renderState = state;
        preview->parameters = source->parameters;
        return preview;
    }

    bool PreviewScene::SetMeshBatch(const PrimitiveSceneProxy& source, size_t index, glm::vec3& center, float& radius,
                                   SceneViewMode mode, const SceneEnvironmentProxy* environment)
    {
        if (index >= source.meshBatches.size()) { return false; }
        const MeshBatch& batch = source.meshBatches[index];
        if (!batch.geometry || !batch.surface || !batch.vertexCount) { return false; }
        PrimitiveSceneInfo preview{0, {}};
        auto& proxy = preview.proxy;
        proxy.meshBatches.push_back(batch);
        proxy.meshTint = source.meshTint;
        proxy.castsShadow = source.castsShadow;
        proxy.isSky = source.isSky && mode == SceneViewMode::Lit;
        proxy.cameraFacing = source.cameraFacing;
        proxy.preserveParticleOrder = source.preserveParticleOrder;
        proxy.gpuEmitter = source.gpuEmitter;
        proxy.instances = source.instances;

        // GPU instances are emitters. Bound both displacement terms over a lifetime so
        // repeated previews do not move the camera as particles respawn.
        glm::vec3 drift{}, travel{};
        float scale = 1.f;
        if (proxy.gpuEmitter)
        {
            const auto& motion = proxy.gpuEmitter->motion;
            const float t = motion.lifetime;
            const auto linear = motion.velocity * t;
            const auto accelerated = motion.acceleration * (.5f * t * t);
            drift = .5f * (linear + accelerated);
            travel = motion.spawnExtent + motion.velocitySpread * t + .5f * (glm::abs(linear) + glm::abs(accelerated));
            scale = glm::max(motion.startScale, motion.endScale);
        }

        // Ignore the entity's world transform. The new proxy also supplies the implicit identity instance.
        glm::vec3 minimum{}, maximum{};
        float spriteRadius = 0.f;
        for (size_t i = 0; i < proxy.InstanceCount(); ++i)
        {
            const glm::mat4 transform = proxy.InstanceToWorld(i);
            const auto basis = glm::mat3(transform);
            glm::vec3 position(transform[3]);
            glm::vec3 extent;
            if (proxy.gpuEmitter || proxy.cameraFacing)
            {
                // A sprite can spin or face a new camera around its instance origin.
                const glm::vec3 axes(glm::length(basis[0]), glm::length(basis[1]), glm::length(basis[2]));
                const float reach = glm::length((glm::abs(batch.localCenter) + batch.localExtent) * axes);
                spriteRadius = glm::max(spriteRadius, reach * scale);
                position += drift;
                extent = travel;
            }
            else
            {
                position += basis * batch.localCenter;
                const auto& e = batch.localExtent;
                extent = glm::abs(basis[0]) * e.x + glm::abs(basis[1]) * e.y + glm::abs(basis[2]) * e.z;
            }
            minimum = i == 0 ? position - extent : glm::min(minimum, position - extent);
            maximum = i == 0 ? position + extent : glm::max(maximum, position + extent);
        }
        center = (minimum + maximum) * .5f;
        radius = glm::length((maximum - minimum) * .5f) + spriteRadius;
        if (!(radius > 0.f) || !std::isfinite(radius)) { return false; }

        if (sourceSurface == batch.surface && batchMode == mode && batchIsSky == source.isSky)
        {
            proxy.meshBatches.front().surface = scene.FindPrimitive(preview.id)->meshBatches.front().surface;
        }
        else { proxy.meshBatches.front().surface = MakeBatchPreviewSurface(batch.surface, mode, proxy.isSky); }
        sourceSurface = batch.surface;
        batchMode = mode;
        batchIsSky = source.isSky;
        batchEnvironment = {};
        if (environment)
        {
            // Studio lights/background remain independent, but keep the actual shader's output
            // format, distortion convention and mapping from component space to reference space.
            const glm::dmat4 transform(source.localToWorld);
            if (glm::determinant(transform) != 0.0)
            { batchEnvironment.worldToReference = environment->worldToReference * transform; }
            batchEnvironment.sceneColor = environment->sceneColor;
            if (batchEnvironment.sceneColor == SceneColorFormat::Automatic && environment->UsesHdr())
            { batchEnvironment.sceneColor = SceneColorFormat::RGBA16Float; }
            batchEnvironment.additiveDistortion = environment->additiveDistortion;
            batchEnvironment.separateTranslucency = environment->separateTranslucency;
        }
        SceneUpdateBatch updates;
        updates.environment = mode == SceneViewMode::Lit ? batchEnvironment : SceneEnvironmentProxy{};
        updates.addedOrChanged.push_back(std::move(preview));
        scene.ApplyUpdates(std::move(updates));
        return true;
    }

    void PreviewScene::SetMeshBatchViewMode(SceneViewMode mode)
    {
        if (!sourceSurface || batchMode == mode) { return; }
        PrimitiveSceneInfo preview{0, *scene.FindPrimitive(0)};
        auto& proxy = preview.proxy;
        proxy.isSky = batchIsSky && mode == SceneViewMode::Lit;
        proxy.meshBatches.front().surface = MakeBatchPreviewSurface(sourceSurface, mode, proxy.isSky);
        SceneUpdateBatch updates;
        updates.environment = mode == SceneViewMode::Lit ? batchEnvironment : SceneEnvironmentProxy{};
        updates.addedOrChanged.push_back(std::move(preview));
        scene.ApplyUpdates(std::move(updates));
        batchMode = mode;
    }

    SceneViewFamily PreviewScene::BuildView(const World& world, SceneEntity mesh, const SceneViewDescription& view)
    {
        SceneUpdateBatch updates;
        if (sourceSurface)
        {
            sourceSurface.reset();
            updates.environment.emplace();
        }
        PrimitiveSceneInfo preview{0, {}};
        if (mesh != NullSceneEntity && world.BuildMeshPreviewProxy(mesh, preview.proxy))
        { updates.addedOrChanged.push_back(std::move(preview)); }
        else { updates.removed.push_back(preview.id); }
        scene.ApplyUpdates(std::move(updates));
        return BuildView(view);
    }

    SceneViewFamily PreviewScene::BuildView(const SceneViewDescription& view) const
    {
        SceneViewFamily family(scene);
        family.AddView(view);
        return family;
    }
}
