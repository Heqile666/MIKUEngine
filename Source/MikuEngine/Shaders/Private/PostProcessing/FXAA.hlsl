#include "Private/ScreenPass/ScreenPassCommon.hlsli"

float4 AntiAliasingPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    float2 pixel = passData.inverseSize;
    float3 center = source.SampleLevel(linearClamp, input.uv, 0).rgb;
    float3 nw = source.SampleLevel(linearClamp, input.uv + pixel * float2(-1, -1), 0).rgb;
    float3 ne = source.SampleLevel(linearClamp, input.uv + pixel * float2(1, -1), 0).rgb;
    float3 sw = source.SampleLevel(linearClamp, input.uv + pixel * float2(-1, 1), 0).rgb;
    float3 se = source.SampleLevel(linearClamp, input.uv + pixel * float2(1, 1), 0).rgb;
    const float3 weights = float3(0.299, 0.587, 0.114);
    float c = dot(center, weights), a = dot(nw, weights), b = dot(ne, weights);
    float d = dot(sw, weights), e = dot(se, weights);
    float minimum = min(c, min(min(a, b), min(d, e)));
    float maximum = max(c, max(max(a, b), max(d, e)));
    if (maximum - minimum < max(0.0312, maximum * 0.125)) { return float4(center, 1); }
    float2 direction = float2(-((a + b) - (d + e)), (a + d) - (b + e));
    float reduction = max((a + b + d + e) * (0.25 * 0.125), 1.0 / 128.0);
    direction = clamp(direction / (min(abs(direction.x), abs(direction.y)) + reduction), -8.0, 8.0) * pixel;
    float3 nearColor = 0.5 * (source.SampleLevel(linearClamp, input.uv + direction * (-1.0 / 6.0), 0).rgb
                           + source.SampleLevel(linearClamp, input.uv + direction * (1.0 / 6.0), 0).rgb);
    float3 wideColor = nearColor * 0.5 + 0.25 * (source.SampleLevel(linearClamp, input.uv - direction * 0.5, 0).rgb
                                              + source.SampleLevel(linearClamp, input.uv + direction * 0.5, 0).rgb);
    float wideLuma = dot(wideColor, weights);
    return float4(wideLuma < minimum || wideLuma > maximum ? nearColor : wideColor, 1);
}
