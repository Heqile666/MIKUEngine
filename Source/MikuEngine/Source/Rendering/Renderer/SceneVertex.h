#pragma once
#include <glm/glm.hpp>

namespace MIKU
{
    struct SceneVertex
    {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
        glm::vec2 uv1{0.0f};
    };
    static_assert(sizeof(SceneVertex) == 40, "Must match the HLSL vertex layout");
}
