#ifndef LAEVATEIN_EYE_SHADING
#define LAEVATEIN_EYE_SHADING

#include "../../../Shaders/Common/Character/CharacterDiffuse.hlsli"
#include "../../../Shaders/Common/Character/CharacterNormals.hlsli"

float3 GetEyeVertexNormal(VertexOutput Input, bool bFrontFace)
{
    return normalize(GetStudioNormal(Input)) * (bFrontFace ? 1 : -1);
}

// Project the light onto the head plane so the eye ramp follows head yaw.
float3 GetHeadLightDirection(float3x3 HeadBasis)
{
    float3 Direction = NormalizeCharacterDirection(mul(GetKeyLightDirection(), HeadBasis));
    Direction.y = 0;
    return NormalizeCharacterDirection(mul(HeadBasis, Direction));
}

float4 ShadeEye(FCharacterPixel Pixel, FCharacterMaterial Material, float3 Highlight, float3 LightDirection,
                float3 Tint, Texture2D<float4> RampTexture)
{
    float NoL = clamp(dot(Material.Normal, LightDirection), -1, 1);
    float4 Ramp = RampTexture.SampleLevel(linearMipPointClamp, float2(NoL * 0.5 + 0.5, 0.5), 0);
    float ViewFill = RampTexture.SampleLevel(linearMipPointClamp,
        float2(dot(Material.Normal, Pixel.ViewAxis) * 0.5 + 0.5, 0.5), 0).a;
    float Weight = min(1.0, Ramp.a);
    float3 Horizontal = normalize(float3(Material.Normal.x, 0.00006103515625, Material.Normal.z));
    float3 Irradiance = GetCharacterIrradiance(Horizontal, GetKeyLightColor(),
        SkyTint, Weight);
    FCharacterMaterial Eye = Material;
    Eye.LitColor *= Tint;
    float3 Albedo = GetCharacterAlbedo(Eye, Ramp, ViewFill, Weight);
    float3 Specular = Highlight * (Irradiance * ((Weight * 0.5 + 0.5) * lerp(0.55, 1.0, Weight)));
    float3 Color = EnhanceCharacterHighlights(Irradiance * Albedo + Specular);
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        FCharacterLight Light = GetCharacterLight(Pixel, Index);
        if (Light.Attenuation <= 0.0001 || Light.Style.model == 3u) { continue; }
        if (Light.Style.model == 4u)
        {
            Color = lerp(Color, Light.Radiance, ApplyFlatLight(Light, Material.VertexNormal));
            continue;
        }
        FLocalLighting Local = EvaluateLocalLighting(Pixel, Material, Light, Albedo, false);
        Color += Local.Radiance * Local.Albedo;
    }
    return float4(Color, 1);
}
#endif
