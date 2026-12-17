#include "../../../Shaders/Common/Studio/StudioScene.hlsli"
#include "../../../Shaders/Common/Character/CharacterLighting.hlsli"

// Expanded outline vertices use the corresponding surface point to read the
// unexpanded mesh's normal and key-light visibility.
struct FOutlinePixel
{
    FCharacterPixel Surface;
    float3 Normal;
    float KeyShadow;
    float3 LitColor;
    float3 ShadeColor;
    float FaceMask;
    float FaceRim;
    float HeadFacing;
};

FOutlinePixel GetOutlinePixel(VertexOutput Input, float3 Pivot)
{
    FOutlinePixel Pixel = (FOutlinePixel)0;
    float3 RelativePosition = GetStudioRelativePosition(Input.ReferencePosition);
    Pixel.Surface = GetCharacterPixel(Input, RelativePosition, Pivot);
    float4 Clip = mul(GetStudioRelativeToClip(), float4(RelativePosition, 1));
    float2 Jitter = GetViewUniforms().temporalJitter.zw * float2(2, -2);
    float2 UV = ((Clip.xy - Jitter * Clip.w) / Clip.w) * 0.5 + 0.5;
    UV.y = 1 - UV.y;
    int3 Location = int3(uint2(UV * GetViewUniforms().viewportSize.xy), 0);
    Pixel.Normal = DecodeOctahedralNormal(LoadStudioNormal(Location).xy);
    Pixel.KeyShadow = LoadStudioTexture(scenePass.sceneShadingMaskTextureIndex, Location).g;
    return Pixel;
}

float3 GetOutlineSkinTint(FOutlinePixel Pixel, float3 EdgeTint, float Strength)
{
    float NoV = saturate(dot(Pixel.Normal, Pixel.Surface.ViewDirection));
    float Weight = saturate((1 - saturate(NoV * 0.85 + 0.15)) * Strength);
    return (1 - Weight) + EdgeTint * Weight;
}

float3 AddOutlineLights(FOutlinePixel Pixel, float3 Albedo, float3 Color, bool bFace, bool bHair)
{
    FCharacterPixel Surface = Pixel.Surface;
    float Grazing = 1 - abs(dot(Surface.ViewDirection, Pixel.Normal));
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        FCharacterLight Light = GetCharacterLight(Surface, Index);
        if (Light.Attenuation <= 0.0001) { continue; }
        LightParameters Style = Light.Style;
        float NoL = dot(Pixel.Normal, Light.Direction);
        if (Style.model == 4u)
        {
            Color = lerp(Color, Light.Radiance, Light.Attenuation * Style.threshold);
        }
        else if (Style.model == 0u)
        {
            Color += (GetLimitedRadiance(Light, NoL, 0) * Light.Attenuation) * Albedo;
        }
        else if (Style.model == 3u)
        {
            float3 RimDirection = GetRimDirection(Surface, Light.Direction);
            float Rim = GetRimWeight(Grazing, Style.threshold);
            if (bHair) { Rim = GetHairRimWeight(Surface, Pixel.Normal, Style.threshold); }
            if (bFace)
            {
                float Facing = smoothstep(0.9, 1.0, abs(Pixel.HeadFacing));
                float Side = max(Facing, float(dot(Surface.ViewAxis, RimDirection) < -0.01));
                Rim = lerp(Rim * Facing, Side * Pixel.FaceRim, saturate(Style.threshold * 10 - 3));
            }
            float3 RimColor = lerp(0.5, Pixel.LitColor, Style.albedoBlend);
            Color += (Light.Radiance * (Light.Attenuation * (Rim * Light.Visibility))) *
                     (RimColor * saturate(dot(Pixel.Normal, RimDirection)));
        }
        else if (Style.model == 1u)
        {
            float Fill = clamp(NoL + Style.threshold, -1, 1);
            Fill = bFace ? smoothstep(0, lerp(0.1, 1.0, Pixel.FaceMask), Fill + Style.materialMask * (1 - Pixel.FaceMask))
                         : saturate(Fill);
            float3 FillColor = lerp(Pixel.ShadeColor * Style.albedoBlend, Pixel.LitColor, Fill * Light.Visibility);
            Color += Light.Radiance * Light.Attenuation * FillColor;
        }
    }
    return Color;
}

float4 ShadeOutline(FOutlinePixel Pixel, Texture2D<float4> RampTexture, bool bSkin, bool bFace, bool bHair,
                    float3 SkinKey = 1, float3 SkinSky = 1)
{
    float NoL = dot(Pixel.Normal, GetKeyLightDirection());
    float4 Ramp = RampTexture.SampleLevel(linearMipPointClamp, float2(clamp(NoL, -1, 1) * 0.5 + 0.5, 0.5), 0);
    float LightWeight = min(Pixel.KeyShadow, Ramp.a);
    float Fill = Pixel.KeyShadow * smoothstep(0.25, 1.0, dot(Pixel.Normal, Pixel.Surface.ViewAxis));
    if (bSkin) { Fill = (1 - Pixel.FaceMask) + Pixel.KeyShadow * Pixel.FaceMask; }

    float3 HalfTone = Pixel.ShadeColor * HalfToneScale;
    float3 DarkTone = AdjustSaturation(HalfTone * DarkToneScale, DarkSaturation);
    float3 Albedo = lerp(lerp(DarkTone, HalfTone, saturate(Fill + Ramp.a)), Pixel.LitColor, LightWeight);
    Albedo = GetTintedRampColor(Albedo, Ramp.rgb);

    float3 SkyColor = bSkin ? SkinSky : SkyTint;
    float3 KeyColor = bSkin ? SkinKey : GetKeyLightColor();
    float3 Radiance = KeyColor * GetDiffuseIntensity();
    float Hemisphere = saturate(dot(Pixel.Normal, float3(0, 1, 4.371139e-8)) + 0.15) * 1.5 + 0.5;
    float3 Ambient = Hemisphere * lerp(SkyColor, 1, LightWeight);
    float3 Lighting = AdjustSaturation(Radiance, LightWeight) + Ambient * AmbientStrength * KeyColor;
    float3 Color = EnhanceCharacterHighlights(Lighting * CharacterExposure * Albedo);
    return float4(AddOutlineLights(Pixel, Albedo, Color, bFace, bHair), 1);
}
