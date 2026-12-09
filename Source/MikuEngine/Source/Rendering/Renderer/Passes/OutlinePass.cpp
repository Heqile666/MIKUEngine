#include "mikupch.h"
#include "PostProcessing.h"
#include "ScreenPass.h"

namespace MIKU
{
    RenderGraphTextureHandle AddOutlinePass(SceneRenderContext& context, RenderGraphTextureHandle color)
    {
        if (context.settings.outlineWidth <= 0.0f) { return color; }
        const uint32 width = context.view.displayWidth;
        const uint32 height = context.view.displayHeight;
        const RenderGraphTextureHandle output = CreateScreenPassTarget(context, "OutlinedSceneColor", width, height,
            RenderBackendTextureFormat::R16G16B16A16Float);
        SceneShader::ScreenPassConstants settings{};
        settings.inverseSize = {1.0f / width, 1.0f / height};
        settings.parameters = {context.settings.outlineWidth, context.settings.outlineNormalThreshold,
                               context.settings.outlineDepthThreshold, 0};
        settings.tint = glm::vec4(context.settings.outlineColor, 1.0f);
        AddScreenPass(context, "Outline", ShaderID::OutlinePS,
            {color, context.textures.depth, context.textures.normals, {}}, output, width, height, settings);
        return output;
    }
}
