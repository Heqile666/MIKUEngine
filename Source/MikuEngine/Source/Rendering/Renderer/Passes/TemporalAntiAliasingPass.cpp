#include "mikupch.h"
#include "PostProcessing.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/SceneViewState.h"
#include <cmath>

namespace MIKU
{
    RenderGraphTextureHandle AddTemporalAntiAliasingPass(SceneRenderContext& context, RenderGraphTextureHandle color)
    {
        if (!context.settings.antiAliasing || !context.settings.temporalAA || !context.view.GetViewState()) { return color; }
        const TemporalAASettings& settings = *context.settings.temporalAA;
        if (!std::isfinite(settings.historyWeight) || settings.historyWeight < 0 || settings.historyWeight > 0.99f ||
            !std::isfinite(settings.varianceGamma) || settings.varianceGamma < 0.5f || settings.varianceGamma > 4 ||
            !std::isfinite(settings.depthThreshold) || settings.depthThreshold < 0 || settings.depthThreshold > 1 ||
            settings.sampleCount < 2 || settings.sampleCount > 32)
        { context.valid = Log::Error("Invalid temporal anti-aliasing settings"); return color; }

        TemporalAAHistory& history = context.view.GetViewState()->PrepareTemporalAA();
        const RenderGraphTextureHandle previous = history.valid
            ? context.graph.ImportExternalTexture(history.color, "TemporalAAHistory") : RenderGraphTextureHandle{};
        const uint32 width = context.view.displayWidth, height = context.view.displayHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(context, "TemporalSceneColor", width, height,
            RenderBackendTextureFormat::R16G16B16A16Float);
        SceneShader::ScreenPassConstants constants{};
        constants.inverseSize = {1.0f / width, 1.0f / height};
        constants.parameters = {settings.historyWeight, settings.varianceGamma, history.valid ? 1.0f : 0.0f, settings.depthThreshold};
        AddScreenPass(context, "TemporalAntiAliasing", ShaderID::TemporalAntiAliasingPS,
            {color, context.textures.depthStencil, previous, {}}, output, width, height, constants);
        context.graph.ExportTextureDeferred(output, &history.color);
        return output;
    }
}
