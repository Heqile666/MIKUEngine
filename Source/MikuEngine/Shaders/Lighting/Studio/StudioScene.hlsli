#ifndef STUDIO_SCENE_INCLUDED
#define STUDIO_SCENE_INCLUDED

// The scene selects the shading basis. Meshes, lights and screen passes share the same view.
float4x4 GetWorldToStudioMatrix() { return GetViewUniforms().worldToReference; }
float4x4 GetStudioToWorldMatrix() { return GetViewUniforms().referenceToWorld; }

#include "StudioView.hlsli"
#include "StudioSceneTextures.hlsli"
#include "StudioLights.hlsli"

float3 GetStudioViewDirection(float3 CameraRelativePosition)
{
    float3 ToCamera = GetViewUniforms().viewToClip[3][2] == 0 ? GetStudioWorldToView()[2].xyz : -CameraRelativePosition;
    return ToCamera * rsqrt(max(dot(ToCamera, ToCamera), 1e-8));
}

float3 GetStudioViewAxis()
{
    return mul((float3x3)GetStudioViewToWorld(), float3(0, 0, 1));
}

float2 GetStudioScreenUV(float2 Pixel)
{
    float4 Size = GetViewUniforms().viewportSize;
    return float2(Pixel.x, Size.y - Pixel.y) * Size.zw;
}

float3 ReconstructStudioPosition(float4 Position)
{
    float2 NDC = GetStudioScreenUV(Position.xy) * 2 - 1;
    float4 World = mul(GetStudioClipToWorld(), float4(NDC.x, -NDC.y, Position.z, 1));
    return World.xyz / World.w;
}

float GetStudioViewDepth(float4 Position)
{
    return abs(mul(GetStudioWorldToView(), float4(ReconstructStudioPosition(Position), 1)).z);
}

float3 DecodeOctahedralNormal(float2 Encoded)
{
    float2 Plane = Encoded * 2 - 1;
    float3 N = float3(Plane.x, 1 - dot(abs(Plane), 1.0), Plane.y);
    if (N.y < 0)
    {
        N.xz = (1 - abs(N.zx)) * float2(N.x >= 0 ? 1 : -1, N.z >= 0 ? 1 : -1);
    }
    return normalize(N);
}

float GetStudioLuminance(float3 Color)
{
    return dot(Color, float3(0.2126729, 0.7151522, 0.072175));
}

float3 AdjustSaturation(float3 Color, float Saturation)
{
    return lerp(GetStudioLuminance(Color).xxx, Color, Saturation);
}

float MaxChannel(float3 Color) { return max(max(Color.r, Color.g), Color.b); }
float MinChannel(float3 Color) { return min(min(Color.r, Color.g), Color.b); }
#endif
