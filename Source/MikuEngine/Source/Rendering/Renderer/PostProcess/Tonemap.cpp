#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"

namespace MIKU
{
    RenderGraphTextureHandle SceneRenderer::AddTonemapPass(RenderGraph& graph, RenderGraphTextureHandle color, RenderGraphTextureHandle bloom)
    {
        const uint32 width = view.displayWidth;
        const uint32 height = view.displayHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(graph, "TonemappedSceneColor", width, height,
            RenderBackendTextureFormat::R8G8B8A8Unorm);
        SceneShader::ScreenPassConstants settings{};
        settings.parameters = {postProcess.exposure, postProcess.bloomIntensity,
                               postProcess.toneMapping ? 1.0f : 0.0f, 0};
        AddScreenPass(graph, "Tonemap", ShaderID::TonemapPS, ScreenPassInputs{}.Color(color).Bloom(bloom), output, width, height, settings);
        return output;
    }
}
