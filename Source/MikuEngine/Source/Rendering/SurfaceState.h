#pragma once
#include "Foundation/FundamentalTypes.h"
#include <cstdint>
#include <optional>

namespace MIKU
{
    enum class SurfaceBlendMode : std::uint32_t { Opaque, Mask, Blend };

    enum class SurfaceBlendFactor : uint8
    {
        Zero, One, SrcColor, OneMinusSrcColor, DstColor, OneMinusDstColor, SrcAlpha, OneMinusSrcAlpha, DstAlpha, OneMinusDstAlpha
    };
    enum class SurfaceBlendOp : uint8
    {
        Add, Subtract, ReverseSubtract, Min, Max
    };
    enum class SurfaceCompareOp : uint8
    {
        Never, Less, LessOrEqual, Equal, Greater, GreaterOrEqual, NotEqual, Always
    };
    enum class SurfaceStencilOp : uint8
    {
        Keep, Zero, Replace, IncreaseAndClamp, DecreaseAndClamp, IncreaseAndWrap, DecreaseAndWrap, Invert
    };

    struct SurfaceDepthStencil
    {
        bool depthWriteEnable = false;
        SurfaceCompareOp depthCompareFunction = SurfaceCompareOp::GreaterOrEqual;
        bool stencilTestEnable = false;
        uint8 stencilReadMask = 255, stencilWriteMask = 255;
        SurfaceCompareOp stencilCompare = SurfaceCompareOp::Always;
        SurfaceStencilOp stencilPass = SurfaceStencilOp::Keep;
        SurfaceStencilOp stencilFail = SurfaceStencilOp::Keep;
        SurfaceStencilOp stencilDepthFail = SurfaceStencilOp::Keep;
    };

    struct SurfaceCustomDepth
    {
        SurfaceDepthStencil depthStencil;
        uint8 stencilReference = 0;
        uint8 priority = 0;
        bool doubleSided = false;
    };

    struct SurfaceBlend
    {
        bool blendEnable = false;
        SurfaceBlendFactor srcColorBlendFactor = SurfaceBlendFactor::One, dstColorBlendFactor = SurfaceBlendFactor::Zero;
        SurfaceBlendFactor srcAlphaBlendFactor = SurfaceBlendFactor::One, dstAlphaBlendFactor = SurfaceBlendFactor::Zero;
        SurfaceBlendOp colorBlendOp = SurfaceBlendOp::Add, alphaBlendOp = SurfaceBlendOp::Add;
        uint8 writeMask = 15;
    };

    // Optional surface state. The ordinary opaque/translucent defaults need no override.
    struct SurfaceRenderState
    {
        SurfaceBlendMode alphaMode = SurfaceBlendMode::Opaque;
        float alphaCutoff = 0.5f;
        bool doubleSided = true;

        // Unspecified uses the opaque/masked default; translucent depth participation is explicit.
        std::optional<bool> depthPrepass;
        bool prepassNormalWrite = true;
        int32 prepassPriority = 0;
        // Render into a separate color/depth layer, then add at matching scene depth.
        // A nonzero mask also requires at least one of those scene stencil bits.
        bool isolatedLayer = false;
        bool layerBase = false;
        uint8 layerStencilMask = 0;
        int32 layerPriority = 0;
        std::optional<SurfaceCustomDepth> customDepth;
        // A section can opt out without disabling shadows on the entire mesh.
        bool castsDirectionalShadow = true;
        // Preserve the deformed mesh but skip material clipping in the directional atlas.
        bool opaqueDirectionalShadow = false;
        std::optional<bool> directionalShadowDoubleSided;
        bool castsLocalShadow = true;
        uint8 directionalShadowLayer = 0; // Zero selects the light's default frustum.
        uint32 directionalShadowMask = UINT32_MAX;
        std::optional<SurfaceDepthStencil> prepassDepthStencil;
        std::optional<SurfaceDepthStencil> depthStencil;
        std::optional<SurfaceBlend> colorBlend;
        uint8 stencilReference = 0;
        std::optional<uint8> prepassStencilReference;
        int32 translucencySortPriority = 0;
        // All readers at this priority sample the same completed lower layers.
        bool sampleSceneColor = false;
        bool screenSpaceReflections = false;
        bool hierarchicalReflections = false;
        // Request a shared current-frame reflection source with fog and independent transparent layers.
        bool reflectTranslucency = false;
        bool surfaceContact = false;
        bool distortion = false;
        // Refractive surfaces can sample the clear scene and contribute their own depth to fog.
        bool beforeFog = false;
        // Blend sharp foreground effects over the distorted, focused scene.
        bool afterDepthOfField = false;

        // Only draws in the same color pass and at the same priority can interleave.
        // Keep all priority bits, including the sign, separate from the pass.
        uint64 TranslucencySortGroup(bool sky) const
        {
            if (!sky && isolatedLayer)
            { return ((5ull + layerStencilMask) << 32) | static_cast<uint32>(layerPriority); }
            const uint64 pass = sky ? 3u : distortion ? 2u : afterDepthOfField ? 1u : beforeFog ? 4u : 0u;
            return (pass << 32) | static_cast<uint32>(translucencySortPriority);
        }

        bool IsOrderIndependentAdditive() const
        {
            const auto& blend = colorBlend;
            return alphaMode == SurfaceBlendMode::Blend && !depthPrepass.value_or(false) &&
                (!depthStencil || (!depthStencil->depthWriteEnable && !depthStencil->stencilTestEnable)) &&
                blend && blend->blendEnable && blend->colorBlendOp == SurfaceBlendOp::Add &&
                (blend->srcColorBlendFactor == SurfaceBlendFactor::One || blend->srcColorBlendFactor == SurfaceBlendFactor::SrcAlpha) &&
                blend->dstColorBlendFactor == SurfaceBlendFactor::One && blend->alphaBlendOp == SurfaceBlendOp::Add &&
                blend->srcAlphaBlendFactor == SurfaceBlendFactor::Zero && blend->dstAlphaBlendFactor == SurfaceBlendFactor::One;
        }
    };
}
