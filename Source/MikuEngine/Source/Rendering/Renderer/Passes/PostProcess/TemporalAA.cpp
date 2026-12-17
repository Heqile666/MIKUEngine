#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"
#include "Rendering/Renderer/View/SceneViewState.h"
#include <cmath>

namespace MIKU
{
    RenderGraphTextureHandle SceneRenderer::AddTemporalAntiAliasingPass(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (!postProcess.antiAliasing || !postProcess.temporalAA || !view.GetViewState()) { return color; }
        const TemporalAASettings& settings = *postProcess.temporalAA;
        if (!std::isfinite(settings.historyWeight) || settings.historyWeight < 0 || settings.historyWeight > 0.99f ||
            !std::isfinite(settings.varianceGamma) || settings.varianceGamma < 0.5f || settings.varianceGamma > 4 ||
            !std::isfinite(settings.depthThreshold) || settings.depthThreshold < 0 || settings.depthThreshold > 1 ||
            settings.sampleCount < 2 || settings.sampleCount > 32)
        { valid = Log::Error("Invalid temporal anti-aliasing settings"); return color; }

        TemporalAAHistory& history = view.GetViewState()->PrepareTemporalAA();
        const RenderGraphTextureHandle previous = history.valid
            ? graph.ImportExternalTexture(history.color, "TemporalAAHistory") : RenderGraphTextureHandle{};
        const uint32 width = view.displayWidth, height = view.displayHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(graph, "TemporalSceneColor", width, height,
            RenderBackendTextureFormat::R16G16B16A16Float);
        SceneShader::ScreenPassConstants constants{};
        constants.inverseSize = {1.0f / width, 1.0f / height};
        constants.parameters = {settings.historyWeight, settings.varianceGamma, history.valid ? 1.0f : 0.0f, settings.depthThreshold};
        AddScreenPass(graph, "TemporalAntiAliasing", ShaderID::TemporalAntiAliasingPS,
            ScreenPassInputs{}.Color(color).Depth(textures.depthStencil).HistoryColor(previous), output, width, height, constants);
        graph.ExportTextureDeferred(output, &history.color);
        return output;
    }
}
