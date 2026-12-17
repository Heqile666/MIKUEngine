// @domain Surface
Texture2D HairBaseColor; // @default(baseColor) @group("Textures")
Texture2D HairControl;
Texture2D HairNormalPairs; // @default(gray)
Texture2D StrandGrain; // @default(black)
Texture2D HairDiffuseRamp;
Texture2D HairSpecularRamp;
Texture2D HairCoverage;
float CoverageCutoff = 0.5; // @group("Coverage") @range(0, 1) @label("Alpha cutoff")

#include "../../../Shaders/Common/Character/HairParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters
#include "../../../Shaders/Common/Character/HeadParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"
#include "../../../Shaders/Common/Character/HairShading.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    float4 Base = HairBaseColor.SampleBias(linearMipPointWrap, Input.uv, -1) * draw.baseColorFactor;
    float4 Control = HairControl.SampleBias(linearMipPointWrap, Input.uv, -1);
    float4 NormalPairs = HairNormalPairs.SampleBias(linearMipPointWrap, Input.uv, -1);
    float2 GrainUV = Input.uv * GrainTiling + GrainOffset;
    float Grain = StrandGrain.Sample(linearMipPointWrap, GrainUV).r;
    float3x3 HeadBasis = GetStudioHeadBasis(Input, HeadBasisX, HeadBasisY, HeadBasisZ);
    float3 Position = GetStudioRelativePosition(Input.worldPosition);
    return ShadeHair(Input, bFrontFace, false, Position, GetStudioNormal(Input), GetStudioTangent(Input),
                     HeadBasis, LightingPivot, Base, Control, NormalPairs, Grain, HairDiffuseRamp, HairSpecularRamp);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    clip(HairCoverage.SampleBias(linearMipPointWrap, Input.uv, -1).r - CoverageCutoff);
    float2 NormalXY = HairNormalPairs.SampleBias(linearMipPointWrap, Input.uv, -1).xy;
    float3x3 Basis = GetTangentBasis(GetStudioNormal(Input), GetStudioTangent(Input));
    return EncodeCharacterNormal(GetCharacterNormal(NormalXY, Basis, bFrontFace), 3);
}
