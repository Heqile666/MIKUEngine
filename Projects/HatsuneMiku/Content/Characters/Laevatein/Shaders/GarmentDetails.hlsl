// @domain Surface
Texture2D EdgeEmission; // @default(black) @group("Textures")
Texture2D EdgePattern; // @default(black)
Texture2D SpecularRamp;
Texture2D SurfaceProperties; // @default(gray)
Texture2D EmissiveMap; // @default(black)
Texture2D DiffuseRamp;
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap; // @default(baseColor)
TextureCube EnvironmentMap;
float ShadowLevel = 0.5; // @group("Shade") @range(0, 1) @label("Shadow level")
#include "ClothingEmissionParameters.hlsli" // @parameters

#include "SurfaceParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

#include "SurfaceShading.hlsli"

#include "ClothingEmission.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    float4 Base = BaseColorMap.SampleBias(linearMipPointWrap, Input.uv, -1) * draw.baseColorFactor;
    float4 Properties = SurfaceProperties.SampleBias(linearMipPointWrap, Input.uv, -1);
    float3 Normal = GetSurfaceNormal(Input, bFrontFace, NormalMap, NormalStrength);
    float3 Shade = Base.rgb * ShadowLevel;
    float3 Emission = GetClothingEmission(Input, false);
    return ShadeSurface(Input, bFrontFace, false, LightingPivot, Base, Shade, Emission,
                        Normal, Properties, DiffuseRamp, SpecularRamp, EnvironmentMap);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    return EncodeCharacterNormal(GetSurfaceNormal(Input, bFrontFace, NormalMap, NormalStrength), 0);
}
