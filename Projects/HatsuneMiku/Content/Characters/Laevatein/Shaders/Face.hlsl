// @domain Surface
Texture2D ShadowColorLUT; // @group("Textures")
Texture2D FaceMask;
Texture2D FaceShadowMap;
Texture2D HighlightMap; // @default(black)
Texture2D DiffuseRamp;
Texture2D BaseColorMap; // @default(baseColor)
float Roughness = 1; // @group("Face") @range(0, 1)
float FaceShadowBias = 0; // @range(-0.5, 0.5) @label("Shadow threshold bias")
float EdgeTintStrength = 0.7; // @range(0, 1) @label("Grazing tint amount")
float FaceShadowStrength = 1; // @range(0, 1) @label("Shadow strength")
float2 HighlightOffset = float2(0.03, 0); // @label("Highlight offset")
float HighlightIntensity = 1; // @range(0, 8) @label("Highlight intensity")

#include "SkinParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters
#include "../../../Shaders/Common/Character/HeadParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

#include "SkinShading.hlsli"

// Mirror the signed distance field for the side facing the key light.
// RG controls the threshold, B turns the local normal and A shapes fill lights.
void EvaluateFaceShadow(float2 UV, float3x3 HeadBasis, float3 Normal, inout FSkinLighting Skin)
{
    float3 Key = GetKeyLightDirection();
    float3 HeadLight = GetHorizontalNormal(mul(Key, HeadBasis));
    bool bRight = HeadLight.x > 0;
    float2 ShadowUV = float2(bRight ? UV.x : 1 - UV.x, UV.y);
    float4 Field = FaceShadowMap.SampleLevel(linearMipPointClamp, ShadowUV, 0);
    float Turn = bRight ? Field.b * 2 - 1 : 1 - Field.b * 2;
    float3 HeadNormal = mul(HeadBasis, normalize(float3(Turn, 0.00006103515625, 1 - abs(Turn))));
    Skin.LocalNormal = normalize(lerp(NormalizeCharacterDirection(HeadNormal), Normal, Skin.NormalWeight));
    Skin.FaceContour = Field.a;
    float LightAngle = clamp(HeadLight.z, -1, 1) * 0.5;
    float Center = clamp(0.5 - LightAngle + FaceShadowBias, 0.001, 0.999);
    float FieldWeight = smoothstep(max(Center - (1 - Center), 0), min(Center + Center, 1), (Field.r + Field.g) * 0.5);
    float SignedLight = lerp(-1, 1, abs(-FieldWeight - LightAngle * ceil(LightAngle)));
    float NoL = lerp(SignedLight, clamp(dot(Normal, Key), -1, 1), Skin.NormalWeight);
    Skin.Ramp = DiffuseRamp.SampleLevel(linearMipPointClamp, float2(NoL * 0.5 + 0.5, 0.5), 0);
}

float3 GetFaceNormal(VertexOutput Input, bool bFrontFace)
{
    return normalize(GetStudioNormal(Input)) * (bFrontFace ? 1 : -1);
}

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    FCharacterPixel Pixel = GetCharacterPixel(Input, GetStudioRelativePosition(Input.worldPosition), LightingPivot);
    float3x3 HeadBasis = GetStudioHeadBasis(Input, HeadBasisX, HeadBasisY, HeadBasisZ);
    float Facing = normalize(NormalizeCharacterDirection(mul(Pixel.ViewAxis, HeadBasis)).xz).y;
    float4 Base = BaseColorMap.SampleBias(linearMipPointWrap, Input.uv, -1) * draw.baseColorFactor;
    float4 Mask = FaceMask.SampleBias(linearMipPointClamp, Input.uv, -1);
    float Tint = Mask.r * lerp(saturate(Facing + 0.5), 1.0, Mask.g) * lerp(1.0, EdgeTintStrength, Mask.b);
    FCharacterMaterial Material;
    Material.Normal = GetFaceNormal(Input, bFrontFace);
    Material.VertexNormal = Material.Normal;
    float NoV = saturate(dot(Material.Normal, Pixel.ViewDirection));
    Material.LitColor = GetSkinTint(Base.rgb, NoV, Tint) * DiffuseReflectance;
    Material.ShadeColor = SampleCharacterColorLUT(ShadowColorLUT, Base.rgb) * DiffuseReflectance;
    Material.Occlusion = Base.a;

    FSkinLighting Skin;
    Skin.Roughness = Roughness;
    Skin.Specular = SkinSpecular * Mask.g;
    Skin.AmbientNormal = normalize(lerp(Pixel.RadialNormal, GetHorizontalNormal(Material.Normal), Mask.g));
    Skin.NormalWeight = Mask.g;
    Skin.RimMask = Mask.a;
    Skin.FaceFront = smoothstep(0.9, 1, abs(Facing));
    float ReceiveShadow = max(Mask.g, Mask.b * smoothstep(0.75, 0.25, Facing));
    Skin.Shadow = lerp(1, GetKeyShadow(Input), ReceiveShadow * FaceShadowStrength);
    Skin.Fill = Base.a * lerp(1, Skin.Shadow, Mask.g);
    float2 HighlightUV = Input.uv + mul(Pixel.ViewDirection, HeadBasis).xy * HighlightOffset;
    Skin.Highlight = HighlightMap.SampleBias(linearMipPointWrap, HighlightUV, -1).rgb * HighlightIntensity;
    EvaluateFaceShadow(Input.uv, HeadBasis, Material.Normal, Skin);
    return ShadeSkin(Pixel, Material, Skin, true);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    return EncodeCharacterNormal(GetFaceNormal(Input, bFrontFace), 1);
}
