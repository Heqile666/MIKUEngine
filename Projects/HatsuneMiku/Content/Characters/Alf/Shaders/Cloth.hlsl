// @domain Surface
#include "../../../Shaders/Surfaces/Client/CharacterParameters.hlsli" // @parameters
#include "../../../Shaders/Surfaces/Client/PortraitLightingParameters.hlsli" // @parameters
#include "../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
float AnisotropyNormal = 1; // @group("Anisotropy")
float2 HighlightSaturation = float2(1, 1); // @group("Anisotropy")
#define MATERIAL_ANISOTROPY
#include "Generated/Anisotropy.hlsli"
#include "../../../Shaders/Surfaces/Client/CharacterLighting.hlsli"

float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace,
                          out float4 surfaceMask : SV_Target1) : SV_Target0
{
    return ClientDepthNormals(input, frontFace, surfaceMask, true);
}

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float4 color = ShadeCharacter(input, frontFace, true);
    return SurfaceOutput(color.rgb, color.a);
}
