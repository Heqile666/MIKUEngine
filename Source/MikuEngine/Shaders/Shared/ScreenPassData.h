#pragma once
#ifdef __cplusplus
#include <cstdint>
#include <glm/glm.hpp>
namespace MIKU::SceneShader
{
    using uint = std::uint32_t;
    using float2 = glm::vec2;
    using float4 = glm::vec4;
#endif

struct ScreenPassConstants
{
    uint colorIndex;
    uint depthIndex;
    uint normalIndex;
    uint bloomIndex;
    uint cocIndex;
    uint historyColorIndex;
    uint historyCocIndex;
    uint realIndex;
    uint imaginaryIndex;
    uint blurredIndex;
    float2 inverseSize;
    float2 direction;
    float4 parameters;
    float4 tint;
    uint outputIndex;
    uint historyConfidenceIndex;
    uint quarterDepthIndex;
    uint eighthDepthIndex;
    uint rejectionIndex;
    uint spatialOffsetIndex;
    uint guideIndex;
    uint lumaIndex;
    uint velocityIndex;
    uint dilatedVelocityIndex;
    uint dilatedDepthIndex;
    uint motionVotesIndex;
    uint motionDepthIndex;
    uint motionIndex;
    float4 motionSize;
    float4 motionProjection;
};

#ifdef __cplusplus
    static_assert(sizeof(ScreenPassConstants) == 176);
}
#endif
