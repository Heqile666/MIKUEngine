#pragma once
#include "Engine/AssetManagement/SceneAsset.h"

namespace MIKU
{
    // Base-pass triangles in the imported asset's reference pose, ready for the preview shader.
    struct MeshThumbnailGeometry
    {
        std::vector<SceneVertex> vertices;
        glm::vec3 boundsMin{}, boundsMax{};

        static std::optional<MeshThumbnailGeometry> Load(const std::filesystem::path& file, std::string* error = nullptr);
    };
}
