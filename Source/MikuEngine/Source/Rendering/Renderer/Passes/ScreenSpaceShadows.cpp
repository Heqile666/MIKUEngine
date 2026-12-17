#include "mikupch.h"
#include "ScreenPass.h"
#include "Rendering/Renderer/SceneRenderer.h"

namespace MIKU
{
    void SceneRenderer::RenderScreenSpaceShadows(RenderGraph& graph)
    {
        if (!textures.shadingMask) { return; }
        const Scene& scene = *view.GetScene();
        ScenePassInputs inputs{};
        inputs.depth = textures.depth;
        inputs.normals = textures.normals;
        if (scene.GetEnvironment().shadingMask.shader->layout.readsSurfaceMask) { inputs.surfaceMask = textures.surfaceMask; }
        inputs.shadowDepth = shadows.depth;
        inputs.lighting = textures.lighting;
        if (!AddScreenPass(graph, "ScreenSpaceShadows", scene.GetEnvironment().shadingMask, inputs, textures.shadingMask))
        { valid = false; }
    }
}
