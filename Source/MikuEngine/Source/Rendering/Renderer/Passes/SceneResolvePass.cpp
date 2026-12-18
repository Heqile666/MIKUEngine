#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "ScreenPass.h"

namespace MIKU
{
    void SceneRenderer::ResolveSceneColor(RenderGraph& graph)
    {
        const uint32 width = view.displayWidth;
        const uint32 height = view.displayHeight;
        if (!meshDraws->selectionDepth.empty())
        {
            // Only the editor display sees this overlay. Never feed it to exposure, bloom or temporal history.
            ScreenPassInputs inputs{};
            inputs.Color(textures.color).Depth(textures.depthStencil);
            inputs.guide = RenderSelectionDepth(graph);
            SceneShader::ScreenPassConstants settings{};
            const glm::vec2 renderSize(view.renderWidth, view.renderHeight);
            settings.inverseSize = 1.f / glm::vec2(width, height);
            settings.direction = view.sampleOffset / renderSize;
            settings.tint = glm::vec4(255.f, 164.f, 48.f, 255.f) / 255.f;
            AddScreenPass(graph, "SelectionOutline", ShaderID::SelectionOutlinePS, inputs,
                          textures.display, width, height, settings);
            return;
        }
        // Alpha in intermediate effects can contain depth or other private filter data.
        AddScreenPass(graph, "ResolveSceneColor", ShaderID::SceneResolvePS, ScreenPassInputs{}.Color(textures.color),
            textures.display, width, height, SceneShader::ScreenPassConstants{});
    }
}
