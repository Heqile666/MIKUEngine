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
        glm::vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f}; // xyz direction, w bitangent sign
        glm::vec4 color{1.0f};
    };
    static_assert(sizeof(SceneVertex) == 72, "Must match the HLSL vertex layout");
}
