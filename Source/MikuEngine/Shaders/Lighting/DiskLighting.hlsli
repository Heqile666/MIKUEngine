#ifndef MIKU_DISK_LIGHTING
#define MIKU_DISK_LIGHTING
#include "Lighting/Portrait/PortraitIrradiance.hlsli"
#include "Lighting/DiskShadow.hlsli"

// Direct BRDF for a directional disk. Solve for the point on the disk
// nearest the specular lobe, then normalize its energy for the solid angle.
float DiskSpecular(float3 N, float3 V, float3 L, float Roughness, float F0)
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

float3 EvaluateDiskLighting(VertexOutput Input, float3 N, float3 Albedo, float Specular, float Roughness)
{
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 Gloss = 0;
    float3 Lighting = SamplePortraitIrradiance(N) * SkyIntensity;
    ViewUniforms View = GetViewUniforms();
    [loop] for (uint Index = 0; Index < View.directionalLightCount; ++Index)
    {
        // Captured stages light the shore with the secondary disk alone.
        // Other stages can receive the character key and its projected shadow.
        bool IsKey = View.hasShadows && Index == View.shadowLightIndex;
        if (IsKey && KeyLightWeight <= 0) { continue; }
        SceneLight Light = GetSceneLight(Index);
        float3 L;
        float Attenuation;
        EvaluateLight(Light, Input.worldPosition, L, Attenuation);
        if (IsKey) { Attenuation *= saturate(KeyLightWeight); }
        // The stage disk can own a fitted projection even if the portrait
        // light uses a separate atlas crop and contributes no stage radiance.
        Attenuation *= DiskShadowVisibility(Light, Input.worldPosition, N, DiskSine);
        float Diffuse = saturate(dot(N, L)) * (1.0 / 3.14159265);
        Gloss += Light.color * Light.intensity * Light.specularScale * Attenuation
               * DiskSpecular(N, V, L, Roughness, 0.64 * Specular);
        Lighting += Light.color * Light.intensity * Light.diffuseScale * Attenuation * Diffuse;
    }
    return Lighting * Albedo + Gloss;
}
#endif
