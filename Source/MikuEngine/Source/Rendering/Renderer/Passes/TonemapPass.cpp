#include "mikupch.h"
#include "PostProcessing.h"
#include "ScreenPass.h"

namespace MIKU
{
    RenderGraphTextureHandle AddTonemapPass(SceneRenderContext& context, RenderGraphTextureHandle color, RenderGraphTextureHandle bloom)
    {
        const uint32 width = context.view.displayWidth;
        const uint32 height = context.view.displayHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(context, "TonemappedSceneColor", width, height,
            RenderBackendTextureFormat::R8G8B8A8Unorm);
        SceneShader::ScreenPassConstants settings{};
        settings.parameters = {context.settings.exposure, context.settings.bloomIntensity,
                               context.settings.toneMapping ? 1.0f : 0.0f, 0};
        AddScreenPass(context, "Tonemap", ShaderID::TonemapPS, {color, {}, {}, bloom}, output, width, height, settings);
        return output;
    }
}
