// @domain Surface
Texture2D SpecularRamp; // @group("Textures")
Texture2D SurfaceProperties; // @default(gray)
Texture2D DiffuseRamp;
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap; // @default(baseColor)
TextureCube EnvironmentMap;
float ShadowLevel = 0.5; // @group("Shade") @range(0, 1) @label("Shadow level")
float VelvetWidth = 0.765; // @group("Velvet") @range(0.001, 1) @label("Rim width")
float VelvetIntensity = 2.49; // @range(0, 10) @label("Rim intensity")
float3 VelvetTint = float3(0.19533129, 0.018207679, 0.018207679); // @color @label("Rim tint")
float OpacityScale = 1; // @range(0, 2) @label("Opacity")

#include "SurfaceParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

#include "SurfaceShading.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    float4 Base = BaseColorMap.SampleBias(linearMipPointWrap, Input.uv, -1) * draw.baseColorFactor;
    float4 Properties = SurfaceProperties.SampleBias(linearMipPointWrap, Input.uv, -1);
    float3 Normal = GetSurfaceNormal(Input, bFrontFace, NormalMap, NormalStrength);
    float3 Shade = Base.rgb * ShadowLevel;
    float3 Emission = 0;
    float4 Color = ShadeSurface(Input, bFrontFace, true, LightingPivot, Base, Shade, Emission,
                        Normal, Properties, DiffuseRamp, SpecularRamp, EnvironmentMap);
    float3 ViewDirection = GetStudioViewDirection(GetStudioRelativePosition(Input.worldPosition));
    float Facing = saturate(dot(ViewDirection, Normal));
    float VelvetRim = smoothstep(1.0 - VelvetWidth, 1.0, 1.0 - Facing);
    Color.rgb += VelvetTint * VelvetRim * VelvetIntensity;
    Color.a = saturate(Color.a * OpacityScale);
    return Color;
}

void ShadowDepthPSMain(VertexOutput Input)
{
    float Opacity = BaseColorMap.SampleBias(linearMipPointWrap, Input.uv, -1).a * draw.baseColorFactor.a * OpacityScale;
    float Threshold = frac(52.982918 * frac(dot(Input.position.xy, float2(0.06711056, 0.00583715))));
    clip(sqrt(saturate(Opacity)) - Threshold);
}
