#include "Public/MeshVertex.hlsli"
#include "Shared/ShaderRoot.h"

// Snapshot the skinned position before the next upload reuses the vertex buffer.
[numthreads(64, 1, 1)]
void SavePositionsCS(uint3 id : SV_DispatchThreadID)
{
    StructuredBuffer<uint> outputs = ResourceDescriptorHeap[bindings.passBuffer];
    StructuredBuffer<uint4> sections = ResourceDescriptorHeap[bindings.drawBuffer];
    uint4 range = sections[bindings.drawIndex];
    if (id.x >= range.w) { return; }
    StructuredBuffer<Vertex> vertices = ResourceDescriptorHeap[range.x];
    RWStructuredBuffer<float3> positions = ResourceDescriptorHeap[outputs[0]];
    positions[range.z + id.x] = vertices[range.y + id.x].position;
}
