#ifndef STUDIO_LIGHTS_INCLUDED
#define STUDIO_LIGHTS_INCLUDED
#include "LightParameters.hlsli"

LightParameters GetLightStyle(uint LightIndex)
{
    if (scenePass.lightParametersIndex == 0xffffffffu) { return (LightParameters)0; }
    StructuredBuffer<LightParameters> Styles = ResourceDescriptorHeap[scenePass.lightParametersIndex];
    return Styles[LightIndex];
}

static const uint CharacterKeyRole = 1u;
static const uint EnvironmentRole = 2u;

SceneLight GetStudioDirectionalLight(uint Role)
{
    uint Count = GetViewUniforms().directionalLightCount;
    if (Count == 0) { return (SceneLight)0; }
    if (Count > 1 && scenePass.lightParametersIndex != 0xffffffffu)
    {
        [loop] for (uint Index = 0; Index < Count; ++Index)
        {
            if (GetLightStyle(Index).directionalRole == Role) { return GetSceneLight(Index); }
        }
    }
    // A conventional scene with a single sun supplies both roles.
    return GetSceneLight(0);
}

float3 GetKeyLightDirection()
{
    return -mul((float3x3)GetWorldToStudioMatrix(), GetStudioDirectionalLight(CharacterKeyRole).direction);
}

float3 GetKeyLightColor()
{
    SceneLight Light = GetStudioDirectionalLight(CharacterKeyRole);
    return Light.color * Light.intensity;
}

float GetDiffuseIntensity()
{
    SceneLight Light = GetStudioDirectionalLight(EnvironmentRole);
    return Light.intensity * Light.diffuseScale;
}
#endif
