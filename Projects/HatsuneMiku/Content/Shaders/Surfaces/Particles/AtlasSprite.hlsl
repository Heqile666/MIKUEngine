// @domain Surface
// @instanceData
float4 ParticleState = float4(0, 0, 1, 0);
// @instanceData
float4 ParticleTint = float4(1, 1, 1, 1);
// @instanceData
float FirstFrame = 0;
// @instanceData
float3 Erosion = float3(0, 1, 0); // Strength, scroll rate and source phase.

Texture2D SpriteAtlas; // @group("Sprite")
float2 AtlasGrid = float2(1, 1); // @label("Columns and rows")
float FramesPerSecond = 0; // @range(0, 120)
float RandomStart = 0; // @range(0, 1)
float RedChannelMask = 0; // @range(0, 1) @label("Use red as coverage")
float3 Tint = float3(1, 1, 1); // @color
float Intensity = 1; // @range(0, 8)
float Opacity = 1; // @range(0, 2)
float EdgeSoftness = 0.03; // @range(0, 0.5)
float IntersectionFade = 0.04; // @range(0, 0.5) @label("Soft particle distance (m)")

Texture2D DetailAtlas; // @group("Detail and emission")
float DetailWeight = 0; // @range(0, 1)
float3 CoreTint = float3(1, 1, 1); // @color
float CoreIntensity = 0; // @range(0, 4)
float EmissionPower = 0; // @group("Flipbook emission") @range(0, 8) @label("Luminance exponent (0 disables)")
float MipBias = 0; // @range(-3, 1)
Texture2D FlowNoise; // @group("Erosion") @default(gray)
Texture2D CellNoise; // @default(gray)
float2 NoiseScale = float2(0.5, 1);
float2 NoiseDrift = float2(0.1, 1);
float2 FlowStrength = float2(0.15, 0.1);
float ErosionWidth = 0; // @range(0, 1)
float VerticalFade = 0; // @range(0, 1)
float PhaseSeconds = 0;
float Flicker = 0; // @range(0, 1)
float FlickerRate = 1; // @range(0, 10)

#include "../../Common/Surface/SurfaceView.hlsli"

float2 CellUV(float2 UV, float2 Grid, float Frame, float2 Padding)
{
    float Row = floor(Frame / Grid.x);
    float2 Cell = float2(Frame - Row * Grid.x, Row);
    return (Cell + clamp(UV, Padding, 1 - Padding)) / Grid;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float2 Grid = max(round(AtlasGrid), 1);
    float Count = Grid.x * Grid.y;
    float Seconds = ParticleState.x;
    float Random = ParticleState.w;
    float Frame = FirstFrame + Seconds * FramesPerSecond + floor(Random * Count * RandomStart);
    Frame -= floor(Frame / Count) * Count;
    float Index = floor(Frame);
    float Next = Index + 1 < Count ? Index + 1 : 0;
    uint Width, Height;
    SpriteAtlas.GetDimensions(Width, Height);
    float2 Padding = min(0.5, 0.5 * Grid / max(float2(Width, Height), 1));
    float2 UV = CellUV(Input.uv, Grid, Index, Padding);
    float2 NextUV = CellUV(Input.uv, Grid, Next, Padding);
    float4 Sprite = SpriteAtlas.SampleBias(linearClamp, UV, MipBias);
    if (FramesPerSecond > 0 && Count > 1)
    {
        Sprite = lerp(Sprite, SpriteAtlas.SampleBias(linearClamp, NextUV, MipBias), frac(Frame));
    }
    float Mask = lerp(Sprite.a, Sprite.r, RedChannelMask);
    float3 Albedo = lerp(Sprite.rgb, float3(1, 1, 1), RedChannelMask);
    if (DetailWeight > 0)
    {
        float Detail = lerp(DetailAtlas.Sample(linearClamp, UV).a, DetailAtlas.Sample(linearClamp, NextUV).a, frac(Frame));
        Mask = lerp(Mask, Detail, DetailWeight);
    }
    float2 Border = min(Input.uv, 1 - Input.uv);
    float Coverage = EdgeSoftness > 0 ? smoothstep(0, max(EdgeSoftness, 0.0001), min(Border.x, Border.y)) : 1;
    float Gap;
    if (IntersectionFade > 0 && GetOpaqueSeparation(Input, GetSurfaceViewDirection(Input.worldPosition), Gap))
    {
        Coverage *= smoothstep(0, IntersectionFade, Gap);
    }
    float Pulse = 1 + Flicker * sin(6.2831853 * (Seconds * FlickerRate + Random));
    float3 Color = Albedo * Tint * ParticleTint.rgb + CoreTint * CoreIntensity * smoothstep(0.16, 1, Mask);
    if (EmissionPower > 0)
    {
        float Luma = dot(Albedo, float3(0.3, 0.59, 0.11));
        Color = ParticleTint.rgb * Tint * 0.5 * (Luma + CoreTint * CoreIntensity * pow(max(Luma, 0), EmissionPower));
    }
    if (ErosionWidth > 0)
    {
        float Clock = GetViewUniforms().worldTimeSeconds + PhaseSeconds;
        float2 Flow = FlowNoise.SampleBias(linearWrap, Input.uv * float2(1, 0.5) + Clock * float2(0.1, -0.2), MipBias).rg;
        float2 Offset = frac(Clock * round(120 * Erosion.y * NoiseDrift) / 120);
        float2 NoiseUV = (Input.uv + Erosion.z + Flow * FlowStrength) * NoiseScale + Offset;
        float Cell = CellNoise.SampleBias(linearWrap, NoiseUV, MipBias).g;
        float Density = lerp(Cell, max(Cell, Input.uv.y), VerticalFade);
        float Threshold = 1 - Erosion.x * (2 + ErosionWidth - Erosion.x);
        Coverage *= smoothstep(Threshold, Threshold + ErosionWidth, Density);
        Coverage *= 1 - smoothstep(0.4, 0.85, Input.uv.y);
    }
    float Alpha = Mask * Coverage * ParticleState.z * ParticleTint.a * Opacity;
    return SurfaceOutput(Color * Intensity * Pulse, saturate(Alpha));
}
