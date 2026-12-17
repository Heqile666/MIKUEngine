#pragma once
#include "Rendering/RenderGraph/RenderGraphHandles.h"
#include <glm/glm.hpp>
#include "Rendering/Renderer/Shadows/SceneShadowData.h"

namespace MIKU
{
    class RenderGraph;
    class SceneView;
    struct ScenePassInputs;

    RenderGraphBufferHandle BuildViewUniforms(RenderGraph& graph, const SceneView& view, const SceneShadowData* shadows,
                                             const glm::mat4* worldToClipOverride);
    bool BuildViewLights(RenderGraph& graph, const SceneView& view, const SceneShadowData* shadows, ScenePassInputs& inputs);
}
