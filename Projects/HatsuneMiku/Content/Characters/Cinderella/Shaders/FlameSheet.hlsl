// @domain Surface
// @instanceData
float4 ParticleState = float4(0, 0, 1, 0);
// @instanceData
float4 ParticleTint = float4(1, 1, 1, 1);
// @instanceData
float FirstFrame = 0;
// @instanceData
float3 Erosion = float3(1, 1, 0);

Texture2D SpriteAtlas; // @group("Flipbook")
Texture2D CellNoise;
Texture2D FlowNoise;
float2 AtlasGrid = float2(8, 8);
float FramesPerSecond = 0; // @range(0, 120)
float3 Tint = float3(1, 1, 1); // @group("Radiance") @color
float EmissionPower = 3; // @range(1, 8)
float CoreIntensity = 3; // @range(0, 8)
float Opacity = 1; // @range(0, 1)
float IntersectionFade = 0.01; // @label("Soft intersection (m)") @range(0, 1)
float2 NoiseScale = float2(0.5, 1); // @group("Erosion")
float2 NoiseDrift = float2(0.1, 1);
float2 FlowStrength = float2(0.15, 0.1);
float ErosionWidth = 0.4; // @range(0.01, 1)
float VerticalFade = 1; // @range(0, 1)
float PhaseSeconds = 0;

#include "../../../Shaders/Common/Surface/SurfaceView.hlsli"
#include "../../../Shaders/Common/Surface/MaterialSampling.hlsli"

float2 FrameUV(float2 UV, float Frame, float2 Grid)
{
    float Row = floor(Frame / Grid.x);
    return (float2(Frame - Row * Grid.x, Row) + UV) / Grid;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Bias = MaterialMipBias();
    float2 Grid = max(1, AtlasGrid);
    float Frame = FirstFrame + ParticleState.x * FramesPerSecond;
    float2 UV = Input.uv;
    float4 A = SpriteAtlas.SampleBias(anisotropicWrap, FrameUV(UV, floor(Frame), Grid), Bias);
    float4 B = SpriteAtlas.SampleBias(anisotropicWrap, FrameUV(UV, floor(Frame) + 1, Grid), Bias);
    float4 Sheet = lerp(A, B, frac(Frame));
    float Luma = dot(Sheet.rgb, float3(0.3, 0.59, 0.11));
    float3 Color = ParticleTint.rgb * Tint * 0.5 * (Luma + CoreIntensity * pow(max(Luma, 0), EmissionPower));

    // The phase is periodic in 120 s and all scroll rates use integer cycles.
    float Clock = frac((GetViewUniforms().worldTimeSeconds + PhaseSeconds) / 120);
    float2 Flow = FlowNoise.SampleBias(anisotropicWrap, UV * float2(1, 0.5) + frac(Clock * float2(12, -24)), Bias).rg;
    float2 Drift = frac(Clock * round(120 * Erosion.y * NoiseDrift));
    float2 NoiseUV = (UV + Erosion.z + Flow * FlowStrength) * NoiseScale + Drift;
    float Noise = CellNoise.SampleBias(anisotropicWrap, NoiseUV, Bias).g;
    float Density = lerp(Noise, max(Noise, UV.y), VerticalFade);
    float Threshold = 1 - Erosion.x * (2 + ErosionWidth - Erosion.x);
    float Coverage = smoothstep(Threshold, Threshold + ErosionWidth, Density) * (1 - smoothstep(0.4, 0.85, UV.y));

    float3 View = GetSurfaceViewDirection(Input.worldPosition);
    float Gap;
    if (IntersectionFade > 0 && GetOpaqueSeparation(Input, View, Gap))
    {
        Coverage *= saturate(Gap * dot(View, GetViewUniforms().worldToView[2].xyz) / IntersectionFade);
    }
    return SurfaceOutput(min(10000, Color), saturate(ParticleTint.a * Sheet.a * Coverage * Opacity));
}
