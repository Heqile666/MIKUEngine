#include "BasePass/DefaultSurface.hlsli"
#include "MeshLighting.hlsli"
#include "GBuffer.hlsli"

GBufferOutput GBufferPSMain(VertexOutput Input)
{
    float4 Surface = SampleDefaultSurface(Input);
    return EncodeGBuffer(Input, normalize(Input.normal), Surface.rgb, 0, 1, 0, 0, 1, GBufferDefaultLit, 0);
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 color = SampleDefaultSurface(input);
    float3 normal = normalize(input.normal);
    return SurfaceOutput(color.rgb * EvaluateDefaultLighting(input.worldPosition, normal), color.a);
}
