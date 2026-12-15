#include "Private/ScreenPass/ScreenPassCommon.hlsli"
SamplerState pointClamp : register(s101);

// A single complex component approximates a circular separable lens kernel.
// Olli Niemitalo: https://yehar.com/blog/?p=1495
static const float2 BokehKernel[9] = {
    float2(-0.002842, 0.052536), float2(0.046849, 0.060761), float2(0.092281, 0.039693),
    float2(0.117476, 0.011971), float2(0.124623, 0), float2(0.117476, 0.011971),
    float2(0.092281, 0.039693), float2(0.046849, 0.060761), float2(-0.002842, 0.052536)
};
static const float2 BokehCombine = float2(0.767583, 1.862321);

float DofCircleOfConfusionPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    float deviceDepth = depth.SampleLevel(pointClamp, input.uv, 0);
    float distance = dot(float2(deviceDepth, 1), passData.direction);
    if (passData.parameters.z == 0) { distance = rcp(distance); }
    return saturate((distance - passData.parameters.x) / (passData.parameters.y - passData.parameters.x));
}

struct DofPrefilterOutput
{
    float coc : SV_Target0;
    float4 color : SV_Target1;
};

static const float3 DofLuminance = float3(0.2126729, 0.7151522, 0.0721750);

float3 DofToneMap(float3 color)
{
    return color * rcp(dot(color, DofLuminance) + 1);
}

float3 ClipDofHistory(float3 history, float3 minimum, float3 maximum)
{
    float3 center = (minimum + maximum) * 0.5;
    float3 extent = max((maximum - minimum) * 0.5, 0.0001);
    float3 offset = history - center;
    float3 distance = abs(offset / extent);
    float largest = max(distance.x, max(distance.y, distance.z));
    return largest > 1 ? center + offset / largest : history;
}

DofPrefilterOutput DofPrefilterPS(ScreenVertex input)
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> coc = ResourceDescriptorHeap[passData.cocIndex];
    const float2 offsets[4] = {float2(-0.5, -0.5), float2(0.5, -0.5), float2(-0.5, 0.5), float2(0.5, 0.5)};
    float radius = 0;
    [unroll] for (uint index = 0; index < 4; ++index)
    { radius += max(0, coc.SampleLevel(pointClamp, input.uv + offsets[index] * passData.inverseSize, 0)); }
    radius *= 0.25;
    float3 weighted = DofToneMap(color.SampleLevel(linearClamp, input.uv, 0).rgb);
    if (passData.tint.x != 0)
    {
        Texture2D<float4> historyColor = ResourceDescriptorHeap[passData.historyColorIndex];
        Texture2D<float> historyCoc = ResourceDescriptorHeap[passData.historyCocIndex];
        float3 neighborhood[9];
        float3 mean = 0;
        float3 squared = 0;
        [unroll] for (int y = -1; y <= 1; ++y)
        {
            [unroll] for (int x = -1; x <= 1; ++x)
            {
                float3 value = DofToneMap(color.SampleLevel(linearClamp, input.uv + float2(x, y) * (passData.inverseSize * 2), 0).rgb);
                neighborhood[(y + 1) * 3 + x + 1] = value;
                mean += value;
                squared += value * value;
            }
        }
        float3 crossMinimum = min(neighborhood[1], min(min(neighborhood[3], neighborhood[4]), min(neighborhood[5], neighborhood[7])));
        float3 crossMaximum = max(neighborhood[1], max(max(neighborhood[3], neighborhood[4]), max(neighborhood[5], neighborhood[7])));
        float3 cornersMinimum = min(min(neighborhood[0], neighborhood[2]), min(neighborhood[6], neighborhood[8]));
        float3 cornersMaximum = max(max(neighborhood[0], neighborhood[2]), max(neighborhood[6], neighborhood[8]));
        mean *= 1.0 / 9.0;
        float3 deviation = sqrt(max(squared * (1.0 / 9.0) - mean * mean, 0)) * 1.25;
        float3 minimum = min((crossMinimum + min(crossMinimum, cornersMinimum)) * 0.5, mean - deviation);
        float3 maximum = max((crossMaximum + max(crossMaximum, cornersMaximum)) * 0.5, mean + deviation);
        float3 previous = ClipDofHistory(DofToneMap(historyColor.SampleLevel(pointClamp, input.uv, 0).rgb), minimum, maximum);
        float previousRadius = historyCoc.SampleLevel(pointClamp, input.uv, 0);
        float stability = radius * previousRadius > 0 ? exp(-10 * abs(radius - previousRadius)) * (1 - exp(-radius * passData.parameters.w)) : 0;
        weighted = lerp(weighted, previous, passData.tint.y * stability);
    }
    else if (passData.tint.z != 0 && radius > 0)
    {
        // Flat regions can stick to the first R11G11B10 code indefinitely. Start inside
        // the same minimum clip box used by subsequent frames, on its darker side.
        float3 previous = ClipDofHistory(0, weighted, weighted);
        float stability = 1 - exp(-radius * passData.parameters.w);
        weighted = lerp(weighted, previous, passData.tint.y * stability);
    }
    DofPrefilterOutput output;
    output.coc = radius;
    weighted = max(weighted, 0);
    output.color = float4(weighted * rcp(max(1 - dot(weighted, DofLuminance), 0.0001)), 1);
    return output;
}

struct DofComplexOutput
{
    float4 real : SV_Target0;
    float4 imaginary : SV_Target1;
};

DofComplexOutput DofFarHorizontalPS(ScreenVertex input)
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> coc = ResourceDescriptorHeap[passData.cocIndex];
    float radius = max(0, coc.SampleLevel(pointClamp, input.uv, 0));
    DofComplexOutput output;
    output.real = 0;
    output.imaginary = 0;
    if (radius == 0) { return output; }
    float step = radius * passData.parameters.w * 0.25 * passData.inverseSize.x;
    float3 center = color.SampleLevel(linearClamp, input.uv, 0).rgb;
    [unroll] for (int tap = -4; tap <= 4; ++tap)
    {
        float2 uv = clamp(input.uv + float2(tap * step, 0), 0.0001, 0.9999);
        float sampleRadius = saturate(coc.SampleLevel(pointClamp, uv, 0));
        float3 value = color.SampleLevel(linearClamp, uv, 0).rgb;
        if (sampleRadius == 0 || sampleRadius * 4 < abs(tap)) { value = center; }
        output.real.rgb += value * BokehKernel[tap + 4].x;
        output.imaginary.rgb += value * BokehKernel[tap + 4].y;
    }
    return output;
}

float4 DofFarVerticalPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float> coc = ResourceDescriptorHeap[passData.cocIndex];
    Texture2D<float4> realInput = ResourceDescriptorHeap[passData.realIndex];
    Texture2D<float4> imaginaryInput = ResourceDescriptorHeap[passData.imaginaryIndex];
    float radius = max(0, coc.SampleLevel(pointClamp, input.uv, 0));
    float step = radius * passData.parameters.w * 0.25 * passData.inverseSize.y;
    float3 real = 0;
    float3 imaginary = 0;
    [unroll] for (int tap = -4; tap <= 4; ++tap)
    {
        float2 uv = clamp(input.uv + float2(0, tap * step), 0.0001, 0.9999);
        float sampleRadius = saturate(coc.SampleLevel(pointClamp, uv, 0));
        if (sampleRadius == 0 || sampleRadius * 4 < abs(tap)) { uv = input.uv; }
        float3 a = realInput.SampleLevel(linearClamp, uv, 0).rgb;
        float3 b = imaginaryInput.SampleLevel(linearClamp, uv, 0).rgb;
        float2 weight = BokehKernel[tap + 4];
        real += a * weight.x - b * weight.y;
        imaginary += a * weight.y + b * weight.x;
    }
    return float4(real * BokehCombine.x + imaginary * BokehCombine.y, 1);
}

float4 DofCompositePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> coc = ResourceDescriptorHeap[passData.cocIndex];
    Texture2D<float4> blurred = ResourceDescriptorHeap[passData.blurredIndex];
    float amount = smoothstep(0.5, 1.5, max(0, coc.SampleLevel(pointClamp, input.uv, 0)) * passData.parameters.w);
    float4 source = color.SampleLevel(linearClamp, input.uv, 0);
    return float4(lerp(source.rgb, blurred.SampleLevel(linearClamp, input.uv, 0).rgb, amount), source.a);
}
