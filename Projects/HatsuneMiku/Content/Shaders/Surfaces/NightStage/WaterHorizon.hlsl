// @domain Surface
// @vertexModifier ModifySurfaceVertex
Texture2D Iridescence; // @group("Distant water")
Texture2D BasePattern;
Texture2D NormalMap; // @default(normal)
Texture2D Caustics;
Texture2D CloudNoise;
Texture2D FoamNoise;
Texture2D SoftNoise;
Texture2D CellNoise;
Texture2D GrainNoise;
Texture2D ContrastNoise;
Texture2D SpeckleMask;
float3 WorldOffset = float3(0, 0, 0);
float3 SkyIrradiance = float3(1.0267202, 0.9616301, 1.1140846); // @color
float3 HorizonTint = float3(0.026569, 0.033554, 0.071181); // @color
float PhaseSeconds = 0;
float FogHeight = 0; // @label("Base height (m)")
float MipBias = 0; // @range(-3, 1)

#include "../../Common/Surface/SurfaceView.hlsli"
#include "../../Common/Surface/MaterialSampling.hlsli"
#include "HeightFog.hlsli"

// The source vertex shader computes height fog before interpolation.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = StageHeightFog(Input.worldPosition, FogHeight, 1);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Time = GetViewUniforms().worldTimeSeconds + PhaseSeconds;
    float2 P = Input.uv - 0.5;
    float2 UV = abs((Input.worldPosition.xz + WorldOffset.xz) / 200 + 0.5) - 0.5;
    float2 BaseUV = 0.5 + UV * float2(58.299, 23.836);
    float2 WaveUV = 0.5 + UV * float2(658.76, 36.602) + Time * float2(0.25415, 1);
    float3 Iridescent = Iridescence.SampleBias(linearWrap, P * float2(10, 2) + 0.5 + Time * float2(0.0064, 0.0384), MaterialMipBias() + MipBias).rgb;
    float3 Tint = HorizonTint + 0.014667 * Iridescent;
    float3 Pattern = BasePattern.SampleBias(linearWrap, BaseUV, MaterialMipBias() + MipBias).rgb;
    float2 XY = NormalMap.SampleBias(linearWrap, BaseUV, MaterialMipBias() + MipBias).rg * 2 - 1;
    float3 T = Input.tangent.xyz;
    float3 B = cross(Input.normal, T) * Input.tangent.w;
    float3 N = (Input.normal + T * XY.x + B * XY.y) * 0.1;
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 L = normalize(mul(SkyIrradiance, (float3x3)GetViewUniforms().worldToReference));
    float Diffuse = (dot(L, N) + 1) * 0.5;
    float Specular = pow(saturate(dot(N, normalize(L + V))), 12.437);
    float3 Lit = Specular + 0.15 * Pattern * lerp(float3(0.01391, 0.057429, 0.61632), 0.94965, Diffuse);

    float3 Grain = GrainNoise.SampleBias(linearWrap, 0.5 + 200 * UV, MaterialMipBias() + MipBias).rgb;
    float Average = dot(Grain, 1.0 / 3.0);
    float Angle = 0.43088 * 6.2831853 * Time;
    float3 Glitter = Average - 0.5 + (Grain - Average) * cos(Angle) + (Grain.zxy - Grain.yzx) * (sin(Angle) * 0.57735);
    float Contrast = ContrastNoise.SampleBias(linearWrap, 0.5 + 25 * UV, MaterialMipBias() + MipBias).r;
    float2 Flecks = SpeckleMask.SampleBias(linearWrap, 0.5 + 500 * UV, MaterialMipBias() + MipBias).br;
    float Shine = saturate(dot(Glitter * rsqrt(max(1e-12, dot(Glitter, Glitter))), mul((float3x3)GetViewUniforms().worldToReference, V)));
    float Glint = Shine * Contrast * pow(saturate(Diffuse), 23.776);
    float Range = length(Input.worldPosition - GetViewUniforms().cameraPosition.xyz);
    Glint = Range < 1 / 0.18708 ? max(Glint, dot(saturate(Flecks * Glint), 1)) : 0;
    Lit = lerp(Lit, float3(0.096729, 0.089384, 0.47743) * Glint, saturate(Glint));

    float Cloud = CloudNoise.SampleBias(linearWrap, WaveUV, MaterialMipBias() + MipBias).r;
    float Crest = Caustics.SampleBias(linearWrap, WaveUV, MaterialMipBias() + MipBias).r;
    float3 Caustic = Lit * (5 * pow(Crest, 0.4) * pow(Cloud, 1.0755)) * float3(0.001577, 0.02774, 0.25521);
    float Y = Input.uv.y;
    float Fade = smoothstep(0.01472, 0.30144, 1 - Y);
    Lit += Fade * lerp(float3(0.000187, 0.000444, 0.001736), Caustic, smoothstep(0.42478, 0.48478, Y));
    float Foam = FoamNoise.SampleBias(linearWrap, Input.uv, MaterialMipBias() + MipBias).r;
    float Shelf = smoothstep(1, 2, 3 * smoothstep(0.22241, 0.97505, Y) + pow(Foam, 0.09532));
    float Soft = SoftNoise.SampleBias(linearWrap, P * float2(-10, 2.5638) + 0.5 + Time * float2(0.0064, 0.0356), MaterialMipBias() + MipBias).r;
    float Cell = CellNoise.SampleBias(linearWrap, P * float2(8.6207, 3.7994) + 0.5 + Time * float2(0.0192, 0.1588), MaterialMipBias() + MipBias).r;
    float Waves = pow(Soft, 0.24106) * (Cell > 0 ? pow(Cell, -0.0576) : 0);
    float Layer = smoothstep(0.99642, 1.9964, 2.9964 * smoothstep(0.1942, 0.5642, Y) + Waves);
    float Alpha = (1 - smoothstep(0.568, 0.624, Y)) * max(lerp(Layer, 1, Shelf), 1 - Fade);
    float4 Fog = Input.color;
    return SurfaceOutput(lerp(Tint, Lit, Shelf) * Fog.a + Fog.rgb, Alpha);
}
