#include "Shared/ScreenPassData.h"
#include "Shared/ShaderRoot.h"

ScreenPassConstants GetScreenPassData()
{
    StructuredBuffer<ScreenPassConstants> records = ResourceDescriptorHeap[bindings.passBuffer];
    return records[bindings.passIndex];
}

static const ScreenPassConstants passData = GetScreenPassData();
SamplerState linearClamp : register(s104);

struct ScreenVertex
{
    float4 position : SV_Position;
    float2 uv : TEXCOORD0;
};
