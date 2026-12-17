// @domain Surface
// @vertexModifier ModifySurfaceVertex
Texture2D FlameAtlas; // @group("Emissive strands")
Texture2D StrandMasks;
Texture2D GlowNoise;
float3 GlowTint = float3(1, 1, 1); // @color
float GlowOpacity = 1; // @range(0, 1)
float PhaseSeconds = 0;
float ShortLock = 0; // @range(0, 1) @label("Short lock profile")
float IntersectionFade = 0.01; // @range(0, 0.2) @label("Soft intersection (m)")
float FogHeight = 0; // @label("Height fog origin (m)")
// @vertexAttribute("CAPTURE_COLOR")
float4 StrandWeights = float4(1, 1, 0.5, 0.5);

#include "../../../Shaders/Common/Surface/SurfaceView.hlsli"
#include "../../../Shaders/Common/Surface/MaterialSampling.hlsli"
#include "../../../Shaders/Surfaces/NightStage/HeightFog.hlsli"

// The source vertex shader computes height fog before interpolation.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = StageHeightFog(Input.worldPosition, FogHeight, 1);
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    float3 Weight = Input.StrandWeights.rgb;
    float Clock = GetViewUniforms().worldTimeSeconds + PhaseSeconds;
    float Bias = MaterialMipBias();
    bool Short = ShortLock > 0.5;
    float2 FlowUV = Input.uv * (Short ? float2(10, 10) : float2(6, 3)) + (Weight.x * 0.9 + 0.1);
    float2 SwirlUV = Input.uv * (Short ? float2(10, 10) : float2(8, 5)) + (Weight.x * 1.6 + 0.4);
    float2 Noise = GlowNoise.SampleBias(anisotropicWrap, FlowUV - Clock * float2(Short ? 0.160000011 : 0.359999985, 0.56), Bias).rg;
    float Swirl = GlowNoise.SampleBias(anisotropicWrap, SwirlUV - Clock * float2(Short ? 0.160000011 : 0.320000023, 0.4), Bias).g;
    float2 Drift = Short ? float2(0.128000006, 0.320000023) : float2(0.256000012, 0.320000023);
    float Flicker = GlowNoise.SampleBias(anisotropicWrap, SwirlUV - Clock * Drift + (Short ? Swirl * 0.1 : 0), Bias).g;

    float U = Input.uv1.x;
    float V = Input.uv1.y;
    float Root = saturate(U * 10);
    float Strand = StrandMasks.SampleBias(anisotropicWrap, Input.uv + float2(0.003, 0), Bias).g;
    float WarpMask = Short ? Strand : pow(max(0, smoothstep(0.15, 0.4, U) * Strand), 0.4);
    float Warp = saturate(WarpMask * (0.05 + 0.95 * Root * saturate((1 - V) * 5)));
    float Scroll = Short ? 1.5344784 * Swirl - 0.480000019 * Noise.x : -0.821104 * Swirl - 0.52576643 * Noise.x;
    float Offset = Warp * Scroll * (1.02 - Weight.z * 0.019999981) * (Short ? 0.03 : 0.04);
    float2 UV = Input.uv + float2(Short ? 0.003 : 0.002, 0) + Offset;
    float Alpha = FlameAtlas.SampleBias(anisotropicWrap, UV, Bias).a;
    float Edge = saturate(Alpha - pow(Alpha, 4));
    float Core = (1 - Edge) * Alpha * saturate(U * 4);
    float Center = pow(saturate(Flicker * 2), 3) * pow(saturate(1 - abs(2 * V - 1)), 1.5);
    float Pulse = pow(max(0, 1.5 * (1 - U - Noise.g * 0.3)), Short ? 8 : 10);
    float3 Boost = saturate(smoothstep(0, 1, 1 - V) * (Short ? 1 : 1.517022)) *
        ((Short ? float3(0.8, 0.46223077, 0) : float3(0.4, 0.2550372, 0.11666681)) * Pulse + 1.5 * clamp(Pulse, 0.7, 1));
    float3 Flame = Short ?
        Center * float3(3, 0.669626, 0) + 0.7 * (float3(3, 1.067389, 0.296875) +
            Edge * float3(30, 3.268325, 0) + Core * float3(10, 2.203535, 1.666667)) :
        Center * float3(5, 4.317521, 0.234375) + 0.7 * (float3(3, 2.117322, 1.140625) +
            Edge * float3(150, 16.3416, 0) + Core * float3(10, 1.632813, 1.5625));
    float3 RootColor = lerp(float3(1, 0.303887, 0.09375), float3(10, 0.067725, 0), pow(saturate(V * 0.5), 3));
    float3 Color = (Short ? Boost * Flame * 0.1 : lerp(RootColor, Boost * Flame * 0.08, 0.75)) * (0.8 + Weight.z * 0.2);
    float Accent = abs(Weight.y - 0.5) <= 0.1 ? 1 : 0;
    float3 Tint = Short ? float3(10, 0, 0) : float3(1, 0.078669, 0);
    Color = lerp(Color, 0.25 * Color + 0.5 * Tint, Weight.y);
    Color = lerp(Color, Short ? Tint : float3(8, 1.666667, 0.4), Accent * 0.25);

    float3 View = GetSurfaceViewDirection(Input.worldPosition);
    float Coverage = Alpha * (0.55 + 0.149999976 * Weight.z) * (1 + 0.15 * Accent);
    Coverage *= saturate(pow(max(0, (Short ? 2.8 : 2) * V), Short ? 2.9 : 2)) * lerp(pow(saturate(V), 10), 1, Root);
    Coverage *= 1 - max(0.0001, 1 - saturate(dot(normalize(Input.normal), View) * (FrontFace ? 1.0 : -1.0))) * 0.8;
    float Gap;
    float Depth = 1;
    if (IntersectionFade > 0 && GetOpaqueSeparation(Input, View, Gap))
    {
        Depth = saturate(Gap * dot(View, GetViewUniforms().worldToView[2].xyz) / IntersectionFade);
    }
    if (Short) { Coverage *= 0.8 * (1.2 * Depth) * (1.2 * Depth); }
    else { Coverage *= 1.2 * Depth * (1 - 0.7 * (1 - smoothstep(0.1, 0.4, U)) * smoothstep(0.6, 0.7, V)); }
    float4 Fog = Input.color;
    return SurfaceOutput(Color * GlowTint * Fog.a + Fog.rgb, saturate(Coverage * GlowOpacity));
}
