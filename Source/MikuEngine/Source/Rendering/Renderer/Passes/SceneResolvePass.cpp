#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"
#include "ScreenPass.h"

namespace MIKU
{
    void SceneRenderer::ResolveSceneColor(SceneRenderContext& context) const
    {
        const uint32 width = context.view.displayWidth;
        const uint32 height = context.view.displayHeight;
        // Alpha in intermediate effects can contain depth or other private filter data.
        AddScreenPass(context, "SceneResolve", ShaderID::SceneResolvePS, {context.textures.color, {}, {}, {}},
            context.textures.display, width, height, SceneShader::ScreenPassConstants{});
    }
}
