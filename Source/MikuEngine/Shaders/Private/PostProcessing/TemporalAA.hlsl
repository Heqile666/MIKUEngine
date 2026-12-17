#include "Private/ScreenPass/ScreenPassCommon.hlsli"
#include "Private/PostProcessing/TemporalVelocity.hlsli"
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

// Cross reconstruction in input pixels. The scene pass jitters the camera,
// while the history and the resolved image share the display pixel grid.
float ReconstructionWeight(float distanceSquared)
{
    float d = saturate(distanceSquared);
    return (0.9 * d - 1.9) * d + 1;
}

float InverseTemporalExposure(float3 rgb)
{
    return max(1e-4, rcp(4 + dot(rgb, float3(1, 2, 1))));
}

struct TemporalReconstruction
{
    float4 color : SV_Target0;
    float confidence : SV_Target1;
};

#include "Private/PostProcessing/TemporalSpatial.hlsli"

float2 TemporalSpatialPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float> luma = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float4> mask = ResourceDescriptorHeap[passData.rejectionIndex];
    uint w, h;
    luma.GetDimensions(w, h);
    int2 pixel = int2(input.position.xy);
    uint flags = uint(round(mask.Load(int3(pixel, 0)).w * 255));
    return SpatialEdgeOffset(luma, pixel, int2(w, h) - 1, (flags & 2u) != 0);
}

// The history lives on the display grid. Filter radiance and support with
// the same five bilinear footprints, omitting the four diagonal lobes.
float4 SampleMovingHistory(Texture2D<float4> color, Texture2D<float> confidence, float2 uv)
{
    float2 texel = passData.inverseSize;
    float2 position = clamp(uv, 0.5 * texel, 1 - 0.5 * texel) / texel;
    float2 base = floor(position - 0.5);
    float2 d = position - (base + 1);
    float2 t = d * d;
    float2 m = (base + 1 + (1.25 - t) * d) * texel;
    float2 side = (t * 0.25 - 0.0625) * (1.125 - t.yx * 0.5);
    float2 lo = side * (1 - d * 2);
    float2 hi = side * (1 + d * 2);
    float center = 1 - lo.x - hi.x - lo.y - hi.y;
    float2 a = (base - 0.5) * texel;
    float2 b = (base + 2.5) * texel;
    float2 taps[5] = {float2(a.x, m.y), float2(b.x, m.y), m, float2(m.x, a.y), float2(m.x, b.y)};
    float weights[5] = {lo.x, hi.x, center, lo.y, hi.y};
    float4 sum = 0;
    float3 central = 0;
    [unroll] for (uint i = 0; i < 5; ++i)
    {
        float3 value = color.SampleLevel(linearClamp, taps[i], 0).rgb;
        if (i == 2) { central = value; }
        sum += float4(value, confidence.SampleLevel(linearClamp, taps[i], 0)) * weights[i];
    }
    if (any(sum.rgb < 0)) { sum.rgb = max(central, 0); }
    return float4(sum.rgb, max(sum.a, 0));
}

TemporalReconstruction TemporalUpscalePS(ScreenVertex input)
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    Texture2D<float4> mask = ResourceDescriptorHeap[passData.rejectionIndex];
    Texture2D<float2> edges = ResourceDescriptorHeap[passData.spatialOffsetIndex];
    uint width, height;
    color.GetDimensions(width, height);
    int2 last = int2(width, height) - 1;
    float2 position = input.uv * float2(width, height) + passData.direction;
    int2 src = clamp(int2(floor(position)), 0, last);
    float4 rejection = mask.Load(int3(src, 0));
    float2 edge = edges.Load(int3(src, 0));
    uint packed = uint(round(edge.x * 255));
    bool moving = false;
    float2 velocity = 0;
    if (passData.motionIndex != 0xffffffffu)
    {
        Texture2D<float4> motion = ResourceDescriptorHeap[passData.motionIndex];
        float2 encoded = motion.Load(int3(src, 0)).xy;
        uint2 code = uint2(round(encoded * 65535));
        moving = any(code != 0u) && any(code != 32767u);
        if (moving) { velocity = DecodeVelocity(encoded); }
    }
    float2 previousUV = input.uv - velocity * float2(0.5, -0.5);
    bool invalid = (uint(round(rejection.w * 255)) & 1u) == 0;
    bool reset = passData.parameters.z == 0 || (moving ? any(abs(previousUV - 0.5) >= 0.5) : invalid);
    float accept = reset ? 0 : rejection.x;
    float2 subpixel = (float2(packed & 15u, packed >> 4u) - 8) / 14;
    // A rejected pixel can still use a bounded history contribution.
    // Only a camera cut or an off-screen lookup invalidates the lookup itself.
    bool refine = moving && !invalid && !reset;
    position += subpixel * (refine ? saturate(1 - 4 * accept) : 1);
    int2 center = clamp(int2(floor(position)), 0, last);
    float2 offset = frac(position) - 0.5;
    float radius2 = dot(offset, offset);
    float deviceDepth = depth.Load(int3(src, 0));
    // Compare opposite pairs in the depth tile. A thin background gap takes
    // the foreground depth only when both sides pass the slope test.
    float layerDepth = deviceDepth;
    float radius = 2 * passData.tint.x;
    float depthPixel = deviceDepth * radius / (1 + radius);
    const int2 axes[4] = {int2(1, 0), int2(1, 1), int2(0, 1), int2(1, -1)};
    [unroll] for (uint axis = 0; axis < 4; ++axis)
    {
        float a = depth.Load(int3(clamp(src + axes[axis], 0, last), 0));
        float b = depth.Load(int3(clamp(src - axes[axis], 0, last), 0));
        if ((a + b) * 0.5 - deviceDepth > max(abs(a - b) * 0.25, depthPixel))
        {
            layerDepth = max(layerDepth, max(a, b));
        }
    }
    float3 previous = 0;
    float support = 0;
    if (accept > 0)
    {
        Texture2D<float4> history = ResourceDescriptorHeap[passData.historyColorIndex];
        Texture2D<float> confidence = ResourceDescriptorHeap[passData.historyConfidenceIndex];
        if (moving)
        {
            float4 sampleValue = SampleMovingHistory(history, confidence, previousUV);
            previous = sampleValue.rgb;
            support = sampleValue.a;
        }
        else
        {
            int3 pixel = int3(input.position.xy, 0);
            previous = history.Load(pixel).rgb;
            support = confidence.Load(pixel);
        }
        support = min(support, 1 - 0.875 * rejection.z);
    }

    float rate = 1 - passData.parameters.x;
    float kernel = 1 - 0.5 * edge.y;
    float baseWeight = rate * ReconstructionWeight(radius2);
    float currentWeight = baseWeight;
    if (refine)
    {
        // Narrow the reconstruction only where history can support the
        // smaller footprint. Confidence is evaluated before exposure weighting.
        float scale = rcp(width * passData.inverseSize.x);
        float narrow = rate * saturate(ReconstructionWeight(radius2 * scale * scale));
        float maxHistory = accept >= 1 ? 1 : saturate(baseWeight * accept / (1 - accept));
        float required = narrow > 0 ? saturate(baseWeight * support / narrow) : 1;
        float blend = maxHistory < required ? 0 : saturate(accept * 16 - 13) * saturate(support / max(1e-8, rate));
        kernel = lerp(kernel, scale, blend);
        float footprint = lerp(1, scale, blend);
        currentWeight = rate * saturate(ReconstructionWeight(radius2 * footprint * footprint));
    }

    const int2 taps[5] = { int2(0,0), int2(0,-1), int2(-1,0), int2(0,1), int2(1,0) };
    float3 lower = 65504;
    float3 upper = 0;
    float3 sum = 0;
    float weights = 0;
    [unroll] for (uint i = 0; i < 5; ++i)
    {
        float2 delta = (offset - taps[i]) * kernel;
        int2 p = clamp(center + taps[i], 0, last);
        float3 value = max(color.Load(int3(p, 0)).rgb, 0);
        float w = saturate(ReconstructionWeight(dot(delta, delta)) + 0.005) * InverseTemporalExposure(value);
        lower = min(lower, value);
        upper = max(upper, value);
        sum += value * w;
        weights += w;
    }
    float3 current = min(sum / weights, 16376);
    float3 clipped = clamp(previous, lower, upper);
    float clampedWeight = (1 - rejection.y) * InverseTemporalExposure(clipped);
    float retainedWeight = rejection.y * InverseTemporalExposure(previous);
    float3 stable = lerp(clipped, previous, retainedWeight / max(1e-8, retainedWeight + clampedWeight));
    float weightForLimit = currentWeight > 0 ? currentWeight : baseWeight;
    float limit = accept >= 1 ? 1 : weightForLimit * accept / max(1e-8, 1 - accept);
    float historyWeight = min(limit, min(support, 1 - currentWeight));
    if (moving)
    {
        float speed = length(velocity / passData.inverseSize);
        float brightness = dot(current, float3(1, 2, 1));
        float oldBrightness = dot(stable, float3(1, 2, 1));
        float contrast = abs(brightness - oldBrightness) / max(max(brightness, oldBrightness), 1e-8);
        historyWeight = min(historyWeight, max(1 - 0.75 * saturate(speed), contrast));
    }
    float wNow = currentWeight * InverseTemporalExposure(current);
    float wPrevious = historyWeight * InverseTemporalExposure(stable);
    float fraction = wPrevious > 0 ? wNow / (wPrevious + wNow) : 1;
    TemporalReconstruction result;
    result.color = float4(lerp(stable, current, fraction), layerDepth);
    result.confidence = ceil((historyWeight + currentWeight) * 255) / 255;
    return result;
}
