#include "BasePass/DefaultSurface.hlsli"

// Directional casters with solid coverage use raster depth alone.
void OpaqueShadowPS() {}

void DepthOnlyPS(VertexOutput input)
{
    SampleDefaultSurface(input);
}

void TranslucentSelectionPS(VertexOutput input)
{
    clip(SampleDefaultSurface(input).a - 1.0 / 255.0);
}

float4 DepthNormalsPS(VertexOutput input) : SV_Target0
{
    SampleDefaultSurface(input);
    return DefaultDepthNormals(input);
}
