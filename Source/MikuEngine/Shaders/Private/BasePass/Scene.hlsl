#include "Public/MeshSurface.hlsli"
#include "Public/LocalVertexFactory.hlsli"

VertexOutput VSMain(uint vertexID : SV_VertexID, uint instanceID : SV_InstanceID)
{
    return BuildVertexOutput(vertexID, instanceID);
}
