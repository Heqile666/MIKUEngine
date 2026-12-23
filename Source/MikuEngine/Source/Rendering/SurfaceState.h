#pragma once
#include "Foundation/FundamentalTypes.h"
#include <cstdint>
#include <optional>

namespace MIKU
{
    // The shader supplies a surface's purpose. Depth, blending and sort order
    // are still defined by the material, independently of the profiling label.
    enum class SurfacePass : uint8 { Default, CartoonOutline, SingleLayerWater };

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

        bool operator==(const SurfaceDepthStencil& other) const
        {
            return depthWriteEnable == other.depthWriteEnable && depthCompareFunction == other.depthCompareFunction &&
                stencilTestEnable == other.stencilTestEnable && stencilReadMask == other.stencilReadMask &&
                stencilWriteMask == other.stencilWriteMask && stencilCompare == other.stencilCompare &&
                stencilPass == other.stencilPass && stencilFail == other.stencilFail && stencilDepthFail == other.stencilDepthFail;
        }
    };

    struct SurfaceCustomDepth
    {
        SurfaceDepthStencil depthStencil;
        uint8 stencilReference = 0;
        uint8 priority = 0;
        bool doubleSided = false;

        bool operator==(const SurfaceCustomDepth& other) const
        {
            return depthStencil == other.depthStencil && stencilReference == other.stencilReference &&
                priority == other.priority && doubleSided == other.doubleSided;
        }
    };

    struct SurfaceBlend
    {
        bool blendEnable = false;
        SurfaceBlendFactor srcColorBlendFactor = SurfaceBlendFactor::One, dstColorBlendFactor = SurfaceBlendFactor::Zero;
        SurfaceBlendFactor srcAlphaBlendFactor = SurfaceBlendFactor::One, dstAlphaBlendFactor = SurfaceBlendFactor::Zero;
        SurfaceBlendOp colorBlendOp = SurfaceBlendOp::Add, alphaBlendOp = SurfaceBlendOp::Add;
        uint8 writeMask = 15;

        bool operator==(const SurfaceBlend& other) const
        {
            return blendEnable == other.blendEnable && srcColorBlendFactor == other.srcColorBlendFactor &&
                dstColorBlendFactor == other.dstColorBlendFactor && srcAlphaBlendFactor == other.srcAlphaBlendFactor &&
                dstAlphaBlendFactor == other.dstAlphaBlendFactor && colorBlendOp == other.colorBlendOp &&
                alphaBlendOp == other.alphaBlendOp && writeMask == other.writeMask;
        }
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
        uint8 layerStencilMask = 0;
        int32 layerPriority = 0;
        std::optional<SurfaceCustomDepth> customDepth;
        // A section can opt out without disabling shadows on the entire mesh.
        bool castsDirectionalShadow = true;
        // Preserve the deformed mesh but skip material clipping in the directional atlas.
        bool opaqueDirectionalShadow = false;
        std::optional<bool> directionalShadowDoubleSided;
        bool castsLocalShadow = true;
        // Disables projected shadows without changing casting, contact AO or custom depth.
        bool receivesShadowMaps = true;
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

        bool operator==(const SurfaceRenderState& other) const
        {
            return alphaMode == other.alphaMode && alphaCutoff == other.alphaCutoff && doubleSided == other.doubleSided &&
                depthPrepass == other.depthPrepass && prepassNormalWrite == other.prepassNormalWrite &&
                prepassPriority == other.prepassPriority && isolatedLayer == other.isolatedLayer &&
                layerStencilMask == other.layerStencilMask &&
                layerPriority == other.layerPriority && customDepth == other.customDepth &&
                castsDirectionalShadow == other.castsDirectionalShadow && opaqueDirectionalShadow == other.opaqueDirectionalShadow &&
                directionalShadowDoubleSided == other.directionalShadowDoubleSided && castsLocalShadow == other.castsLocalShadow &&
                receivesShadowMaps == other.receivesShadowMaps &&
                directionalShadowLayer == other.directionalShadowLayer && directionalShadowMask == other.directionalShadowMask &&
                prepassDepthStencil == other.prepassDepthStencil && depthStencil == other.depthStencil &&
                colorBlend == other.colorBlend && stencilReference == other.stencilReference &&
                prepassStencilReference == other.prepassStencilReference && translucencySortPriority == other.translucencySortPriority &&
                sampleSceneColor == other.sampleSceneColor && screenSpaceReflections == other.screenSpaceReflections &&
                hierarchicalReflections == other.hierarchicalReflections && reflectTranslucency == other.reflectTranslucency &&
                surfaceContact == other.surfaceContact && distortion == other.distortion &&
                beforeFog == other.beforeFog && afterDepthOfField == other.afterDepthOfField;
        }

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
