#ifndef PORTRAIT_DIRECTIONAL_SHADOW_INCLUDED
#define PORTRAIT_DIRECTIONAL_SHADOW_INCLUDED

#include "../../Lighting/PortraitContours/LightParameters.hlsli"

// The normal-dependent filter uses the scene directional light even
// when a different light owns the character shadow projection.
float3 PortraitTransitionDirection(float3 Fallback)
{
    if (scenePass.lightParametersIndex != 0xffffffffu)
    {
        StructuredBuffer<LightParameters> Styles = ResourceDescriptorHeap[scenePass.lightParametersIndex];
        uint Count = GetViewUniforms().directionalLightCount;
        [loop] for (uint Id = 0; Id < Count; ++Id)
        {
            if (Styles[Id].model == 2u) { return GetSceneLight(Id).direction; }
        }
    }
    return Fallback;
}

// Three-texel box on the projected shadow map with fractional endpoints.
// The visibility target stores the square root of the lighting attenuation.
float PortraitRegionPCF(float3 Position, SceneShadowRegion Region, float Transition)
{
    float4 P = mul(Region.projection, float4(Position, 1));
    if (P.w <= 0 || P.z < 0 || P.z > P.w) { return 1; }
    float2 UV = P.xy / P.w * float2(0.5, -0.5) + 0.5;
    if (any(UV < 0) || any(UV > 1)) { return 1; }
    float4 Rect = Region.rect;
    float2 Texel = UV * Rect.zw - 0.5;
    int2 Corner = int2(floor(Texel)) - 1;
    float2 Fraction = frac(Texel);
    Texture2D<float> Atlas = ResourceDescriptorHeap[scenePass.shadowTextureIndex];
    float Receiver = max(P.z / P.w, 1e-5);
    float Sum = 0;
    [unroll] for (int Y = 0; Y < 4; ++Y)
    {
        float Wy = Y == 0 ? 1 - Fraction.y : Y == 3 ? Fraction.y : 1;
        [unroll] for (int X = 0; X < 4; ++X)
        {
            float Wx = X == 0 ? 1 - Fraction.x : X == 3 ? Fraction.x : 1;
            int2 Pixel = int2(Rect.xy) + clamp(Corner + int2(X, Y), int2(0, 0), int2(Rect.zw) - 1);
            float Occluder = Atlas.Load(int3(Pixel, 0));
            Sum += Wx * Wy * saturate(1 + (Receiver - Occluder) * Transition);
        }
    }
    return Sum / 9;
}

float PortraitDirectionalMask(VertexOutput Input, SceneLight Key, uint ReceiverMask, bool HasMaterial)
{
    if (Key.shadowStrength <= 0 || scenePass.shadowTextureIndex == 0xffffffffu) { return 1; }
    // The unlit outline has no GBuffer normal. The source keeps the
    // unmodulated transition and evaluates all directional regions there.
    float Transition = 500;
    if (HasMaterial)
    {
        Transition *= lerp(0.3, 1, saturate(dot(normalize(Input.normal), PortraitTransitionDirection(Key.direction))));
    }
    float Visibility = 1;
    [loop] for (uint I = 0; I <= Key.shadowRegionCount; ++I)
    {
        SceneShadowRegion Region = GetSceneShadowRegion(Key, I);
        if ((ReceiverMask & Region.mask) == 0) { continue; }
        Visibility = min(Visibility, PortraitRegionPCF(Input.worldPosition, Region, Transition));
    }
    return sqrt(lerp(1, Visibility * Visibility, Key.shadowStrength));
}
float PortraitDirectionalMask(VertexOutput Input, SceneLight Key)
{
    return PortraitDirectionalMask(Input, Key, draw.directionalShadowMask, true);
}
#endif
