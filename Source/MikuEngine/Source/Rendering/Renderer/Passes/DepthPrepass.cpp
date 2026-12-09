#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"

namespace MIKU
{
    void SceneRenderer::RenderPrePass(SceneRenderContext& context) const
    {
        if (!context.depthPrepass) { return; }
        const uint32 width = context.view.displayWidth;
        const uint32 height = context.view.displayHeight;
        const std::shared_ptr<const MeshDrawList> meshes = context.meshes;
        context.graph.AddPass("DepthPrepass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareDepthReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, context.textures.normals,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(context.textures.depthStencil,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store,
                context.textures.hasStencil ? RenderBackendRenderPassLoadOperation::Clear : RenderBackendRenderPassLoadOperation::None,
                context.textures.hasStencil ? RenderBackendRenderPassStoreOperation::Store : RenderBackendRenderPassStoreOperation::None,
                context.textures.hasStencil ? RenderBackendDepthStencilAccessType::DepthWrite_StencilWrite : RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess);
            return [width, height, meshes](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                meshes->DrawDepthNormals(commands, registry);
            };
        });
        if (context.textures.separateDepth)
        {
            const SceneTextures textures = context.textures;
            context.graph.AddPass("SceneDepthResolve", RenderGraphPassFlags::Copy, [=](RenderGraphBuilder& builder) {
                builder.ReadTexture(textures.depthStencil, RenderBackendResourceState::CopySrc);
                builder.WriteTexture(textures.depth, RenderBackendResourceState::CopyDst);
                return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    commands.CopyTexture2D(registry.GetRenderBackendTextureHandle(textures.depthStencil), {0, 0}, 0,
                        registry.GetRenderBackendTextureHandle(textures.depth), {0, 0}, 0, {width, height});
                };
            });
        }
    }
}
