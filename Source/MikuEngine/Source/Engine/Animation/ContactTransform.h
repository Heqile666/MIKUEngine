#pragma once
#include "SecondaryMotion.h"
#include <algorithm>
#include <cmath>

namespace MIKU
{
    // Colliders are authored in bone space. A capsule has a single radius,
    // so use the larger axis scale of either endpoint, including reflections.
    inline float ContactScale(const glm::mat4& a, const glm::mat4& b)
    {
        float squared=0.f;
        for (int k=0; k<3; ++k)
        {
            const glm::vec3 u(a[k]), v(b[k]);
            squared=(std::max)({squared,glm::dot(u,u),glm::dot(v,v)});
        }
        return std::sqrt(squared);
    }

    // Followers are skinned first and then transformed relative to their
    // owner. Express that final placement in the two animated bone frames
    // used by the live solvers. Always start from the authored offsets.
    inline MotionCollider PlaceContact(const MotionCollider& shape, const glm::mat4& relative,
                                       const std::vector<glm::mat4>& globals)
    {
        if (relative==glm::mat4(1.f)) { return shape; }
        const auto& a=globals[shape.a];
        const auto& b=globals[shape.b];
        if (std::abs(glm::determinant(glm::mat3(a)))<1.e-12f ||
            std::abs(glm::determinant(glm::mat3(b)))<1.e-12f) { return shape; }
        const auto u=relative*a, v=relative*b;
        auto posed=shape;
        posed.offsetA=glm::vec3(glm::inverse(a)*(u*glm::vec4(shape.offsetA,1.f)));
        posed.offsetB=glm::vec3(glm::inverse(b)*(v*glm::vec4(shape.offsetB,1.f)));
        posed.radius*=ContactScale(u,v)/ContactScale(a,b);
        return posed;
    }
}
