#include "Private/ScreenPass/ScreenPassCommon.hlsli"
SamplerState pointClamp : register(s101);

float3 TemporalLuminanceSpace(float3 color)
{
    return float3(dot(color, float3(1, 2, 1)), dot(color, float3(2, 0, -2)), dot(color, float3(-1, 2, -1)));
}

float3 TemporalRgb(float3 value)
{
    value *= 0.25;
    return float3(value.x + value.y - value.z, value.x + value.z, value.x - value.y - value.z);
}

float3 ToneMapTemporalHistory(float3 color)
{
    return color / (1 + dot(color, float3(0.2126, 0.7152, 0.0722)));
}

// Five bilinear samples approximate a Catmull-Rom reconstruction without the four corners.
float3 SampleTemporalHistory(Texture2D<float4> history, float2 uv)
{
    float2 size = rcp(passData.inverseSize);
    float2 position = uv * size;
    float2 integer = floor(position - 0.5);
    float2 center = integer + 0.5;
    float2 fraction = position - center;
    float2 squared = fraction * fraction;
    float2 cubed = squared * fraction;
    float2 left = squared - (cubed + fraction) * 0.5;
    float2 middleLeft = 1 + cubed * 1.5 - squared * 2.5;
    float2 right = (cubed - squared) * 0.5;
    float2 middleRight = 1 - left - middleLeft - right;
    float2 middle = middleLeft + middleRight;
    float2 low = (integer - 0.5) * passData.inverseSize;
    float2 mid = (center + middleRight / middle) * passData.inverseSize;
    float2 high = (integer + 2.5) * passData.inverseSize;
    float weights[5] = {middle.x * left.y, left.x * middle.y, middle.x * middle.y, right.x * middle.y, middle.x * right.y};
    float2 coordinates[5] = {float2(mid.x, low.y), float2(low.x, mid.y), mid, float2(high.x, mid.y), float2(mid.x, high.y)};
    float3 result = 0;
    float total = 0;
    [unroll] for (uint tap = 0; tap < 5; ++tap)
    {
        result += ToneMapTemporalHistory(history.SampleLevel(linearClamp, coordinates[tap], 0).rgb) * weights[tap];
        total += weights[tap];
    }
    result /= total;
    result /= max(1 - dot(result, float3(0.2126, 0.7152, 0.0722)), 0.001);
    float3 centerColor = history.SampleLevel(linearClamp, uv, 0).rgb;
    return clamp(result, centerColor * 0.2, centerColor * 1.8);
}

float4 TemporalAntiAliasingPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    uint width, height;
    color.GetDimensions(width, height);
    int2 pixel = int2(input.position.xy);
    float3 current = max(color.Load(int3(pixel, 0)).rgb, 0);
    float deviceDepth = depth.Load(int3(pixel, 0));
    if (passData.parameters.z == 0) { return float4(current, deviceDepth); }

    Texture2D<float4> history = ResourceDescriptorHeap[passData.historyColorIndex];
    float3 mean = 0;
    float3 squared = 0;
    [unroll] for (int y = -1; y <= 1; ++y)
    {
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            int2 coordinate = clamp(pixel + int2(x, y), 0, int2(width, height) - 1);
            float3 value = TemporalLuminanceSpace(max(color.Load(int3(coordinate, 0)).rgb, 0));
            mean += value;
            squared += value * value;
        }
    }
    mean *= 1.0 / 9.0;
    float3 deviation = sqrt(abs(squared * (1.0 / 9.0) - mean * mean)) * passData.parameters.y;
    float3 currentValue = TemporalLuminanceSpace(current);
    float3 previous = TemporalLuminanceSpace(SampleTemporalHistory(history, input.uv));
    previous = clamp(previous, min(mean - deviation, currentValue), max(mean + deviation, currentValue));

    float previousDepth = history.SampleLevel(pointClamp, input.uv, 0).a;
    float depthTolerance = max(max(deviceDepth, previousDepth) * passData.parameters.w, 0.00001);
    float weight = abs(previousDepth - deviceDepth) <= depthTolerance ? passData.parameters.x : min(passData.parameters.x, 0.4);
    float3 result = lerp(currentValue / (1 + currentValue.x), previous / (1 + previous.x), weight);
    result /= max(1 - result.x, 0.001);
    return float4(max(TemporalRgb(result), 0), deviceDepth);
}
