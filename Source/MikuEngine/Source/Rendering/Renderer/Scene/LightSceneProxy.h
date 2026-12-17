#pragma once
#include "Rendering/Renderer/Shadows/LightShadowSettings.h"
#include "Rendering/Shader/ShaderLayout.h"
#include <vector>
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

        void SetParameters(const ShaderParameterLayout& layout, const ShaderParameterValues& values);
        bool operator==(const LightSceneProxy& other) const
        {
            return type == other.type && position == other.position && direction == other.direction && color == other.color &&
                   intensity == other.intensity && range == other.range && coneCosine == other.coneCosine &&
                   innerConeCosine == other.innerConeCosine && sourceRadius == other.sourceRadius &&
                   sourceLength == other.sourceLength && falloffExponent == other.falloffExponent &&
                   inverseSquaredFalloff == other.inverseSquaredFalloff && castsShadow == other.castsShadow &&
                   diffuseScale == other.diffuseScale && specularScale == other.specularScale &&
                   parameters == other.parameters && shadowBias == other.shadowBias && shadow == other.shadow;
        }
    };
}
