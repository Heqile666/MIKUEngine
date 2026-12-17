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
    uint shadowRegionStart;
    uint shadowRegionCount;
    uint defaultShadowMask;
    float3 sourceTangent;
    float softSourceRadius;
};

struct SceneShadowRegion
{
    float4x4 projection;
    float4 rect;
    uint mask;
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
    uint directionalShadowMask;
};

struct SceneOcclusionCapsule
{
    float3 start;
    float radius;
    float3 end;
    float range;
    float strength;
};

static const uint SurfaceLayerBase = 1u;
static const uint SurfaceLayerColor = 2u;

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
    uint sceneReflectionTextureIndex;
    uint surfaceContactTextureIndex;
    uint localExposureGridTextureIndex;
    uint logLuminanceTextureIndex;
    uint shadowRegionsIndex;
    uint customDepthTextureIndex;
    uint customStencilTextureIndex;
    uint surfaceLayerPass;
    uint surfaceMaskTextureIndex;
    uint layerDepthTextureIndex;
    uint lightWrapTextureIndex;
    uint velocityDrawsIndex;
    uint previousTransformsIndex;
    uint previousPositionsIndex;
};

struct ViewUniforms
{
    float4x4 worldToShadow;
    float4 cameraPosition;
    float shadowReceiverBias;
    float shadowStrength;
    float shadowFilterRadius;
    float worldTimeSeconds;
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
    float4 displaySize;
    uint additiveDistortion;
    uint customDepthPass;
    uint sampleIndex;
    uint hasScreenFog;
    float4 rasterViewport; // Pixel origin and extent of this draw, including shadow atlas subviews.
};

#ifdef __cplusplus
    static_assert(sizeof(DrawTransform) == 256);
    static_assert(sizeof(SceneLight) == 204);
    static_assert(sizeof(SceneShadowRegion) == 84);
    static_assert(sizeof(DrawData) == 68);
    static_assert(sizeof(SceneOcclusionCapsule) == 36);
    static_assert(sizeof(ScenePassData) == 108);
    static_assert(sizeof(ViewUniforms) == 880);
}
#endif
