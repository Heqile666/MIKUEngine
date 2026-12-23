#ifndef PORTRAIT_SPOT_SHADOW_INCLUDED
#define PORTRAIT_SPOT_SHADOW_INCLUDED
#include "Lighting/ContactShadows/LightParameters.hlsli"

// The source caster shifts its normalized linear depth. The shared engine
// atlas uses perspective depth, so apply that shift after unprojection.
float PortraitSpotDepthBias(uint Index)
{
    if (scenePass.lightParametersIndex == 0xffffffffu) { return 0; }
    StructuredBuffer<LightParameters> Styles = ResourceDescriptorHeap[scenePass.lightParametersIndex];
    return Styles[Index].spotDepthBias;
}

// Spotlight visibility uses linear distance along the cone axis. Recover it
// from the live reversed perspective shadow projection, then filter the
// fractional comparison results rather than filtering depth.
// One bilinear footprint at each end adds a tap to the box width.
// Return unsquared visibility so face anchors can be combined first.
float PortraitSpotPCF(float3 Position, float3 N, SceneLight Light, float Transition, float Bias, int Radius)
{
    const int Width = 2 * Radius + 1;
    float4 P = mul(Light.shadowMatrix, float4(Position, 1));
    if (P.w <= 0 || P.z < 0 || P.z > P.w) { return 1; }
    float2 UV = P.xy / P.w * float2(0.5, -0.5) + 0.5;
    if (any(UV < 0) || any(UV > 1)) { return 1; }

    float4 Rect = Light.shadowRect;
    float2 Texel = UV * Rect.zw - 0.5;
    int2 Corner = int2(floor(Texel)) - Radius;
    float2 Fraction = frac(Texel);
    float3 L = normalize(Light.position - Position);
    float Scale = Transition * lerp(0.5, 1, saturate(dot(N, L)));
    float DepthTerm = max(-dot(Light.shadowMatrix[2].xyz, Light.direction), 1e-8);
    float InvSpan = rcp(max(Light.range - 0.001, 1e-5));
    float Receiver = min(P.w, Light.range - 1e-5 / InvSpan);
    Texture2D<float> Atlas = ResourceDescriptorHeap[scenePass.shadowTextureIndex];
    float Sum = 0;
    [unroll] for (int Y = 0; Y <= Width; ++Y)
    {
        float Wy = Y == 0 ? 1 - Fraction.y : Y == Width ? Fraction.y : 1;
        [unroll] for (int X = 0; X <= Width; ++X)
        {
            float Wx = X == 0 ? 1 - Fraction.x : X == Width ? Fraction.x : 1;
            int2 Pixel = int2(Rect.xy) + clamp(Corner + int2(X, Y), int2(0, 0), int2(Rect.zw) - 1);
            float ReversedZ = Atlas.Load(int3(Pixel, 0));
            float Distance = Light.range * DepthTerm / max(DepthTerm + ReversedZ, 1e-8);
            Sum += Wx * Wy * saturate(1 + ((Distance - Receiver) * InvSpan + Bias) * Scale);
        }
    }
    return Sum / float(Width * Width);
}

float SamplePortraitSpotShadow(float3 Position, float3 N, SceneLight Light, uint Index, float Transition)
{
    if (draw.skipShadowMaps || Light.shadowStrength <= 0 || scenePass.shadowTextureIndex == 0xffffffffu) { return 1; }
    if (Light.type != 2u) { return SampleSceneShadow(Position, N, Index); }
    float Visibility = PortraitSpotPCF(Position, N, Light, Transition, PortraitSpotDepthBias(Index), 1);
    return lerp(1, Visibility * Visibility, Light.shadowStrength);
}

#endif
