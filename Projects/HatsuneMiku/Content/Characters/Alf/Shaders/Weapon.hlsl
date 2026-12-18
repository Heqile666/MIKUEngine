// @domain Surface
#include "../../../Shaders/Surfaces/Client/CharacterParameters.hlsli" // @parameters
#include "../../../Shaders/Surfaces/Client/PortraitLightingParameters.hlsli" // @parameters
#include "../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
float AnisotropyNormal = 1; // @group("Anisotropy")
float2 HighlightSaturation = float2(1, 1); // @group("Anisotropy")
Texture2D DissolveMask;
float Visibility = 1; // @group("Dissolve") @range(0, 1)
float2 PackedEmission = float2(0, 0); // @group("Emission")
float EmissionSaturation = 1; // @range(0, 3)
#define MATERIAL_ANISOTROPY
#include "Generated/Anisotropy.hlsli"
#include "../../../Shaders/Surfaces/Client/CharacterLighting.hlsli"

float GetMaterialCoverage(VertexOutput input)
{
    float alpha = BaseColorMap.Sample(linearWrap, input.uv).a * draw.baseColorFactor.a;
    float mask = DissolveMask.Sample(linearWrap, input.uv).r;
    return min(alpha - draw.alphaThreshold, mask - (1 - Visibility));
}

float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace,
                          out float4 surfaceMask : SV_Target1) : SV_Target0
{
    return ClientDepthNormals(input, frontFace, surfaceMask, true);
}

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float4 color = ShadeCharacter(input, frontFace, true);
    if (any(PackedEmission > 0))
    {
        float mask = MaterialMap.SampleLevel(linearWrap, input.uv, 0).a;
        float3 base = BaseColorMap.Sample(linearWrap, input.uv).rgb * draw.baseColorFactor.rgb;
        float3 n = GetClientNormal(input, frontFace, true);
        float lit = smoothstep(-0.16, 0.24, dot(n, GetPortraitKeyLight().direction));
        float3 emission = lerp(dot(base, float3(0.3, 0.59, 0.11)), base, EmissionSaturation);
        color.rgb += max(0, emission) * mask * lerp(PackedEmission.y, PackedEmission.x, lit);
    }
    return SurfaceOutput(color.rgb, color.a);
}
