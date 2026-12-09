#include "mikupch.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"

namespace MIKU
{
    void SceneRenderer::RenderScreenSpaceShadows(SceneRenderContext& context) const
    {
        if (!context.textures.shadingMask) { return; }
        const RenderScene& scene = *context.view.GetRenderScene();
        const AuthoredScreenPassInputs inputs{{}, {}, context.textures.depth, context.textures.normals, {}, context.shadows.depth, context.textures.lighting};
        if (!AddScreenPass(context, "ScreenSpaceShadows", scene.GetShadingMaskShader(), scene.GetShadingMaskParameters(), inputs, context.textures.shadingMask))
        { context.valid = false; }
    }
}
