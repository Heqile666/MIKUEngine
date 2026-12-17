#include "MeshThumbnailLoader.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/SceneAsset.h"
#include "Engine/Animation/MeshSkinning.h"
#include "Foundation/Log/Log.h"
#include <algorithm>

namespace MIKU
{
    std::optional<MeshThumbnailGeometry> LoadMeshThumbnailGeometry(const std::filesystem::path& file, std::string* error)
    {
        const bool sourceFbx = AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::Fbx);
        std::optional<SceneAsset> asset = sourceFbx ? SceneAsset::LoadFbxGeometry(file, error) : SceneAsset::Load(file, error);
        if (!asset) { return std::nullopt; }

        MeshThumbnailGeometry result;
        if (asset->skeleton)
        {
            MeshSkinning skin;
            if (!skin.Initialize(*asset, error)) { return std::nullopt; }
            result.vertices = std::move(skin.referenceVertices);
        }
        else { result.vertices = std::move(asset->vertices); }

        // Importers append each section's triangles in order. Compact them in place so even
        // a rigged asset only needs one vertex buffer after its reference pose is evaluated.
        std::size_t visible = 0;
        for (const SceneMeshSection& section : asset->sections)
        {
            if (asset->slots[section.slotIndex].outlineOnly) { continue; }
            if (visible != section.firstVertex)
            {
                const std::vector<SceneVertex>::iterator first = result.vertices.begin() + section.firstVertex;
                std::move(first, first + section.vertexCount, result.vertices.begin() + visible);
            }
            visible += section.vertexCount;
        }
        result.vertices.resize(visible);
        if (result.vertices.empty())
        {
            Log::Error("Mesh preview contains no surface triangles: " + file.u8string(), error);
            return std::nullopt;
        }
        result.boundsMin = result.boundsMax = result.vertices.front().position;
        for (const SceneVertex& vertex : result.vertices)
        {
            result.boundsMin = glm::min(result.boundsMin, vertex.position);
            result.boundsMax = glm::max(result.boundsMax, vertex.position);
        }
        return result;
    }
}
