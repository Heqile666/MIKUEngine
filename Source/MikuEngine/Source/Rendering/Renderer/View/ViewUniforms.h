#pragma once
#include "Rendering/RenderGraph/RenderGraphHandles.h"
#include <glm/glm.hpp>
#include <vector>

namespace MIKU
{
    class RenderGraph;
    class SceneView;
    struct ScenePassInputs;

    struct ShadowTile
    {
        // Point lights use a perspective matrix and a 3x2 block of faces. The viewport identifies face 0.
        glm::mat4 projection{1.f};
        glm::uvec4 viewport{0};
    };

    struct SceneShadowData
    {
        RenderGraphTextureHandle depth;
        glm::uvec2 atlasExtent{0};
        std::vector<ShadowTile> tiles; // Indexed like Scene::GetLights(), zero width means disabled.
        uint32 primaryDirectional = UINT32_MAX;
    };

    RenderGraphBufferHandle BuildViewUniforms(RenderGraph& graph, const SceneView& view, const SceneShadowData* shadows,
                                             const glm::mat4* worldToClipOverride);
    bool BuildViewLights(RenderGraph& graph, const SceneView& view, const SceneShadowData* shadows, ScenePassInputs& inputs);
}
