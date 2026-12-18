#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/View/SceneDepth.h"

namespace MIKU
{
    RenderGraphTextureHandle SceneRenderer::RenderSelectionDepth(RenderGraph& graph)
    {
        const auto meshes = meshDraws;
        const uint32 width = view.displayWidth, height = view.displayHeight;
        // Reuse the scene's vertex transforms but cancel their temporal sample offset
        // in raster space. The editor silhouette is always on the display pixel grid.
        const glm::vec2 offset = -view.sampleOffset * glm::vec2(width, height) / glm::vec2(view.renderWidth, view.renderHeight);
        const RenderBackendViewport viewport{offset.x, offset.y, float(width), float(height)};
        auto desc = RenderBackendTextureDesc::CreateTexture2D(width, height, 1, RenderBackendTextureFormat::D32Float,
            RenderBackendTextureClearValue::CreateDepthValue(SceneDepth::Far));
        desc.flags = RenderBackendTextureCreateFlags::DepthStencil | RenderBackendTextureCreateFlags::ShaderResource;
        const auto depth = graph.CreateTexture(desc, "SelectionDepth");
        graph.AddPass("SelectionOutline::Depth", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->selectionArguments.Declare(builder);
            meshes->DeclareInstances(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetDepthStencilBinding(depth,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store,
                RenderBackendRenderPassLoadOperation::None, RenderBackendRenderPassStoreOperation::None,
                RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess);
            return [meshes, viewport, width, height](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                const RenderBackendScissor scissor(width, height);
                commands.SetViewports(&viewport, 1);
                commands.SetScissors(&scissor, 1);
                SubmitMeshDrawCommands(commands, registry, meshes->selectionDepth, meshes->selectionArguments,
                                       meshes->vertexShader, meshes->indirect);
            };
        });
        return depth;
    }

    void SceneRenderer::RenderEditorPrimitives(RenderGraph& graph)
    {
        if (view.environment != SceneViewEnvironment::StudioWithGrid) { return; }
        const ViewportEnvironment environment = *viewportEnvironment;
        const uint32 width = view.renderWidth;
        const uint32 height = view.renderHeight;
        graph.AddPass("EditorPrimitives", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, textures.color,
                RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(textures.depthStencil,
                RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store,
                RenderBackendRenderPassLoadOperation::None, RenderBackendRenderPassStoreOperation::None,
                RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess);
            return [width, height, environment](RenderBackendCommandList& commands, const RenderGraphResourceRegistry&) {
                SetSceneViewport(commands, width, height);
                environment.DrawGrid(commands);
            };
        });
    }
}
