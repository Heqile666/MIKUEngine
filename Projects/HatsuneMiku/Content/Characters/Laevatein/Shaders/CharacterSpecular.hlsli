#ifndef CHARACTER_SPECULAR_INCLUDED
#define CHARACTER_SPECULAR_INCLUDED
#include "../../../Shaders/Common/Character/CharacterDiffuse.hlsli"
#include "../../../Shaders/Common/Character/CharacterNormals.hlsli"

float3 GetSurfaceNormal(VertexOutput Input, bool bFrontFace, Texture2D<float4> NormalMap, float Strength)
{
    float4 Sample = NormalMap.SampleBias(linearMipPointWrap, Input.uv, -1);
    float3x3 Basis = GetTangentBasis(GetStudioNormal(Input), GetStudioTangent(Input));
    float2 Encoded = float2(Sample.a * Sample.r, Sample.g);
    return GetCharacterNormal(lerp(0.5, Encoded, Strength), Basis, bFrontFace);
}

struct FCharacterSpecular
{
    float3 Tint;
    float3 F0;
    float NoV;
    float Roughness;
    float Alpha;
    float Metallic;
};

float GetGGXDistribution(float NoH, float Alpha)
{
    float AlphaSquared = Alpha * Alpha;
    float Denominator = ((NoH * AlphaSquared - NoH) * NoH) + 1;
    Denominator *= Denominator;
    return AlphaSquared != Denominator ? AlphaSquared / Denominator : 1.0;
}

float GetSpecularWeight(float Distribution, float NoV, float Alpha)
{
    float Visibility = 0.5 / (2 * NoV + Alpha * ((1 + NoV) - NoV) + 0.0001);
    return clamp(Distribution * Visibility - 0.00006103515625, 0, 20);
}

float3 GetLocalSpecular(FCharacterPixel Pixel, FCharacterMaterial Material, FCharacterSpecular Specular, FCharacterLight Light)
{
    if (Light.Style.model == 3u) { return 0; }
    float Weight = 1;
    float Alpha = Specular.Alpha;
    if (Light.Style.model == 2u)
    {
        float Threshold = Light.Style.threshold;
        Weight = smoothstep(Threshold + 0.05, Threshold - 0.05, Specular.Roughness);
        if (Light.Style.materialMask != 0u) { Weight *= step(0.5, Specular.Metallic); }
        Alpha = lerp(Alpha, 0.01, Light.Style.albedoBlend);
    }
    float NoH = dot(Material.Normal, normalize(Light.Direction + Pixel.ViewDirection));
    return Specular.Tint * GetSpecularWeight(GetGGXDistribution(NoH, Alpha), Specular.NoV, Alpha) * Weight;
}

#endif
