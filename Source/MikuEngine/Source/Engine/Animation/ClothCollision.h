#pragma once
#include <glm/vec3.hpp>
#include <cstdint>

namespace MIKU
{
    // The geometry is selected on the owner's skeletal mesh. The collision
    // thickness and friction stay in the panel's existing fabric overrides.
    struct ClothCollisionSettings
    {
        std::uint32_t target = UINT32_MAX; // use the preset collider
        bool continuous = true, selfCollision = true;
        std::uint32_t iterations = 8;
        float recovery = 1.f;
        float distance = -1.f; // -1 derives the extra render margin from the bind patch, otherwise metres

        bool Valid() const
        {
            return iterations >= 1 && iterations <= 32 && recovery >= 0.f && recovery <= 1.f &&
                   (distance == -1.f || (distance >= 0.f && distance <= .48f));
        }
        bool operator==(const ClothCollisionSettings& b) const
        {
            return target == b.target && continuous == b.continuous && selfCollision == b.selfCollision &&
                   iterations == b.iterations && recovery == b.recovery && distance == b.distance;
        }
    };

    struct ClothContactPoint
    {
        glm::vec3 position; // mesh space, after final section blending
        float depth;        // positive inside the collider, metres
        bool limited;       // pinned, masked or at the travel limit
        std::uint32_t section;
    };
}
