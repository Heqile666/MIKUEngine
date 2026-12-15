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
};

#ifdef __cplusplus
    static_assert(sizeof(ScreenPassConstants) == 88);
}
#endif
