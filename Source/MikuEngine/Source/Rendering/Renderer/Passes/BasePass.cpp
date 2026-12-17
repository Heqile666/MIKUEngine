#include "mikupch.h"
#include "ScreenPass.h"
#include "Shared/SceneDrawData.h"

namespace MIKU
{
    void SceneRenderer::RenderBasePass(RenderGraph& graph)
    {
        const uint32 width = view.renderWidth;
        const uint32 height = view.renderHeight;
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

    void SceneRenderer::RenderSurfaceLayers(RenderGraph& graph)
    {
        if (meshDraws->layers.empty()) { return; }
        const auto vertex = shaders.GetOrLoadShader(ShaderID::ScreenVS);
        const auto pixel = shaders.GetOrLoadShader(ShaderID::SurfaceLayerCompositePS);
        if (!vertex || !pixel) { valid = false; return; }

        using Load = RenderBackendRenderPassLoadOperation;
        using Store = RenderBackendRenderPassStoreOperation;
        using Access = RenderBackendDepthStencilAccessType;
        const auto meshes = meshDraws;
        const uint32 width = view.renderWidth, height = view.renderHeight;
        const auto readAccess = textures.hasStencil ? Access::DepthReadOnly_StencilReadOnly : Access::DepthReadOnly_StencilNoAccess;
        const auto stencilLoad = textures.hasStencil ? Load::Load : Load::None;
        const auto stencilStore = textures.hasStencil ? Store::Store : Store::None;

        auto drawLayer = [&](const std::vector<MeshDrawCommand>& draws, RenderGraphTextureHandle color,
                             RenderGraphTextureHandle depth, bool base) {
            if (draws.empty()) { return; }
            auto inputs = meshes->surfaceInputs;
            inputs.surfaceLayerPass = base ? SceneShader::SurfaceLayerBase : SceneShader::SurfaceLayerColor;
            auto arguments = meshes->surfaceArguments;
            arguments.pass = inputs.Build(graph);
            graph.AddPass(base ? "SurfaceLayerBase" : "SurfaceLayer", RenderGraphPassFlags::Graphics,
                          [&](RenderGraphBuilder& builder) {
                arguments.Declare(builder);
                meshes->DeclareInstances(builder);
                builder.SetRenderArea(0, 0, width, height);
                builder.SetRenderTargetBinding(0, color, base ? Load::Load : Load::Clear, Store::Store);
                builder.SetDepthStencilBinding(depth, base ? Load::Load : Load::Clear, Store::Store,
                    base ? stencilLoad : Load::Clear, base ? stencilStore : Store::Store,
                    base ? readAccess : Access::DepthWrite_StencilWrite);
                return [meshes, arguments, width, height, &draws](RenderBackendCommandList& commands,
                                                                 const RenderGraphResourceRegistry& registry) {
                    SetSceneViewport(commands, width, height);
                    SubmitMeshDrawCommands(commands, registry, draws, arguments, meshes->vertexShader, meshes->indirect);
                };
            });
        };

        for (const auto& [mask, layer] : meshes->layers)
        {
            if (layer.color.empty()) { continue; }
            drawLayer(layer.base, textures.color, textures.depthStencil, true);
            const auto color = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(width, height, 1,
                RenderBackendTextureFormat::R16G16B16A16Float, RenderBackendTextureClearValue(0.f, 0.f, 0.f, 1.f)), "SurfaceLayerColor");
            auto desc = graph.GetTextureDesc(textures.depthStencil);
            desc.format = RenderBackendTextureFormat::D32FloatS8Uint;
            const auto depth = graph.CreateTexture(desc, "SurfaceLayerDepthStencil");
            drawLayer(layer.color, color, depth, false);
            if (textures.surfaceMask)
            {
                // Keep the nearest layer in reverse Z, independently of stencil group order.
                if (!textures.layerDepth) { textures.layerDepth = depth; }
                else
                {
                    auto nearest = CreateScreenPassTarget(graph, "SurfaceLayerNearest", width, height, RenderBackendTextureFormat::R32Float);
                    AddScreenPass(graph, "SurfaceLayerNearest", ShaderID::SurfaceLayerNearestPS,
                        ScreenPassInputs{}.Depth(depth).Color(textures.layerDepth), nearest, width, height, {});
                    textures.layerDepth = nearest;
                }
            }

            using Data = SceneShader::ScreenPassConstants;
            RenderGraphParameters block;
            block.Append(Data{});
            block.Bind(offsetof(Data, colorIndex), color);
            block.Bind(offsetof(Data, depthIndex), depth);
            ShaderArguments args;
            args.pass = graph.CreateParameterBuffer(std::move(block), "SurfaceLayerComposite", sizeof(Data));
            RenderBackendGraphicsPipelineStateDescription pipeline{};
            auto& state = pipeline.depthStencilState;
            state.depthTestEnable = true;
            state.depthCompareFunction = RenderBackendCompareOp::Equal;
            state.stencilTestEnable = mask != 0;
            state.stencilReadMask = mask;
            state.stencilWriteMask = 0;
            state.frontFaceStencilCompareFunction = state.backFaceStencilCompareFunction = RenderBackendCompareOp::NotEqual;
            auto& blend = pipeline.colorBlendState.targetBlends[0];
            blend = RenderBackendColorBlendAttachmentState::AdditiveRGB;
            blend.srcAlphaBlendFactor = RenderBackendBlendFactor::Zero;
            blend.dstAlphaBlendFactor = RenderBackendBlendFactor::One;
            graph.AddPass("SurfaceLayerComposite", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
                args.Declare(builder);
                builder.SetRenderArea(0, 0, width, height);
                builder.SetRenderTargetBinding(0, textures.color, Load::Load, Store::Store);
                builder.SetDepthStencilBinding(textures.depthStencil, Load::Load, Store::Store, stencilLoad, stencilStore, readAccess);
                return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    SetSceneViewport(commands, width, height);
                    commands.SetStencilReference(0);
                    commands.Draw(vertex, pixel, pipeline, args.Resolve(registry), 3, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
                };
            });
        }
    }
}
