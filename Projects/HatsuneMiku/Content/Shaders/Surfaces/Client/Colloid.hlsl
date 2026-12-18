// @domain Surface
Texture2D BaseColorMap; // @srgb @label("Tube noise")
Texture2D NormalMap; // @default(normal)
Texture2D DetailNormal; // @default(normal)
float NormalStrength = 1; // @group("Liquid") @range(0, 2)
float4 NormalMotion = float4(1, 1, 0, 0); // @label("Tiling and velocity")
float4 NoiseUV = float4(1, 1, 0, 0); // @label("Noise tiling and offset")
float NoiseSpeed = 0; // @range(-1, 1)
float Roughness = 0.4; // @range(0.01, 1)
float ParallaxStrength = 0; // @range(-1, 1)
float3 EdgeTint = float3(1, 1, 1); // @color
float3 SpecularTint = float3(1, 1, 1); // @color
float2 FresnelRange = float2(0.5, 0.3); // @label("Fresnel offset and softness")
float2 RefractionDepth = float2(0.35, 0.4); // @group("Refraction")
float2 DepthDesaturation = float2(0, 0);
float DetailsThickness = 0.21;
float DetailsRange = 0.3;
float4 DistortionUV = float4(1, 1, 0, 0);
float DistortionStrength = 0;
float3 GlitterTint = float3(1, 1, 1); // @group("Glitter") @color
float GlitterStrength = 0;
float4 FlareUV = float4(30, 38, 0, 0);
float FlareSpeed = 0;
float FlareStrength = 0;
float FlareSize = 0.1;
float BloomScale = 1; // @range(0, 4)
#include "PortraitLightingParameters.hlsli" // @parameters
#include "../Portrait/PortraitLighting.hlsli"

float3 UnpackLiquidNormal(float2 encoded)
{
    float2 xy = 2 * encoded - 1;
    return float3(xy, sqrt(saturate(1 - dot(xy, xy))));
}

float3 LiquidNormal(VertexOutput input, bool frontFace)
{
    // M_NewCharacterColloid t13/t14 scroll in opposite directions.
    float2 phase = frac(NormalMotion.zw * GetViewUniforms().worldTimeSeconds);
    float2 uv = input.uv * NormalMotion.xy;
    float3 a = UnpackLiquidNormal(NormalMap.Sample(linearWrap, uv + phase).rg);
    float3 b = UnpackLiquidNormal(DetailNormal.Sample(linearWrap, uv - phase).rg);
    float3 n = NormalizePortraitVector((a + b) * float3(NormalStrength, NormalStrength, 1));
    return GetPortraitNormal(input, 0.5 + n.xy * float2(0.5, -0.5), 1, frontFace);
}

float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace,
                          out float4 surfaceMask : SV_Target1) : SV_Target0
{
    surfaceMask = PortraitSurfaceMask(0);
    return float4(LiquidNormal(input, frontFace) * 0.5 + 0.5, 1);
}

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float3 view = GetPortraitView(input);
    float3 n = LiquidNormal(input, frontFace);
    float time = GetViewUniforms().worldTimeSeconds;
    float2 uv = input.uv * NoiseUV.xy + NoiseUV.zw;
    float2 shift = BaseColorMap.Sample(linearWrap, input.uv * DistortionUV.xy + time * DistortionUV.zw).rg;
    float2 ray = float2(dot(input.tangent.xyz, view), dot(cross(n, input.tangent.xyz), view) * input.tangent.w);
    float2 offset = ray * ParallaxStrength + (shift - 0.5) * DistortionStrength;
    float2 drift = time * NoiseSpeed;
    float3 noise = 0.5 * (BaseColorMap.Sample(linearWrap, uv + offset + drift).rgb +
                          BaseColorMap.Sample(linearWrap, uv - offset - drift).rgb);
    // M_NewCharacterColloid uses this optical path to attenuate each
    // channel separately. The liquid is darker in the middle of the tube.
    const float3 luma = float3(0.30, 0.59, 0.11);
    float intensity = dot(noise, luma);
    float facing = saturate(abs(dot(view, n)));
    float path = facing * facing;
    path += path * (1 - path) * (2 * intensity - 1);
    float thickness = lerp(RefractionDepth.x, RefractionDepth.y, path);
    thickness = lerp(thickness, DetailsThickness, smoothstep(0.5, 0.5 + max(DetailsRange, 0.001), intensity));
    float3 absorption = pow(max(noise, 0.00001), 4 * max(thickness, 0.001));
    absorption = lerp(absorption, dot(absorption, luma), lerp(DepthDesaturation.x, DepthDesaturation.y, saturate(thickness)));
    float width = max(0.001, FresnelRange.y);
    float edge = smoothstep(FresnelRange.x - width, FresnelRange.x + width, 1 - abs(dot(view, n)));
    FPortraitLighting light = EvaluatePortraitLighting(input, n, lerp(128, 8, Roughness), 0.15);
    float3 tube = lerp(draw.baseColorFactor.rgb, EdgeTint, edge) * max(0, absorption);
    float2 cell = input.uv * FlareUV.xy + FlareUV.zw;
    float seed = frac(sin(dot(floor(cell), float2(269.5, 183.3))) * 43758.5453);
    float flash = saturate(sin(6.283185 * (time * FlareSpeed + seed)));
    float radius = max(0.001, FlareSize);
    float footprint = max(length(fwidth(cell)), radius);
    float sparkle = saturate(1 - length(frac(cell) - 0.5) / footprint) * radius / footprint;
    float3 glitter = GlitterTint * GlitterStrength * FlareStrength * sparkle * pow(flash, 8);
    return SurfaceOutput(tube * light.Diffuse * BloomScale + glitter + SpecularTint * light.Specular * 0.22 + light.Rim * tube, 1);
}
