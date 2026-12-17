#include "mikupch.h"
#include "World.h"
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/intersect.hpp>
#include <cmath>

namespace MIKU
{
    static bool IntersectsBounds(glm::vec3 origin, glm::vec3 direction, glm::vec3 low, glm::vec3 high, float farDistance)
    {
        float nearDistance = 0.0f;
        for (int axis = 0; axis < 3; ++axis)
        {
            if (std::abs(direction[axis]) < 1e-10f)
            {
                if (origin[axis] < low[axis] || origin[axis] > high[axis])
                {
                    return false;
                }
                continue;
            }
            float a = (low[axis] - origin[axis]) / direction[axis];
            float b = (high[axis] - origin[axis]) / direction[axis];
            if (a > b)
            {
                std::swap(a, b);
            }
            nearDistance = (std::max)(nearDistance, a);
            farDistance = (std::min)(farDistance, b);
            if (nearDistance > farDistance)
            {
                return false;
            }
        }
        return true;
    }

    bool World::RaycastMeshes(const glm::vec3& origin, const glm::vec3& direction, float maxDistance, WorldRayHit& hit) const
    {
        hit = {};
        const float length = glm::length(direction);
        if (!(maxDistance > 0) || !(length > 0) || !std::isfinite(length))
        {
            return false;
        }
        const glm::vec3 ray = direction / length;
        float closest = maxDistance;
        for (SceneEntity entity : GetEntityRegistry().GetEntities())
        {
            const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
            // Transient particles must not intercept clicks on the subject behind them. Select the source in the Outliner.
            if (!mesh || mesh->shadowOnly || mesh->particleEmitter || !GetEntityRegistry().TryGet<VisibilityComponent>(entity)->visible)
            {
                continue;
            }
            const MeshAssetMap::const_iterator found = sceneAssets.meshes.find(mesh->asset);
            if (found == sceneAssets.meshes.end())
            {
                continue;
            }
            const MeshAsset& asset = found->second;
            if (GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity) && !asset.skin) { continue; }
            const PosedMesh* pose = GetPose(entity, asset);
            const std::vector<SceneVertex>* skinned = pose ? &pose->vertices : nullptr;
            const auto world = GetEntityRegistry().GetWorldTransform(entity);
            for (size_t instance = 0; instance < mesh->InstanceCount(); ++instance)
            {
                const glm::mat4 transform = mesh->instances.empty() ? world :
                    world * mesh->instances[instance].transform.GetRelativeTransform();
                if (std::abs(glm::determinant(glm::mat3(transform))) < 1e-12f)
                {
                    continue;
                }
                const glm::mat4 inverse = glm::inverse(transform);
                const glm::vec3 localOrigin(inverse * glm::vec4(origin, 1));
                // Preserve the world-distance parameter under non-uniform scale.
                const glm::vec3 localDirection = glm::mat3(inverse) * ray;
                for (size_t index = 0; index < asset.sections.size(); ++index)
                {
                    const MeshSection& section = asset.sections[index];
                    const MeshSlotOverrides* override = asset.FindOverride(*mesh, index);
                    if (!asset.IsVisibleSection(*mesh, index, override)) { continue; }
                    const glm::vec3& low = pose ? pose->sectionBounds[index].first : section.boundsMin;
                    const glm::vec3& high = pose ? pose->sectionBounds[index].second : section.boundsMax;
                    if (!IntersectsBounds(localOrigin, localDirection, low, high, closest))
                    {
                        continue;
                    }
                    const auto slotIndex = asset.info.sectionSlots[index];
                    const auto& batch = asset.info.slots[slotIndex];
                    const auto& textures = asset.slotTextures[slotIndex];
                    const auto& shader = ResolveSurfaceShader(batch, override);
                    const auto state = ResolveSurfaceState(batch.renderState, sceneAssets.GetShaderLayout(shader));
                    const AlphaMask* alphaMask = textures.alpha.get();
                    if (override && state.alphaMode != SurfaceBlendMode::Opaque)
                    {
                        if (override->baseColorTexture)
                        {
                            const auto* texture = sceneAssets.FindModelTexture(*override->baseColorTexture);
                            if (texture) { alphaMask = texture->alpha.get(); }
                        }
                    }
                    for (size_t i = section.firstVertex, end = i + section.vertexCount; i < end; i += 3)
                    {
                        PickVertex deformed[3];
                        if (skinned)
                        {
                            for (size_t j = 0; j < 3; ++j) { deformed[j] = {(*skinned)[i+j].position, (*skinned)[i+j].uv}; }
                        }
                        const PickVertex* v = skinned ? deformed : &asset.pickVertices[i];
                        if (!state.doubleSided &&
                            glm::dot(glm::cross(v[1].position - v[0].position, v[2].position - v[0].position), localDirection) >=
                                0.0f)
                        {
                            continue;
                        }
                        glm::vec2 barycentric{};
                        float distance = 0;
                        if (!glm::intersectRayTriangle(localOrigin, localDirection, v[0].position, v[1].position, v[2].position,
                                                       barycentric, distance) ||
                            distance < 0 || distance >= closest)
                        {
                            continue;
                        }
                        if (state.alphaMode != SurfaceBlendMode::Opaque)
                        {
                            const glm::vec2 uv =
                                v[0].uv + barycentric.x * (v[1].uv - v[0].uv) + barycentric.y * (v[2].uv - v[0].uv);
                            const float alpha = mesh->meshTint.a * (override ? override->tint.a : 1.0f) * batch.baseColorFactor.a *
                                                (alphaMask ? alphaMask->Sample(uv) : 1.0f);
                            if (state.alphaMode == SurfaceBlendMode::Mask ? alpha < state.alphaCutoff : alpha <= 1.0f / 255.0f)
                            {
                                continue;
                            }
                        }
                        closest = distance;
                        hit.entity = entity;
                        hit.instanceIndex = instance;
                        hit.position = origin + ray * distance;
                        hit.distance = distance;
                        hit.slotName = batch.name;
                    }
                }
            }
        }
        return hit.entity != NullSceneEntity;
    }
} // namespace MIKU
