#include "mikupch.h"
#include "World.h"
#include "Engine/Animation/SkeletalMeshPose.h"
#include <algorithm>
#include <limits>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/intersect.hpp>
#include <cmath>

namespace MIKU
{
    bool World::GetMeshBounds(const MeshComponent& mesh, glm::vec3& minimum, glm::vec3& maximum) const
    {
        const MeshAssetMap::const_iterator found = assetManager.GetMeshes().find(mesh.asset);
        if (found == assetManager.GetMeshes().end()) { return false; }
        return GetBounds(mesh, found->second, nullptr, nullptr, minimum, maximum);
    }

    bool World::GetEntityMeshBounds(SceneEntity entity, glm::vec3& minimum, glm::vec3& maximum) const
    {
        const MeshComponent* mesh = GetEntityRegistry().GetMesh(entity);
        if (!mesh) { return false; }
        const MeshAssetMap::const_iterator found = assetManager.GetMeshes().find(mesh->asset);
        if (found == assetManager.GetMeshes().end()) { return false; }
        if (GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity) && !found->second.skin) { return false; }
        return GetBounds(*mesh, found->second, GetPose(entity, found->second),
                         registry.TryGet<ParticleEmitterComponent>(entity), minimum, maximum);
    }

    bool World::GetBounds(const MeshComponent& mesh, const MeshAsset& asset, const SkeletalMeshPose* pose,
                          const ParticleEmitterComponent* emitter, glm::vec3& minimum, glm::vec3& maximum) const
    {
        if (emitter && !emitter->IsValid(mesh.InstanceCount())) { return false; }
        const bool whole = mesh.sectionIndex == MeshComponent::AllSections;
        const size_t first = whole ? 0 : mesh.sectionIndex;
        if (first >= asset.sections.size()) { return false; }
        const size_t end = whole ? asset.sections.size() : first + 1;
        bool visible = false;
        for (size_t i = first; i < end; ++i)
        {
            if (!mesh.IsVisibleSection(asset, i, mesh.FindSectionOverride(asset, i))) { continue; }
            const MeshSection& section = asset.sections[i];
            const glm::vec3& low = pose ? pose->sectionBounds[i].first : section.boundsMin;
            const glm::vec3& high = pose ? pose->sectionBounds[i].second : section.boundsMax;
            const auto include = [&](const glm::vec3& a, const glm::vec3& b) {
                minimum = visible ? glm::min(minimum, a) : a;
                maximum = visible ? glm::max(maximum, b) : b;
                visible = true;
            };
            if (emitter)
            {
                // Conservative bounds for all spawn points, rotations and times, including camera-facing planes.
                const float t = emitter->lifetime;
                const auto travel = emitter->spawnExtent + (glm::abs(emitter->velocity) + emitter->velocitySpread) * t +
                                    glm::abs(emitter->acceleration) * (.5f * t * t);
                const auto corner = glm::max(glm::abs(low), glm::abs(high)) * glm::max(emitter->startScale, emitter->endScale);
                const auto includeSource = [&](const TransformComponent& source) {
                    const auto radius = travel + glm::length(corner * source.scale);
                    include(source.position - radius, source.position + radius);
                };
                if (mesh.instances.empty()) { includeSource({}); }
                for (const auto& source : mesh.instances) { includeSource(source.transform); }
                continue;
            }
            if (mesh.instances.empty()) { include(low, high); continue; }
            const glm::vec3 extent = (high - low) * .5f;
            for (const auto& instance : mesh.instances)
            {
                const auto matrix = instance.transform.GetRelativeTransform();
                const glm::vec3 center(matrix * glm::vec4((low + high) * .5f, 1.f));
                const glm::vec3 radius = glm::abs(glm::vec3(matrix[0])) * extent.x +
                    glm::abs(glm::vec3(matrix[1])) * extent.y + glm::abs(glm::vec3(matrix[2])) * extent.z;
                include(center - radius, center + radius);
            }
        }
        return visible;
    }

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
        return TraceMeshes(origin, direction, maxDistance, hit, nullptr, nullptr);
    }

    bool World::FindNearestVertex(const glm::vec3& origin, const glm::vec3& direction, float maxDistance,
                                  const std::vector<SceneEntity>& excluded, glm::vec3& point) const
    {
        WorldRayHit hit;
        return TraceMeshes(origin, direction, maxDistance, hit, &excluded, &point);
    }

    bool World::TraceMeshes(const glm::vec3& origin, const glm::vec3& direction, float maxDistance, WorldRayHit& hit,
                            const std::vector<SceneEntity>* excluded, glm::vec3* nearestVertex) const
    {
        hit = {};
        const float length = glm::length(direction);
        if (!(maxDistance > 0) || !(length > 0) || !std::isfinite(length))
        {
            return false;
        }
        const auto& registry = GetEntityRegistry();
        const auto movesWithSelection = [&](SceneEntity entity) {
            if (!excluded || excluded->empty()) { return false; }
            for (auto parent = entity; parent != NullSceneEntity; parent = registry.GetParent(parent))
            {
                if (std::find(excluded->begin(), excluded->end(), parent) != excluded->end()) { return true; }
            }
            return false;
        };
        const glm::vec3 ray = direction / length;
        float closest = maxDistance;
        for (SceneEntity entity : registry.GetEntities())
        {
            const MeshComponent* mesh = registry.GetMesh(entity);
            if (!mesh || mesh->shadowOnly || registry.TryGet<ParticleEmitterComponent>(entity) ||
                !registry.IsVisible(entity) || movesWithSelection(entity))
            {
                continue;
            }
            const MeshAssetMap::const_iterator found = assetManager.GetMeshes().find(mesh->asset);
            if (found == assetManager.GetMeshes().end())
            {
                continue;
            }
            const MeshAsset& asset = found->second;
            if (registry.TryGet<SkeletalMeshComponent>(entity) && !asset.skin) { continue; }
            const SkeletalMeshPose* pose = GetPose(entity, asset);
            const std::vector<SceneVertex>* skinned = pose ? &pose->vertices : nullptr;
            const auto world = registry.GetWorldTransform(entity);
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
                    const MeshSlotOverrides* override = mesh->FindSectionOverride(asset, index);
                    if (!mesh->IsVisibleSection(asset, index, override)) { continue; }
                    const glm::vec3& low = pose ? pose->sectionBounds[index].first : section.boundsMin;
                    const glm::vec3& high = pose ? pose->sectionBounds[index].second : section.boundsMax;
                    if (!IntersectsBounds(localOrigin, localDirection, low, high, closest))
                    {
                        continue;
                    }
                    const auto slotIndex = asset.info.sectionSlots[index];
                    const auto& batch = asset.info.slots[slotIndex];
                    const auto& material = assetManager.ResolveMaterial(batch, override);
                    const auto& shader = ResolveSurfaceShader(material, override);
                    const auto* layout = assetManager.GetShaderLayout(shader);
                    const auto state = ResolveSurfaceState(material.renderState, layout);
                    const AlphaMask* alphaMask = nullptr;
                    if (layout && state.alphaMode != SurfaceBlendMode::Opaque)
                    {
                        const auto* field = layout->Find(DefaultSurfaceTextureName);
                        if (field && field->usedByEntry && field->defaultValue.type == ShaderParameterType::Texture2D)
                        {
                            const auto& value = ResolveShaderParameterValue(*field, material.ParametersFor(shader),
                                override ? &override->shaderParameters : nullptr);
                            alphaMask = assetManager.FindAlphaMask(value.resourceKey);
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
                            const float alpha = mesh->meshTint.a * (override ? override->tint.a : 1.0f) * material.baseColorFactor.a *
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
                        if (nearestVertex)
                        {
                            // Compare in world space so non-uniform scales do not change the result.
                            float best = (std::numeric_limits<float>::max)();
                            for (int corner = 0; corner < 3; ++corner)
                            {
                                const glm::vec3 vertex(transform * glm::vec4(v[corner].position, 1.f));
                                const glm::vec3 offset = vertex - hit.position;
                                const float squared = glm::dot(offset, offset);
                                if (squared < best) { best = squared; *nearestVertex = vertex; }
                            }
                        }
                    }
                }
            }
        }
        return hit.entity != NullSceneEntity;
    }
} // namespace MIKU
