#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"

namespace MIKU
{
    void SceneRenderer::RenderTranslucency(RenderGraph& graph)
    {
        if (!meshDraws->HasTranslucency()) { return; }
        const uint32 width = view.displayWidth;
        const uint32 height = view.displayHeight;
        const std::shared_ptr<const MeshDrawList> meshes = meshDraws;
        graph.AddPass("Translucency", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, textures.color,
                RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(textures.depthStencil,
                RenderBackendRenderPassLoadOperation::Load, RenderBackendRenderPassStoreOperation::Store,
                textures.hasStencil ? RenderBackendRenderPassLoadOperation::Load : RenderBackendRenderPassLoadOperation::None,
                textures.hasStencil ? RenderBackendRenderPassStoreOperation::Store : RenderBackendRenderPassStoreOperation::None,
                textures.hasStencil ? RenderBackendDepthStencilAccessType::DepthWrite_StencilReadOnly :
                textures.separateDepth ? RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess : RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess);
            return [width, height, meshes](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                meshes->DrawTranslucent(commands, registry);
            };
        });
    }
}
