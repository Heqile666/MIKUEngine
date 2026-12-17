#include "Public/MeshSurface.hlsli"

// Directional casters with solid coverage use raster depth alone.
void OpaqueShadowPS() {}

void DepthOnlyPS(VertexOutput input)
{
    SampleSurface(input);
}

float4 DepthNormalsPS(VertexOutput input) : SV_Target0
{
    return DefaultDepthNormals(input);
}
