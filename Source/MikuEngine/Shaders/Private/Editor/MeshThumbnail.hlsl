#include "Public/MeshVertex.hlsli"

cbuffer Preview : register(b999)
{
    float4x4 normalizedToClip;
    float3 boundsCenter;
    float inverseExtent;
    float3 cameraPosition;
    uint vertexIndex;
};

struct PreviewVertex
{
    float4 clip : SV_Position;
    float3 position : TEXCOORD0;
    float3 normal : NORMAL;
};

PreviewVertex VSMain(uint id : SV_VertexID)
{
    StructuredBuffer<Vertex> vertices = ResourceDescriptorHeap[vertexIndex];
    Vertex vertex = vertices[id];
    PreviewVertex result;
    result.position = (vertex.position - boundsCenter) * inverseExtent;
    result.normal = vertex.normal;
    result.clip = mul(normalizedToClip, float4(result.position, 1.0));
    return result;
}

float4 PSMain(PreviewVertex input) : SV_Target
{
    float3 view = normalize(cameraPosition - input.position);
    float3 normal = input.normal;
    if (dot(normal, normal) < 1e-8) { normal = cross(ddx(input.position), ddy(input.position)); }
    normal *= rsqrt(max(dot(normal, normal), 1e-12));
    if (dot(normal, view) < 0.0) { normal = -normal; }

    // A soft studio key, cool bounce and narrow silhouette highlight reveal curvature
    // even when the source mesh has no textures or material assignments.
    const float3 key = normalize(float3(-0.55, 0.76, 0.55));
    const float3 rimLight = normalize(float3(0.65, 0.45, -0.62));
    float keyDiffuse = saturate(dot(normal, key));
    float sky = normal.y * 0.5 + 0.5;
    float highlight = pow(saturate(dot(normal, normalize(key + view))), 28.0);
    float rim = pow(1.0 - saturate(dot(normal, view)), 2.0) * saturate(dot(normal, rimLight));
    float3 linearColor = lerp(float3(0.055, 0.070, 0.098), float3(0.20, 0.23, 0.27), sky)
                       + keyDiffuse * float3(0.48, 0.46, 0.42) + highlight * 0.16
                       + rim * float3(0.18, 0.22, 0.28);
    return float4(pow(saturate(linearColor), 1.0 / 2.2), 1.0);
}
