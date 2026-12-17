#ifndef MIKU_CAPTURE_SCENE_LIGHTS
#define MIKU_CAPTURE_SCENE_LIGHTS

// The import basis converts project coordinates to the source shader's coordinate convention.
// Light values themselves always come from the current frame's component data.
#ifndef SOURCE_LIGHT_FROM_WORLD
#define SOURCE_LIGHT_FROM_WORLD float4x4(1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1)
#endif

#ifndef SOURCE_CHARACTER_LIGHT_SLOT
#define SOURCE_CHARACTER_LIGHT_SLOT 0u
#endif
#ifndef SOURCE_PHYSICAL_LIGHT_SLOT
#define SOURCE_PHYSICAL_LIGHT_SLOT 1u
#endif

SceneLight SourceDirectionalLight(uint slot)
{
    uint count = GetViewUniforms().directionalLightCount;
    if (count) { return GetSceneLight(slot < count ? slot : 0u); }
    return (SceneLight)0;
}

SceneLight SourceMainLight() { return SourceDirectionalLight(SOURCE_CHARACTER_LIGHT_SLOT); }
SceneLight SourcePhysicalMainLight() { return SourceDirectionalLight(SOURCE_PHYSICAL_LIGHT_SLOT); }

float4 SourceMainLightDirection()
{
    SceneLight light = SourceMainLight();
    return float4(-mul((float3x3)SOURCE_LIGHT_FROM_WORLD, light.direction), 0);
}

float4 SourceMainLightRadiance()
{
    SceneLight light = SourceMainLight();
    return float4(light.color, light.intensity * light.diffuseScale);
}

float4 SourcePhysicalMainLightDirection()
{
    return float4(-mul((float3x3)SOURCE_LIGHT_FROM_WORLD, SourcePhysicalMainLight().direction), 0);
}

float4 SourcePhysicalMainLightColor()
{
    SceneLight light = SourcePhysicalMainLight();
    return float4(light.color * light.intensity, light.intensity);
}

float4 SourcePhysicalMainLightRadiance()
{
    SceneLight light = SourcePhysicalMainLight();
    return float4(light.color, light.intensity);
}

float4 SourcePhysicalMainLightDiffuseRadiance()
{
    SceneLight light = SourcePhysicalMainLight();
    return float4(light.color, light.intensity * light.diffuseScale);
}

uint SourceLocalLightCount()
{
    return scenePass.lightCount - GetViewUniforms().directionalLightCount;
}

uint SourceLightWordCount() { return (SourceLocalLightCount() + 31u) / 32u; }

uint SourceLightMask(uint word)
{
    uint first = word * 32u;
    uint count = SourceLocalLightCount();
    if (first >= count) { return 0u; }
    uint remaining = min(count - first, 32u);
    return remaining == 32u ? 0xffffffffu : ((1u << remaining) - 1u);
}

float2 SourcePackedDirection(float3 direction)
{
    float3 unit = direction / max(dot(abs(direction), 1.0), 0.0001);
    return float2((direction.z >= 0 ? 1.0 : -1.0) * (0.5 - 0.5 * unit.x + 0.5 * unit.y), unit.x + unit.y);
}

#include "LightParameters.hlsli"

LightParameters SourceLightStyle(uint index)
{
    if (scenePass.lightParametersIndex == 0xffffffffu) { return (LightParameters)0; }
    StructuredBuffer<LightParameters> styles = ResourceDescriptorHeap[scenePass.lightParametersIndex];
    return styles[index];
}

float4 SourceLightRecord(uint address)
{
    uint index = address / 8u;
    if (index >= SourceLocalLightCount()) { return 0.0; }
    uint lightIndex = GetViewUniforms().directionalLightCount + index;
    SceneLight light = GetSceneLight(lightIndex);
    uint field = address & 7u;
    bool spot = light.type == 2u;
    if (field == 0u) { return float4(light.color * light.intensity, spot ? 0.0 : 1.0); }
    if (field == 1u) { return float4(mul(SOURCE_LIGHT_FROM_WORLD, float4(light.position, 1)).xyz, 1.0 / max(light.range, 0.0001)); }
    if (field == 2u)
    {
        float2 direction = SourcePackedDirection(mul((float3x3)SOURCE_LIGHT_FROM_WORLD, light.direction));
        // Packed 1023 indices mean that a local light has no cube shadow map.
        float cone = spot ? light.coneCosine : (light.sourceLength > 0 ? light.sourceLength : -1.0);
        float scale = spot ? 1.0 / max(light.innerConeCosine - light.coneCosine, 0.0001) : asfloat(0x3fffffffu);
        return float4(direction, cone, scale);
    }
    if (field == 3u) { return float4(spot ? -1.0 : asfloat(0x3fffffffu), light.specularScale, light.diffuseScale, asfloat(SourceLightStyle(lightIndex).model)); }
    if (field == 4u)
    {
        LightParameters style = SourceLightStyle(lightIndex);
        return float4(style.threshold, style.albedoBlend, float(style.materialMask), style.normalInfluence);
    }
    if (field == 6u) { return float4(0, 0, 0, light.inverseSquaredFalloff ? -1.0 : light.falloffExponent); }
    if (field == 7u) { return float4(light.sourceRadius, 0, 1, -1); }
    return 0.0;
}
#endif
