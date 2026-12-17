#ifndef LAEVATEIN_SKIN_SHADING
#define LAEVATEIN_SKIN_SHADING
#include "CharacterSpecular.hlsli"

struct FSkinLighting
{
    float3 AmbientNormal;
    float3 LocalNormal;
    float3 Highlight;
    float Roughness;
    float Specular;
    float Shadow;
    float Fill;
    float4 Ramp;
    float FaceContour;
    float FaceFront;
    float NormalWeight;
    float RimMask;
};

float3 GetSkinTint(float3 Base, float NoV, float Amount)
{
    float Edge = saturate((1 - saturate(NoV * 0.85 + 0.15)) * Amount);
    return Base * lerp(1.0, SkinEdgeTint, Edge);
}

float3 GetHorizontalNormal(float3 Normal)
{
    return normalize(float3(Normal.x, 0.00006103515625, Normal.z));
}

FLocalLighting GetSkinLocalLighting(FCharacterPixel Pixel, FCharacterMaterial Material, FCharacterLight Light,
                                     FSkinLighting Skin, float3 Albedo, bool bFace)
{
    float NoL = dot(Skin.LocalNormal, Light.Direction);
    if (Light.Style.model == 0u)
    {
        FLocalLighting Result;
        float3 Radial = float3(Pixel.RadialNormal.x, 0.00006103515625, Pixel.RadialNormal.z);
        float3 Normal = bFace ? normalize(lerp(Radial, Skin.LocalNormal, Skin.NormalWeight)) : Material.Normal;
        Result.Radiance = GetLimitedRadiance(Light, dot(Normal, Light.Direction), 0, 0.5) * Light.Attenuation;
        Result.Albedo = Albedo;
        Result.NoL = saturate(NoL);
        return Result;
    }
    Material.Normal = Skin.LocalNormal;
    FLocalLighting Local = EvaluateLocalLighting(Pixel, Material, Light, Albedo, false);
    if (bFace && Light.Style.model == 1u)
    {
        float Boundary = smoothstep(0, -0.2, Skin.FaceContour - Light.Style.normalInfluence);
        float Fill = clamp(NoL + Light.Style.threshold, -1, 1) + Light.Style.materialMask * (1 - Skin.NormalWeight);
        Local.NoL = max(Boundary, smoothstep(0, lerp(0.1, 1.0, Skin.NormalWeight), Fill) * Light.Visibility);
        Local.Albedo = lerp(Material.ShadeColor * Light.Style.albedoBlend, Material.LitColor, Local.NoL);
    }
    if (bFace && Light.Style.model == 3u)
    {
        float3 RimDirection = GetRimDirection(Pixel, Light.Direction);
        float Grazing = 1 - abs(dot(Pixel.ViewDirection, Skin.LocalNormal));
        float Edge = GetRimWeight(Grazing, Light.Style.threshold) * Skin.FaceFront;
        float Contour = max(Skin.FaceFront, float(dot(Pixel.ViewAxis, RimDirection) < -0.01)) * Skin.RimMask;
        float Rim = lerp(Edge, Contour, saturate(Light.Style.threshold * 10 - 3));
        Local.Radiance = Light.Radiance * (Light.Attenuation * (Rim * Light.Visibility));
    }
    return Local;
}

float4 ShadeSkin(FCharacterPixel Pixel, FCharacterMaterial Material, FSkinLighting Skin, bool bFace)
{
    float Weight = min(min(Skin.Shadow, Material.Occlusion), Skin.Ramp.a);
    float3 Albedo = GetCharacterAlbedo(Material, Skin.Ramp, Skin.Fill, Weight);
    float3 Irradiance = GetCharacterIrradiance(Skin.AmbientNormal, SkinKeyTint,
                                               SkinSkyTint, Weight);
    float3 Key = GetKeyLightDirection();
    float3 ViewLight = NormalizeCharacterDirection(float3(Pixel.ViewAxis.x, Key.y, Pixel.ViewAxis.z));
    float3 H = normalize((Key + ViewLight * 2) + Pixel.ViewDirection * 3);
    FCharacterSpecular Specular;
    Specular.Metallic = 0;
    Specular.F0 = Specular.Tint = 0.04 * Skin.Specular;
    Specular.Roughness = Skin.Roughness;
    Specular.Alpha = max(Skin.Roughness * Skin.Roughness, 0.0078125);
    Specular.NoV = saturate(dot(Material.Normal, Pixel.ViewDirection));
    float Distribution = GetGGXDistribution(dot(Material.Normal, H), Specular.Alpha);
    float3 Reflection = Specular.Tint * GetSpecularWeight(Distribution, Specular.NoV, Specular.Alpha);
    float3 SpecularLight = Irradiance * ((Weight * 0.5 + 0.5) * lerp(0.55, 1.0, Weight));
    float3 Color = EnhanceCharacterHighlights(Irradiance * Albedo + (Reflection * SpecularLight + Skin.Highlight * SpecularLight));
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        FCharacterLight Light = GetCharacterLight(Pixel, Index);
        if (Light.Attenuation <= 0.0001) { continue; }
        if (Light.Style.model == 4u)
        {
            Color = lerp(Color, Light.Radiance, ApplyFlatLight(Light, Material.VertexNormal));
            continue;
        }
        FLocalLighting Local = GetSkinLocalLighting(Pixel, Material, Light, Skin, Albedo, bFace);
        float3 Highlight = GetLocalSpecular(Pixel, Material, Specular, Light);
        Color += Local.Radiance * Local.Albedo + Local.Radiance * Highlight * Local.NoL;
    }
    return float4(Color, 1);
}
#endif
