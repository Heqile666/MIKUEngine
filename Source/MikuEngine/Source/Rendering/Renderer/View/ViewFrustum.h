#pragma once
#include <glm/glm.hpp>

namespace MIKU
{
    class ViewFrustum
    {
    public:
        explicit ViewFrustum(const glm::mat4& worldToClip);
        bool Intersects(const glm::vec3& center, const glm::vec3& extent) const;
    private:
        glm::vec4 planes[6];
    };
}
