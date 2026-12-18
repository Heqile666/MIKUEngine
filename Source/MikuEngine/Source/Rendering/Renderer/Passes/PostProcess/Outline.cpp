#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"

namespace MIKU
{
    RenderGraphTextureHandle SceneRenderer::AddScreenSpaceOutlinePass(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (postProcess.outlineWidth <= 0.0f) { return color; }
        const uint32 width = view.renderWidth;
        const uint32 height = view.renderHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(graph, "OutlinedSceneColor", width, height,
            RenderBackendTextureFormat::R16G16B16A16Float);
        SceneShader::ScreenPassConstants settings{};
        settings.inverseSize = {1.0f / width, 1.0f / height};
        settings.parameters = {postProcess.outlineWidth, postProcess.outlineNormalThreshold,
                               postProcess.outlineDepthThreshold, 0};
        settings.tint = glm::vec4(postProcess.outlineColor, 1.0f);
        AddScreenPass(graph, "ScreenSpaceOutline", ShaderID::OutlinePS,
            ScreenPassInputs{}.Color(color).Depth(textures.depth).Normal(textures.normals), output, width, height, settings);
        return output;
    }
}
