#pragma once

namespace MIKU
{
    enum class LightShadingModel { Default, Fill, Toon, Rim, Flat };

    struct LightShadowBias
    {
        float slope = 0.001f;
        float normal = 0.002f;
        float depth = 0.001f;
        bool operator==(const LightShadowBias& other) const
        { return slope == other.slope && normal == other.normal && depth == other.depth; }
        bool operator!=(const LightShadowBias& other) const { return !(*this == other); }
    };

    // Artist controls for light response, independent of scene ownership and the graphics backend.
    struct LightShadingSettings
    {
        LightShadingModel model = LightShadingModel::Default;
        float diffuseScale = 1.0f;
        float specularScale = 1.0f;
        float threshold = 0.0f;
        float albedoBlend = 0.0f;
        bool materialMask = false;
        float normalInfluence = 0.0f;

        bool operator!=(const LightShadingSettings& other) const
        {
            return model != other.model || diffuseScale != other.diffuseScale || specularScale != other.specularScale ||
                threshold != other.threshold || albedoBlend != other.albedoBlend || materialMask != other.materialMask ||
                normalInfluence != other.normalInfluence;
        }
    };
}
