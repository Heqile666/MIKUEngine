// @domain Surface
// @vertexModifier ModifySurfaceVertex
Texture2D PanelMap; // @group("Backdrop") @default(baseColor)
Texture2D PanelNoise; // @default(gray)
Texture2D OpacityMask; // @default(gray)
float MaskStrength = 0; // @range(0, 1)
float2 PanelOffset = float2(0, 0);
float3 PanelTint = float3(1, 1, 1); // @color
float PanelOpacity = 1; // @range(0, 1)
float Desaturation = 0; // @range(0, 1)
float PatternContrast = 1; // @range(0.1, 3)
float Dissolve = 0; // @group("Dissolve") @range(-1, 1)
float DissolveScale = 2; // @range(0, 10)
float NoiseFloor = 0; // @range(0, 1)
float2 NoiseRotation = float2(1, 0);
float2 NoiseScale = float2(1, 1);
float2 NoiseOffset = float2(0, 0);
float FogHeight = 0; // @group("Atmosphere") @label("Base height (m)")

#include "../../Common/Surface/MaterialSampling.hlsli"
#include "HeightFog.hlsli"

// The source passes scattering and transmittance through a perspective
// interpolator. These materials do not otherwise read COLOR0.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = StageHeightFog(Input.worldPosition, FogHeight, 1);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float LOD = MaterialMipBias() - 1;
    float4 Panel = PanelMap.SampleLevel(anisotropicWrap, Input.uv + PanelOffset, LOD);
    float2 P = Input.uv - 0.5;
    float2 NoiseUV = float2(dot(P, NoiseRotation * float2(1, -1)), dot(P, NoiseRotation.yx)) + 0.5;
    float Noise = PanelNoise.SampleLevel(anisotropicWrap, NoiseUV * NoiseScale + NoiseOffset, LOD).b;
    float4 Mask = OpacityMask.SampleLevel(anisotropicWrap, Input.uv, LOD);
    Noise *= lerp(1, Mask.a, MaskStrength);
    float Value = saturate((lerp(Noise, 1, NoiseFloor) + 0.5) / 1.5);
    float Coverage = saturate(1 + Dissolve * (1 + DissolveScale) + Value * DissolveScale);
    float Opacity = lerp(1, Mask.r, MaskStrength);
    float Grey = dot(Panel.rgb, float3(0.3, 0.59, 0.11));
    float3 Pattern = lerp(Panel.rgb, Grey, Desaturation);
    float3 Color = pow(max(Pattern, 0), PatternContrast) * PanelTint;
    float4 Fog = Input.color;
    return SurfaceOutput(Color * Fog.a + Fog.rgb, Panel.a * PanelOpacity * Opacity * Coverage);
}
