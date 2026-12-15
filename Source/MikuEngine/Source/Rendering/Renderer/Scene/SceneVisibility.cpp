#include "mikupch.h"
#include "SceneVisibility.h"
#include <cmath>

namespace MIKU
{
    // AABB support points against the D3D homogeneous clip planes, including reversed Z.
    ViewFrustum::ViewFrustum(const glm::mat4& worldToClip)
    {
        const auto rows = glm::transpose(worldToClip);
        planes[0] = rows[3] + rows[0];
        planes[1] = rows[3] - rows[0];
        planes[2] = rows[3] + rows[1];
        planes[3] = rows[3] - rows[1];
        planes[4] = rows[2];
        planes[5] = rows[3] - rows[2];
    }

    bool ViewFrustum::Intersects(const glm::vec3& center, const glm::vec3& extent) const
    {
        for (const auto& plane : planes)
        {
            const float distance = glm::dot(plane, glm::vec4(center, 1.f));
            const float radius = glm::dot(glm::abs(glm::vec3(plane)), extent);
            if (distance + radius < -1e-5f * (1.f + std::abs(plane.w) + radius)) { return false; }
        }
        return true;
    }
}
