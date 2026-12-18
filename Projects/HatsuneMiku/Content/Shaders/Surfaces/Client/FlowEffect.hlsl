// @domain Surface
Texture2D DistortionMap; // @default(gray)
Texture2D FlowMap;
Texture2D OpacityMap;
// @vertexAttribute("UE_COLOR_0")
float4 VertexWeights = float4(1, 1, 1, 1);
float4 FlowMotion = float4(1, 2, 0.08, -0.36); // @group("Flow") @label("Tiling and velocity")
float4 DistortionMotion = float4(2, 1, 0.12, 0.18);
float4 MaskMotion = float4(1, 1, 0, -0.08);
float2 DistortionStrength = float2(0.08, 0.04);
float Rotation = 0; // @range(0, 1)
float PolarBlend = 0; // @range(0, 1)
float3 EmissionTint = float3(1, 1, 1); // @color
float3 EdgeTint = float3(1, 1, 1); // @color
float Opacity = 1.8; // @group("Coverage") @range(0, 4)
float MaskPower = 1; // @range(0.1, 4)
float EdgeWidth = 0.1; // @range(0.001, 1)

// The client program quantizes panning speeds to a 120 second cycle.
float2 MovingUV(float2 uv, float4 motion)
{
    float cycle = frac(GetViewUniforms().worldTimeSeconds / 120.0);
    return uv * motion.xy + frac(round(motion.zw * 120.0) * cycle);
}

float2 FlowUV(float2 uv)
{
    float2 xy = uv - 0.5;
    float s, c;
    sincos(Rotation * 6.2831853, s, c);
    float2 rotated = float2(c * xy.x - s * xy.y, s * xy.x + c * xy.y) + 0.5;
    if (PolarBlend <= 0) { return rotated; }
    float radius = length(xy);
    float angle = radius > 0 ? atan2(xy.y, xy.x) : 0;
    return lerp(rotated, float2(frac(angle / 6.2831853), radius * 2), PolarBlend);
}

float2 FlowOffset(float2 uv)
{
    return (DistortionMap.SampleLevel(linearWrap, MovingUV(uv, DistortionMotion), 0).rg - 0.5) * DistortionStrength;
}

float GetMaterialCoverage(VertexOutput input)
{
    float2 uv = MovingUV(input.uv, MaskMotion) + FlowOffset(input.uv);
    float mask = OpacityMap.SampleLevel(linearWrap, uv, 0).r;
    return pow(saturate(mask), MaskPower) * input.VertexWeights.a * Opacity - draw.alphaThreshold;
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float2 uv = MovingUV(FlowUV(input.uv), FlowMotion) + FlowOffset(input.uv);
    float3 flow = FlowMap.Sample(linearWrap, uv).rgb;
    float edge = 1 - smoothstep(0, EdgeWidth, GetMaterialCoverage(input));
    return SurfaceOutput(lerp(flow * EmissionTint, EdgeTint, edge), 1);
}
