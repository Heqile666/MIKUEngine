#include "mikupch.h"
#include "PostProcessing.h"
#include "ScreenPass.h"

namespace MIKU
{
    RenderGraphTextureHandle AddAntiAliasingPass(SceneRenderContext& context, RenderGraphTextureHandle color)
    {
        if (!context.settings.antiAliasing || (context.settings.temporalAA && context.view.GetViewState())) { return color; }
        const uint32 width = context.view.displayWidth;
        const uint32 height = context.view.displayHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(context, "AntialiasedSceneColor", width, height,
            RenderBackendTextureFormat::R8G8B8A8Unorm);
        SceneShader::ScreenPassConstants settings{};
        settings.inverseSize = {1.0f / width, 1.0f / height};
        AddScreenPass(context, "AntiAliasing", ShaderID::AntiAliasingPS, {color, {}, {}, {}}, output, width, height, settings);
        return output;
    }
}
