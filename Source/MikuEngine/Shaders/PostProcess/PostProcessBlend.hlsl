#include "ScreenPass/ScreenPassCommon.hlsli"

// Both results cover the same grid. Do not resample the previous pass or interpret its alpha as a weight.
float4 PostProcessBlendPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> previous = ResourceDescriptorHeap[passData.historyColorIndex];
    Texture2D<float4> current = ResourceDescriptorHeap[passData.colorIndex];
    int3 pixel = int3(input.position.xy, 0);
    return lerp(previous.Load(pixel), current.Load(pixel), passData.parameters.x);
}
