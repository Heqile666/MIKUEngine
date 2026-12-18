#include "mikupch.h"
#include "ScreenPass.h"
#include "Rendering/Shader/GBufferFormats.h"
#include <algorithm>

namespace MIKU
{
    using Load = RenderBackendRenderPassLoadOperation;
    using Store = RenderBackendRenderPassStoreOperation;
    using Access = RenderBackendDepthStencilAccessType;

    void SceneRenderer::RenderBasePass(RenderGraph& graph)
    {
        const auto meshes = meshDraws;
        const uint32 width = view.renderWidth, height = view.renderHeight;
        if (!meshes->gBuffer.empty())
        {
            deferredInputs = meshes->surfaceInputs;
            const char* names[] = {"GBufferNormal", "GBufferMaterial", "GBufferBaseColor", "GBufferTangent", "GBufferDraw"};
            static_assert(std::size(names) == GBufferFormats.size());
            for (uint32 i = 0; i < GBufferFormats.size(); ++i)
            {
                deferredInputs.gBuffer[i] = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(
                    width, height, 1, GBufferFormats[i], RenderBackendTextureClearValue(0.f, 0.f, 0.f, 0.f)), names[i]);
            }
            graph.AddPass("BasePass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
                meshes->gBufferArguments.Declare(builder);
                meshes->DeclareInstances(builder);
                builder.SetRenderArea(0, 0, width, height);
                for (uint32 i = 0; i < GBufferFormats.size(); ++i)
                { builder.SetRenderTargetBinding(i, deferredInputs.gBuffer[i], Load::Clear, Store::Store); }
                builder.SetDepthStencilBinding(textures.depthStencil, Load::Load, Store::Store,
                    textures.hasStencil ? Load::Load : Load::None, textures.hasStencil ? Store::Store : Store::None,
                    textures.hasStencil ? Access::DepthReadOnly_StencilReadOnly : Access::DepthReadOnly_StencilNoAccess);
                return [meshes, width, height](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    SetSceneViewport(commands, width, height);
                    SubmitMeshDrawCommands(commands, registry, meshes->gBuffer, meshes->gBufferArguments,
                                           meshes->vertexShader, meshes->indirect);
                };
            });

            deferredInputs.readOnlyDepthAttachment = false;
        }
        // Sky uses the same prepass depth but writes scene color only.
        if (hasBackground) { RenderSkyPass(graph); }
    }

    void SceneRenderer::RenderSkyPass(RenderGraph& graph)
    {
        const auto meshes = meshDraws;
        const auto environment = viewportEnvironment;
        const uint32 width = view.renderWidth, height = view.renderHeight;
        graph.AddPass("SkyPass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            if (!meshes->sky.empty())
            {
                meshes->skyArguments.Declare(builder);
                meshes->DeclareInstances(builder);
            }
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, textures.color, Load::Clear, Store::Store);
            builder.SetDepthStencilBinding(textures.depthStencil, depthPrepass ? Load::Load : Load::Clear, Store::Store,
                textures.hasStencil ? Load::Load : Load::None, textures.hasStencil ? Store::Store : Store::None,
                !depthPrepass ? Access::DepthWrite_StencilNoAccess :
                    textures.hasStencil ? Access::DepthReadOnly_StencilReadOnly : Access::DepthReadOnly_StencilNoAccess);
            return [meshes, width, height, environment](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                if (environment) { environment->DrawBackground(commands); }
                if (!meshes->sky.empty())
                {
                    SubmitMeshDrawCommands(commands, registry, meshes->sky, meshes->skyArguments,
                                           meshes->vertexShader, meshes->indirect);
                }
            };
        });
    }

    void SceneRenderer::RenderForwardOpaque(RenderGraph& graph, ForwardPass pass)
    {
        const bool equalDepth = pass == ForwardPass::EqualDepth;
        const auto meshes = meshDraws;
        const bool loadColor = hasBackground || !meshes->gBuffer.empty();
        if (equalDepth ? meshes->equalDepthOpaque.empty() : loadColor && meshes->opaque.empty()) { return; }
        const uint32 width = view.renderWidth, height = view.renderHeight;
        const bool cartoonOutline = equalDepth && std::all_of(meshes->equalDepthOpaque.begin(), meshes->equalDepthOpaque.end(),
            [](const auto& draw) { return draw.surfacePass == SurfacePass::CartoonOutline; });
        graph.AddPass(cartoonOutline ? "CartoonOutline" : "ForwardOpaque", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes->DeclareReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, textures.color, loadColor ? Load::Load : Load::Clear, Store::Store);
            builder.SetDepthStencilBinding(textures.depthStencil, depthPrepass || hasBackground ? Load::Load : Load::Clear, Store::Store,
                textures.hasStencil ? Load::Load : Load::None, textures.hasStencil ? Store::Store : Store::None,
                textures.hasStencil ? Access::DepthWrite_StencilWrite :
                depthPrepass && !textures.separateDepth ? Access::DepthReadOnly_StencilNoAccess : Access::DepthWrite_StencilNoAccess);
            return [meshes, width, height, equalDepth](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                SubmitMeshDrawCommands(commands, registry, equalDepth ? meshes->equalDepthOpaque : meshes->opaque,
                                       meshes->surfaceArguments, meshes->vertexShader, meshes->indirect);
            };
        });
    }
}
