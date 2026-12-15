#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"

namespace MIKU
{
    void SceneRenderer::RenderBasePass(RenderGraph& graph)
    {
        const uint32 width = view.displayWidth;
        const uint32 height = view.displayHeight;
        const std::shared_ptr<const MeshDrawList> meshes = meshDraws;
        const std::optional<ViewportEnvironment> environment = viewportEnvironment;
        graph.AddPass("BasePass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, textures.color,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(textures.depthStencil,
                depthPrepass ? RenderBackendRenderPassLoadOperation::Load : RenderBackendRenderPassLoadOperation::Clear,
                RenderBackendRenderPassStoreOperation::Store,
                textures.hasStencil ? RenderBackendRenderPassLoadOperation::Load : RenderBackendRenderPassLoadOperation::None,
                textures.hasStencil ? RenderBackendRenderPassStoreOperation::Store : RenderBackendRenderPassStoreOperation::None,
                textures.hasStencil ? RenderBackendDepthStencilAccessType::DepthWrite_StencilWrite :
                depthPrepass && !textures.separateDepth ? RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess
                                     : RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess);
            return [width, height, meshes, environment]
                (RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                if (environment) { environment->DrawBackground(commands); }
                meshes->DrawOpaque(commands, registry);
                meshes->DrawSky(commands, registry);
            };
        });
    }
}
