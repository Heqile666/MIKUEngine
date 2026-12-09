#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>
#include <limits>

namespace MIKU
{
    bool SceneRenderer::PrepareShadowDepths(SceneRenderContext& context) const
    {
        if (!context.settings.shadows) { return true; }
        const RenderScene& scene = *context.view.GetRenderScene();
        const std::vector<RenderLight>& lights = scene.GetLights();
        uint32 lightIndex = 0;
        while (lightIndex < lights.size() && (lights[lightIndex].type != RenderLightType::Directional ||
               lights[lightIndex].intensity <= 0 || !lights[lightIndex].castsShadow))
        { ++lightIndex; }
        if (lightIndex == lights.size()) { return true; }

        const std::optional<SceneShadowProjection>& projectionOverride = context.settings.shadowProjection;
        if (projectionOverride)
        {
            context.shadows.worldToShadow = projectionOverride->worldToClip;
            if (projectionOverride->referenceDirection)
            {
                const glm::vec3 direction = glm::normalize(lights[lightIndex].direction);
                const glm::quat rotation = glm::rotation(direction, glm::normalize(*projectionOverride->referenceDirection));
                const glm::vec4 center = glm::inverse(projectionOverride->worldToClip) * glm::vec4(0, 0, .5f, 1);
                if (std::abs(center.w) < 1e-6f) { return Log::Error("Directional shadow projection has no finite center"); }
                const glm::vec3 pivot = glm::vec3(center) / center.w;
                context.shadows.worldToShadow *= glm::translate(glm::mat4(1), pivot) * glm::mat4_cast(rotation) *
                    glm::translate(glm::mat4(1), -pivot);
            }
            context.shadows.atlasExtent = projectionOverride->atlasExtent;
            context.shadows.viewport = projectionOverride->viewport;
        }
        else
        {
            glm::vec3 minimum((std::numeric_limits<float>::max)());
            glm::vec3 maximum(-(std::numeric_limits<float>::max)());
            bool foundBounds = false;
            for (const PrimitiveSceneProxy* primitive : scene.GetPrimitives())
            {
                if (!primitive->visible || !primitive->castsShadow || primitive->isSky) { continue; }
                for (const MeshBatch& batch : primitive->meshBatches)
                {
                    for (uint32 corner = 0; corner < 8; ++corner)
                    {
                        const glm::vec3 signs(corner & 1 ? 1.0f : -1.0f, corner & 2 ? 1.0f : -1.0f, corner & 4 ? 1.0f : -1.0f);
                        const glm::vec3 position = primitive->localToWorld * glm::vec4(batch.localCenter + signs * batch.localExtent, 1.0f);
                        minimum = glm::min(minimum, position);
                        maximum = glm::max(maximum, position);
                        foundBounds = true;
                    }
                }
            }
            if (!foundBounds) { return true; }
            const glm::vec3 center = (minimum + maximum) * 0.5f;
            const float radius = (std::max)(glm::length(maximum - minimum) * 0.55f, 0.1f);
            const glm::vec3 direction = glm::normalize(lights[lightIndex].direction);
            const glm::vec3 up = std::abs(direction.y) < 0.95f ? glm::vec3(0, 1, 0) : glm::vec3(0, 0, 1);
            const float distance = radius * 2.0f;
            const glm::mat4 lightView = glm::lookAtRH(center + direction * distance, center, up);
            const glm::mat4 projection = glm::orthoRH_ZO(-radius, radius, -radius, radius, radius * 4.0f, 0.01f);
            context.shadows.worldToShadow = projection * lightView;
            context.shadows.atlasExtent = glm::uvec2(context.settings.shadowResolution);
            context.shadows.viewport = {0, 0, context.settings.shadowResolution, context.settings.shadowResolution};
        }
        context.shadows.lightIndex = lightIndex;

        const RenderBackendTextureFormat format = projectionOverride && !projectionOverride->highPrecisionDepth
            ? RenderBackendTextureFormat::D16Unorm : RenderBackendTextureFormat::D32Float;
        RenderBackendTextureDesc description = RenderBackendTextureDesc::CreateTexture2D(
            context.shadows.atlasExtent.x, context.shadows.atlasExtent.y, 1,
            format, RenderBackendTextureClearValue::CreateDepthValue(SceneView::FarDepth));
        description.flags = RenderBackendTextureCreateFlags::DepthStencil | RenderBackendTextureCreateFlags::ShaderResource;
        context.shadows.depth = context.graph.CreateTexture(description, "DirectionalShadowDepth");
        context.shadowMeshes = std::make_shared<MeshDrawList>(context.graph, context.view, context.shaders,
            nullptr, false, &context.shadows.worldToShadow);
        return context.shadowMeshes->IsValid() && context.graph.IsValid();
    }

    void SceneRenderer::RenderShadowDepths(SceneRenderContext& context) const
    {
        if (!context.shadows.depth) { return; }
        const glm::uvec2 extent = context.shadows.atlasExtent;
        const glm::uvec4 viewport = context.shadows.viewport;
        const std::shared_ptr<const MeshDrawList> meshes = context.shadowMeshes;
        context.graph.AddPass("ShadowDepths", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareReads(builder);
            builder.SetRenderArea(0, 0, extent.x, extent.y);
            builder.SetDepthStencilBinding(context.shadows.depth,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store,
                RenderBackendRenderPassLoadOperation::None, RenderBackendRenderPassStoreOperation::None,
                RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess);
            return [viewport, meshes](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                const RenderBackendViewport shadowViewport(static_cast<float>(viewport.x), static_cast<float>(viewport.y),
                    static_cast<float>(viewport.z), static_cast<float>(viewport.w));
                const RenderBackendScissor scissor(static_cast<int32>(viewport.x), static_cast<int32>(viewport.y), viewport.z, viewport.w);
                commands.SetViewports(&shadowViewport, 1);
                commands.SetScissors(&scissor, 1);
                meshes->DrawDepth(commands, registry);
            };
        });
    }
}
