// @domain Surface
Texture2D SpecularRamp; // @group("Textures")
Texture2D ShadowColorLUT;
Texture2D SurfaceProperties; // @default(gray)
Texture2D EmissiveMap; // @default(black)
Texture2D DiffuseRamp;
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap; // @default(baseColor)
TextureCube EnvironmentMap;
float EmissionStrength = 4; // @group("Emission") @range(0, 32) @label("Emission strength")
float3 EmissionTint = float3(1, 1, 1); // @color @label("Emission tint")

#include "SurfaceParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

#include "SurfaceShading.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    float4 Base = BaseColorMap.SampleBias(linearMipPointWrap, Input.uv, -1) * draw.baseColorFactor;
    float4 Properties = SurfaceProperties.SampleBias(linearMipPointWrap, Input.uv, -1);
    float3 Normal = GetSurfaceNormal(Input, bFrontFace, NormalMap, NormalStrength);
    float3 Shade = SampleCharacterColorLUT(ShadowColorLUT, Base.rgb);
    float3 Emission = EmissiveMap.SampleBias(linearMipPointWrap, Input.uv, -1).rgb * EmissionStrength * EmissionTint;
    return ShadeSurface(Input, bFrontFace, false, LightingPivot, Base, Shade, Emission,
                        Normal, Properties, DiffuseRamp, SpecularRamp, EnvironmentMap);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    return EncodeCharacterNormal(GetSurfaceNormal(Input, bFrontFace, NormalMap, NormalStrength), 0);
}
