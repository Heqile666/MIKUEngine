// @domain Surface
// @vertexModifier ModifySurfaceVertex
Texture2D ColorMap; // @group("Cloud ribbons")
Texture2D CellNoise;
Texture2D SoftNoise;
Texture2D DensityNoise;
Texture2D GradientLUT;
float3 EmissionTint = float3(0.34369, 0.1597, 1); // @color
float Emission = 10; // @range(0, 64)
float Frequency = 128; // @range(1, 512)
float Sharpness = 10; // @range(1, 20)
float Warp = 0.05; // @range(0, 0.2)
float CloudPower = 1; // @range(0.1, 8)
float PhaseSeconds = 0;
float FogHeight = 0; // @group("Atmosphere") @label("Base height (m)")
float2 CellScale = float2(2.0617, 2.2161); // @group("Advection")
float2 CellDrift = float2(0.0128, 0.0292);
float2 SoftScale = float2(2.2111, 2.0205);
float2 SoftDrift = float2(0.1012, -0.0703);
float2 DistortionScale = float2(3.7675, 1.8291);
float2 DistortionDrift = float2(0.01, 0.01);
float MipBias = 0; // @range(-3, 1)

#include "../../Common/Surface/MaterialSampling.hlsli"
#include "Lighting/HeightFog.hlsli"

// The source passes scattering and transmittance through a perspective
// interpolator. These materials do not otherwise read COLOR0.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = StageHeightFog(Input.worldPosition, FogHeight, 1);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float2 UV = Input.uv;
    float Time = GetViewUniforms().worldTimeSeconds + PhaseSeconds;
    float2 Centered = UV - 0.5;
    float Cell = CellNoise.SampleBias(linearWrap, 0.5 + Centered * CellScale + Time * CellDrift, MaterialMipBias() + MipBias).r;
    float Soft = SoftNoise.SampleBias(linearWrap, 0.5 + Centered * SoftScale + Time * SoftDrift, MaterialMipBias() + MipBias).r;
    float Density = DensityNoise.SampleBias(linearWrap, 0.5 + Centered * DistortionScale + Time * DistortionDrift, MaterialMipBias() + MipBias).r;
    float Wave = frac((UV.y + (2 * Density - 1) * Warp) * Frequency);
    float Stripe = saturate(1 - abs(Wave - 0.5) * 2);
    float Weight = pow(Stripe, Sharpness) * pow(saturate(Cell * Soft), CloudPower);
    float3 Tint = ColorMap.SampleBias(linearWrap, UV, MaterialMipBias() + MipBias).rgb * EmissionTint;
    float Fade = GradientLUT.Sample(linearClamp, float2(UV.x, 0.25)).a;
    // In the source vertex fog, RGB is scattered radiance and A is transmission.
    float4 Fog = Input.color;
    float3 Radiance = Fog.rgb + Tint * (Weight * Emission * Fog.a);
    return SurfaceOutput(Radiance, saturate(Fade * Weight));
}
