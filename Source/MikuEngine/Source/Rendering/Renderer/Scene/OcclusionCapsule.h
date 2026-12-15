#pragma once
#include <glm/glm.hpp>
#include <cmath>

namespace MIKU
{
    // Local to the mesh. A primitive can cast indirect shadows from several shapes.
    struct OcclusionCapsule
    {
        glm::vec3 start{0.f, .25f, 0.f};
        glm::vec3 end{0.f, 1.25f, 0.f};
        float radius = .2f;
        float range = 2.5f; // Multiplier of the capsule's full length, including the caps.
        float strength = 1.f;

        bool IsValid() const
        {
            for (int axis = 0; axis < 3; ++axis)
            { if (!std::isfinite(start[axis]) || !std::isfinite(end[axis])) { return false; } }
            return radius > 0.f && std::isfinite(radius) && range > 0.f && std::isfinite(range) &&
                   strength >= 0.f && std::isfinite(strength);
        }
        bool operator==(const OcclusionCapsule& other) const
        {
            return start == other.start && end == other.end && radius == other.radius &&
                   range == other.range && strength == other.strength;
        }
    };
}
