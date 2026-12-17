#include "Public/MeshSurface.hlsli"
#include "Public/LocalVertexFactory.hlsli"

VertexOutput VSMain(uint vertexID : SV_VertexID, uint instanceID : SV_InstanceID)
{
    return BuildVertexOutput(vertexID, instanceID);
}

// Raster sky vertices are pinned to the far plane. Use the interpolated
// world position for the finite background range in the reflection pass.
float ReflectionSkyDepthPS(VertexOutput input) : SV_Target0
{
    ViewUniforms view = GetViewUniforms();
    float distance = dot(view.cameraPosition.xyz - input.worldPosition, view.worldToView[2].xyz);
    return distance > 0 ? saturate(view.depthReconstruction.z / distance) : 0;
}
