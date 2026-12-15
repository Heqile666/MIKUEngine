#include "Private/ScreenPass/ScreenPassCommon.hlsli"

// Soft threshold and luminance-weighted filtering keep isolated HDR pixels stable.
float3 FilterBloomHighlight(float3 color)
{
    color = all(isfinite(color)) ? max(color, 0.0) : 0.0;
    float brightness = max(color.r, max(color.g, color.b));
    float soft = clamp(brightness - passData.parameters.y, 0.0, passData.parameters.z);
    float contribution = max(soft * soft * passData.parameters.w, brightness - passData.parameters.x);
    return color * (contribution / max(brightness, 0.0001));
}

float4 BloomPrefilterPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    static const float3 taps[13] = {
        float3(0, 0, 4), float3(-2, -2, 1), float3(2, -2, 1), float3(2, 2, 1), float3(-2, 2, 1),
        float3(-2, 0, 2), float3(2, 0, 2), float3(0, 2, 2), float3(0, -2, 2),
        float3(-1, 1, 4), float3(1, 1, 4), float3(-1, -1, 4), float3(1, -1, 4)
    };
    float3 result = 0;
    float total = 0;
    [unroll] for (uint index = 0; index < 13; ++index)
    {
        float3 color = FilterBloomHighlight(source.SampleLevel(linearClamp, input.uv + taps[index].xy * passData.inverseSize, 0).rgb);
        float weight = taps[index].z / (1.0 + dot(color, float3(0.2126729, 0.7151522, 0.0721750)));
        result += color * weight;
        total += weight;
    }
    return float4(result / total, 1);
}

float4 BloomReducePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    static const float weights[5] = {0.2734375, 0.21875, 0.109375, 0.03125, 0.00390625};
    float3 result = 0;
    // The spacing is measured in output pixels: filtering and reduction happen together.
    [loop] for (int y = -4; y <= 4; ++y)
    {
        float3 row = 0;
        [loop] for (int x = -4; x <= 4; ++x)
        {
            float3 color = source.SampleLevel(linearClamp, input.uv + float2(x, y) * passData.inverseSize, 0).rgb;
            row += f16tof32(f32tof16(color)) * weights[abs(x)];
        }
        result += row * weights[abs(y)];
    }
    return float4(result, 1);
}

float3 SampleBloomBicubic(Texture2D<float4> source, float2 uv, float4 sourceSize, float2 maximumUv)
{
    float2 position = uv * sourceSize.xy + 0.5;
    float2 integer = floor(position);
    float2 fraction = frac(position);
    float2 a = 1.0 / 6.0 + fraction * (-0.5 + fraction * (0.5 - fraction / 6.0));
    float2 b = 2.0 / 3.0 + fraction * (-1.0 + fraction * 0.5) * fraction;
    float2 c = 1.0 / 6.0 + fraction * (0.5 + fraction * (0.5 - fraction * 0.5));
    float2 d = 1.0 - a - b - c;
    float2 leftWeight = a + b;
    float2 rightWeight = c + d;
    float2 left = integer - 1.5 + b / leftWeight;
    float2 right = integer + 0.5 + d / rightWeight;
    float3 top = source.SampleLevel(linearClamp, min(left * sourceSize.zw, maximumUv), 0).rgb * leftWeight.x;
    top += source.SampleLevel(linearClamp, min(float2(right.x, left.y) * sourceSize.zw, maximumUv), 0).rgb * rightWeight.x;
    float3 bottom = source.SampleLevel(linearClamp, min(float2(left.x, right.y) * sourceSize.zw, maximumUv), 0).rgb * leftWeight.x;
    bottom += source.SampleLevel(linearClamp, min(right * sourceSize.zw, maximumUv), 0).rgb * rightWeight.x;
    return top * leftWeight.y + bottom * rightWeight.y;
}

float4 BloomUpsamplePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> coarse = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float4> detail = ResourceDescriptorHeap[passData.bloomIndex];
    uint width, height;
    coarse.GetDimensions(width, height);
    float4 size = float4(width, height, 1.0 / width, 1.0 / height);
    float3 low = SampleBloomBicubic(coarse, input.uv, size, 1.0 - passData.inverseSize);
    float3 high = detail.Load(int3(input.position.xy, 0)).rgb;
    return float4(lerp(high, low, passData.parameters.x), 1);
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
