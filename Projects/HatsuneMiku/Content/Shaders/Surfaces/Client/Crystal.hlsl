// @domain Surface
#include "CharacterParameters.hlsli" // @parameters
#include "PortraitLightingParameters.hlsli" // @parameters
#include "../Portrait/PortraitProbeParameters.hlsli" // @parameters
Texture2D CrystalMask; // @default(black)
Texture2D CrystalColor; // @srgb
Texture2D CrystalNoise; // @default(gray)
Texture2D CrystalNormal; // @default(normal)
Texture2D CrystalDepth; // @default(black)
Texture2D FlashMap; // @default(black)
float2 FlashScale = float2(20, 20); // @group("Crystal")
float Glint = 0.6; // @range(0, 1)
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
    float3 normal = normalize(input.normal);
    float3 tangent = input.tangent.xyz;
    float3 bitangent = cross(normal, tangent) * input.tangent.w;
    float2 offset = float2(dot(view, tangent), dot(view, bitangent));
    float depth = CrystalDepth.Sample(linearWrap, input.uv).r;
    float2 facet = CrystalNormal.Sample(linearWrap, input.uv).rg * 2 - 1;
    float2 uv = input.uv + 0.04 * (depth * offset + facet);
    float3 tint = CrystalColor.Sample(linearWrap, uv).rgb;
    float variation = CrystalNoise.Sample(linearWrap, uv).r;
    float mask = CrystalMask.Sample(linearWrap, input.uv).r;
    float flash = FlashMap.Sample(linearWrap, uv * FlashScale).r;
    float edge = 1 - saturate(abs(dot(normal, view)));
    color.rgb += mask * tint * (variation * edge + Glint * flash);
    return SurfaceOutput(color.rgb, color.a);
}
