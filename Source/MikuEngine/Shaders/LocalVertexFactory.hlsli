VertexOutput BuildVertexOutput(uint vertexID, uint instanceID)
{
    StructuredBuffer<Vertex> vertices = ResourceDescriptorHeap[draw.vertexBufferIndex];
    VertexOutput result = (VertexOutput)0;
    result.instanceID = draw.firstInstance + instanceID;
    DrawTransform transform = GetDrawTransform(result);
    Vertex vertex = vertices[draw.firstVertex + vertexID];
    result.position = mul(transform.localToClip, float4(vertex.position, 1.0));
    if (draw.isSky) { result.position.z = 0.0; }
    result.normal = mul((float3x3)transform.normalToWorld, vertex.normal);
    result.worldPosition = mul(transform.localToWorld, float4(vertex.position, 1.0)).xyz;
    result.viewNormal = mul((float3x3)transform.normalToView, vertex.normal);
    result.uv = vertex.uv;
    result.uv1 = vertex.uv1;
    float3x3 localToWorld = (float3x3)transform.localToWorld;
    float3 tangent = mul(localToWorld, vertex.tangent.xyz);
    float parity = determinant(localToWorld) < 0.0 ? -1.0 : 1.0;
    result.tangent = float4(tangent * rsqrt(max(dot(tangent, tangent), 1e-16)), vertex.tangent.w * parity);
    result.color = vertex.color;
    return result;
}
