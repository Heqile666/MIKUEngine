#ifndef SKY_PARTICLE_SHADING_INCLUDED
#define SKY_PARTICLE_SHADING_INCLUDED
#include "../../Common/Surface/SurfaceView.hlsli"
#include "../../Common/Surface/MaterialSampling.hlsli"
#include "HeightFog.hlsli"

// The source passes scattering and transmittance through a perspective
// interpolator. These materials do not otherwise read COLOR0.
void ApplyParticleFog(inout VertexOutput Input)
{
    Input.color = StageHeightFog(Input.worldPosition, FogHeight, 1);
}

float3 MaskCurve(float3 Mask, float3 Curve)
{
    float3 Positive = Mask > 2.98023224e-8;
    float3 Value = min(60000, exp2(log2(max(Mask, 2.98023224e-8)) * Curve.x));
    return Positive * Value * Curve.y + Mask * Curve.z;
}

float4 ShadeParticleMasks(float2 UV, float4 Tint, float4 Parameters, float LOD)
{
    float2 Offset = (WarpNormal.SampleLevel(linearWrap, UV, LOD).rg - 0.5) * (Warp * Parameters.y);
    float4 Ramp = Gradient.SampleLevel(linearWrap, UV * GradientScale + GradientOffset, LOD);
    float4 Channels = ShapeMask.SampleLevel(linearWrap, UV + Parameters.zw + ShapeWarp * Offset, LOD);
    float Shape = dot(Channels, ShapeChannels);
    float4 Cell = Cells.SampleLevel(linearWrap, UV * CellScale + CellOffset + CellWarp * Offset, LOD);
    float3 Base = lerp(Cell.rgb, dot(Cell.rgb, float3(0.3, 0.59, 0.11)), CellGrayscale);
    float3 Color = lerp(MaskCurve(Base, CellCurve) * CellColor, 1, CellLift);
    float3 Radiance = MaskCurve(Shape.xxx, ShapeCurve) * Color * Tint.rgb;
    float Noise = Detail.SampleLevel(linearWrap, UV * DetailScale, LOD).r;
    float Threshold = saturate((lerp(Noise, Ramp.a, GradientWeight) + 0.5) * (2.0 / 3.0));
    float Coverage = saturate(Parameters.x * (1 + Contrast) - Contrast * (1 - Threshold));
    float Alpha = Shape * lerp(Cell.a, 1, CellLift) * Coverage;
    Alpha *= lerp(1, Ramp.r, GradientOpacity);
    return float4(min(10000, max(0, Radiance)), Tint.a * AlphaScale * Alpha);
}

float4 ShadeSkyParticle(VertexOutput Input, float2 UV, float4 Tint, float4 Parameters)
{
    float4 Result = ShadeParticleMasks(UV, Tint, Parameters, MaterialMipBias() - 1);
    float Alpha = Result.a;
    ViewUniforms View = GetViewUniforms();
    float Z = dot(View.cameraPosition.xyz - Input.worldPosition, View.worldToView[2].xyz);
    Alpha *= 1 - saturate((1 - abs(Z) / max(1e-5, NearFade)) / 0.9);
    if (scenePass.sceneDepthTextureIndex != 0xffffffffu && IntersectionFade > 0)
    {
        Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
        float D = Depth.Load(int3(Input.position.xy, 0));
        if (D > 0) { Alpha *= saturate((SurfaceViewDepth(D) - Z) / IntersectionFade); }
    }
    float4 Fog = Input.color;
    return SurfaceOutput(Fog.rgb + Result.rgb * Fog.a, saturate(Alpha));
}
#endif
