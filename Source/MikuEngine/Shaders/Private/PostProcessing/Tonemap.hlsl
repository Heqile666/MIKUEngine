#include "Private/ScreenPass/ScreenPassCommon.hlsli"

float3 ToneMapACES(float3 color)
{
    return saturate((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14));
}

float4 TonemapPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    float3 color = source.SampleLevel(linearClamp, input.uv, 0).rgb;
    if (passData.parameters.y > 0.0)
    {
        Texture2D<float4> bloom = ResourceDescriptorHeap[passData.bloomIndex];
        color += bloom.SampleLevel(linearClamp, input.uv, 0).rgb * passData.parameters.y;
    }
    color = max(color * passData.parameters.x, 0.0);
    color = passData.parameters.z > 0.5 ? ToneMapACES(color) : saturate(color);
    return float4(pow(color, 1.0 / 2.2), 1.0);
}
