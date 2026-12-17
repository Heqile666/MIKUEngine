// @domain Surface
Texture2D GridMap;
float4 GridTint = float4(0.22287723, 0.22287723, 0.22287723, 0.6); // @color @label("Grid tint")
float GridNear = 2; // @range(0, 100) @label("Near fade")
float GridFar = 120; // @range(0, 500) @label("Far fade")
float GridFadeWidth = 20; // @range(0.01, 200) @label("Fade width")
float CoverageCutoff = 0.049; // @range(0, 1) @label("Alpha cutoff")

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Depth = GetStudioViewDepth(Input.position);
    float Fade = saturate(Depth - GridNear) * saturate((GridFar - Depth) / GridFadeWidth);
    float Grid = GridMap.SampleBias(linearMipPointWrap, Input.uv1, -1).r;
    float4 Tint = Input.color * GridTint;
    float Opacity = saturate(Tint.a * Grid * Fade);
    clip(Opacity - CoverageCutoff);
    return float4(clamp(Tint.rgb, 0, 1000), Opacity);
}
