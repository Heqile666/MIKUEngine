#ifndef CHARACTER_DIFFUSE_INCLUDED
#define CHARACTER_DIFFUSE_INCLUDED
#include "CharacterLighting.hlsli"

struct FCharacterMaterial
{
    float3 Normal;
    float3 VertexNormal;
    float3 LitColor;
    float3 ShadeColor;
    float Occlusion;
};

struct FCharacterDiffuse
{
    float3 Albedo;
    float3 Irradiance;
    float LightWeight;
};

float3 GetCharacterIrradiance(float3 Normal, float3 KeyColor, float3 SkyColor, float LightWeight)
{
    float Hemisphere = saturate(dot(Normal, float3(0, 1, 4.371139e-8)) + 0.15) * 1.5 + 0.5;
    float3 Ambient = Hemisphere * lerp(SkyColor, 1, LightWeight);
    float3 Direct = KeyColor * GetDiffuseIntensity();
    return (AdjustSaturation(Direct, LightWeight) + Ambient * AmbientStrength * KeyColor) * CharacterExposure;
}

float3 GetCharacterAlbedo(FCharacterMaterial Material, float4 Ramp, float Fill, float Weight)
{
    float3 HalfTone = Material.ShadeColor * HalfToneScale;
    float3 DarkTone = AdjustSaturation(HalfTone * DarkToneScale, DarkSaturation);
    float3 Albedo = lerp(lerp(DarkTone, HalfTone, saturate(Fill + Ramp.a)), Material.LitColor, Weight);
    return GetTintedRampColor(Albedo, Ramp.rgb);
}

FCharacterDiffuse EvaluateCharacterDiffuse(FCharacterPixel Pixel, FCharacterMaterial Material,
    Texture2D<float4> DiffuseRamp, float Shadow)
{
    float NoL = dot(Material.Normal, GetKeyLightDirection());
    float NoV = dot(Material.Normal, Pixel.ViewAxis);
    float4 Ramp = DiffuseRamp.SampleLevel(linearMipPointClamp, float2(clamp(NoL, -1, 1) * 0.5 + 0.5, 0.5), 0);
    float ViewRamp = DiffuseRamp.SampleLevel(linearMipPointClamp, float2(NoV * 0.5 + 0.5, 0.5), 0).a;
    FCharacterDiffuse Result;
    Result.LightWeight = min(min(Shadow, Material.Occlusion), Ramp.a);
    Result.Albedo = GetCharacterAlbedo(Material, Ramp, (Material.Occlusion * Shadow) * ViewRamp, Result.LightWeight);
    Result.Irradiance = GetCharacterIrradiance(Material.Normal, GetKeyLightColor(),
        SkyTint, Result.LightWeight);
    return Result;
}

float ApplyFlatLight(FCharacterLight Light, float3 VertexNormal)
{
    float NormalMask = smoothstep(-0.5, 0.5, dot(VertexNormal, Light.Direction));
    float Blend = Light.Style.normalInfluence;
    return Light.Attenuation * (Light.Style.threshold * ((1 - Blend) + NormalMask * Blend));
}

struct FLocalLighting
{
    float3 Radiance;
    float3 Albedo;
    float NoL;
};

FLocalLighting EvaluateLocalLighting(FCharacterPixel Pixel, FCharacterMaterial Material,
    FCharacterLight Light, float3 Albedo, bool bUseDepthRim)
{
    FLocalLighting Result;
    float NoL = dot(Material.Normal, Light.Direction);
    Result.NoL = saturate(NoL);
    Result.Radiance = Light.Radiance * Light.Attenuation;
    Result.Albedo = 0;
    LightParameters Style = Light.Style;
    if (Style.model == 0u)
    {
        Result.Radiance = GetLimitedRadiance(Light, NoL, 0) * Light.Attenuation;
        Result.Albedo = Albedo;
    }
    else if (Style.model == 1u)
    {
        Result.NoL = saturate(NoL + Style.threshold) * Light.Visibility;
        Result.Albedo = lerp(Material.ShadeColor * Style.albedoBlend, Material.LitColor, Result.NoL);
    }
    else if (Style.model == 3u)
    {
        float Grazing = 1 - abs(dot(Pixel.ViewDirection, Material.Normal));
        float Rim = bUseDepthRim ? GetHairRimWeight(Pixel, Material.Normal, Style.threshold)
                                  : GetRimWeight(Grazing, Style.threshold);
        Result.NoL = saturate(dot(Material.Normal, GetRimDirection(Pixel, Light.Direction)));
        Result.Albedo = lerp(0.5, Material.LitColor, Style.albedoBlend) * Result.NoL;
        Result.Radiance = Light.Radiance * (Light.Attenuation * (Rim * Light.Visibility));
    }
    return Result;
}

float GetKeyShadow(VertexOutput Input)
{
    return LoadStudioTexture(scenePass.sceneShadingMaskTextureIndex, int3(GetCharacterScreenPixel(Input), 0)).g;
}
#endif
