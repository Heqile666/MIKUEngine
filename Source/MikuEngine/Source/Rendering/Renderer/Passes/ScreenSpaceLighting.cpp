#include "mikupch.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/SceneRendering.h"

namespace MIKU
{
    void SceneRenderer::RenderScreenSpaceLighting(SceneRenderContext& context) const
    {
        if (!context.textures.lighting) { return; }
        const RenderScene& scene = *context.view.GetRenderScene();
        const uint32 scale = context.settings.lightingDownsample;
        const glm::uvec2 extent{(std::max)(context.view.displayWidth / scale, 1u), (std::max)(context.view.displayHeight / scale, 1u)};
        const AuthoredScreenPassInputs inputs{{}, {}, context.textures.depth, context.textures.normals, {}, context.shadows.depth, {}, extent};
        if (!AddScreenPass(context, "LightAccumulation", scene.GetLightingShader(), scene.GetLightingParameters(), inputs, context.textures.lighting))
        { context.valid = false; }
    }
}
