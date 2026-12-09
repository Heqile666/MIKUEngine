#include "MeshSurface.hlsli"

VertexOutput ScreenSurfaceVS(uint vertexID : SV_VertexID)
{
    VertexOutput output = (VertexOutput)0;
    float2 corner = float2((vertexID << 1) & 2, vertexID & 2);
    output.position = float4(corner * 2.0 - 1.0, 0.0, 1.0);
    output.uv = float2(corner.x, 1.0 - corner.y);
    return output;
}

VertexOutput VSMain(uint vertexID : SV_VertexID)
{
    StructuredBuffer<Vertex> vertices = ResourceDescriptorHeap[draw.vertexBufferIndex];
    StructuredBuffer<DrawTransform> transforms = ResourceDescriptorHeap[draw.transformsBufferIndex];
    DrawTransform transform = transforms[draw.transformIndex];
    Vertex vertex = vertices[draw.firstVertex + vertexID];
    VertexOutput result;
    result.position = mul(transform.localToClip, float4(vertex.position, 1.0));
    if (draw.isSky) { result.position.z = 0.0; }
    result.normal = mul((float3x3)transform.normalToWorld, vertex.normal);
    result.worldPosition = mul(transform.localToWorld, float4(vertex.position, 1.0)).xyz;
    result.viewNormal = mul((float3x3)transform.normalToView, vertex.normal);
    result.uv = vertex.uv;
    result.uv1 = vertex.uv1;
    [unroll] for (uint channel = 0; channel < 8; ++channel)
    {
        result.custom[channel] = 0.0;
        if (channel * 16 < draw.customVertexStride)
        {
            ByteAddressBuffer attributes = ResourceDescriptorHeap[draw.customVertexBufferIndex];
            result.custom[channel] = asfloat(attributes.Load4((draw.firstVertex + vertexID) * draw.customVertexStride + channel * 16));
        }
    }
    return result;
}

