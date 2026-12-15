#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "ScreenPass.h"

namespace MIKU
{
    void SceneRenderer::ResolveSceneColor(RenderGraph& graph)
    {
        const uint32 width = view.displayWidth;
        const uint32 height = view.displayHeight;
        // Alpha in intermediate effects can contain depth or other private filter data.
        AddScreenPass(graph, "SceneResolve", ShaderID::SceneResolvePS, ScreenPassInputs{}.Color(textures.color),
            textures.display, width, height, SceneShader::ScreenPassConstants{});
    }
}
