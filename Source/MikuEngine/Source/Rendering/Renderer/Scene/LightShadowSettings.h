#pragma once
#include <glm/glm.hpp>
#include <cstdint>
#include <optional>
#include <vector>

namespace MIKU
{
    // A named subset of a directional shadow atlas. The center follows the
    // participating meshes in their local units. The basis follows the light.
    struct DirectionalShadowRegion
    {
        std::uint32_t layer = 1;
        glm::vec3 center{0.f};
        glm::vec3 size{1.f};
        float rollDegrees = 0.f;
        glm::uvec4 viewport{0};

        bool operator==(const DirectionalShadowRegion& other) const
        {
            return layer == other.layer && center == other.center && size == other.size &&
                   rollDegrees == other.rollDegrees && viewport == other.viewport;
        }
    };

    // Optional authored light projection. Empty means fit the directional light to scene bounds.
    struct SceneShadowProjection
    {
        // Local space on the component, world space after scene extraction.
        glm::mat4 matrix{1.0f};
        glm::uvec2 atlasExtent{2048, 2048};
        glm::uvec4 viewport{0, 0, 2048, 2048};
        bool highPrecisionDepth = true;
        std::optional<glm::vec3> referenceDirection;
        bool twoSidedCasters = false;
        glm::vec2 filterScale{1.f};
        std::int32_t casterDepthBias = 0; // Rasterizer depth units, independent of the receiver bias.

        std::vector<DirectionalShadowRegion> regions;

        bool operator==(const SceneShadowProjection& other) const
        {
            return regions == other.regions && filterScale == other.filterScale &&
                   matrix == other.matrix && atlasExtent == other.atlasExtent && viewport == other.viewport &&
                   highPrecisionDepth == other.highPrecisionDepth && referenceDirection == other.referenceDirection &&
                   twoSidedCasters == other.twoSidedCasters && casterDepthBias == other.casterDepthBias;
        }
    };

    struct LightShadowBias
    {
        float slope = 0.001f;
        float normal = 0.002f;
        float depth = 0.001f;
        bool operator==(const LightShadowBias& other) const
        { return slope == other.slope && normal == other.normal && depth == other.depth; }
        bool operator!=(const LightShadowBias& other) const { return !(*this == other); }
    };

    struct LightShadowSettings
    {
        std::uint32_t resolution = 2048;
        float receiverBias = 0.001f;
        float strength = 0.75f;
        float filterRadius = 4.f; // Primary directional shadow, in shadow-map texels.
        std::optional<SceneShadowProjection> projection;
        std::int32_t priority = 0; // Selects the primary directional shadow for single-shadow shaders.

        std::uint32_t borderTexels = 0; // Padding per edge around a spotlight's projected cone.

        bool operator==(const LightShadowSettings& other) const
        {
            return resolution == other.resolution && borderTexels == other.borderTexels && receiverBias == other.receiverBias &&
                   strength == other.strength && filterRadius == other.filterRadius && projection == other.projection && priority == other.priority;
        }
    };
}
