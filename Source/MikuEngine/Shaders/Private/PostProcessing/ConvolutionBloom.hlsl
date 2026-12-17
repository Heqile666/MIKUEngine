#include "Private/ScreenPass/ScreenPassCommon.hlsli"

// Each line holds two complex signals, R + iG and B + i0. The spatial
// kernel is real, so one spectrum filters both signals independently.
static const uint LineLength = 1024;
static const uint LaneCount = LineLength / 4;
groupshared float4 Exchange[LineLength];

float4 MultiplyComplex(float4 z, float2 w)
{
    return z * w.x + z.yxwz * float4(-w.y, w.y, -w.y, w.y);
}

// Five radix-4 Stockham stages. Each lane owns four samples a quarter of
// a line apart. The final stage already returns them in frequency order.
void TransformLine(inout float4 v[4], uint lane, float direction)
{
    [unroll] for (uint stride = 1; stride <= LaneCount; stride *= 4)
    {
        uint j = lane & (stride - 1);
        float2 w;
        sincos(direction * 1.5707963267948966 * j / stride, w.y, w.x);
        float2 w2 = float2(w.x * w.x - w.y * w.y, 2 * w.x * w.y);
        float4 a = v[0];
        float4 b = MultiplyComplex(v[1], w);
        float4 c = MultiplyComplex(v[2], w2);
        float4 d = MultiplyComplex(MultiplyComplex(v[3], w2), w);
        float4 odd = MultiplyComplex(b - d, float2(0, direction));
        v[0] = (a + c) + (b + d);
        v[1] = (a - c) + odd;
        v[2] = (a + c) - (b + d);
        v[3] = (a - c) - odd;

        if (stride < LaneCount)
        {
            // Reuse one 16 KiB array. Finish the preceding reads before
            // overwriting it, including between the two column transforms.
            GroupMemoryBarrierWithGroupSync();
            uint base = 4 * (lane - j) + j;
            [unroll] for (uint i = 0; i < 4; ++i) { Exchange[base + i * stride] = v[i]; }
            GroupMemoryBarrierWithGroupSync();
            [unroll] for (uint k = 0; k < 4; ++k) { v[k] = Exchange[lane + k * LaneCount]; }
        }
    }
}

[numthreads(LaneCount, 1, 1)]
void BloomForwardCS(uint3 group : SV_GroupID, uint lane : SV_GroupIndex)
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    RWTexture2D<float4> output = ResourceDescriptorHeap[passData.outputIndex];
    float4 v[4];
    [unroll] for (uint i = 0; i < 4; ++i)
    {
        uint x = lane + i * LaneCount;
        v[i] = x < uint(passData.parameters.x) ? float4(source.Load(int3(x, group.x, 0)).rgb, 0) : 0;
    }
    TransformLine(v, lane, -1);
    [unroll] for (uint k = 0; k < 4; ++k) { output[uint2(lane + k * LaneCount, group.x)] = v[k]; }
}

[numthreads(LaneCount, 1, 1)]
void BloomConvolveCS(uint3 group : SV_GroupID, uint lane : SV_GroupIndex)
{
    Texture2D<float4> rows = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float2> spectrum = ResourceDescriptorHeap[passData.bloomIndex];
    RWTexture2D<float4> output = ResourceDescriptorHeap[passData.outputIndex];
    uint height = uint(passData.parameters.y);
    float4 v[4];
    [unroll] for (uint i = 0; i < 4; ++i)
    {
        uint y = lane + i * LaneCount;
        v[i] = y < height ? rows.Load(int3(group.x, y, 0)) : 0;
    }
    TransformLine(v, lane, -1);
    [unroll] for (uint j = 0; j < 4; ++j)
    {
        float2 kernel = spectrum.Load(int3(group.x, lane + j * LaneCount, 0));
        v[j] = MultiplyComplex(v[j], kernel);
    }
    TransformLine(v, lane, 1);
    [unroll] for (uint k = 0; k < 4; ++k)
    {
        uint y = lane + k * LaneCount;
        if (y < height) { output[uint2(group.x, y)] = v[k] / LineLength; }
    }
}

[numthreads(LaneCount, 1, 1)]
void BloomInverseCS(uint3 group : SV_GroupID, uint lane : SV_GroupIndex)
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    RWTexture2D<float4> output = ResourceDescriptorHeap[passData.outputIndex];
    float4 v[4];
    [unroll] for (uint i = 0; i < 4; ++i) { v[i] = source.Load(int3(lane + i * LaneCount, group.x, 0)); }
    TransformLine(v, lane, 1);
    [unroll] for (uint k = 0; k < 4; ++k)
    {
        uint x = lane + k * LaneCount;
        if (x < uint(passData.parameters.x)) { output[uint2(x, group.x)] = float4(v[k].rgb / LineLength, 1); }
    }
}

// Negative normal alpha optionally packs a bloom profile in the integer
// part and a logarithmic gain in the fraction. Other surfaces use profile 0.
SamplerState profilePointClamp : register(s101);

float4 ConvolutionSourcePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> scene = ResourceDescriptorHeap[passData.colorIndex];
    float2 offset = passData.inverseSize * 0.25;
    float2 opposite = float2(offset.x, -offset.y);
    float3 color = scene.SampleLevel(linearClamp, input.uv + offset, 0).rgb;
    color += scene.SampleLevel(linearClamp, input.uv - offset, 0).rgb;
    color += scene.SampleLevel(linearClamp, input.uv + opposite, 0).rgb;
    color += scene.SampleLevel(linearClamp, input.uv - opposite, 0).rgb;
    color *= 0.25;
    float saturation = 0.3;
    if (passData.normalIndex != 0xffffffffu)
    {
        Texture2D<float4> normals = ResourceDescriptorHeap[passData.normalIndex];
        float2 uv = input.position.xy * passData.inverseSize;
        float profile = -normals.SampleLevel(profilePointClamp, uv, 0).a;
        if (profile >= 1)
        {
            // Depth normals store one byte as N/256 so it cannot carry into
            // the profile number. Restore the original UNORM8 scale first.
            float encoded = frac(profile) * (256.0 / 255.0);
            float gain = exp2(encoded * 16 - 8) - 1.0 / 256.0;
            color *= 1.25 * lerp(1, gain, 0.8);
            uint index = uint(profile);
            if (index == 1) { saturation += 0.5; }
            else if (index == 2) { saturation += 1; }
            else if (index == 3 || index == 4) { saturation += 0.8; }
        }
    }
    float peak = max(color.r, max(color.g, color.b));
    float3 chroma = peak > 1e-4 ? color / peak : color;
    return float4(lerp(color, chroma * chroma * peak, saturation), 1);
}

