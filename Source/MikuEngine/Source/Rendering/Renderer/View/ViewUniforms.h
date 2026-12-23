#pragma once
#include "Rendering/RenderGraph/RenderGraphHandles.h"
#include <glm/glm.hpp>
#include "Rendering/Renderer/Shadows/SceneShadowData.h"

namespace MIKU
{
    class RenderGraph;
    class SceneView;
    struct ScenePassInputs;

    enum class ViewUniformPass { Scene, CustomDepth, Display, Selection, FittedDirectionalDepth };
    RenderGraphBufferHandle BuildViewUniforms(RenderGraph& graph, const SceneView& view, const SceneShadowData* shadows,
                                             const glm::mat4* worldToClipOverride, ViewUniformPass pass = ViewUniformPass::Scene,
                                             glm::uvec4 rasterViewport = {});
    bool BuildViewLights(RenderGraph& graph, const SceneView& view, const SceneShadowData* shadows, ScenePassInputs& inputs);
}
