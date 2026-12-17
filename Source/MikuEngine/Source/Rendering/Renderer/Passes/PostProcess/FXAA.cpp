#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"

namespace MIKU
{
    RenderGraphTextureHandle SceneRenderer::AddAntiAliasingPass(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (!postProcess.antiAliasing || (postProcess.temporalAA && view.GetViewState())) { return color; }
        const uint32 width = view.displayWidth;
        const uint32 height = view.displayHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(graph, "AntialiasedSceneColor", width, height,
            RenderBackendTextureFormat::R8G8B8A8Unorm);
        SceneShader::ScreenPassConstants settings{};
        settings.inverseSize = {1.0f / width, 1.0f / height};
        AddScreenPass(graph, "AntiAliasing", ShaderID::AntiAliasingPS, ScreenPassInputs{}.Color(color), output, width, height, settings);
        return output;
    }
}
