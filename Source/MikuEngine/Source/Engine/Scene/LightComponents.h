#pragma once
#include <glm/glm.hpp>
#include <optional>
#include "Rendering/Material/LightShading.h"
namespace MIKU
{
    struct DirectionalLightComponent
    {
        glm::vec3 direction{-0.4f, 0.8f, 0.6f};
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        LightShadingSettings shading;
        bool castsShadow = true;
        std::optional<LightShadowBias> shadowBias;
        // Shading stores the direction toward the sun. Its rays travel the other way.
        glm::vec3 LocalRay() const { return -direction; }
    };

    struct PointLightComponent
    {
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        float range = 5.0f;
        float sourceRadius = 0.0f;
        float sourceLength = 0.0f;
        float falloffExponent = 2.0f;
        bool inverseSquaredFalloff = false;
        LightShadingSettings shading;
    };
    struct SpotLightComponent
    {
        glm::vec3 direction{0.0f, -1.0f, 0.0f};
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        float range = 5.0f;
        float angleDegrees = 30.0f;
        float innerAngleDegrees = 24.0f;
        float sourceRadius = 0.0f;
        float sourceLength = 0.0f;
        float falloffExponent = 2.0f;
        bool inverseSquaredFalloff = false;
        LightShadingSettings shading;
        glm::vec3 LocalRay() const { return direction; }
    };
}
