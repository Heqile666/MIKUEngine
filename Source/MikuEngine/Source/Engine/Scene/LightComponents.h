#pragma once
#include <glm/glm.hpp>
namespace MIKU
{
    struct PointLightComponent
    {
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        float range = 5.0f;
    };
    struct SpotLightComponent
    {
        glm::vec3 direction{0.0f, -1.0f, 0.0f};
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        float range = 5.0f;
        float angleDegrees = 30.0f;
        glm::vec3 LocalRay() const { return direction; }
    };
}
