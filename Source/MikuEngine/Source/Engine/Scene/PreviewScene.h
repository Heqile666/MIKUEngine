#pragma once
#include "Engine/Scene/EntityRegistry.h"
#include "Rendering/Renderer/View/SceneView.h"

namespace MIKU
{
    class World;

    // A preview has its own light and scene revision. Only the selected mesh pose is borrowed from the world.
    class PreviewScene
    {
    public:
        PreviewScene();
        SceneViewFamily BuildView(const World& world, SceneEntity mesh, const SceneViewDescription& view);
    private:
        Scene scene;
    };
}
