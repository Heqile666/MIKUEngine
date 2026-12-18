// @domain Surface
// @gbuffer Layer
// @vertexModifier ModifySurfaceVertex
// E3971 supplies the surface channels. E9022 shades the same sphere impostor.
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
Texture2D BaseColorMap;
Texture2D DitherNoise; // @default(black)
float PearlMetallic = 0.15; // @group("Surface") @range(0, 1)
float PearlRoughness = 0.3; // @range(0.05, 1)
float2 DiffuseRange = float2(0.21, 0.79);
float2 RimRange = float2(0.62, 1.38);
float3 RimLit = float3(1, 1, 1); // @color
float3 RimShadow = float3(0, 0, 0); // @color

float3 SkyScale = float3(1, 1, 1); // @group("Irradiance") @color
float3 ProbeScale = float3(1, 1, 1); // @color
#include "Lighting/Portrait/PortraitIrradiance.hlsli"

#include "../../../Shaders/Surfaces/Portrait/PortraitSpotParameters.hlsli" // @parameters
#include "../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
#include "../../../Shaders/Surfaces/Portrait/PortraitCaster.hlsli"
#include "../../../Shaders/Surfaces/Portrait/PortraitKeyLight.hlsli"
#include "Lighting/ContactShadows/DirectionalShadow.hlsli"
#include "Lighting/Portrait/PortraitSpotShadow.hlsli"
#include "Lighting/Portrait/PortraitSpot.hlsli"
#include "Lighting/Portrait/PortraitProbe.hlsli"
#include "../../../Shaders/Surfaces/Portrait/PortraitDither.hlsli"

float GetMaterialCoverage(VertexOutput Input)
{
    float Alpha = BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, -1).a;
    return PortraitDitherCoverage(Input, Alpha);
}

float3 PearlNormal(float2 UV)
{
    float2 XY = 2 * saturate(UV) - 1;
    float3 ViewNormal = float3(XY.x, -XY.y, sqrt(saturate(1 - dot(XY, XY))));
    return normalize(mul(ViewNormal, (float3x3)GetViewUniforms().worldToView));
}

float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    // GBuffer D.g = 1 and D.a = round((log2(1 + 1/256) / 16 + 0.5) * 255).
    SurfaceMask = PortraitSurfaceMask(PearlMetallic);
    return float4(PearlNormal(Input.uv1) * 0.5 + 0.5, -(1 + 128.0 / 256.0));
}

float3 PearlKey(VertexOutput Input, float3 N, float3 V, float3 Base, bool FrontFace)
{
    SceneLight Key = GetPortraitKeyLight();
    float3 Energy = Key.color * Key.intensity;
    float3 L = Key.direction;
    float3 Sky = SkyScale * SamplePortraitIrradiance(N);
    float Mask = GetViewUniforms().hasShadows ? PortraitDirectionalMask(Input, Key) : 1;
    float Visibility = Mask * Mask;
    float3 Luma = float3(0.3, 0.59, 0.11);
    float Power = dot(Energy, Luma);
    float Peak = max(Sky.x, max(Sky.y, Sky.z));
    float3 Chroma = Peak > 0 ? Sky / Peak : 0;
    float3 Shade = Chroma * Power * saturate(0.5 + 0.5 * dot(Sky, Luma) / max(Power, 0.01));

    float NL = dot(N, L);
    float Ramp = smoothstep(DiffuseRange.x, DiffuseRange.y, FrontFace ? NL * 0.5 + 0.5 : saturate(NL)) * Visibility;
    float3 Direct = Energy * Visibility;
    float3 Diffuse = Base * ((1 - PearlMetallic) * 0.305577576) * lerp(Shade * 0.25, Direct, Ramp);

    // The direct highlight takes the red-channel F0 for all three components.
    float3 H = L + V;
    H *= rsqrt(max(dot(H, H), 1e-12));
    float NH = saturate(dot(N, H));
    float VH = saturate(dot(V, H));
    float Alpha = max(PearlRoughness * PearlRoughness, 0.0078125);
    float A2 = Alpha * Alpha;
    float D = 1.000010014 + (A2 - 1) * NH * NH;
    float Specular = A2 / (D * D * (4 * Alpha + 2) * max(0.1, VH * VH));
    float F0 = lerp(0.04, Base.r, PearlMetallic);
    float Rim = smoothstep(RimRange.x, RimRange.y, length(Input.uv1 * 2 - 1));
    return Diffuse + Direct * (Visibility * saturate(NL) * F0 * Specular) + Rim * Sky * lerp(RimShadow, RimLit, Ramp);
}

#include "GBuffer.hlsli"

float3 SamplePearlColor(VertexOutput Input)
{
    return BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, -1).rgb;
}

float3 PearlTangent(VertexOutput Input, float3 N)
{
    float3 T = Input.tangent.xyz - N * dot(Input.tangent.xyz, N);
    if (dot(T, T) < 1e-8) { T = cross(N, abs(N.z) < 0.9 ? float3(0, 0, 1) : float3(0, 1, 0)); }
    return normalize(T);
}

GBufferOutput GBufferPSMain(VertexOutput Input)
{
    float3 N = PearlNormal(Input.uv1);
    return EncodeGBuffer(Input, N, SamplePearlColor(Input), PearlMetallic, PearlRoughness,
        PearlTangent(Input, N), 0, 1, GBufferPearl, 0.0625);
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    float3 Base = SamplePearlColor(Input);
    float3 N = PearlNormal(Input.uv1);
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 Color = PearlKey(Input, N, V, Base, FrontFace);
    if (scenePass.cartoonPass == CartoonBasePass) { return SurfaceOutput(ApplySurfaceFog(Input, Color), 1); }
    float3 T = PearlTangent(Input, N);
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.intensity <= 0) { continue; }
        float Visibility = SamplePortraitSpotShadow(Input.worldPosition, N, Light, Index, 149.999985);
        Color += EvaluatePortraitLight(Index, Input, Light, N, V, Base, PearlMetallic, PearlRoughness, T, 0, 1, 0.0625, Visibility);
    }
    // D.r bit 5 adds diffuse irradiance. Bit 6 enables the sphere reflection.
    float AO = 1;
    if (scenePass.sceneShadingMaskTextureIndex != 0xffffffffu)
    {
        Texture2D<float2> Masks = ResourceDescriptorHeap[scenePass.sceneShadingMaskTextureIndex];
        AO = Masks.Load(int3(Input.position.xy, 0)).y;
    }
    float Metal = round(PearlMetallic * 255) / 255;
    float Rough = round(PearlRoughness * 255) / 255;
    float3 F0 = lerp(0.64 * (16.0 / 255.0), Base, Metal);
    Color += SamplePortraitIrradiance(N) * ProbeScale * Base * ((1 - Metal) * AO);
    Color += EvaluateSphereProbe(Input, N, F0, Rough, T, 0, AO);
    return SurfaceOutput(ApplySurfaceFog(Input, Color), 1);
}
