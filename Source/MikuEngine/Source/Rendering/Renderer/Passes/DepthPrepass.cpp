#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"

namespace MIKU
{
    void SceneRenderer::RenderCustomDepth(RenderGraph& graph)
    {
        if (!textures.customDepth) { return; }
        const auto meshes = meshDraws;
        const uint32 width = view.renderWidth, height = view.renderHeight;
        graph.AddPass("CustomDepth", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->customDepthArguments.Declare(builder);
            meshes->DeclareInstances(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetDepthStencilBinding(textures.customDepth,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store,
                RenderBackendDepthStencilAccessType::DepthWrite_StencilWrite);
            return [meshes, width, height](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                SubmitMeshDrawCommands(commands, registry, meshes->customDepth, meshes->customDepthArguments,
                                       meshes->vertexShader, meshes->indirect);
            };
        });
    }

    void SceneRenderer::RenderPrePass(RenderGraph& graph)
    {
        if (!depthPrepass) { return; }
        const uint32 width = view.renderWidth;
        const uint32 height = view.renderHeight;
        const std::shared_ptr<const MeshDrawList> meshes = meshDraws;
        graph.AddPass("DepthPrepass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareDepthReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, textures.normals,
                RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
            if (textures.surfaceMask)
            {
                builder.SetRenderTargetBinding(1, textures.surfaceMask,
                    RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
            }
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
        ResolveSceneDepth(graph);
    }

    void SceneRenderer::ResolveSceneDepth(RenderGraph& graph)
    {
        if (!textures.separateDepth) { return; }
        const uint32 width = view.renderWidth, height = view.renderHeight;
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
