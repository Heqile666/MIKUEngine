#include "ScreenPass/ScreenPassCommon.hlsli"

float4 SceneResolvePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    return float4(color.Load(int3(input.position.xy, 0)).rgb, 1);
}

// Scene depth is reversed Z and can be jittered or lower resolution than the
// display. A conservative depth footprint keeps the mesh from occluding its own edge.
float SceneDepthAtEdge(Texture2D<float> depth, float2 uv)
{
    float4 z = depth.GatherRed(linearClamp, uv + passData.direction);
    return min(min(z.x, z.y), min(z.z, z.w));
}

float4 SelectionOutlinePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float> selection = ResourceDescriptorHeap[passData.guideIndex];
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    float4 color = SceneResolvePS(input);
    int2 pixel = int2(input.position.xy);
    if (selection.Load(int3(pixel, 0)) > 0) { return color; }

    // All selected sections share a single silhouette. Soften only its outer rim.
    const int radius = 3; // Display pixels.
    float coverage = 0;
    float nearest = 0;
    int2 source = 0;
    [unroll] for (int y = -radius; y <= radius; ++y)
    {
        [unroll] for (int x = -radius; x <= radius; ++x)
        {
            int radiusSquared = x * x + y * y;
            if (radiusSquared == 0 || radiusSquared > radius * radius + 1) { continue; }
            float z = selection.Load(int3(pixel + int2(x, y), 0));
            if (z > 0) { coverage += radiusSquared < radius * radius ? 1.0 : 0.3; }
            if (z > nearest) { nearest = z; source = int2(x, y); }
        }
    }
    if (nearest == 0) { return color; }
    float scene = max(SceneDepthAtEdge(depth, input.uv),
                      SceneDepthAtEdge(depth, input.uv + source * passData.inverseSize));
    if (nearest + max(1e-7, scene * 2e-5) < scene) { return color; }
    return lerp(color, passData.tint, saturate(coverage));
}
