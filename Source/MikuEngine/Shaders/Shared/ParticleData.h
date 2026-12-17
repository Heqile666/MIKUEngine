#pragma once
#include "SceneDrawData.h"
#ifdef __cplusplus
namespace MIKU::SceneShader
{
#endif

static const uint ParticleTileSize = 128;
static const uint ParticleFaceCamera = 1;
static const uint ParticleSky = 2;

// A range contains consecutive source instances with the same winding.
struct ParticleRange
{
    float4x4 parent;
    float3 spawnExtent;
    float lifetime;
    float3 velocity;
    float spin;
    float3 velocitySpread;
    float startScale;
    float3 acceleration;
    float endScale;
    float3 bounds;
    float phase;
    float fadeIn;
    float fadeOut;
    uint generation;
    uint seed;
    uint copies;
    uint flags;
    uint sourceBase;
    uint firstSource;
    uint particleBase;
    uint particleCount;
    uint tileBase;
    uint tileCount;
    uint drawBase;
    uint drawCount;
};

struct ParticleDraw
{
    uint argumentIndex;
    uint vertexCount;
    uint sourceOffset;
    uint outputOffset;
    uint headerBytes;
    uint stride;
    uint stateOffset;
};

struct ParticleResult
{
    float4x4 world;
    float4 state;
};

struct ParticlePassData
{
    uint sources;
    uint particles;
    uint masks;
    uint draws;
    uint sourceInputs;
    uint transforms;
    uint outputInputs;
    uint arguments;
};

#ifdef __cplusplus
    static_assert(sizeof(ParticleRange) == 200);
    static_assert(sizeof(ParticleDraw) == 28);
    static_assert(sizeof(ParticleResult) == 80);
    static_assert(sizeof(ParticlePassData) == 32);
}
#endif
