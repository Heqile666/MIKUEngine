#include "ScreenPassData.h"
ConstantBuffer<ScreenPassConstants> passData : register(b999);
SamplerState linearClamp : register(s104);

struct ScreenVertex
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};

ScreenVertex VSMain(uint id : SV_VertexID)
{
    float2 corner = float2((id << 1) & 2, id & 2);
    ScreenVertex result;
    result.position = float4(corner * 2.0 - 1.0, 0.0, 1.0);
    result.uv = float2(corner.x, 1.0 - corner.y);
    return result;
}

float4 SceneResolvePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    return float4(color.Load(int3(input.position.xy, 0)).rgb, 1);
}

float4 OutlinePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    Texture2D<float4> normals = ResourceDescriptorHeap[passData.normalIndex];
    float centerDepth = depth.SampleLevel(linearClamp, input.uv, 0);
    float4 centerNormal = normals.SampleLevel(linearClamp, input.uv, 0);
    float edge = 0.0;
    const float2 directions[4] = {float2(-1, 0), float2(1, 0), float2(0, -1), float2(0, 1)};
    [unroll] for (uint index = 0; index < 4; ++index)
    {
        float2 uv = input.uv + directions[index] * passData.inverseSize * passData.parameters.x;
        float otherDepth = depth.SampleLevel(linearClamp, uv, 0);
        float4 otherNormal = normals.SampleLevel(linearClamp, uv, 0);
        float silhouette = abs(step(0.5, centerNormal.a) - step(0.5, otherNormal.a));
        float normalEdge = length(centerNormal.xyz - otherNormal.xyz) / passData.parameters.y;
        float depthEdge = abs(centerDepth - otherDepth) / max(max(centerDepth, otherDepth), 0.00001);
        edge = max(edge, max(silhouette, min(normalEdge, depthEdge / passData.parameters.z)));
    }
    float4 source = color.SampleLevel(linearClamp, input.uv, 0);
    return float4(lerp(source.rgb, passData.tint.rgb, smoothstep(0.35, 0.9, edge) * 0.85), source.a);
}

float4 BloomDownsamplePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    float3 color = 0.0;
    [unroll] for (int y = -1; y <= 1; ++y)
    {
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            float3 sampleColor = source.SampleLevel(linearClamp, input.uv + float2(x, y) * passData.inverseSize, 0).rgb;
            float brightness = max(sampleColor.r, max(sampleColor.g, sampleColor.b));
            color += sampleColor * max(brightness - passData.parameters.x, 0.0) / max(brightness, 0.0001);
        }
    }
    return float4(color / 9.0, 1.0);
}

float4 BloomBlurPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    float2 step = passData.direction * passData.inverseSize;
    float3 color = source.SampleLevel(linearClamp, input.uv, 0).rgb * 0.227027;
    color += source.SampleLevel(linearClamp, input.uv + step * 1.384615, 0).rgb * 0.316216;
    color += source.SampleLevel(linearClamp, input.uv - step * 1.384615, 0).rgb * 0.316216;
    color += source.SampleLevel(linearClamp, input.uv + step * 3.230769, 0).rgb * 0.070270;
    color += source.SampleLevel(linearClamp, input.uv - step * 3.230769, 0).rgb * 0.070270;
    return float4(color, 1.0);
}

float3 ToneMapACES(float3 color)
{
    return saturate((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14));
}

float4 TonemapPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    float3 color = source.SampleLevel(linearClamp, input.uv, 0).rgb;
    if (passData.parameters.y > 0.0)
    {
        Texture2D<float4> bloom = ResourceDescriptorHeap[passData.bloomIndex];
        color += bloom.SampleLevel(linearClamp, input.uv, 0).rgb * passData.parameters.y;
    }
    color = max(color * passData.parameters.x, 0.0);
    color = passData.parameters.z > 0.5 ? ToneMapACES(color) : saturate(color);
    return float4(pow(color, 1.0 / 2.2), 1.0);
}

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
