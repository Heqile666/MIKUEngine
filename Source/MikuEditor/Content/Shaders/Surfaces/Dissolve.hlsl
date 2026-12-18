// @domain Surface
Texture2D BaseColorMap; // @srgb
// @vertexAttribute("DissolveWeight")
float DissolveWeight = 1.0;
// @primitiveData
float DissolveOffset = 0.0; // @range(-1, 1) @label("Dissolve offset")
// @instanceData
float3 InstanceTint = float3(1, 1, 1); // @color @label("Instance tint")

float Progress = 0.0; // @group("Dissolve") @range(0, 1)
Texture2D Mask;
float3 EdgeColor = float3(1.0, 0.32, 0.06); // @color @label("Edge color")
float NoiseScale = 32; // @range(0.1, 128) @label("Noise scale")
float EdgeWidth = 0.045; // @range(0.001, 0.5) @label("Edge width")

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

float DissolveProgress(VertexOutput input)
{
    return saturate(Progress + DissolveOffset) * saturate(input.DissolveWeight);
}

// Negative coverage discards the same fragment in color, depth and shadow passes.
float GetMaterialCoverage(VertexOutput input)
{
    float alpha = BaseColorMap.Sample(linearWrap, input.uv).a * draw.baseColorFactor.a;
    float mask = Mask.Sample(linearWrap, input.uv).r;
    return min(alpha - draw.alphaThreshold, mask * DissolveNoise(input.uv * NoiseScale) - DissolveProgress(input));
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 surface = SampleSurface(input, BaseColorMap);
    float remaining = GetMaterialCoverage(input);
    float edge = DissolveProgress(input) > 0.0 ? 1.0 - smoothstep(0.0, EdgeWidth, remaining) : 0.0;
    return SurfaceOutput(lerp(surface.rgb, EdgeColor, edge) * InstanceTint, surface.a);
}
