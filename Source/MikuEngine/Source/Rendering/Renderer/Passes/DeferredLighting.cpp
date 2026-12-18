#include "mikupch.h"
#include "ScreenPass.h"
#include <algorithm>

namespace MIKU
{
    using Load = RenderBackendRenderPassLoadOperation;
    using Store = RenderBackendRenderPassStoreOperation;

    void SceneRenderer::RenderDeferredLighting(RenderGraph& graph)
    {
        const bool deferred = !meshDraws->gBuffer.empty();
        const auto& lights = view.GetScene()->GetLights();
        const bool localLights = deferred && meshDraws->hasCustomGBuffer &&
            std::any_of(lights.begin(), lights.end(), [](const auto& light) {
                return light.type == RenderLightType::Point && light.intensity > 0;
            });
        if (localLights)
        {
            // Point lights sample the atlas before the projected shadow mask is available.
            auto inputs = deferredInputs;
            inputs.shadingMask = {};
            AddDeferredLightingPass(graph, "LocalLights", ShaderID::DeferredLocalLightsPS, inputs, false);
        }

        // Forward materials also consume the projected shadow mask.
        RenderShadowProjection(graph);
        if (deferred)
        {
            AddDeferredLightingPass(graph, "DirectLighting", ShaderID::DeferredLightingPS, deferredInputs, localLights);
        }
    }

    void SceneRenderer::RenderDeferredReflectionsAndSkyLighting(RenderGraph& graph)
    {
        if (!meshDraws->hasCustomGBuffer) { return; }
        AddDeferredLightingPass(graph, "DeferredReflectionsAndSkyLighting",
            ShaderID::DeferredReflectionsAndSkyLightingPS, deferredInputs, true);
    }

    void SceneRenderer::AddDeferredLightingPass(RenderGraph& graph, const char* name, ShaderID pixelShader,
                                                const ScenePassInputs& inputs, bool additive)
    {
        const auto vertex = shaders.GetOrLoadShader(ShaderID::ScreenVS);
        const auto pixel = shaders.GetOrLoadShader(pixelShader);
        if (!vertex || !pixel) { valid = false; return; }

        auto args = meshDraws->surfaceArguments;
        args.pass = inputs.Build(graph);
        args.parameters = meshDraws->deferredMaterials;
        const uint32 width = view.renderWidth, height = view.renderHeight;
        graph.AddPass(name, RenderGraphPassFlags::Graphics, [&](RenderGraphBuilder& builder) {
            args.Declare(builder);
            builder.SetRenderArea(0, 0, width, height);
            builder.SetRenderTargetBinding(0, textures.color, additive || hasBackground ? Load::Load : Load::Clear, Store::Store);
            return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                SetSceneViewport(commands, width, height);
                RenderBackendGraphicsPipelineStateDescription pipeline{};
                if (additive)
                {
                    auto& blend = pipeline.colorBlendState.targetBlends[0];
                    blend = RenderBackendColorBlendAttachmentState::AdditiveRGB;
                    blend.srcAlphaBlendFactor = RenderBackendBlendFactor::Zero;
                    blend.dstAlphaBlendFactor = RenderBackendBlendFactor::One;
                }
                commands.Draw(vertex, pixel, pipeline, args.Resolve(registry), 3, 1, 0, 0, RenderBackendPrimitiveTopology::TriangleList);
            };
        });
    }
}
