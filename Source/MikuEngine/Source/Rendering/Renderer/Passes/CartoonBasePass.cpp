#include "mikupch.h"
#include "ScreenPass.h"
#include "Shared/SceneDrawData.h"

namespace MIKU
{
    void SceneRenderer::RenderCartoonBasePass(RenderGraph& graph)
    {
        if (meshDraws->cartoonLayers.empty()) { return; }
        const auto vertex = shaders.GetOrLoadShader(ShaderID::ScreenVS);
        const auto pixel = shaders.GetOrLoadShader(ShaderID::CartoonCompositePS);
        if (!vertex || !pixel) { valid = false; return; }

        using Load = RenderBackendRenderPassLoadOperation;
        using Store = RenderBackendRenderPassStoreOperation;
        using Access = RenderBackendDepthStencilAccessType;
        const auto meshes = meshDraws;
        const uint32 width = view.renderWidth, height = view.renderHeight;
        const auto readAccess = textures.hasStencil ? Access::DepthReadOnly_StencilReadOnly : Access::DepthReadOnly_StencilNoAccess;
        const auto stencilLoad = textures.hasStencil ? Load::Load : Load::None;
        const auto stencilStore = textures.hasStencil ? Store::Store : Store::None;

        auto inputs = meshes->surfaceInputs;
        inputs.cartoonPass = SceneShader::CartoonBasePass;
        auto arguments = meshes->surfaceArguments;
        arguments.pass = inputs.Build(graph);

        for (const auto& [mask, draws] : meshes->cartoonLayers)
        {
            if (draws.empty()) { continue; }
            const auto color = graph.CreateTexture(RenderBackendTextureDesc::CreateTexture2D(width, height, 1,
                RenderBackendTextureFormat::R16G16B16A16Float, RenderBackendTextureClearValue(0.f, 0.f, 0.f, 1.f)), "CartoonColor");
            auto desc = graph.GetTextureDesc(textures.depthStencil);
            desc.format = RenderBackendTextureFormat::D32FloatS8Uint;
            const auto depth = graph.CreateTexture(desc, "CartoonDepthStencil");
            graph.AddPass("CartoonBasePass", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
                arguments.Declare(builder);
                meshes->DeclareInstances(builder);
                builder.SetRenderArea(0, 0, width, height);
                builder.SetRenderTargetBinding(0, color, Load::Clear, Store::Store);
                builder.SetDepthStencilBinding(depth, Load::Clear, Store::Store, Load::Clear, Store::Store,
                    Access::DepthWrite_StencilWrite);
                return [meshes, arguments, width, height, list = &draws](RenderBackendCommandList& commands,
                                                                      const RenderGraphResourceRegistry& registry) {
                    SetSceneViewport(commands, width, height);
                    SubmitMeshDrawCommands(commands, registry, *list, arguments, meshes->vertexShader, meshes->indirect);
                };
            });
            if (textures.surfaceMask)
            {
                // Keep the nearest layer in reverse Z, independently of stencil group order.
                if (!textures.layerDepth) { textures.layerDepth = depth; }
                else
                {
                    auto nearest = CreateScreenPassTarget(graph, "CartoonNearestDepth", width, height, RenderBackendTextureFormat::R32Float);
                    AddScreenPass(graph, "CartoonBasePass::ResolveDepth", ShaderID::CartoonNearestDepthPS,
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
            args.pass = graph.CreateParameterBuffer(std::move(block), "CartoonCompositeParameters", sizeof(Data));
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
            graph.AddPass("CartoonComposite", RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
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
