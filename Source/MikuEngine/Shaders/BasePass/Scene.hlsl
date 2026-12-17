#include "MeshSurface.hlsli"
#include "LocalVertexFactory.hlsli"

VertexOutput VSMain(uint vertexID : SV_VertexID, uint instanceID : SV_InstanceID)
{
    return BuildVertexOutput(vertexID, instanceID);
}
