// @domain Surface
#include "CharacterParameters.hlsli" // @parameters
#include "PortraitLightingParameters.hlsli" // @parameters
#include "../Portrait/PortraitProbeParameters.hlsli" // @parameters
float UseMeshTangentSign = 0; // @group("Surface") @range(0, 1) @label("Use mesh tangent sign")
#include "CharacterLighting.hlsli"

float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace,
                          out float4 surfaceMask : SV_Target1) : SV_Target0
{
    return ClientDepthNormals(input, frontFace, surfaceMask, UseMeshTangentSign > 0.5);
}

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float4 color = ShadeCharacter(input, frontFace, UseMeshTangentSign > 0.5);
    return SurfaceOutput(color.rgb, color.a);
}
