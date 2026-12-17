// @domain Surface
float Progress = 0.0; // @range(0, 1)
Texture2D Mask;
float3 EdgeColor = float3(1.0, 0.32, 0.06); // @color @label("Edge color")

// A smooth noise field makes Progress useful even with the default white mask.
float DissolveHash(float2 cell)
{
    return frac(sin(dot(cell, float2(12.9898, 78.233))) * 43758.5453);
}

float DissolveNoise(float2 uv)
{
    float2 cell = floor(uv);
    float2 t = smoothstep(0.0, 1.0, frac(uv));
    float low = lerp(DissolveHash(cell), DissolveHash(cell + float2(1, 0)), t.x);
    float high = lerp(DissolveHash(cell + float2(0, 1)), DissolveHash(cell + 1), t.x);
    return lerp(low, high, t.y);
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 base = SampleSurface(input);
    float progress = saturate(Progress);
    float mask = Mask.Sample(linearWrap, input.uv).r;
    float remaining = mask * DissolveNoise(input.uv * 32.0) - progress;
    clip(remaining);
    float edge = progress > 0.0 ? 1.0 - smoothstep(0.0, 0.045, remaining) : 0.0;
    return SurfaceOutput(lerp(base.rgb, EdgeColor, edge), base.a);
}
