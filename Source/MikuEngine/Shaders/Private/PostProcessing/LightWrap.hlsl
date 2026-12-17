#include "Private/ScreenPass/ScreenPassCommon.hlsli"

// Initialize the whole target. A partial texture copy leaves the odd
// edge undefined and cannot initialize a placed D3D12 render target.
float4 LightWrapCoveragePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> mask = ResourceDescriptorHeap[passData.colorIndex];
    uint width, height;
    mask.GetDimensions(width, height);
    uint2 pixel = min(uint2(input.position.xy), uint2(width, height) - 1u);
    float4 value = mask.Load(int3(pixel, 0));
    // In offset mode the point sampler selects both coverage and its source
    // texel within the 2x2 footprint, including a replicated row or column.
    if (passData.parameters.x != 0) { value.ba = float2(pixel & 1u); }
    return value;
}

// The dual filter uses the destination footprint for UVs and source
// texels for the kernel. This distinction matters at odd mip extents.
float4 DiagonalTaps(Texture2D<float4> input, float2 uv, float2 delta)
{
    return input.SampleLevel(linearClamp, uv + float2(delta.x, -delta.y), 0)
         + input.SampleLevel(linearClamp, uv - delta, 0)
         + input.SampleLevel(linearClamp, uv + delta, 0)
         + input.SampleLevel(linearClamp, uv + float2(-delta.x, delta.y), 0);
}

float4 LightWrapDownPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    float2 uv = input.position.xy * passData.direction;
    return DiagonalTaps(source, uv, 0.5 * passData.inverseSize) * 0.125
         + source.SampleLevel(linearClamp, uv, 0) * 0.5;
}

float4 LightWrapUpPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    float2 uv = input.position.xy * passData.direction;
    float2 dx = float2(passData.inverseSize.x, 0);
    float2 dy = float2(0, passData.inverseSize.y);
    float4 diagonal = DiagonalTaps(source, uv, 0.5 * passData.inverseSize) * (1.0 / 6.0);
    float4 axial = (source.SampleLevel(linearClamp, uv + dy, 0)
                  + source.SampleLevel(linearClamp, uv - dx, 0)
                  + source.SampleLevel(linearClamp, uv + dx, 0)
                  + source.SampleLevel(linearClamp, uv - dy, 0)) * (1.0 / 12.0);
    if (passData.blurredIndex == 0xffffffffu) { return diagonal + axial; }
    // Retain the high-frequency background on the last reconstruction step.
    Texture2D<float4> setup = ResourceDescriptorHeap[passData.blurredIndex];
    float4 sharp = setup.Load(int3(input.position.xy, 0));
    return sharp + ((diagonal - sharp) + axial) * (1.0 - 0.9);
}
