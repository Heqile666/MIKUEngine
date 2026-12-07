#include "mikupch.h"
#include "SceneRenderer.h"
#include "RasterizationRenderer/MeshDrawCommand.h"
#include "SceneView.h"
#include "RasterizationRenderer/ViewportEnvironment.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"

namespace MIKU
{
    bool SceneRenderer::Render(RenderGraph& graph, const SceneView& view) const
    {
        if (!view.IsValid()) { return false; }
        const uint32 width = view.displayWidth, height = view.displayHeight;
        const RenderBackendTextureFormat format = view.displayTexture->GetDesc().format;
        if (format != RenderBackendTextureFormat::R8G8B8A8Unorm)
        { return Log::Error("Current renderer requires an RGBA8 display texture"); }

        const RenderGraphTextureHandle output = graph.ImportExternalTexture(view.displayTexture, "DisplayTexture");
        const RenderGraphTextureHandle color = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(width, height, 1, format,
            RenderBackendTextureClearValue(0.08f, 0.10f, 0.13f, 1.0f)), "SceneColor");
        RenderBackendTextureDesc depthDesc = RenderBackendTextureDesc::CreateTexture2D(width, height, 1, RenderBackendTextureFormat::D32Float,
            RenderBackendTextureClearValue::CreateDepthValue(SceneView::FarDepth));
        depthDesc.flags = RenderBackendTextureCreateFlags::DepthStencil | RenderBackendTextureCreateFlags::ShaderResource;
        const RenderGraphTextureHandle depth = graph.CreateTexture(depthDesc, "SceneDepth");
        std::optional<ViewportEnvironment> environment;
        if (view.environment != SceneViewEnvironment::None) { environment.emplace(view, shaders); }
        if (environment && !environment->IsValid(view.environment == SceneViewEnvironment::StudioWithGrid)) { return false; }
        MeshDrawList meshes(graph, view, shaders);

        if (!meshes.IsValid() || !graph.IsValid()) { return false; }
        graph.AddPass("BasePass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            meshes.DeclareReads(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, color, RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store);
            builder.SetDepthStencilBinding(depth, RenderBackendRenderPassLoadOperation::Clear, RenderBackendRenderPassStoreOperation::Store,
                RenderBackendRenderPassLoadOperation::None, RenderBackendRenderPassStoreOperation::None,
                RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess);
            return [width, height, environment, meshes = std::move(meshes)](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                const RenderBackendViewport viewport{float(width), float(height)};
                const RenderBackendScissor scissor(width, height);
                commands.SetViewports(&viewport, 1);
                commands.SetScissors(&scissor, 1);
                if (environment) { environment->DrawBackground(commands); }
                meshes.DrawOpaque(commands, registry);
                if (environment) { environment->DrawGrid(commands); }
                meshes.DrawTranslucent(commands, registry);
            };
        });
        graph.AddPass("OutputToDisplay", RenderGraphPassFlags::Copy, [=](RenderGraphBuilder& builder) {
            builder.ReadTexture(color, RenderBackendResourceState::CopySrc);
            builder.WriteTexture(output, RenderBackendResourceState::CopyDst);
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                commands.CopyTexture2D(registry.GetRenderBackendTextureHandle(color), {0, 0}, 0,
                    registry.GetRenderBackendTextureHandle(output), {0, 0}, 0, {width, height});
            };
        });
        return graph.IsValid();
    }
}
