#pragma once
#ifdef __cplusplus
#include <cstdint>
#include <glm/glm.hpp>
namespace MIKU::SceneShader
{
    using uint = std::uint32_t;
    using float3 = glm::vec3;
    using float4 = glm::vec4;
    using float4x4 = glm::mat4;
#endif

struct DrawTransform
{
    float4x4 localToClip;
    float4x4 normalToWorld;
    float4x4 localToWorld;
    float4x4 normalToView;
};

struct SceneLight
{
    float3 position;
    uint type;
    float3 direction;
    float coneCosine;
    float3 color;
    float intensity;
    float range;
    float3 padding;
};

struct DrawConstants
{
    uint vertexBufferIndex;
    uint baseColorIndex;
    uint firstVertex;
    uint transformsBufferIndex;
    uint transformIndex;
    uint lightsBufferIndex;
    uint lightCount;
    uint viewMode;
    float4 baseColorFactor;
    float alphaThreshold;
    uint blendAlpha;
    uint rampTextureIndex;
    uint hasRampTexture;
    uint sphereTextureIndex;
    uint sphereMode;
    uint surfaceParametersIndex;
    uint surfaceParametersOffset;
};

#ifdef __cplusplus
    static_assert(sizeof(DrawTransform) == 256);
    static_assert(sizeof(DrawConstants) == 80);
}
#endif
