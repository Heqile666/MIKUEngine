#include "Private/ScreenPass/ScreenPassCommon.hlsli"

SamplerState linearMirror : register(s106);

float LogIntensity(float3 color)
{
    return log2(max(dot(color, 1.0 / 3.0), 1.0 / 1024.0));
}

float4 ExposureReducePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    // Clamp each tap to the centers of the source edge pixels, including odd rows.
    float2 lower = 0.5 * passData.inverseSize;
    float2 delta = passData.direction;
    float2 a = clamp(input.uv - delta, lower, 1 - lower);
    float2 b = clamp(input.uv + delta, lower, 1 - lower);
    float3 sum = source.SampleLevel(linearClamp, float2(b.x, a.y), 0).rgb;
    sum += source.SampleLevel(linearClamp, a, 0).rgb;
    sum += source.SampleLevel(linearClamp, float2(a.x, b.y), 0).rgb;
    sum += source.SampleLevel(linearClamp, b, 0).rgb;
    return float4(max(sum * 0.25, 0), 1);
}

float ExposureLogPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    return LogIntensity(source.Load(int3(input.position.xy, 0)).rgb);
}

// One lane accumulates at most 64 pixels. Each packed half holds up to
// 64 * 512, so the low sum cannot carry into the high sum.
groupshared uint Histogram[32 * 64];

[numthreads(8, 8, 1)]
void LocalExposureGridCS(uint3 tile : SV_GroupID, uint3 thread : SV_GroupThreadID, uint lane : SV_GroupIndex)
{
    Texture2D<float4> source = ResourceDescriptorHeap[passData.colorIndex];
    RWTexture2D<float2> grid = ResourceDescriptorHeap[passData.outputIndex];
    uint2 size;
    source.GetDimensions(size.x, size.y);
    [unroll] for (uint bin = 0; bin < 32; ++bin) { Histogram[bin * 64 + lane] = 0; }
    GroupMemoryBarrierWithGroupSync();
    [loop] for (uint y = 0; y < 8; ++y)
    {
        [loop] for (uint x = 0; x < 8; ++x)
        {
            uint2 p = tile.xy * 64 + thread.xy * 8 + uint2(x, y);
            if (any(p >= size)) { continue; }
            float3 color = source.Load(int3(p, 0)).rgb;
            float logLight = LogIntensity(color);
            float value = saturate((logLight + 10) / 30);
            float z = value * 31;
            [unroll] for (uint offset = 0; offset < 2; ++offset)
            {
                float weight = (offset ? frac(z) : 1 - frac(z)) * 512;
                uint bin = min(uint(z) + offset, 31u);
                Histogram[bin * 64 + lane] += uint(weight * value) | (uint(weight) << 16);
            }
        }
    }
    GroupMemoryBarrierWithGroupSync();
    if (lane >= 32) { return; }
    uint2 sum = 0;
    [unroll] for (uint i = 0; i < 64; ++i)
    {
        uint packed = Histogram[lane * 64 + i];
        sum += uint2(packed & 65535u, packed >> 16);
    }
    float2 result = float2(sum) / 512;
    result.x = 30 * result.x - 10 * result.y;
    grid[uint2(tile.x + lane * ((size.x + 63) / 64), tile.y)] = result;
}

// Pair adjacent Gaussian taps into bilinear samples. The same kernel is
// applied along each axis at 1/32 resolution.
float2 ExposureBlurPS(ScreenVertex input) : SV_Target0
{
    Texture2D<float2> source = ResourceDescriptorHeap[passData.colorIndex];
    static const float2 taps[25] = {
        float2(-23.294813, 5.94803714e-06),
        float2(-21.31048, 3.11374315e-05),
        float2(-19.32659, 0.000140680902),
        float2(-17.343113, 0.000548586366),
        float2(-15.360031, 0.00184639916),
        float2(-13.377306, 0.00536400033),
        float2(-11.394897, 0.0134507138),
        float2(-9.4127655, 0.0291141979),
        float2(-7.4308634, 0.0543970764),
        float2(-5.4491472, 0.0877332538),
        float2(-3.4675741, 0.122145109),
        float2(-1.4860868, 0.146796197),
        float2(0.49535751, 0.152293876),
        float2(2.4768162, 0.136389017),
        float2(4.4583464, 0.105439775),
        float2(6.439991, 0.0703646913),
        float2(8.421793, 0.0405345932),
        float2(10.403795, 0.0201563407),
        float2(12.386069, 0.00865176506),
        float2(14.368629, 0.00320550357),
        float2(16.351532, 0.00102512212),
        float2(18.334808, 0.000282964582),
        float2(20.318485, 6.74143594e-05),
        float2(22.302589, 1.3861928e-05),
        float2(24.000006, 1.75356934e-06)
    };
    float2 value = 0;
    [unroll] for (uint index = 0; index < 25; ++index)
    {
        float2 uv = input.uv + passData.direction * taps[index].x;
        value += source.SampleLevel(linearMirror, uv, 0) * taps[index].y;
    }
    return value;
}

