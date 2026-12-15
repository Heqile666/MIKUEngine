#include "Public/MeshSurface.hlsli"

void DepthOnlyPS(VertexOutput input)
{
    SampleSurface(input);
}

float4 DepthNormalsPS(VertexOutput input) : SV_Target0
{
    return DefaultDepthNormals(input);
}
