// Reduce a pair of color signals on a 32x32 tile with a one-texel apron.
// The guide lives on the input grid. It is separate from display history.
#include "Private/ScreenPass/ScreenPassCommon.hlsli"
#include "Private/PostProcessing/TemporalSpatial.hlsli"

#include "Private/PostProcessing/TemporalVelocity.hlsli"

groupshared float4 tile[1024];

struct Neighborhood
{
    float4 low;
    float4 high;
    float4 mean;
    float4 sum;
};

// The source wave wraps horizontally in 32 lanes. Use shared memory in
// both axes so this also works on devices with different wave sizes.
Neighborhood FilterTile(uint2 pos, float4 value)
{
    GroupMemoryBarrierWithGroupSync();
    tile[pos.y * 32 + pos.x] = value;
    GroupMemoryBarrierWithGroupSync();
    Neighborhood n;
    n.low = value;
    n.high = value;
    n.mean = 0;
    n.sum = 0;
    [unroll] for (int y = -1; y <= 1; ++y)
    {
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            uint2 at = uint2(int2(pos) + int2(x, y)) & 31;
            float4 p = tile[at.y * 32 + at.x];
            n.low = min(n.low, p);
            n.high = max(n.high, p);
            n.sum += p;
            n.mean += p * ((x == 0 ? 0.5 : 0.25) * (y == 0 ? 0.5 : 0.25));
        }
    }
    return n;
}

float4 MedianTile(uint2 pos, float4 value)
{
    GroupMemoryBarrierWithGroupSync();
    tile[pos.y * 32 + pos.x] = value;
    GroupMemoryBarrierWithGroupSync();
    float4 maxLow = 0, minHigh = 1;
    float4 mid[3];
    [unroll] for (int x = 0; x < 3; ++x)
    {
        uint col = (pos.x + x + 31) & 31;
        float4 a = tile[((pos.y + 31) & 31) * 32 + col];
        float4 b = tile[pos.y * 32 + col];
        float4 c = tile[((pos.y + 1) & 31) * 32 + col];
        float4 low = min(a, c), high = max(a, c);
        mid[x] = clamp(b, low, high);
        maxLow = max(maxLow, min(low, b));
        minHigh = min(minHigh, max(high, b));
    }
    float4 median = clamp(mid[1], min(mid[0], mid[2]), max(mid[0], mid[2]));
    return clamp(maxLow, min(median, minHigh), max(median, minHigh));
}

float3 ClipGuide(float3 v, Neighborhood bounds)
{
    return clamp(v, bounds.low.rgb, bounds.high.rgb);
}

float MinChannel(float3 v) { return min(v.x, min(v.y, v.z)); }

// Both the reprojected guide and the updated guide are stored in
// R10G10B10A2. Only RGB is dithered. A is motion consistency.
float TemporalGuideNoise(uint2 pixel, uint seed)
{
    uint y = pixel.y * 1664525u + 1013904223u;
    uint z = seed * 1664525u + 1013904223u;
    uint x = pixel.x * 1664525u + 1013904223u + y * z;
    y += x * z;
    return float(((y * (y * x + z) + x) >> 16u)) / 65536 - 0.5;
}

float4 ReprojectTemporalGuide(Texture2D<float4> guide, int2 pixel, float2 velocity, float2 size, uint seed)
{
    // The guide is on the unjittered input grid. Its velocity has not
    // undergone the disocclusion correction used for the display history.
    float2 position = float2(pixel) + 0.5 - velocity * size * float2(0.5, -0.5);
    float2 base = floor(position - 0.5);
    float2 d = position - (base + 1);
    float2 t = d * d;
    float2 mid = base + 1 + (1.25 - t) * d;
    float2 side = (t * 0.25 - 0.0625) * (1.125 - t.yx * 0.5);
    float2 lo = side * (1 - d * 2);
    float2 hi = side * (1 + d * 2);
    float center = 1 - lo.x - hi.x - lo.y - hi.y;
    float4 old = guide.SampleLevel(linearClamp, float2(base.x + 2.5, mid.y) / size, 0) * hi.x;
    old += guide.SampleLevel(linearClamp, float2(base.x - 0.5, mid.y) / size, 0) * lo.x;
    old += guide.SampleLevel(linearClamp, mid / size, 0) * center;
    old += guide.SampleLevel(linearClamp, float2(mid.x, base.y - 0.5) / size, 0) * lo.y;
    old += guide.SampleLevel(linearClamp, float2(mid.x, base.y + 2.5) / size, 0) * hi.y;
    old.rgb = max(old.rgb, 0) + TemporalGuideNoise(uint2(pixel), seed) / 1024;
    // Match the intermediate R10G10B10A2 store used by reprojection.
    // Its alpha code changes at 10-bit codes 192, 512 and 832.
    float4 code = ceil(floor(saturate(old) * 16384) * (1023.0 / 16384.0) - 0.5);
    return float4(code.rgb / 1023, floor((code.a + 128) / 320) / 3);
}

[numthreads(32, 32, 1)]
void TemporalRejectionCS(uint3 group : SV_GroupID, uint3 tid : SV_GroupThreadID)
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    uint w, h;
    color.GetDimensions(w, h);
    int2 last = int2(w, h) - 1;
    uint2 lane = tid.xy;
    int2 loc = int2(group.xy * 30 + lane) - 1;
    int2 pixel = clamp(loc, 0, last);
    float3 current = clamp(color.Load(int3(pixel, 0)).rgb, 0, 16376);
    float z = depth.Load(int3(pixel, 0));
    float4 old = 0;
    bool reset = true;
    uint seed = uint(passData.tint.y) & 7;
    float consistency = 1;
    bool moving = false;
    if (passData.motionIndex != 0xffffffffu && passData.dilatedVelocityIndex != 0xffffffffu)
    {
        Texture2D<float4> motion = ResourceDescriptorHeap[passData.motionIndex];
        Texture2D<float2> dilated = ResourceDescriptorHeap[passData.dilatedVelocityIndex];
        float4 info = motion.Load(int3(pixel, 0));
        float2 encoded = dilated.Load(int3(pixel, 0));
        uint2 code = uint2(round(encoded * 65535));
        uint2 corrected = uint2(round(info.xy * 65535));
        moving = (any(code != 0u) && any(code != 32767u))
              || (any(corrected != 0u) && any(corrected != 32767u));
        if (moving && passData.parameters.z != 0)
        {
            Texture2D<float4> guide = ResourceDescriptorHeap[passData.guideIndex];
            float2 velocity = any(code != 0u) ? DecodeVelocity(encoded) : 0;
            old = ReprojectTemporalGuide(guide, pixel, velocity, float2(w, h), seed);
            reset = (uint(round(info.z * 255)) & 1u) != 0;
            consistency = info.w;
        }
    }
    if (!moving && passData.parameters.z != 0)
    {
        Texture2D<float4> guide = ResourceDescriptorHeap[passData.guideIndex];
        Texture2D<float4> history = ResourceDescriptorHeap[passData.historyColorIndex];
        old = guide.Load(int3(pixel, 0));
        float2 uv = (float2(pixel) + 0.5 - passData.direction) / float2(w, h);
        int2 displayLast = int2(round(1 / passData.inverseSize)) - 1;
        int2 prev = clamp(int2(uv / passData.inverseSize), 0, displayLast);
        float prior = history.Load(int3(prev, 0)).a;
        float tolerance = max(max(z, prior) * passData.parameters.w, 1e-5);
        reset = abs(z - prior) > tolerance;
        if (reset)
        {
            [unroll] for (int y = -1; y <= 1; ++y)
            [unroll] for (int x = -1; x <= 1; ++x)
            {
                float d = depth.Load(int3(clamp(pixel + int2(x,y), 0, last), 0));
                reset = reset && abs(d - prior) > tolerance;
            }
        }
    }

    // Apply the two symmetric 3x3 clipping operations before testing
    // residuals. The history texture uses a different transfer function.
    float3 priorColor = old.rgb * min(rcp(max(1 - old.rgb, 1e-8)), 65504);
    float3 a = current / (current + 0.125);
    float3 b = priorColor / (priorColor + 0.125);
    Neighborhood now = FilterTile(lane, float4(a, old.a));
    float3 clippedB = ClipGuide(b, now);
    float3 filteredA = ClipGuide(a, FilterTile(lane, float4(clippedB, 0)));
    float3 clippedA = ClipGuide(a, FilterTile(lane, float4(b, 0)));
    float3 filteredB = ClipGuide(b, FilterTile(lane, float4(clippedA, 0)));

    Neighborhood area = FilterTile(lane, float4(filteredA, 0));
    float3 residual = abs(a - filteredA);
    float3 residualSum = FilterTile(lane, float4(residual, 0)).sum.rgb;
    float3 variation = min(abs(9 * residual - residualSum), abs(9 * filteredA - area.sum.rgb)) * 0.125;
    float3 noise = FilterTile(lane, float4(variation, 0)).mean.rgb;
    float3 range = area.high.rgb - area.low.rgb;
    float3 slack = max(max(noise, 1.0 / 2048), range / 16) + 1.0 / 2048;

    float3 historyMean = FilterTile(lane, float4(filteredB, 0)).mean.rgb;
    Neighborhood smooth = FilterTile(lane, area.mean);
    float3 error = abs(clamp(historyMean, smooth.low.rgb - slack, smooth.high.rgb + slack) - historyMean);
    float3 limit = max(abs(area.mean.rgb - historyMean), range * 0.25 + 1.0 / 4096);
    float trust = MinChannel(saturate(1 - error / limit));
    Neighborhood rejection = FilterTile(lane, MedianTile(lane, float4(error, trust)));
    float accept = MinChannel(saturate(1 - rejection.high.rgb / limit));
    float stability = rejection.low.a;

    // All lanes must finish exchanges before discarding the apron.
    if (any(lane == 0) || any(lane == 31) || any(loc > last)) { return; }
    RWTexture2D<float4> next = ResourceDescriptorHeap[passData.outputIndex];
    RWTexture2D<float4> mask = ResourceDescriptorHeap[passData.rejectionIndex];
    RWTexture2D<float> luma = ResourceDescriptorHeap[passData.lumaIndex];
    float blend = reset ? 1 : max(passData.tint.z, 1 - accept);
    float dither = TemporalGuideNoise(lane, seed);
    next[pixel] = float4(lerp(old.rgb, current / (1 + current), blend) + dither / 1024, consistency);
    float contrast = dot(now.high.rgb - now.low.rgb, float3(0.299, 0.587, 0.114));
    bool active = contrast > 0.05 && (reset || accept < 0.25);
    uint flags = (reset ? 0u : 1u) | (active ? 2u : 0u);
    float keep = reset ? 0 : min(stability, min(now.low.a, consistency));
    mask[pixel] = float4(float3(accept, keep, reset ? 1 : 1 - stability) - 1.0 / 512, flags / 255.0);
    luma[pixel] = SpatialEdgeLuma(current);
}
