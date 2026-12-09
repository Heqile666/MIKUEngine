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
    float sourceRadius;
    float sourceLength;
    float falloffExponent;
    float innerConeCosine;
    uint inverseSquaredFalloff;
    float diffuseScale;
    float specularScale;
    uint shadingModel;
    float toonThreshold;
    float albedoBlend;
    uint materialMask;
    float normalInfluence;
    float3 padding;
    float3 shadowBias;
    uint shadowPadding;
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
    uint viewBufferIndex;
    uint shadowTextureIndex;
    uint isSky;
    uint customVertexBufferIndex;
    uint customVertexStride;
    uint sceneDepthTextureIndex;
    uint sceneNormalTextureIndex;
    uint sceneShadingMaskTextureIndex;
    uint sceneColorTextureIndex;
    uint sceneBloomTextureIndex;
    uint sceneLightingTextureIndex;
};

struct ViewUniforms
{
    float4x4 worldToShadow;
    float4 cameraPosition;
    float4 shadowParameters;
    float4 viewportSize;
    uint hasShadows;
    uint linearOutput;
    uint shadowLightIndex;
    uint directionalLightCount;
    float4x4 worldToView;
    float4x4 viewToWorld;
    float4x4 viewToClip;
    float4x4 clipToView;
    float4x4 worldToClip;
    float4x4 clipToWorld;
    float4x4 unjitteredWorldToClip;
    float4x4 unjitteredClipToWorld;
    float4 depthReconstruction;
    float4 temporalJitter;
    float4 shadowAtlasTransform;
};

#ifdef __cplusplus
    static_assert(sizeof(DrawTransform) == 256);
    static_assert(sizeof(SceneLight) == 128);
    static_assert(sizeof(DrawConstants) == 124);
    static_assert(sizeof(ViewUniforms) == 688);
}
#endif
