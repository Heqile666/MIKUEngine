#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"

namespace MIKU
{
    void SceneRenderer::RenderTranslucency(SceneRenderContext& context) const
    {
        if (!context.meshes->HasTranslucency()) { return; }
        const uint32 width = context.view.displayWidth;
        const uint32 height = context.view.displayHeight;
        const std::shared_ptr<const MeshDrawList> meshes = context.meshes;
        context.graph.AddPass("Translucency", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, context.textures.color,
                RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(context.textures.depthStencil,
                RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store,
                context.textures.hasStencil ? RenderBackendRenderPassLoadOperation::Load : RenderBackendRenderPassLoadOperation::None,
                context.textures.hasStencil ? RenderBackendRenderPassStoreOperation::Store : RenderBackendRenderPassStoreOperation::None,
                context.textures.hasStencil ? RenderBackendDepthStencilAccessType::DepthWrite_StencilReadOnly :
                context.textures.separateDepth ? RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess : RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess);
            return [width, height, meshes](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                meshes->DrawTranslucent(commands, registry);
            };
        });
    }
}
