#pragma once
#include "Rendering/Renderer/Mesh/SceneVertex.h"
#include <vector>

namespace MIKU
{
    // Triangle list and its mesh-space bounds for a single preview.
    struct MeshThumbnailGeometry
    {
        std::vector<SceneVertex> vertices;
        glm::vec3 boundsMin{}, boundsMax{};
    };
}
