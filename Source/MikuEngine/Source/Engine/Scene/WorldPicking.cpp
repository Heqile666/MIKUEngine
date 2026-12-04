#include "mikupch.h"
#include "World.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/intersect.hpp>
#include <cmath>

namespace MIKU
{
    std::shared_ptr<const World::AlphaMask> World::AlphaMask::FromImage(const DecodedImage& image)
    {
        const size_t pixels = size_t(image.GetWidth()) * image.GetHeight();
        const unsigned char* rgba = image.Data();
        size_t pixel = 0;
        while (pixel < pixels && rgba[4 * pixel + 3] == 255) { ++pixel; }
        if (pixel == pixels) { return {}; }
        std::shared_ptr<AlphaMask> mask = std::make_shared<AlphaMask>();
        mask->width = image.GetWidth();
        mask->height = image.GetHeight();
        mask->values.resize(pixels, 255);
        for (; pixel < pixels; ++pixel) { mask->values[pixel] = rgba[4 * pixel + 3]; }
        return mask;
    }

    float World::AlphaMask::Sample(glm::vec2 uv) const
    {
        const glm::vec2 pixel = glm::fract(uv) * glm::vec2(width, height) - 0.5f;
        const glm::ivec2 base(glm::floor(pixel));
        const glm::vec2 fraction = glm::fract(pixel);
        const auto value = [&](int x, int y)
        { return values[size_t((y + height) % height) * width + (x + width) % width] / 255.0f; };
        return glm::mix(glm::mix(value(base.x, base.y), value(base.x + 1, base.y), fraction.x),
                        glm::mix(value(base.x, base.y + 1), value(base.x + 1, base.y + 1), fraction.x), fraction.y);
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
        hit = {};
        const float length = glm::length(direction);
        if (!(maxDistance > 0) || !(length > 0) || !std::isfinite(length))
        {
            return false;
        }
        const glm::vec3 ray = direction / length;
        float closest = maxDistance;
        for (SceneEntity entity : entities.GetEntities())
        {
            const MeshComponent* mesh = entities.GetMesh(entity);
            if (!mesh || !entities.TryGet<VisibilityComponent>(entity)->visible)
            {
                continue;
            }
            const MeshAssetMap::const_iterator found = assets.find(mesh->asset);
            if (found == assets.end())
            {
                continue;
            }
            const glm::mat4 transform = entities.GetWorldTransform(entity);
            if (std::abs(glm::determinant(glm::mat3(transform))) < 1e-12f)
            {
                continue;
            }
            const glm::mat4 inverse = glm::inverse(transform);
            const glm::vec3 localOrigin(inverse * glm::vec4(origin, 1));
            // Preserve the world-distance parameter under non-uniform scale.
            const glm::vec3 localDirection = glm::mat3(inverse) * ray;
            const MeshAsset& asset = found->second;
            if (entities.TryGet<SkeletalMeshComponent>(entity) && !asset.skin) { continue; }
            const PosedMesh* pose = GetPose(entity, asset);
            const std::vector<SceneVertex>* skinned = pose ? &pose->vertices : nullptr;
            for (size_t index = 0; index < asset.sections.size(); ++index)
            {
                const MeshSection& section = asset.sections[index];
                const MeshMaterialOverride* override = asset.FindOverride(*mesh, index);
                if (!asset.IsVisibleSection(*mesh, index, override)) { continue; }
                const glm::vec3& low = pose ? pose->sectionBounds[index].first : section.boundsMin;
                const glm::vec3& high = pose ? pose->sectionBounds[index].second : section.boundsMax;
                if (!IntersectsBounds(localOrigin, localDirection, low, high, closest))
                {
                    continue;
                }
                const MeshBatch& batch = section.batch;
                const AlphaMask* alphaMask = section.alpha.get();
                if (override && batch.alphaMode != MaterialAlphaMode::Opaque)
                {
                    const std::map<MeshTextureChannel, std::string>::const_iterator base = override->textures.find(MeshTextureChannel::BaseColor);
                    if (base != override->textures.end())
                    {
                        const TextureResource* texture = FindModelTexture(base->second);
                        if (texture) { alphaMask = texture->alpha.get(); }
                    }
                }
                for (size_t i = batch.firstVertex, end = i + batch.vertexCount; i < end; i += 3)
                {
                    PickVertex deformed[3];
                    if (skinned)
                    {
                        for (size_t j = 0; j < 3; ++j) { deformed[j] = {(*skinned)[i+j].position, (*skinned)[i+j].uv}; }
                    }
                    const PickVertex* v = skinned ? deformed : &asset.pickVertices[i];
                    if (!batch.doubleSided &&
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
                    if (batch.alphaMode != MaterialAlphaMode::Opaque)
                    {
                        const glm::vec2 uv =
                            v[0].uv + barycentric.x * (v[1].uv - v[0].uv) + barycentric.y * (v[2].uv - v[0].uv);
                        const float alpha = mesh->materialTint.a * (override ? override->tint.a : 1.0f) * batch.baseColorFactor.a *
                                            (alphaMask ? alphaMask->Sample(uv) : 1.0f);
                        if (batch.alphaMode == MaterialAlphaMode::Mask ? alpha < batch.alphaCutoff : alpha <= 1.0f / 255.0f)
                        {
                            continue;
                        }
                    }
                    closest = distance;
                    hit.entity = entity;
                    hit.position = origin + ray * distance;
                    hit.distance = distance;
                    hit.materialSlot = asset.info.materialSlots[asset.info.sectionMaterialSlots[index]];
                }
            }
        }
        return hit.entity != NullSceneEntity;
    }
} // namespace MIKU
