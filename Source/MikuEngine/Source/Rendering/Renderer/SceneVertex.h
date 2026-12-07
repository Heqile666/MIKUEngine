#pragma once
#include <glm/glm.hpp>

namespace MIKU
{
    struct SceneVertex
    {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec2 uv;
    };
    static_assert(sizeof(SceneVertex) == 32, "Must match the HLSL vertex layout");
}
