#pragma once
#include <glm/glm.hpp>
namespace MIKU
{
    struct DirectionalLightComponent
    {
        glm::vec3 direction{-0.4f, 0.8f, 0.6f};
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        // Shading stores the direction toward the sun. Its rays travel the other way.
        glm::vec3 LocalRay() const { return -direction; }
    };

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
