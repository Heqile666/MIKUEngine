#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include <optional>

namespace MIKU
{
    enum class PostProcessStage { BeforeBloom, BeforeTonemapping, ReplacingTonemapper, AfterTonemapping };

    struct FarDepthOfFieldSettings
    {
        float startDistance = 9.0f;
        float endDistance = 20.0f;
        float maxBlurRadius = 1.8f; // Half-resolution pixels.
        float temporalWeight = 0.95f;
        bool stabilizePackedHistory = false;

        bool operator==(const FarDepthOfFieldSettings& other) const
        {
            return startDistance == other.startDistance && endDistance == other.endDistance &&
                   maxBlurRadius == other.maxBlurRadius && temporalWeight == other.temporalWeight &&
                   stabilizePackedHistory == other.stabilizePackedHistory;
        }
    };

    struct TemporalAASettings
    {
        float historyWeight = 0.95f;
        float varianceGamma = 1.25f;
        float depthThreshold = 0.01f;
        std::uint32_t sampleCount = 8;
        float renderScale = 1.0f;

        bool operator==(const TemporalAASettings& other) const
        {
            return historyWeight == other.historyWeight && varianceGamma == other.varianceGamma &&
                   depthThreshold == other.depthThreshold && sampleCount == other.sampleCount && renderScale == other.renderScale;
        }
    };

    // Per-view effect values. No volume state, entity references, property masks or project asset keys.
    struct PostProcessValues
    {
        bool toneMapping = false;
        bool antiAliasing = false;
        std::optional<TemporalAASettings> temporalAA;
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

        bool UsesHdr() const
        {
            return toneMapping || exposure != 1.f || antiAliasing || bloomIntensity > 0.f || outlineWidth > 0.f ||
                   (farDepthOfField && farDepthOfField->maxBlurRadius > 0.f);
        }
    };
}
