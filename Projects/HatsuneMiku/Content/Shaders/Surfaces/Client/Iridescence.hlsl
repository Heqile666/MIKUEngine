// @domain Surface
#include "CharacterParameters.hlsli" // @parameters
#include "PortraitLightingParameters.hlsli" // @parameters
#include "../Portrait/PortraitProbeParameters.hlsli" // @parameters
Texture2D IridescenceMask; // @default(black)
Texture2D IridescenceRamp; // @srgb
Texture2D SpecularMask; // @default(black)
Texture2D SpecularRamp; // @srgb
Texture2D IridescenceNoise; // @default(gray)
float RampRange = 1; // @group("Iridescence") @range(0, 8)
float RampOffset = 0; // @range(-1, 1)
#include "CharacterLighting.hlsli"

float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace,
                          out float4 surfaceMask : SV_Target1) : SV_Target0
{
    return ClientDepthNormals(input, frontFace, surfaceMask);
}

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float4 color = ShadeCharacter(input, frontFace);
    float3 view = normalize(GetViewUniforms().cameraPosition.xyz - input.worldPosition);
    float edge = 1 - saturate(abs(dot(view, normalize(input.normal))));
    float noise = IridescenceNoise.Sample(linearWrap, input.uv).r - 0.5;
    float2 uv = float2(edge + noise * 0.15, 0.5);
    float coating = IridescenceMask.Sample(linearWrap, input.uv).r;
    float gloss = SpecularMask.Sample(linearWrap, input.uv).r;
    float3 tint = IridescenceRamp.Sample(linearClamp, uv).rgb;
    float3 reflection = SpecularRamp.Sample(linearWrap, float2(uv.x * RampRange + RampOffset, 0.5)).rgb;
    color.rgb = lerp(color.rgb, color.rgb * tint, coating) + reflection * (edge * gloss);
    return SurfaceOutput(color.rgb, color.a);
}
