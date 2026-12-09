#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include <optional>
#include "Rendering/Material/ShaderParameters.h"

namespace MIKU
{
    // Optional authored light projection. Empty means fit the directional light to scene bounds.
    struct SceneShadowProjection
    {
        glm::mat4 worldToClip{1.0f};
        glm::uvec2 atlasExtent{2048, 2048};
        glm::uvec4 viewport{0, 0, 2048, 2048};
        bool highPrecisionDepth = true;
        std::optional<glm::vec3> referenceDirection;
    };

    struct FarDepthOfFieldSettings
    {
        float startDistance = 9.0f;
        float endDistance = 20.0f;
        float maxBlurRadius = 1.8f; // Half-resolution pixels.
        float temporalWeight = 0.95f;
    };

    struct TemporalAASettings
    {
        float historyWeight = 0.95f;
        float varianceGamma = 1.25f;
        float depthThreshold = 0.01f;
        std::uint32_t sampleCount = 8;
    };

    // Scene-owned values. Neither editor state nor native graphics objects belong here.
    struct SceneRenderSettings
    {
        bool hdr = false;
        bool highPrecisionColor = true;
        bool toneMapping = false;
        bool antiAliasing = false;
        std::optional<TemporalAASettings> temporalAA;
        glm::vec3 backgroundTop{0.08f, 0.10f, 0.13f};
        glm::vec3 backgroundBottom{0.08f, 0.10f, 0.13f};
        float exposure = 1.0f;
        float bloomIntensity = 0.0f;
        float bloomThreshold = 1.0f;
        float bloomKnee = 0.5f;
        float bloomScatter = 0.7f;
        std::uint32_t bloomMipCount = 1;
        std::optional<FarDepthOfFieldSettings> farDepthOfField;
        float outlineWidth = 0.0f;
        glm::vec3 outlineColor{0.025f, 0.018f, 0.035f};
        float outlineNormalThreshold = 0.35f;
        float outlineDepthThreshold = 0.008f;
        bool shadows = false;
        std::uint32_t shadowResolution = 2048;
        float shadowBias = 0.001f;
        float shadowStrength = 0.75f;
        std::optional<SceneShadowProjection> shadowProjection;
        std::string shadingMaskShader;
        ShaderParameterValues shadingMaskParameters;
        std::string lightingShader;
        ShaderParameterValues lightingParameters;
        std::uint32_t lightingDownsample = 2;
        std::string postProcessShader;
        ShaderParameterValues postProcessParameters;

        bool UsesHdr() const { return hdr || toneMapping || antiAliasing || bloomIntensity > 0.0f || outlineWidth > 0.0f ||
            (farDepthOfField && farDepthOfField->maxBlurRadius > 0.0f) || !postProcessShader.empty() || !shadingMaskShader.empty() || !lightingShader.empty(); }
    };
}
