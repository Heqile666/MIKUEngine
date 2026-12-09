#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"

namespace MIKU
{
    void SceneRenderer::RenderBasePass(SceneRenderContext& context) const
    {
        const uint32 width = context.view.displayWidth;
        const uint32 height = context.view.displayHeight;
        const std::shared_ptr<const MeshDrawList> meshes = context.meshes;
        const std::optional<ViewportEnvironment> environment = context.environment;
        context.graph.AddPass("BasePass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, context.textures.color,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(context.textures.depthStencil,
                context.depthPrepass ? RenderBackendRenderPassLoadOperation::Load : RenderBackendRenderPassLoadOperation::Clear,
                RenderBackendRenderPassStoreOperation::Store,
                context.textures.hasStencil ? RenderBackendRenderPassLoadOperation::Load : RenderBackendRenderPassLoadOperation::None,
                context.textures.hasStencil ? RenderBackendRenderPassStoreOperation::Store : RenderBackendRenderPassStoreOperation::None,
                context.textures.hasStencil ? RenderBackendDepthStencilAccessType::DepthWrite_StencilWrite :
                context.depthPrepass && !context.textures.separateDepth ? RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess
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
