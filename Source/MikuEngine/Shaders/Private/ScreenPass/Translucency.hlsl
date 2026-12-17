#include "Private/ScreenPass/ScreenPassCommon.hlsli"

// RGB is premultiplied radiance, A is the fraction of the scene still visible.
// Write directly to the output format, without rounding the sum to half first.
[numthreads(8, 8, 1)]
void TranslucencyCompositeCS(uint3 thread : SV_DispatchThreadID)
{
    uint2 pixel = thread.xy;
    if (any(pixel >= uint2(passData.parameters.xy))) { return; }
    Texture2D<float4> background = ResourceDescriptorHeap[passData.colorIndex];
    RWTexture2D<float4> target = ResourceDescriptorHeap[passData.outputIndex];
    float4 front = float4(0, 0, 0, 1);
    if (passData.normalIndex != 0xffffffffu)
    {
        Texture2D<float4> layer = ResourceDescriptorHeap[passData.normalIndex];
        float2 uv = (float2(pixel) + 0.5) * passData.inverseSize;
        front = layer.SampleLevel(linearClamp, uv, 0);
    }
    float4 back = background.Load(int3(pixel, 0));
    float3 color = min(back.rgb * front.a + front.rgb, 16376.0);
    target[pixel] = float4(color, back.a);
}
