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

static const uint ColorGradingLUTSide = 32;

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
    float3 shadowBias;
    float shadowStrength;
    float4x4 shadowMatrix;
    float4 shadowRect;
};

struct DrawData
{
    uint vertexBufferIndex;
    uint baseColorIndex;
    uint firstVertex;
    uint transformsBufferIndex;
    uint transformIndex;
    uint viewMode;
    float4 baseColorFactor;
    float alphaThreshold;
    uint blendAlpha;
    uint isSky;
    uint firstInstance;
    uint meshInputBufferIndex;
    uint meshInputOffset;
};

struct SceneOcclusionCapsule
{
    float3 start;
    float radius;
    float3 end;
    float range;
    float strength;
};

struct ScenePassData
{
    uint lightsBufferIndex;
    uint lightCount;
    uint shadowTextureIndex;
    uint sceneDepthTextureIndex;
    uint sceneNormalTextureIndex;
    uint sceneShadingMaskTextureIndex;
    uint sceneColorTextureIndex;
    uint sceneBloomTextureIndex;
    uint sceneLightingTextureIndex;
    uint colorGradingTextureIndex;
    uint lightParametersIndex;
    uint occlusionCapsulesIndex;
    uint occlusionCapsuleCount;
};

struct ViewUniforms
{
    float4x4 worldToShadow;
    float4 cameraPosition;
    float shadowReceiverBias;
    float shadowStrength;
    float shadowFilterRadius;
    float reserved;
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
    float bloomIntensity;
    float shadowFilterScaleX;
    float shadowFilterScaleY;
    uint shadowDepthPass;
    float4x4 worldToReference;
    float4x4 referenceToWorld;
};

#ifdef __cplusplus
    static_assert(sizeof(DrawTransform) == 256);
    static_assert(sizeof(SceneLight) == 176);
    static_assert(sizeof(DrawData) == 64);
    static_assert(sizeof(SceneOcclusionCapsule) == 36);
    static_assert(sizeof(ScenePassData) == 52);
    static_assert(sizeof(ViewUniforms) == 832);
}
#endif
