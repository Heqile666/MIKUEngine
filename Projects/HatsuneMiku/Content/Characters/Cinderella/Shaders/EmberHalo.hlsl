// @domain Surface
// @vertexModifier ModifySurfaceVertex
// @instanceData
float4 ParticleState = float4(0, 0, 1, 0);
// @instanceData
float4 ParticleTint = float4(1, 1, 1, 1);
// @instanceData
float SourceRandom = 0;

Texture2D MaskMap; // @group("Halo")
Texture2D GlowNoise;
float PhaseSeconds = 0;
float FogHeight = 0;
float3 Tint = float3(0.661458, 0.295225, 0.203261); // @color
float Opacity = 0.4; // @range(0, 1)

#include "../../../Shaders/Common/Surface/SurfaceView.hlsli"
#include "../../../Shaders/Common/Surface/MaterialSampling.hlsli"
#include "../../../Shaders/Surfaces/NightStage/HeightFog.hlsli"

// The source vertex shader computes height fog before interpolation.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = StageHeightFog(Input.worldPosition, FogHeight, 1);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Bias = MaterialMipBias();
    float Clock = (GetViewUniforms().worldTimeSeconds + PhaseSeconds) * (0.8 + 0.4 * SourceRandom);
    float2 UV = Input.uv + 2 * SourceRandom - 1;
    float2 A = float2(-0.15, 0.35) * Clock + UV * float2(0.6, 0.4);
    float2 B = float2(-0.1, 0.5) * Clock + UV * float2(1, 0.5);
    float Warp = (0.7 * GlowNoise.SampleBias(anisotropicWrap, A, Bias).g -
        0.308311 * GlowNoise.SampleBias(anisotropicWrap, B, Bias).r) * 0.64 * 0.6;
    float Mask = MaskMap.SampleBias(anisotropicClamp, Input.uv + float2(-0.096, 0.168) + Warp, Bias).g;
    float Facing = abs(dot(normalize(Input.normal), GetSurfaceViewDirection(Input.worldPosition)));
    float View = 1.425 * (1 - sqrt(max(0.0001, 1 - Facing)));
    float Tail = 2 * (1 - Input.uv.y);
    float Alpha = saturate(View * View * ParticleTint.a * Mask * saturate(Tail * Tail) * Opacity);
    float4 Fog = Input.color;
    return SurfaceOutput(ParticleTint.rgb * Tint * 0.6 * 0.88 * Fog.a + Fog.rgb, Alpha);
}
