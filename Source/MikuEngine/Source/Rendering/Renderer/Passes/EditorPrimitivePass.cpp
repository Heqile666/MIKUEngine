#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"

namespace MIKU
{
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
