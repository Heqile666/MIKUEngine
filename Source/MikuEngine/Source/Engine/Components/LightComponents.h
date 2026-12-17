#pragma once
#include "Rendering/Shader/ShaderLayout.h"
#include <glm/glm.hpp>
#include <optional>
#include <cmath>
#include "Rendering/Renderer/Shadows/LightShadowSettings.h"
namespace MIKU
{
    inline bool ValidateLightParameters(const ShaderParameterLayout* layout, const ShaderParameterValues& values)
    {
        for (const auto& item : values)
        {
            const auto* field = layout ? layout->Find(item.first) : nullptr;
            const float value = item.second.numbers.front();
            if (item.second.type != ShaderParameterType::Float || !std::isfinite(value)) { return false; }
            // Keep inactive overrides when a lighting program is detached or changed.
            if (!field) { continue; }
            if ((field->unsignedInteger && (value < 0.f || value > 16777216.f || std::trunc(value) != value)) ||
                (field->range && (value < (*field->range)[0] || value > (*field->range)[1]))) { return false; }
        }
        return true;
    }

    struct DirectionalLightComponent
    {
        glm::vec3 direction{-0.4f, 0.8f, 0.6f};
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        float diffuseScale = 1.0f, specularScale = 1.0f;
        ShaderParameterValues parameters;
        bool castsShadow = true;
        LightShadowSettings shadow;
        std::optional<LightShadowBias> shadowBias;
        // Shading stores the direction toward the sun. Its rays travel the other way.
        glm::vec3 LocalRay() const { return -direction; }
        bool operator==(const DirectionalLightComponent& other) const
        {
            return direction == other.direction && shadowBias == other.shadowBias && color == other.color &&
                   intensity == other.intensity && diffuseScale == other.diffuseScale && specularScale == other.specularScale &&
                   parameters == other.parameters && castsShadow == other.castsShadow && shadow == other.shadow;
        }
    };

    struct PointLightComponent
    {
        glm::vec3 color{1.0f};
        float intensity = 1.0f;
        float range = 5.0f;
        float sourceRadius = 0.0f;
        float sourceLength = 0.0f;
        float softSourceRadius = 0.0f;
        glm::vec3 sourceTangent{0.f}; // Emitter axis in component space. Zero selects the default orientation.
        float falloffExponent = 2.0f;
        bool inverseSquaredFalloff = false;
        bool castsShadow = false;
        LightShadowSettings shadow{512};
        float diffuseScale = 1.0f, specularScale = 1.0f;
        ShaderParameterValues parameters;
        bool operator==(const PointLightComponent& other) const
        {
            return range == other.range && sourceRadius == other.sourceRadius && sourceLength == other.sourceLength &&
                   softSourceRadius == other.softSourceRadius && sourceTangent == other.sourceTangent &&
                   falloffExponent == other.falloffExponent && inverseSquaredFalloff == other.inverseSquaredFalloff && color == other.color &&
                   intensity == other.intensity && diffuseScale == other.diffuseScale && specularScale == other.specularScale &&
                   parameters == other.parameters && castsShadow == other.castsShadow && shadow == other.shadow;
        }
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
        float softSourceRadius = 0.0f;
        glm::vec3 sourceTangent{0.f}; // Emitter axis in component space. Zero selects the default orientation.
        float falloffExponent = 2.0f;
        bool inverseSquaredFalloff = false;
        bool castsShadow = false;
        LightShadowSettings shadow{512};
        float diffuseScale = 1.0f, specularScale = 1.0f;
        ShaderParameterValues parameters;
        glm::vec3 LocalRay() const { return direction; }
        bool operator==(const SpotLightComponent& other) const
        {
            return direction == other.direction && range == other.range && angleDegrees == other.angleDegrees &&
                   innerAngleDegrees == other.innerAngleDegrees && sourceRadius == other.sourceRadius && sourceLength == other.sourceLength &&
                   softSourceRadius == other.softSourceRadius && sourceTangent == other.sourceTangent &&
                   falloffExponent == other.falloffExponent && inverseSquaredFalloff == other.inverseSquaredFalloff && color == other.color &&
                   intensity == other.intensity && diffuseScale == other.diffuseScale && specularScale == other.specularScale &&
                   parameters == other.parameters && castsShadow == other.castsShadow && shadow == other.shadow;
        }
    };
}
