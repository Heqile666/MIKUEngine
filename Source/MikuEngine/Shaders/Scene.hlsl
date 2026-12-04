#include "MeshSurface.hlsli"

VertexOutput VSMain(uint vertexID : SV_VertexID)
{
    StructuredBuffer<Vertex> vertices = ResourceDescriptorHeap[draw.vertexBufferIndex];
    StructuredBuffer<DrawTransform> transforms = ResourceDescriptorHeap[draw.transformsBufferIndex];
    DrawTransform transform = transforms[draw.transformIndex];
    Vertex vertex = vertices[draw.firstVertex + vertexID];
    VertexOutput result;
    result.position = mul(transform.localToClip, float4(vertex.position, 1.0));
    result.normal = mul((float3x3)transform.normalToWorld, vertex.normal);
    result.worldPosition = mul(transform.localToWorld, float4(vertex.position, 1.0)).xyz;
    result.viewNormal = mul((float3x3)transform.normalToView, vertex.normal);
    result.uv = vertex.uv;
    return result;
}

