// @domain Surface
Texture2D ShadowColorLUT; // @group("Textures")
Texture2D DiffuseRamp;
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap; // @default(baseColor)
float NormalStrength = 1; // @group("Skin surface") @range(0, 2) @label("Normal strength")
float Roughness = 0.742; // @range(0, 1)
float EdgeTintStrength = 0.7; // @range(0, 1) @label("Grazing tint amount")

#include "SkinParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

#include "SkinShading.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    FCharacterPixel Pixel = GetCharacterPixel(Input, GetStudioRelativePosition(Input.worldPosition), LightingPivot);
    float4 Base = BaseColorMap.SampleBias(linearMipPointWrap, Input.uv, -1) * draw.baseColorFactor;
    FCharacterMaterial Material;
    Material.Normal = GetSurfaceNormal(Input, bFrontFace, NormalMap, NormalStrength);
    Material.VertexNormal = normalize(GetStudioNormal(Input)) * (bFrontFace ? 1 : -1);
    float NoV = saturate(dot(Material.Normal, Pixel.ViewDirection));
    Material.LitColor = GetSkinTint(Base.rgb, NoV, EdgeTintStrength) * DiffuseReflectance;
    Material.ShadeColor = SampleCharacterColorLUT(ShadowColorLUT, Base.rgb) * DiffuseReflectance;
    Material.Occlusion = Base.a;

    FSkinLighting Skin = (FSkinLighting)0;
    Skin.Roughness = Roughness;
    Skin.Specular = SkinSpecular;
    Skin.AmbientNormal = GetHorizontalNormal(Material.Normal);
    Skin.LocalNormal = Material.Normal;
    Skin.Shadow = GetKeyShadow(Input);
    Skin.Fill = Base.a * Skin.Shadow;
    float NoL = clamp(dot(Material.Normal, GetKeyLightDirection()), -1, 1);
    Skin.Ramp = DiffuseRamp.SampleLevel(linearMipPointClamp, float2(NoL * 0.5 + 0.5, 0.5), 0);
    return ShadeSkin(Pixel, Material, Skin, false);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    return EncodeCharacterNormal(GetSurfaceNormal(Input, bFrontFace, NormalMap, NormalStrength), 1);
}
