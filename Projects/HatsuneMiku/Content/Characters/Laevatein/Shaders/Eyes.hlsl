// @domain Surface
Texture2D CatchlightMap; // @default(black) @group("Textures")
Texture2D DiffuseRamp;
Texture2D IrisMap; // @default(baseColor)
float IrisRadius = 0.5; // @group("Iris") @range(0.05, 0.71) @label("Iris radius")
float IrisCurvature = 0.125; // @range(0, 1) @label("Curvature")
float ParallaxScale = 0.15; // @range(0, 0.5) @label("Parallax")
float ParallaxAspect = 0.25; // @range(0, 2) @label("Vertical parallax")
float3 ScleraTint = float3(3.4415908, 3.0091395, 2.8109329); // @color @label("Sclera tint")
float3 IrisTint = float3(0, 3.2831938, 16.94838); // @color @label("Iris tint")
float3 CatchlightTint = float3(1.2754714, 0.23824833, 0.73298275); // @group("Catchlight") @color @label("Tint")
float CatchlightIntensity = 1; // @range(0, 10) @label("Intensity")
float EyeShadowScale = 0.55; // @range(0, 1) @label("Shadow level")

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters
#include "../../../Shaders/Common/Character/HeadParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

#include "EyeShading.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    FCharacterPixel Pixel = GetCharacterPixel(Input, GetStudioRelativePosition(Input.worldPosition), LightingPivot);
    float3 Normal = GetStudioNormal(Input);
    float4 Tangent = GetStudioTangent(Input);
    float3x3 Basis = GetTangentBasis(Normal, Tangent);

    // UV describes a unit iris inside each eye tile. Fade parallax near its boundary.
    float2 EyeUV = frac(Input.uv);
    float2 Offset = EyeUV - 0.5;
    float RadiusSquared = dot(Offset, Offset);
    float Sclera = step(IrisRadius * IrisRadius, RadiusSquared);
    float3x3 ParallaxBasis = GetTangentBasis(Normal, float4(Tangent.xyz, Tangent.w > 0 ? 1 : -1));
    float2 ViewOffset = normalize(mul(ParallaxBasis * rcp(length(Normal)), Pixel.ViewDirection)).xy;
    float2 Parallax = ViewOffset * ParallaxScale * float2(1.0, ParallaxAspect)
                    * smoothstep(IrisRadius * IrisRadius, IrisRadius * IrisRadius * 0.2, RadiusSquared);
    float4 Base = IrisMap.SampleBias(linearMipPointWrap, Input.uv - Parallax, -1) * draw.baseColorFactor;
    float3 Cornea = DecodeNormalXY(EyeUV) * float3(-1, -1, 1);
    float3 Iris = lerp(Cornea * float3(-IrisCurvature, -IrisCurvature, 1), float3(0, 0, 1), Sclera);
    float3 Reflection = normalize(mul((float3x3)GetStudioWorldToView(), mul(Cornea, Basis)));
    float4 Glint = CatchlightMap.SampleBias(linearMipPointClamp, Reflection.xy * 0.5 + 0.5, -1);
    float3 Highlight = (Glint.rgb + CatchlightTint * Glint.a) * (1 - Sclera) * CatchlightIntensity;
    float3 Tint = lerp(1.0, ScleraTint, Sclera);
    Tint *= lerp(1.0, IrisTint, Base.a);

    FCharacterMaterial Material;
    Material.Normal = normalize(mul(Iris, Basis));
    Material.VertexNormal = GetEyeVertexNormal(Input, bFrontFace);
    Material.LitColor = Base.rgb * DiffuseReflectance;
    Material.ShadeColor = Base.rgb * EyeShadowScale * DiffuseReflectance;
    Material.Occlusion = 1;
    float3 Direction = GetHeadLightDirection(GetStudioHeadBasis(Input, HeadBasisX, HeadBasisY, HeadBasisZ));
    return ShadeEye(Pixel, Material, Highlight, Direction, Tint, DiffuseRamp);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    return EncodeCharacterNormal(GetEyeVertexNormal(Input, bFrontFace), 2);
}
