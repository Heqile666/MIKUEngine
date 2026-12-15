#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"

namespace MIKU
{
    void SceneRenderer::RenderPrePass(RenderGraph& graph)
    {
        if (!depthPrepass) { return; }
        const uint32 width = view.displayWidth;
        const uint32 height = view.displayHeight;
        const std::shared_ptr<const MeshDrawList> meshes = meshDraws;
        graph.AddPass("DepthPrepass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareDepthReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, textures.normals,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(textures.depthStencil,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store,
                textures.hasStencil ? RenderBackendRenderPassLoadOperation::Clear : RenderBackendRenderPassLoadOperation::None,
                textures.hasStencil ? RenderBackendRenderPassStoreOperation::Store : RenderBackendRenderPassStoreOperation::None,
                textures.hasStencil ? RenderBackendDepthStencilAccessType::DepthWrite_StencilWrite : RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess);
            return [width, height, meshes](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                meshes->DrawDepth(commands, registry);
            };
        });
        if (textures.separateDepth)
        {
            const auto source = textures.depthStencil;
            const auto target = textures.depth;
            graph.AddPass("SceneDepthResolve", RenderGraphPassFlags::Copy, [=](RenderGraphBuilder& builder) {
                builder.ReadTexture(source, RenderBackendResourceState::CopySrc);
                builder.WriteTexture(target, RenderBackendResourceState::CopyDst);
                return [source, target, width, height](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    commands.CopyTexture2D(registry.GetRenderBackendTextureHandle(source), {0, 0}, 0,
                        registry.GetRenderBackendTextureHandle(target), {0, 0}, 0, {width, height});
                };
            });
        }
    }
}
