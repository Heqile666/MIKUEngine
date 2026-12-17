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
        std::optional<SurfaceDepthStencil> prepassDepthStencil;
        std::optional<SurfaceDepthStencil> depthStencil;
        std::optional<SurfaceBlend> colorBlend;
        uint8 stencilReference = 0;
        std::optional<uint8> prepassStencilReference;
        int32 translucencySortPriority = 0;
    };
}
