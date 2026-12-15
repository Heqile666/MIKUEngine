#include "Private/ScreenPass/ScreenPassCommon.hlsli"

float4 SceneResolvePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    return float4(color.Load(int3(input.position.xy, 0)).rgb, 1);
}
