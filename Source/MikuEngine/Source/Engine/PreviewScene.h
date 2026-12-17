#pragma once
#include "Engine/World/EntityRegistry.h"
#include "Rendering/Renderer/View/SceneView.h"

namespace MIKU
{
    class World;

    // The preview owns its light and scene revision while sharing the model's render resources.
    class PreviewScene
    {
    public:
        PreviewScene();
        // Frame one batch in component space, including relative instances and GPU particle travel.
        bool SetMeshBatch(const PrimitiveSceneProxy& source, size_t index, glm::vec3& center, float& radius);
        SceneViewFamily BuildView(const SceneViewDescription& view) const;
        SceneViewFamily BuildView(const World& world, SceneEntity mesh, const SceneViewDescription& view);
    private:
        Scene scene;
    };
}
