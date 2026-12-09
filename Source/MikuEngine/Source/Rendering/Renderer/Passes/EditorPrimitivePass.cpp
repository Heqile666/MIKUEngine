#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"

namespace MIKU
{
    void SceneRenderer::RenderEditorPrimitives(SceneRenderContext& context) const
    {
        if (context.view.environment != SceneViewEnvironment::StudioWithGrid) { return; }
        const ViewportEnvironment environment = *context.environment;
        const uint32 width = context.view.displayWidth;
        const uint32 height = context.view.displayHeight;
        context.graph.AddPass("EditorPrimitives", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, context.textures.color,
                RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(context.textures.depthStencil,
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
