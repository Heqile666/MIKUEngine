// @domain Surface
Texture2D MaskMap; // @group("Emissive ribbon")
Texture2D CloudNoise;
Texture2D GlowNoise;
float4 ParticleTint = float4(1, 1, 1, 1); // @color
float PhaseSeconds = 0;

#include "../../../Shaders/Common/Surface/SurfaceView.hlsli"
#include "../../../Shaders/Common/Surface/MaterialSampling.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Clock = GetViewUniforms().worldTimeSeconds + PhaseSeconds;
    float Bias = MaterialMipBias();
    float2 Flow = float2(-0.2, 1) * Clock;
    float2 UV = Input.uv + 0.264;
    float Density = saturate(0.5 + CloudNoise.SampleBias(anisotropicWrap,
        Input.uv * float2(2, 3.5) + frac(Clock * float2(0.1, 2)), Bias).g);
    float2 Base = GlowNoise.SampleBias(anisotropicWrap, UV * float2(2, 1) + Flow, Bias).rg;
    float2 Detail = GlowNoise.SampleBias(anisotropicWrap, UV * float2(1, 1.5) + Flow, Bias).rg;
    float Tail = saturate(pow(max(0, (1 - Input.uv.y) * 1.5), 2));
    float2 Drift = (2 * Detail + 0.45882 * Base) * 0.7;
    float2 MaskUV = Input.uv + lerp(float2(-0.024, 0.2), Drift, 0.05 + 0.15 * Tail);
    float3 Mask = MaskMap.SampleBias(anisotropicClamp, MaskUV, Bias).rgb * Tail;
    float3 Weight = Mask * 5 - (5 - 0.63708 * 6);
    float3 Edge = 1 - saturate(abs(Weight - 1));
    float3 Color = Edge * Mask * float3(8, 0.50854, 0) + ParticleTint.rgb * float3(1.5, 0.12606, 0)
        + saturate(Weight) * (1 - Edge) * 0.7 * float3(0.85417, 0.22794, 0);
    float3 View = GetSurfaceViewDirection(Input.worldPosition);
    float Coverage = 2 * Mask.r * ParticleTint.a * abs(dot(normalize(Input.normal), View));
    float Gap;
    if (GetOpaqueSeparation(Input, View, Gap))
    {
        Coverage *= saturate(Gap * dot(View, GetViewUniforms().worldToView[2].xyz) * 100);
    }
    return SurfaceOutput(Color * (Density * 0.03 * 0.94), saturate(Coverage));
}
