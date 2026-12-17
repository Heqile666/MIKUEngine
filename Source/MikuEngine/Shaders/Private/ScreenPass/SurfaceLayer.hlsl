#include "Private/ScreenPass/ScreenPassCommon.hlsli"

// Re-test the final layer depth against the main surface. Never filter either
// value at an edge, or a neighboring strand can change the visibility test.
float4 SurfaceLayerCompositePS(ScreenVertex input, out float depth : SV_Depth) : SV_Target0
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> layerDepth = ResourceDescriptorHeap[passData.depthIndex];
    int3 pixel = int3(input.position.xy, 0);
    depth = layerDepth.Load(pixel);
    return color.Load(pixel);
}

float SurfaceLayerNearestPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float> previous = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> next = ResourceDescriptorHeap[passData.depthIndex];
    int3 pixel = int3(input.position.xy, 0);
    return max(previous.Load(pixel), next.Load(pixel));
}
