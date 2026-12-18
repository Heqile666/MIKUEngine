#ifndef HAIR_SHADING_INCLUDED
#define HAIR_SHADING_INCLUDED
#include "CharacterDiffuse.hlsli"
#include "CharacterNormals.hlsli"
#include "Lighting/Studio/CharacterShadow.hlsli"

// The first normal pair shapes the diffuse lobe. The second steers the strand tangent.
struct FHairStrands
{
    float3 Flow;
    float3 SpecularNormal;
    float3 HeadView;
    float Facing;
    float SpecularMask;
    float SecondaryMask;
};

FHairStrands GetHairStrands(FCharacterPixel Pixel, float3x3 HeadBasis, float4 Tangent, float3 Normal, float4 Control)
{
    float3 HeadUp = NormalizeCharacterDirection(mul(HeadBasis, float3(0, 1, 0)));
    float3 CombDirection = lerp(cross(Normal, HeadUp), Tangent.xyz, Control.r);
    FHairStrands Hair;
    Hair.Flow = cross(Normal, CombDirection) * lerp(1.0, Tangent.w, Control.r);
    Hair.SpecularNormal = Normal;
    Hair.HeadView = mul(Pixel.ViewDirection, HeadBasis);
    float2 HeadNormal = normalize(mul(Normal, HeadBasis).xz);
    Hair.Facing = pow(saturate(dot(HeadNormal, normalize(Hair.HeadView.xz))), FacingPower);
    Hair.SpecularMask = Control.g;
    Hair.SecondaryMask = Control.a;
    return Hair;
}

float GetStrandHighlight(FHairStrands Hair, float3 HalfVector, float Shift, float Exponent, out float TangentDotHalf)
{
    float3 Direction = normalize(Hair.Flow + Hair.SpecularNormal * (Shift * 2.0 - 1.0));
    TangentDotHalf = dot(Direction, HalfVector);
    float Sine = sqrt(saturate(1.0 - TangentDotHalf * TangentDotHalf));
    return pow(max(Sine, 0.0001), Exponent);
}

float3 GetHairHalfVector(float3 LightDirection, float3 ViewDirection)
{
    float3 Sum = LightDirection + ViewDirection;
    return Sum * rsqrt(max(0.00006103515625, dot(Sum, Sum)));
}

float3 GetPrimaryHairHighlight(FHairStrands Hair, float3 HalfVector, Texture2D<float4> SpecularRamp)
{
    float TangentDotHalf;
    float Intensity = GetStrandHighlight(Hair, HalfVector, PrimaryShift, PrimaryExponent, TangentDotHalf);
    float Strength = saturate(Intensity * Hair.SpecularMask);
    float RampRow = float(TangentDotHalf > 0) * (Hair.Facing * Hair.Facing);
    float3 Tint = SpecularRamp.SampleLevel(linearMipPointClamp, float2(Strength, RampRow), 0).rgb;
    return (Strength * Tint) * Hair.Facing;
}

float3 EvaluateHairKeyLight(FCharacterPixel Pixel, FHairStrands Hair, FCharacterDiffuse Diffuse,
    float3x3 HeadBasis, float Grain, Texture2D<float4> SpecularRamp)
{
    float3 KeyDirection = GetKeyLightDirection();
    float3 HeadLight = mul(HeadBasis, float3(Hair.HeadView.x, KeyDirection.y, Hair.HeadView.z));
    float3 HalfVector = GetHairHalfVector(normalize(KeyDirection + HeadLight * HighlightSteering), Pixel.ViewDirection);
    float3 Primary = GetPrimaryHairHighlight(Hair, HalfVector, SpecularRamp);
    float Peak = MaxChannel(Primary);
    float TangentDotHalf;
    float Secondary = GetStrandHighlight(Hair, HalfVector, SecondaryShift, SecondaryExponent, TangentDotHalf);
    float Broad = GetStrandHighlight(Hair, HalfVector, BroadShift, BroadExponent, TangentDotHalf);
    float3 SecondaryGlint = SecondaryTint * Hair.SecondaryMask;
    float3 Specular = (Primary * (0.04 * Hair.SpecularMask) * 1.3) * PrimaryIntensity;
    Specular += lerp(Secondary * Hair.Facing * SecondaryGlint, 0, Peak);
    float Weight = Diffuse.LightWeight;
    Specular *= Diffuse.Irradiance * ((Weight * 0.5 + 0.5) * lerp(0.55, 1.0, Weight));

    // Bright highlights wash out the small-scale strand pattern.
    float Striation = lerp(GrainFloor, 1.0, 1.0 - Grain);
    float GrainWeight = lerp(1.0, lerp(1.0, lerp(Striation, 1.0, Peak), saturate(Broad)), Hair.SpecularMask);
    float3 DiffuseColor = Diffuse.Irradiance * Diffuse.Albedo * GrainWeight;
    return EnhanceCharacterHighlights(AdjustSaturation(DiffuseColor, lerp(GrainSaturation, 1.0, GrainWeight)) + Specular);
}

float4 ShadeHair(VertexOutput Input, bool bFrontFace, bool bBackLayer, float3 RelativePosition, float3 Normal,
                 float4 Tangent, float3x3 HeadBasis, float3 Pivot, float4 Base, float4 Control, float4 NormalPairs,
                 float Grain, Texture2D<float4> DiffuseRamp, Texture2D<float4> SpecularRamp)
{
    FCharacterPixel Pixel = GetCharacterPixel(Input, RelativePosition, Pivot);
    float3x3 TangentBasis = GetTangentBasis(Normal, Tangent);
    float3 HighlightNormal = normalize(mul(DecodeNormalXY(NormalPairs.zw), TangentBasis));
    FHairStrands Hair = GetHairStrands(Pixel, HeadBasis, Tangent, HighlightNormal, Control);
    FCharacterMaterial Material;
    Material.Normal = GetCharacterNormal(NormalPairs.xy, TangentBasis, bFrontFace);
    Material.VertexNormal = normalize(Normal) * (bFrontFace ? 1.0 : -1.0);
    Material.LitColor = Base.rgb * DiffuseReflectance;
    Material.ShadeColor = AdjustSaturation(Base.rgb * HairShadowScale, HairShadowSaturation) * DiffuseReflectance;
    Material.Occlusion = Control.b;

    // The translucent layer has no prepass coverage. Resolve its shadow at its own depth.
    float Shadow = bBackLayer ? SampleCharacterShadow(Pixel.WorldPosition, Material.VertexNormal, GetCharacterScreenPixel(Input))
                              : GetKeyShadow(Input);
    FCharacterDiffuse Diffuse = EvaluateCharacterDiffuse(Pixel, Material, DiffuseRamp, Shadow);
    float3 Color = EvaluateHairKeyLight(Pixel, Hair, Diffuse, HeadBasis, Grain, SpecularRamp);
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        FCharacterLight Light = GetCharacterLight(Pixel, Index);
        if (Light.Attenuation <= 0.0001) { continue; }
        if (Light.Style.model == 4u)
        {
            Color = lerp(Color, Light.Radiance, ApplyFlatLight(Light, Material.VertexNormal));
            continue;
        }
        FLocalLighting Local = EvaluateLocalLighting(Pixel, Material, Light, Diffuse.Albedo, !bBackLayer);
        float3 Specular = 0;
        if (Light.Style.model != 3u)
        {
            float3 HalfVector = GetHairHalfVector(Light.Direction, Pixel.ViewDirection);
            Specular = GetPrimaryHairHighlight(Hair, HalfVector, SpecularRamp) * (0.04 * Hair.SpecularMask) * 1.3 * PrimaryIntensity;
        }
        Color += Local.Radiance * Local.Albedo + (Local.Radiance * Specular) * Local.NoL;
    }
    return float4(Color, bBackLayer ? Base.a : 1.0);
}
#endif
