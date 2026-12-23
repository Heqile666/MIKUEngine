#pragma once
#include <glm/glm.hpp>

namespace MIKU
{
    // Exact nearest point, including the edge and corner Voronoi regions.
    inline glm::vec3 ClosestTriangleWeights(glm::vec3 p, glm::vec3 a, glm::vec3 b, glm::vec3 c)
    {
        const glm::vec3 u = b - a, v = c - a;
        const float d1 = glm::dot(u, p - a), d2 = glm::dot(v, p - a);
        if (d1 <= 0.f && d2 <= 0.f)
        {
            return {1, 0, 0};
        }
        const float d3 = glm::dot(u, p - b), d4 = glm::dot(v, p - b);
        if (d3 >= 0.f && d4 <= d3)
        {
            return {0, 1, 0};
        }
        const float z = d1 * d4 - d3 * d2;
        if (z <= 0.f && d1 >= 0.f && d3 <= 0.f)
        {
            const float t = d1 / (d1 - d3);
            return {1 - t, t, 0};
        }
        const float d5 = glm::dot(u, p - c), d6 = glm::dot(v, p - c);
        if (d6 >= 0.f && d5 <= d6)
        {
            return {0, 0, 1};
        }
        const float y = d5 * d2 - d1 * d6;
        if (y <= 0.f && d2 >= 0.f && d6 <= 0.f)
        {
            const float t = d2 / (d2 - d6);
            return {1 - t, 0, t};
        }
        const float x = d3 * d6 - d5 * d4;
        if (x <= 0.f && d4 >= d3 && d5 >= d6)
        {
            const float t = (d4 - d3) / ((d4 - d3) + (d5 - d6));
            return {0, 1 - t, t};
        }
        return glm::vec3(x, y, z) / (x + y + z);
    }
} // namespace MIKU
