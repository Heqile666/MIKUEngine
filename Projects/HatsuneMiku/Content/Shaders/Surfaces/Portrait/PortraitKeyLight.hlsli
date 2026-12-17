#ifndef PORTRAIT_KEY_LIGHT
#define PORTRAIT_KEY_LIGHT
#include "../../Common/Surface/SurfaceView.hlsli"
#include "../../Common/Surface/MaterialSampling.hlsli"

// RG feeds the background-light filter. BA carries the material's
// directional receiver bits to screen-space shadows (16 portrait layers).
float4 PortraitSurfaceMask(float Suppression)
{
    uint Mask = draw.directionalShadowMask;
    return float4(1, Suppression, float2(Mask & 255u, (Mask >> 8u) & 255u) / 255.0);
}

// Respect the renderer's primary shadow caster. With shadows disabled,
// select the strongest directional source independently of submission order.
SceneLight GetPortraitKeyLight()
{
    ViewUniforms View = GetViewUniforms();
    if (View.hasShadows && View.shadowLightIndex < View.directionalLightCount)
    {
        return GetSceneLight(View.shadowLightIndex);
    }
    SceneLight Key = (SceneLight)0;
    float Maximum = 0;
    [loop] for (uint Index = 0; Index < View.directionalLightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        float Power = Light.intensity * Light.diffuseScale * dot(Light.color, float3(0.2126, 0.7152, 0.0722));
        if (Power > Maximum)
        {
            Key = Light;
            Maximum = Power;
        }
    }
    return Key;
}

#endif
