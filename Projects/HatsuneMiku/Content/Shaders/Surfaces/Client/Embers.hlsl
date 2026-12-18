// @domain Surface
#include "CharacterParameters.hlsli" // @parameters
#include "PortraitLightingParameters.hlsli" // @parameters
#include "../Portrait/PortraitProbeParameters.hlsli" // @parameters
Texture2D FireMask; // @default(black)
Texture2D FireNoise; // @default(gray)
Texture2D EmissiveFlow; // @default(black)
Texture2D Glitter; // @default(black)
Texture2D VerticalRamp; // @srgb
float RampStrength = 0; // @group("Gradient") @range(0, 1)
float3 FireColor1 = float3(0.2, 0.04, 0); // @group("Embers") @color
float3 FireColor2 = float3(0.8, 0.12, 0); // @color
float3 FireColor3 = float3(8, 1.5, 0); // @color
float4 FireMotion = float4(6, 4, 0.1, 0.1); // @label("Tiling and speed")
float FireStrength = 1; // @range(0, 8)
#include "CharacterLighting.hlsli"

float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace,
                          out float4 surfaceMask : SV_Target1) : SV_Target0
{
    return ClientDepthNormals(input, frontFace, surfaceMask);
}

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float4 color = ShadeCharacter(input, frontFace);
    float time = GetViewUniforms().worldTimeSeconds;
    float2 uv = input.uv * FireMotion.xy + time * FireMotion.zw;
    float noise = FireNoise.Sample(linearWrap, uv).r;
    float mask = FireMask.Sample(linearWrap, input.uv).r;
    float flow = EmissiveFlow.Sample(linearWrap, input.uv + float2(0, -0.2 * time)).r;
    float heat = saturate(mask * (1 + noise + flow));
    float3 flame = lerp(FireColor1, FireColor2, smoothstep(0, 0.45, heat));
    flame = lerp(flame, FireColor3, smoothstep(0.62, 1, heat));
    float sparkle = Glitter.Sample(linearWrap, input.uv).r * pow(noise, 8);
    float3 ramp = VerticalRamp.Sample(linearClamp, float2(0.5, input.uv.y)).rgb;
    color.rgb *= lerp(1, ramp, RampStrength);
    color.rgb += flame * (heat * FireStrength) + sparkle;
    return SurfaceOutput(color.rgb, color.a);
}
