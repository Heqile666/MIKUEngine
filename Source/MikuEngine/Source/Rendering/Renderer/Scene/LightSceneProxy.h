#pragma once
#include "Rendering/Renderer/Shadows/LightShadowSettings.h"
#include "Rendering/Shader/ShaderLayout.h"
#include <vector>
#include <glm/geometric.hpp>
#include "Foundation/FundamentalTypes.h"

namespace MIKU
{
    enum class RenderLightType { Directional, Point, Spot };
    struct LightSceneProxy
    {
        RenderLightType type;
        glm::vec3 position, direction, color;
        float intensity, range, coneCosine;
        float innerConeCosine = 1.0f;
        float sourceRadius = 0.0f, sourceLength = 0.0f, falloffExponent = 2.0f;
        bool inverseSquaredFalloff = false, castsShadow = false;
        LightShadowSettings shadow;
        float diffuseScale = 1.0f, specularScale = 1.0f;
        std::vector<uint32> parameters;
        std::optional<LightShadowBias> shadowBias;
        float softSourceRadius = 0.f;
        glm::vec3 sourceTangent{0.f};

        glm::vec3 GetSourceTangent() const
        {
            if (type == RenderLightType::Directional) { return glm::vec3(0.f); }
            glm::vec3 axis = sourceTangent;
            if (type == RenderLightType::Spot)
            {
                axis -= direction * glm::dot(direction, axis);
                if (glm::dot(axis, axis) < 1e-8f)
                {
                    const glm::vec3 up = std::abs(direction.y) < .95f ? glm::vec3(0, 1, 0) : glm::vec3(0, 0, 1);
                    axis = glm::cross(up, direction);
                }
            }
            return glm::dot(axis, axis) > 1e-12f ? glm::normalize(axis) : glm::vec3(1, 0, 0);
        }

        void SetParameters(const ShaderParameterLayout& layout, const ShaderParameterValues& values);
        bool operator==(const LightSceneProxy& other) const
        {
            return type == other.type && position == other.position && direction == other.direction && color == other.color &&
                   intensity == other.intensity && range == other.range && coneCosine == other.coneCosine &&
                   innerConeCosine == other.innerConeCosine && sourceRadius == other.sourceRadius &&
                   softSourceRadius == other.softSourceRadius && sourceTangent == other.sourceTangent &&
                   sourceLength == other.sourceLength && falloffExponent == other.falloffExponent &&
                   inverseSquaredFalloff == other.inverseSquaredFalloff && castsShadow == other.castsShadow &&
                   diffuseScale == other.diffuseScale && specularScale == other.specularScale &&
                   parameters == other.parameters && shadowBias == other.shadowBias && shadow == other.shadow;
        }
    };
}
