// @domain Surface
// @instanceData
float4 ParticleState = float4(0, 0, 1, 0);
// @instanceData
float4 ParticleTint = float4(1, 1, 1, 1);
// @instanceData
float4 AtlasRect = float4(0, 0, 1, 1);

Texture2D BubbleAtlas; // @group("Bubble particles")
float Emission = 15; // @range(0, 30)

#include "../../../Shaders/Common/Surface/MaterialSampling.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    // The selected subimage uses its own UV rectangle. The source material
    // zeros the flow and second-frame weights, leaving one explicit LOD read.
    float2 UV = AtlasRect.xy + Input.uv * AtlasRect.zw;
    float3 Sample = BubbleAtlas.SampleLevel(anisotropicWrap, UV, MaterialMipBias() - 1).rgb;
    float3 Radiance = min(60000, Sample) * Emission;
    float Coverage = Radiance.r * ParticleTint.a * ParticleState.z;
    return SurfaceOutput(min(10000, ParticleTint.rgb * Radiance), saturate(Coverage));
}
