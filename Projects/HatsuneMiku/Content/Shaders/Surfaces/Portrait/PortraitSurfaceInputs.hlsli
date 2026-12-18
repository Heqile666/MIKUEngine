#ifndef PORTRAIT_SURFACE_INPUTS
#define PORTRAIT_SURFACE_INPUTS

#include "GBuffer.hlsli"
#include "PortraitViewInputs.hlsli"
#include "Lighting/Portrait/PortraitSpotShadow.hlsli"

FPortraitInputs GetSurfaceGeometry(VertexOutput Input, bool FrontFace, float PhaseOffset = 0)
{
    FPortraitInputs P = GetPortraitGeometry(Input, FrontFace);
    P.Animation.z += PhaseOffset;
    P.Model1 = Input.ModelData;
    float3 Center = mul(GetDrawTransform(Input).localToWorld, float4(ProbeCenter, 1)).xyz;
    P.Center.xyz = mul((float3x3)GetViewUniforms().worldToReference, Center) * 100;
    return P;
}

FPortraitInputs GetPortraitInputs(VertexOutput Input, bool FrontFace, float Reception = 1)
{
    FPortraitInputs P = GetSurfaceGeometry(Input, FrontFace);
    SetPortraitLighting(P, Input, Reception);
    return P;
}

float4 PortraitDeviceDepth(float2 UV)
{
    if (scenePass.sceneDepthTextureIndex == 0xffffffffu) { return 0; }
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    // The offset rim test filters device Z before reconstructing linear depth.
    float Z = Depth.SampleLevel(linearClamp, UV, 0);
    return Z > 0 ? (0.02 / max(1e-6, SurfaceViewDepth(Z))).xxxx : 0;
}

#include "PortraitDither.hlsli"

struct FSurfaceChannels
{
    float4 NormalBloom;
    float4 Material;
    float4 Albedo;
};

float3 ReferenceToWorld(float3 Direction)
{
    return normalize(mul(Direction, (float3x3)GetViewUniforms().worldToReference));
}

float4 EncodeSurfaceProfile(FSurfaceChannels Channels)
{
    float3 N = ReferenceToWorld(Channels.NormalBloom.xyz * 2 - 1);
    float Gain = round(saturate(Channels.NormalBloom.w) * 255) / 256;
    return float4(N * 0.5 + 0.5, -(1 + Gain));
}

GBufferOutput EncodePortraitSurface(VertexOutput Input, FSurfaceChannels Channels, float4 TangentMask)
{
    float3 Normal = ReferenceToWorld(Channels.NormalBloom.xyz * 2 - 1);
    float3 Tangent = ReferenceToWorld(TangentMask.xyz * 2 - 1);
    return EncodeGBuffer(Input, Normal, Channels.Albedo.rgb, Channels.Material.r, Channels.Material.b,
        Tangent, TangentMask.a * 2 - 1, Channels.Albedo.a, GBufferCloth, Channels.Material.g);
}

// Standalone forward previews reproduce the stored channel precision in shader.
float3 PortraitStoredColor(float3 BaseColor)
{
    float3 Linear = saturate(BaseColor);
    float3 SRGB = lerp(12.92 * Linear, 1.055 * pow(Linear, 1 / 2.4) - 0.055, step(0.0031308, Linear));
    SRGB = round(saturate(SRGB) * 255) / 255;
    return lerp(SRGB / 12.92, pow((SRGB + 0.055) / 1.055, 2.4), step(0.04045, SRGB));
}

// Reproduce the linear UNORM outputs read by the deferred lights. The
// captured render targets truncate to four extra fractional bits, then
// round to the nearest channel code with exact ties going to the lower one.
// In particular, a neutral anisotropy of 0.5 reads back as 127 / 255.
float4 PortraitStoredUNorm(float4 Value, float MaxCode)
{
    float Scale = (MaxCode + 1) * 16;
    float4 Fixed = floor(saturate(Value) * Scale);
    return ceil(Fixed * (MaxCode / Scale) - 0.5) / MaxCode;
}

float3 EvaluateSurfaceLighting(VertexOutput Input, FSurfaceChannels Channels, float4 TangentMask)
{
    Channels.NormalBloom.rgb = PortraitStoredUNorm(Channels.NormalBloom, 1023).rgb;
    Channels.Material = PortraitStoredUNorm(Channels.Material, 255);
    Channels.Albedo = float4(PortraitStoredColor(Channels.Albedo.rgb), PortraitStoredUNorm(Channels.Albedo, 255).a);
    TangentMask = PortraitStoredUNorm(TangentMask, 255);
    float3 Normal = ReferenceToWorld(Channels.NormalBloom.xyz * 2 - 1);
    float3 Tangent = ReferenceToWorld(TangentMask.xyz * 2 - 1);
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 Scatter = EvaluatePortraitProbe(Input, Normal, Channels.Albedo.rgb, Channels.Material.b,
        Channels.Material.r, Tangent, TangentMask.a * 2 - 1, Channels.Albedo.a);
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.intensity <= 0) { continue; }
        float Visibility = SamplePortraitSpotShadow(Input.worldPosition, Normal, Light, Index, 149.999985);
        Scatter += EvaluatePortraitLight(Index, Input, Light, Normal, V, Channels.Albedo.rgb,
            Channels.Material.r, Channels.Material.b, Tangent, TangentMask.a * 2 - 1,
            1, Channels.Material.g, Visibility);
    }
    return Scatter;
}
#endif
