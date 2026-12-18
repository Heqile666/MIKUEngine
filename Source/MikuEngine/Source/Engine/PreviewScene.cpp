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
        BuildMeshBatches(proxy, asset->second, *mesh, pose, registry.TryGet<ParticleEmitterComponent>(entity));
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
        proxy.cameraFacing = source.cameraFacing;
        proxy.preserveParticleOrder = source.preserveParticleOrder;
        proxy.gpuEmitter = source.gpuEmitter;
        proxy.instances = source.instances;

        // GPU instances are emitters. Bound both displacement terms over a lifetime so
        // repeated previews do not move the camera as particles respawn.
        glm::vec3 drift{}, travel{};
        float scale = 1.f;
        if (proxy.gpuEmitter)
        {
            const auto& motion = proxy.gpuEmitter->motion;
            const float t = motion.lifetime;
            const auto linear = motion.velocity * t;
            const auto accelerated = motion.acceleration * (.5f * t * t);
            drift = .5f * (linear + accelerated);
            travel = motion.spawnExtent + motion.velocitySpread * t + .5f * (glm::abs(linear) + glm::abs(accelerated));
            scale = glm::max(motion.startScale, motion.endScale);
        }

        // Ignore the entity's world transform. The new proxy also supplies the implicit identity instance.
        glm::vec3 minimum{}, maximum{};
        float spriteRadius = 0.f;
        for (size_t i = 0; i < proxy.InstanceCount(); ++i)
        {
            const glm::mat4 transform = proxy.InstanceToWorld(i);
            const auto basis = glm::mat3(transform);
            glm::vec3 position(transform[3]);
            glm::vec3 extent;
            if (proxy.gpuEmitter || proxy.cameraFacing)
            {
                // A sprite can spin or face a new camera around its instance origin.
                const glm::vec3 axes(glm::length(basis[0]), glm::length(basis[1]), glm::length(basis[2]));
                const float reach = glm::length((glm::abs(batch.localCenter) + batch.localExtent) * axes);
                spriteRadius = glm::max(spriteRadius, reach * scale);
                position += drift;
                extent = travel;
            }
            else
            {
                position += basis * batch.localCenter;
                const auto& e = batch.localExtent;
                extent = glm::abs(basis[0]) * e.x + glm::abs(basis[1]) * e.y + glm::abs(basis[2]) * e.z;
            }
            minimum = i == 0 ? position - extent : glm::min(minimum, position - extent);
            maximum = i == 0 ? position + extent : glm::max(maximum, position + extent);
        }
        center = (minimum + maximum) * .5f;
        radius = glm::length((maximum - minimum) * .5f) + spriteRadius;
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
