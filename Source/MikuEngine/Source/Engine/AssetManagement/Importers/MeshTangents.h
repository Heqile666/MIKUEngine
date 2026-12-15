#pragma once

#include "Rendering/Renderer/Mesh/SceneVertex.h"
#include <cmath>

namespace MIKU
{
    // The importers emit independent triangle corners. Generate a frame only
    // where the source did not supply one, including triangles with no UVs.
    inline void BuildMissingTangents(SceneVertex* triangle)
    {
        const glm::vec3 e1 = triangle[1].position - triangle[0].position;
        const glm::vec3 e2 = triangle[2].position - triangle[0].position;
        const glm::vec2 d1 = triangle[1].uv - triangle[0].uv;
        const glm::vec2 d2 = triangle[2].uv - triangle[0].uv;
        const float det = d1.x * d2.y - d1.y * d2.x;
        const float inverse = std::abs(det) > 1e-12f ? 1.0f / det : 0.0f;
        const glm::vec3 tangent = (e1 * d2.y - e2 * d1.y) * inverse;
        const glm::vec3 bitangent = (e2 * d1.x - e1 * d2.x) * inverse;
        for (int i = 0; i < 3; ++i)
        {
            SceneVertex& vertex = triangle[i];
            if (vertex.tangent.w != 0.0f) { continue; }
            const glm::vec3 normal = vertex.normal;
            glm::vec3 axis = tangent - normal * glm::dot(normal, tangent);
            if (glm::dot(axis, axis) < 1e-16f)
            {
                axis = glm::cross(std::abs(normal.z) < 0.99f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0), normal);
            }
            const float sign = glm::dot(glm::cross(normal, axis), bitangent) < 0.0f ? -1.0f : 1.0f;
            vertex.tangent = glm::vec4(glm::normalize(axis), sign);
        }
    }
}
