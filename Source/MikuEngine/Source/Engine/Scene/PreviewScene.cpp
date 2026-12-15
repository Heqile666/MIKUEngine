#include "mikupch.h"
#include "PreviewScene.h"
#include "World.h"

namespace MIKU
{
    PreviewScene::PreviewScene()
    {
        const DirectionalLightComponent key;
        SceneUpdateBatch setup;
        setup.lights = std::vector<LightSceneProxy>{
            {RenderLightType::Directional, {}, key.direction, key.color, key.intensity, 0, 0}
        };
        scene.ApplyUpdates(std::move(setup));
    }

    SceneViewFamily PreviewScene::BuildView(const World& world, SceneEntity mesh, const SceneViewDescription& view)
    {
        SceneUpdateBatch updates;
        PrimitiveSceneInfo preview{0, {}};
        if (mesh != NullSceneEntity && world.BuildMeshPreviewProxy(mesh, preview.proxy))
        { updates.addedOrChanged.push_back(std::move(preview)); }
        else { updates.removed.push_back(preview.id); }
        scene.ApplyUpdates(std::move(updates));
        SceneViewFamily family(scene);
        family.AddView(view);
        return family;
    }
}
