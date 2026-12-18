// @domain Surface
Texture2D BaseColorMap; // @group("Shore")
Texture2D SurfaceDetail; // @default(gray)
Texture2D GrainNoise; // @default(gray)
Texture2D TintMap;
Texture2D FlatNormal; // @default(normal)
float DiskSine = 0.0046748; // @label("Light angular radius sine") @range(0, 1)
float KeyLightWeight = 0; // @label("Shadowed key light weight") @range(0, 1)
float PhaseSeconds = 0;
float MipBias = 0; // @range(-3, 1)
float NormalStrength = 5.5; // @range(0, 10)
// @vertexAttribute("CAPTURE_COLOR")
float4 SandWeights = float4(1, 1, 1, 1);
float3 SandTint = float3(0.97396, 0.97622, 1); // @color
float2 RippleDirection = float2(0.7071, 0.7071);
float GrainTiling = 5; // @range(1, 30)
float SandTiling = 10.8; // @range(1, 30)
float3 SkyIntensity = float3(1.2, 1.1058983, 1.0755233); // @color
float FogHeight = 0; // @label("Base height (m)")

#include "../../Common/Surface/SphereProbeParameters.hlsli" // @parameters
#include "Lighting/SphereProbe.hlsli"
#include "Lighting/HeightFog.hlsli"
#include "../../Common/Surface/MaterialSampling.hlsli"


float SandGlitter(float2 UV, float2 View, float Time)
{
    float2 Offset = float2(0, frac(Time * 0.001) + (1 - View.x) * 0.006);
    float2 Drift = frac(Time * float2(0.006, 0.0005)) - float2(0, View.y * 0.004);
    return GrainNoise.SampleBias(anisotropicWrap, UV + Offset, MaterialMipBias() + MipBias - 1).r *
           GrainNoise.SampleBias(anisotropicWrap, UV + Drift, MaterialMipBias() + MipBias - 1).g;
}

// Reoriented normal mapping. The added unit Z term keeps the flat surface unchanged.
float3 LayerNormal(float3 Base, float3 Detail)
{
    Base.z += 1;
    Detail.xy = -Detail.xy;
    return normalize(Base * dot(Base, Detail) - Detail * Base.z);
}

float3 NormalFromXY(float2 XY)
{
    return float3(XY, sqrt(saturate(1 - dot(XY, XY))));
}


#include "GBuffer.hlsli"
#include "Lighting/DiskLighting.hlsli"

struct SandSample
{
    float3 Normal;
    float3 Albedo;
    float3 Emission;
    float Specular;
    float Roughness;
};

SandSample SampleSand(VertexOutput Input)
{
    float LengthSquared = dot(RippleDirection, RippleDirection);
    float2 U = LengthSquared > 1e-6 ? RippleDirection * rsqrt(LengthSquared) : float2(1, 0);
    float2 P = Input.uv * SandTiling - 0.5;
    float2 UV = float2(dot(P, U), dot(P, float2(-U.y, U.x))) + 0.5;
    float3 Sand = BaseColorMap.SampleBias(anisotropicWrap, UV, MaterialMipBias() + MipBias).rgb;
    float4 Detail = SurfaceDetail.SampleBias(anisotropicWrap, UV, MaterialMipBias() + MipBias);
    float3 Tint = TintMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias() + MipBias).rgb;
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 Flat = float3(0, 0, 1);
    float2 FlatXY = FlatNormal.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()).rg * 2 - 1;
    float FlatWeight = 1 - dot(Input.SandWeights.rgb, 1);
    float3 Base = lerp(Flat, NormalFromXY(FlatXY), FlatWeight);
    float3 Wave = lerp(Flat, NormalFromXY(Detail.rg * 2 - 1), NormalStrength);
    float3 Mixed = lerp(Flat, LayerNormal(Base, Wave), Input.SandWeights.a * 0.5 + 0.5);
    float3 Grain = LayerNormal(Mixed, normalize(float3(Wave.xy, Mixed.z)));
    float3x3 TBN = float3x3(Input.tangent.xyz, cross(Input.normal, Input.tangent.xyz) * Input.tangent.w, Input.normal);
    float3 N = normalize(mul(normalize(Mixed), TBN));
    float3 Facet = mul(Grain, TBN);
    float Time = PhaseSeconds + GetViewUniforms().worldTimeSeconds;
    float Grazing = saturate(1 - 2 * dot(Facet, V));
    float Fine = 4 * SandGlitter(Input.uv * GrainTiling, V.zy, Time);
    float Coarse = 3 * SandGlitter(Input.uv * SandTiling, V.zy, Time);
    float Cool = 2 * pow(Grazing, 3.33333) * max(Fine * Fine - 0.5, 0);
    float Warm = 2 * pow(Grazing, 10) * max(2.5 * Coarse * Coarse * Coarse - 0.4, 0);
    float3 Sparkles = (Cool * float3(15.938, 16.294, 20) + Warm * float3(2, 1.0058, 0)) * (0.2 + 0.8 * Input.SandWeights.a);
    float Relief = saturate(2.8 * dot(Sand, float3(0.3, 0.59, 0.11)) - 1.6);
    float3 Albedo = saturate(SandTint * Tint * Relief * float3(0.8, 0.82333, 1) + Sparkles);
    float Red = SandTint.r * Tint.r * Relief * 0.8;
    SandSample S;
    S.Normal = N;
    S.Albedo = Albedo;
    S.Emission = 0.5 * Sparkles;
    S.Specular = min(Red * Red, 0.5) * 0.125;
    S.Roughness = saturate(lerp(0.35, 1, Red * Red));
    return S;
}

GBufferOutput GBufferPSMain(VertexOutput Input)
{
    SandSample S = SampleSand(Input);
    return EncodeDiskSurface(Input, S.Normal, S.Albedo, S.Roughness, S.Specular, S.Emission);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    SandSample S = SampleSand(Input);
    float3 Direct = EvaluateDiskLighting(Input, S.Normal, S.Albedo, S.Specular, S.Roughness);
    float3 Indirect = EvaluateSphereProbe(Input, S.Normal, 0.64 * S.Specular, S.Roughness, 0, 0, 1);
    float4 Fog = StageOpaqueFog(Input.worldPosition, FogHeight);
    return SurfaceOutput((S.Emission + Direct + Indirect) * Fog.a + Fog.rgb, 1);
}
