#ifndef LAEVATEIN_SURFACE_SHADING
#define LAEVATEIN_SURFACE_SHADING
#include "CharacterSpecular.hlsli"
#include "../../../Shaders/Common/Character/CharacterShadow.hlsli"

// Rational fit of the scale and bias of the split-sum environment BRDF.
float2 IntegrateEnvironmentBRDF(float NoV, float Roughness)
{
    float NoV2 = NoV * NoV;
    float NoV3 = NoV2 * NoV;
    float R2 = Roughness * Roughness;
    float2 R = float2(1, R2);
    float3 R6 = float3(1, R2, R2 * R2 * R2);
    float2 V = float2(1, NoV);
    float Scale = dot(mul(V, float2x2(0.0365463, 9.0632, 3.32707, -9.04756)), R);
    Scale /= dot(mul(float3(1, NoV2, NoV3), float3x3(1, 9.04401, 5.56589,
                                                    3.59685, -16.3174, 19.7886,
                                                    -1.36772, 9.22949, -20.2123)), R6);
    float Bias = dot(mul(V, float2x2(0.99044, 1.29678, -1.28514, -0.755907)), R);
    Bias /= dot(mul(float3(1, NoV, NoV3), float3x3(1, 20.3225, 121.563,
                                                  2.92338, -27.0302, 626.13,
                                                  59.4188, 222.592, 316.627)), R6);
    return float2(Scale, Bias);
}

float3 GetEnvironmentLighting(FCharacterPixel Pixel, FCharacterMaterial Material, FCharacterSpecular Specular,
                              float LightWeight, TextureCube<float4> Environment)
{
    float2 BRDF = IntegrateEnvironmentBRDF(Specular.NoV, Specular.Roughness);
    float3 SingleScatter = Specular.F0 * BRDF.x + BRDF.y;
    float Energy = BRDF.x + BRDF.y;
    float3 MultiScatter = Specular.F0 * ((1 - Energy) / Energy) * SingleScatter;
    float3 Direction = reflect(-Pixel.ViewDirection, Material.Normal);
    float Mip = 1.2 * log2(max(Specular.Roughness, 0.001)) + ReflectionMipBias;
    float3 Reflection = Environment.SampleLevel(linearMipPointClamp, Direction, Mip).rgb;
    float Gain = ReflectionStrength * lerp(0.55, 1.0, LightWeight);
    return Reflection * (SingleScatter + MultiScatter) * Gain * SkyTint;
}

float3 GetSurfaceKeyLight(FCharacterPixel Pixel, FCharacterMaterial Material, FCharacterDiffuse Diffuse,
                          Texture2D<float4> SpecularRamp, inout FCharacterSpecular Specular)
{
    float3 Key = GetKeyLightDirection();
    float3 ViewLight = NormalizeCharacterDirection(float3(Pixel.ViewAxis.x, Key.y, Pixel.ViewAxis.z));
    float3 H = normalize((Key + ViewLight * 2.0) + Pixel.ViewDirection * 3.0);
    float Distribution = GetGGXDistribution(dot(Material.Normal, H), Specular.Alpha);
    float MaxDistribution = min(rcp(Specular.Alpha * Specular.Alpha + 0.0001), 65504.0);
    float2 RampUV = float2(Distribution / MaxDistribution, Specular.Roughness * (1 - Specular.Metallic));
    Specular.Tint = Specular.F0 * SpecularRamp.SampleLevel(linearMipPointClamp, RampUV, 0).rgb;
    float3 Highlight = Specular.Tint * GetSpecularWeight(Distribution, Specular.NoV, Specular.Alpha);
    float Weight = Diffuse.LightWeight;
    float3 SpecularLight = Diffuse.Irradiance * ((Weight * 0.5 + 0.5) * lerp(0.55, 1.0, Weight));
    return EnhanceCharacterHighlights(Diffuse.Irradiance * Diffuse.Albedo + Highlight * SpecularLight);
}

float4 ShadeSurface(VertexOutput Input, bool bFrontFace, bool bTranslucent, float3 Pivot, float4 Base,
                    float3 ShadeColor, float3 Emission, float3 Normal, float4 Properties,
                    Texture2D<float4> DiffuseRamp, Texture2D<float4> SpecularRamp, TextureCube<float4> Environment)
{
    FCharacterPixel Pixel = GetCharacterPixel(Input, GetStudioRelativePosition(Input.worldPosition), Pivot);
    // Packed material channels are metal, specular, occlusion and smoothness.
    FCharacterSpecular Specular;
    Specular.Metallic = saturate(Properties.r * MetallicScale);
    Specular.F0 = lerp(0.04 * Properties.g, Base.rgb, Specular.Metallic) * SpecularScale;
    Specular.Roughness = saturate(1 - Properties.a + RoughnessBias);
    Specular.Alpha = max(Specular.Roughness * Specular.Roughness, 0.0078125);
    Specular.NoV = saturate(dot(Normal, Pixel.ViewDirection));
    Specular.Tint = 0;

    FCharacterMaterial Material;
    Material.Normal = Normal;
    Material.VertexNormal = normalize(GetStudioNormal(Input)) * (bFrontFace ? 1.0 : -1.0);
    float DiffuseWeight = DiffuseReflectance - Specular.Metallic * DiffuseReflectance;
    Material.LitColor = Base.rgb * DiffuseWeight;
    Material.ShadeColor = ShadeColor * DiffuseWeight * SurfaceShadowTint;
    Material.Occlusion = lerp(1.0, Properties.b, OcclusionStrength);
    float Shadow = bTranslucent ? SampleCharacterShadow(Pixel.WorldPosition, Material.VertexNormal, GetCharacterScreenPixel(Input))
                                : GetKeyShadow(Input);
    FCharacterDiffuse Diffuse = EvaluateCharacterDiffuse(Pixel, Material, DiffuseRamp, Shadow);
    float3 Color = GetSurfaceKeyLight(Pixel, Material, Diffuse, SpecularRamp, Specular) + Emission;
    Color += GetEnvironmentLighting(Pixel, Material, Specular, Diffuse.LightWeight, Environment);
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        FCharacterLight Light = GetCharacterLight(Pixel, Index);
        if (Light.Attenuation <= 0.0001) { continue; }
        if (Light.Style.model == 4u)
        {
            Color = lerp(Color, Light.Radiance, ApplyFlatLight(Light, Material.VertexNormal));
            continue;
        }
        FLocalLighting Local = EvaluateLocalLighting(Pixel, Material, Light, Diffuse.Albedo, false);
        float3 Highlight = GetLocalSpecular(Pixel, Material, Specular, Light);
        Color += Local.Radiance * Local.Albedo + Local.Radiance * Highlight * Local.NoL;
    }
    return float4(Color, bTranslucent ? Base.a : 1.0);
}
#endif
