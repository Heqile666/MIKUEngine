#pragma once
#include "Framework/Viewport/EditorCamera.h"
#include "Rendering/Renderer/View/SceneView.h"
#include <optional>

namespace MIKU
{
    class Renderer;
    class World;
    struct SceneCameraPose;

    // Describes one editor view. Scene synchronization is the frame coordinator's responsibility.
    class EditorViewport
    {
    public:
        EditorCamera camera;
        std::optional<SceneView> Draw(Renderer& renderer, const World& world, const RenderTarget& target,
                                      const SceneCameraPose* sceneCamera, SceneViewMode mode, SceneViewEnvironment environment,
                                      bool useHistory, uint64* drawCalls) const;
    };
}
