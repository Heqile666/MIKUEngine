// @domain Surface
Texture2D ShadowColorLUT; // @group("Textures")
Texture2D DiffuseRamp;
Texture2D BaseColorMap; // @default(baseColor)
float3 LashTint = float3(1, 1, 1); // @group("Eyelashes") @color @label("Lash tint")

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters
#include "../../../Shaders/Common/Character/HeadParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

#include "EyeShading.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    FCharacterPixel Pixel = GetCharacterPixel(Input, GetStudioRelativePosition(Input.worldPosition), LightingPivot);
    float3 Base = BaseColorMap.SampleBias(linearMipPointWrap, Input.uv, -1).rgb * draw.baseColorFactor.rgb * LashTint;
    FCharacterMaterial Material;
    Material.Normal = GetEyeVertexNormal(Input, bFrontFace);
    Material.VertexNormal = Material.Normal;
    Material.LitColor = Base * DiffuseReflectance;
    Material.ShadeColor = SampleCharacterColorLUT(ShadowColorLUT, Base) * DiffuseReflectance;
    Material.Occlusion = 1;
    float3 Direction = GetHeadLightDirection(GetStudioHeadBasis(Input, HeadBasisX, HeadBasisY, HeadBasisZ));
    return ShadeEye(Pixel, Material, 0, Direction, 1, DiffuseRamp);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    return EncodeCharacterNormal(GetEyeVertexNormal(Input, bFrontFace), 2);
}
