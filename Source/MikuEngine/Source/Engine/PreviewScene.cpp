#include "mikupch.h"
#include "PreviewScene.h"
#include "Engine/World/World.h"
#include <cmath>

namespace MIKU
{
    bool World::BuildMeshPreviewProxy(SceneEntity entity, PrimitiveSceneProxy& proxy) const
    {
        proxy.meshBatches.clear();
        const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
        if (!mesh) { return false; }
        const MeshAssetMap::const_iterator asset = assetManager.GetMeshes().find(mesh->asset);
        if (asset == assetManager.GetMeshes().end() || (mesh->sectionIndex != MeshComponent::AllSections &&
                                      mesh->sectionIndex >= asset->second.sections.size())) { return false; }
        SkeletalMeshPose* pose = GetPose(entity, asset->second);
        if (pose && !UploadPose(*pose)) { return false; }
        BuildMeshBatches(proxy, asset->second, *mesh, pose);
        proxy.localToWorld = glm::mat4(1.0f);
        proxy.visible = true;
        return true;
    }

    PreviewScene::PreviewScene()
    {
        const DirectionalLightComponent key;
        SceneUpdateBatch setup;
        setup.lights = std::vector<LightSceneProxy>{
            {RenderLightType::Directional, {}, key.direction, key.color, key.intensity, 0, 0}
        };
        scene.ApplyUpdates(std::move(setup));
    }

    bool PreviewScene::SetMeshBatch(const PrimitiveSceneProxy& source, size_t index, glm::vec3& center, float& radius)
    {
        if (index >= source.meshBatches.size()) { return false; }
        const MeshBatch& batch = source.meshBatches[index];
        PrimitiveSceneInfo preview{0, {}};
        auto& proxy = preview.proxy;
        proxy.meshBatches.push_back(batch);
        proxy.meshTint = source.meshTint;
        proxy.castsShadow = source.castsShadow;
        proxy.instances = source.instances;

        // Ignore the actor's world transform. The new proxy also supplies the implicit identity instance.
        glm::vec3 minimum{}, maximum{};
        for (size_t i = 0; i < proxy.InstanceCount(); ++i)
        {
            const glm::mat4 transform = proxy.InstanceToWorld(i);
            const glm::vec3 position = transform * glm::vec4(batch.localCenter, 1.f);
            const auto& e = batch.localExtent;
            const glm::vec3 extent = glm::abs(glm::vec3(transform[0])) * e.x +
                glm::abs(glm::vec3(transform[1])) * e.y + glm::abs(glm::vec3(transform[2])) * e.z;
            minimum = i == 0 ? position - extent : glm::min(minimum, position - extent);
            maximum = i == 0 ? position + extent : glm::max(maximum, position + extent);
        }
        center = (minimum + maximum) * .5f;
        radius = glm::length((maximum - minimum) * .5f);
        if (!(radius > 0.f) || !std::isfinite(radius)) { return false; }

        SceneUpdateBatch updates;
        updates.addedOrChanged.push_back(std::move(preview));
        scene.ApplyUpdates(std::move(updates));
        return true;
    }

    SceneViewFamily PreviewScene::BuildView(const World& world, SceneEntity mesh, const SceneViewDescription& view)
    {
        SceneUpdateBatch updates;
        PrimitiveSceneInfo preview{0, {}};
        if (mesh != NullSceneEntity && world.BuildMeshPreviewProxy(mesh, preview.proxy))
        { updates.addedOrChanged.push_back(std::move(preview)); }
        else { updates.removed.push_back(preview.id); }
        scene.ApplyUpdates(std::move(updates));
        return BuildView(view);
    }

    SceneViewFamily PreviewScene::BuildView(const SceneViewDescription& view) const
    {
        SceneViewFamily family(scene);
        family.AddView(view);
        return family;
    }
}
