// @domain Surface
Texture2D BaseColorMap; // @group("Shore") @default(baseColor)
Texture2D SurfaceDetail; // @default(gray)
Texture2D GrainNoise; // @default(gray)
Texture2D TintMap; // @default(baseColor)
Texture2D FlatNormal; // @default(normal)
float DiskSine = 0.0046748; // @label("Light angular radius sine") @range(0, 1)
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
#include "../../Common/Surface/SphereProbe.hlsli"
#include "HeightFog.hlsli"
#include "../../Common/Surface/MaterialSampling.hlsli"
#include "../Portrait/PortraitIrradiance.hlsli"

#include "../../Common/Surface/SurfaceView.hlsli"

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


// Direct BRDF for a directional disk. Solve for the point on the disk
// nearest the specular lobe, then normalize its energy for the solid angle.
float ShoreSpecular(float3 N, float3 V, float3 L, float Roughness, float F0)
{
    float NoL = dot(N, L);
    if (NoL <= 0 || F0 <= 0) { return 0; }
    float NoV = dot(N, V);
    float VoL = dot(V, L);
    float RoL = 2 * NoL * NoV - VoL;
    float a = Roughness * Roughness;
    float Sn = saturate(DiskSine * (1 - a));
    float Cs = sqrt(1 - Sn * Sn);
    float NoH = 1;
    float VoH = saturate(abs(NoV));
    if (RoL < Cs)
    {
        float Scale = Sn * rsqrt(max(1e-8, 1 - RoL * RoL));
        float NoT = Scale * (NoV - RoL * NoL);
        float VoT = Scale * (2 * NoV * NoV - 1 - RoL * VoL);
        float NoB = Scale * sqrt(saturate(1 - NoL * NoL - NoV * NoV - VoL * VoL + 2 * NoL * NoV * VoL));
        float VoB = 2 * NoV * NoB;
        float Base = Cs * NoL + NoV;
        float P = Base + NoT;
        float Q = Cs * VoL + 1 + VoT;
        float A = NoB * Q;
        float B = P * Q;
        float C = VoB * P;
        float Numerator = (0.25 * C - 0.5 * A) * B;
        float Denominator = (C - 2 * A) * C + A * A + ((-0.5 - 0.5 * (Q + Cs * VoL)) * B + Q * Q * Base) * P;
        float Correction = 2 * Numerator / max(Denominator * Denominator + Numerator * Numerator, 1e-18);
        float S = Denominator * Correction;
        float C2 = 1 - Numerator * Correction;
        float DotL = Cs * NoL + S * NoB + C2 * NoT;
        float DotV = Cs * VoL + S * VoB + C2 * VoT;
        float InvH = rsqrt(max(2 * DotV + 2, 1e-8));
        NoH = saturate((DotL + NoV) * InvH);
        VoH = saturate((DotV + 1) * InvH);
    }
    float a2 = a * a;
    float ApproxA = asfloat((asuint(a2) >> 1u) + 532487669u);
    float Energy = a2 / (a2 + 0.25 * Sn * (3 * ApproxA + Sn) / (VoH + 0.001));
    float D = 1 + (a2 - 1) * NoH * NoH;
    float Visibility = 0.5 / ((a + (1 - a) * saturate(abs(NoV) + 1e-5)) * NoL
                           + (a + (1 - a) * NoL) * saturate(abs(NoV) + 1e-5));
    float Fresnel = lerp(F0, saturate(F0 * 50), pow(1 - VoH, 5));
    return NoL * Visibility * Fresnel * Energy * a2 / (3.14159265 * D * D);
}

float3 StoredSandColor(float3 Albedo)
{
    float3 Encoded = lerp(Albedo * 12.92, 1.055 * pow(Albedo, 1.0 / 2.4) - 0.055, step(0.0031308, Albedo));
    Encoded = round(255 * Encoded) / 255;
    return lerp(Encoded / 12.92, pow((Encoded + 0.055) / 1.055, 2.4), step(0.04045, Encoded));
}

float4 PSMain(VertexOutput Input) : SV_Target0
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
    // The deferred pass reads the quantized red reflectance and roughness.
    float Red = SandTint.r * Tint.r * Relief * 0.8;
    float Specular = round(min(Red * Red, 0.5) * 0.125 * 255) / 255;
    float Roughness = round(saturate(lerp(0.35, 1, Red * Red)) * 255) / 255;
    N = normalize(round((N * 0.5 + 0.5) * 1023) * (2.0 / 1023) - 1);
    Albedo = StoredSandColor(Albedo);
    float3 Gloss = 0;
    float3 Lighting = SamplePortraitIrradiance(N) * SkyIntensity;
    ViewUniforms View = GetViewUniforms();
    [loop] for (uint Index = 0; Index < View.directionalLightCount; ++Index)
    {
        if (View.hasShadows && Index == View.shadowLightIndex) { continue; }
        SceneLight Light = GetSceneLight(Index);
        float3 L;
        float Attenuation;
        EvaluateLight(Light, Input.worldPosition, L, Attenuation);
        float Diffuse = saturate(dot(N, L)) * (1.0 / 3.14159265);
        Gloss += Light.color * Light.intensity * Light.specularScale * Attenuation
               * ShoreSpecular(N, V, L, Roughness, 0.64 * Specular);
        Lighting += Light.color * Light.intensity * Light.diffuseScale * Attenuation * Diffuse;
    }
    float3 Indirect = EvaluateSphereProbe(Input, N, 0.64 * Specular, Roughness, 0, 0, 1);
    float3 Radiance = 0.5 * Sparkles + Lighting * Albedo + Gloss + Indirect;
    float4 Fog = StageOpaqueFog(Input.worldPosition, FogHeight);
    return SurfaceOutput(Radiance * Fog.a + Fog.rgb, 1);
}
