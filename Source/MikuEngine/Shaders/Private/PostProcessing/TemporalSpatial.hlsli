#ifndef MIKU_TEMPORAL_SPATIAL_EDGE_OFFSET
#define MIKU_TEMPORAL_SPATIAL_EDGE_OFFSET

// Return this value to an R8_UNORM target alongside the active-edge mask.
// Use resolved HDR after translucency, before reducing RGB precision.
float SpatialEdgeLuma(float3 color)
{
    float luma = dot(min(color, 16376.0), float3(0.299, 0.587, 0.114));
    return luma / (luma + 0.5);
}

struct SpatialEdge
{
    float2 normal;
    float2 tangent;
    float midpoint;
    float contrast;
    bool brighter;
    float blur;
};

SpatialEdge SpatialEdgeGradient(float c, float n, float s, float e, float w,
                                float ne, float nw, float se, float sw)
{
    float dx = abs((w + e) * 0.5 - c);
    float dy = abs((s + n) * 0.5 - c);
    float x = dx + abs((nw + ne) * 0.5 - n) + abs((sw + se) * 0.5 - s);
    float y = dy + abs((se + ne) * 0.5 - e) + abs((sw + nw) * 0.5 - w);
    bool west = abs(w - c) > abs(e - c);
    bool north = abs(n - c) > abs(s - c);
    float adjacent = x > y ? (west ? w : e) : (north ? n : s);
    SpatialEdge edge;
    edge.normal = x > y ? float2(west ? -1 : 1, 0) : float2(0, north ? -1 : 1);
    edge.tangent = abs(edge.normal.yx);
    edge.midpoint = (adjacent + c) * 0.5;
    edge.contrast = abs(adjacent - c);
    edge.brighter = adjacent > c;
    edge.blur = max(saturate(2 * dx - max(abs(e - c), abs(w - c))),
                    saturate(2 * dy - max(abs(n - c), abs(s - c))));
    return edge;
}

// Follow each side until its first exit from the middle half of the edge.
float2 SpatialEdgePack(SpatialEdge edge, float2 hits[3])
{
    float lo = edge.midpoint - edge.contrast * 0.25;
    float hi = edge.midpoint + edge.contrast * 0.25;
    float2 distance = 3;
    bool2 sameSide = false;
    [unroll] for (int i = 2; i >= 0; --i)
    {
        [unroll] for (int side = 0; side < 2; ++side)
        {
            float value = hits[i][side];
            if (value < lo || value > hi)
            {
                distance[side] = i;
                sameSide[side] = edge.brighter ? value > hi : value < lo;
            }
        }
    }
    float shift = 0;
    float invSpan = rcp(distance.x + 1 + distance.y);
    if (all(sameSide)) { shift = 0.5; }
    else if (any(sameSide))
    {
        float span = sameSide.y ? distance.y : distance.x;
        shift = 0.5 - (span + 0.5) * invSpan;
    }
    shift = (edge.contrast * 0.5 > 0.05 ? shift : 0) * saturate(edge.contrast * 10);
    precise float2 steps = (edge.normal * shift) * 14;
    precise float blur = edge.blur * 255;
    uint2 xy = uint2(clamp(int2(round(steps)) + 8, 1, 15));
    return float2((xy.y << 4) | xy.x, round(blur)) / 255;
}

float2 SpatialEdgeOffset(Texture2D<float> luma, int2 pixel, int2 last, bool active)
{
    if (!active) { return float2(136.0 / 255, 0); }
    int2 lo = max(0, pixel - 1);
    int2 hi = min(last, pixel + 1);
    SpatialEdge edge = SpatialEdgeGradient(
        luma.Load(int3(pixel, 0)), luma.Load(int3(pixel.x, lo.y, 0)),
        luma.Load(int3(pixel.x, hi.y, 0)), luma.Load(int3(hi.x, pixel.y, 0)),
        luma.Load(int3(lo.x, pixel.y, 0)), luma.Load(int3(hi.x, lo.y, 0)),
        luma.Load(int3(lo, 0)), luma.Load(int3(hi, 0)), luma.Load(int3(lo.x, hi.y, 0)));
    uint width, height;
    luma.GetDimensions(width, height);
    float2 texel = rcp(float2(width, height));
    float2 origin = float2(pixel) + 0.5 + edge.normal * 0.5;
    float2 hits[3];
    [unroll] for (int i = 0; i < 3; ++i)
    {
        float2 delta = edge.tangent * (i + 1);
        float2 pos = min(origin + delta, float2(last) + 0.5);
        float2 neg = max(origin - delta, 0.5);
        hits[i].x = luma.SampleLevel(linearClamp, pos * texel, 0);
        hits[i].y = luma.SampleLevel(linearClamp, neg * texel, 0);
    }
    return SpatialEdgePack(edge, hits);
}

#endif

