#include "MeshSurface.hlsli"

// DefaultSurfaceShader declares one Texture2D. A custom surface without a
// matching parameter supplies only its tint to built-in passes.
float4 SampleDefaultSurface(VertexOutput input)
{
    if (bindings.materialOffset == 0xffffffffu) { return ApplySurfaceTint(1.0); }
    Texture2D<float4> BaseColorMap = ResourceDescriptorHeap[LoadSurfaceWord(0u)];
    return SampleSurface(input, BaseColorMap);
}
