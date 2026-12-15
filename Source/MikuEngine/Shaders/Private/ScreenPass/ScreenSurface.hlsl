#include "Public/MeshSurface.hlsli"

VertexOutput ScreenSurfaceVS(uint vertexID : SV_VertexID)
{
    VertexOutput output = (VertexOutput)0;
    float2 corner = float2((vertexID << 1) & 2, vertexID & 2);
    output.position = float4(corner * 2.0 - 1.0, 0.0, 1.0);
    output.uv = float2(corner.x, 1.0 - corner.y);
    return output;
}
