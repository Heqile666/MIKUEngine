#include "MeshSurface.hlsli"

void DepthOnlyPS(VertexOutput input)
{
    SampleSurface(input);
}

float4 DepthNormalsPS(VertexOutput input) : SV_Target0
{
    SampleSurface(input);
    return float4(normalize(input.normal) * 0.5 + 0.5, 1.0);
}
