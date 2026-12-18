// @domain Surface
#include "CharacterParameters.hlsli" // @parameters
#include "PortraitLightingParameters.hlsli" // @parameters
#include "../Portrait/PortraitProbeParameters.hlsli" // @parameters
Texture2D DissolveMask;
Texture2D FlowMap; // @default(black)
Texture2D RefractionMap; // @default(gray)
float Visibility = 1; // @group("Dissolve") @range(0, 1)
float FlowSpeed = 0.4; // @group("Flow")
float FlowStrength = 0; // @range(0, 3)
float RefractionStrength = 1; // @range(0, 10)
float4 CenterUV = float4(1, 1, 0, 0);
float4 RefractionUV = float4(1, 1, 0, 0);
float2 PannerSpeed = float2(0, 1);
float UsePanner = 1; // @range(0, 1)
float RotatorSpeed = 1;
float ParallaxStrength = 0; // @range(-1, 1)
float CentralContrast = 0.8; // @range(0, 1)
float CenterBrightening = 0.3; // @range(0, 3)
float3 CenterTint = float3(1, 1, 1); // @color
float3 EdgeTint = float3(1, 1, 1); // @color
float2 PackedEmission = float2(0, 0); // @group("Emission") @label("MRA alpha in light / shade")
float EmissionSaturation = 1; // @range(0, 3)
#include "CharacterLighting.hlsli"

float GetMaterialCoverage(VertexOutput input)
{
    float alpha = BaseColorMap.Sample(linearWrap, input.uv).a * draw.baseColorFactor.a;
    float mask = DissolveMask.Sample(linearWrap, input.uv).r;
    return min(alpha - draw.alphaThreshold, mask - (1 - Visibility));
}

float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace,
                          out float4 surfaceMask : SV_Target1) : SV_Target0
{
    return ClientDepthNormals(input, frontFace, surfaceMask);
}

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float4 color = ShadeCharacter(input, frontFace);
    if (any(PackedEmission > 0))
    {
        // MIT_Weapon_Emissive reads MRA.a at full resolution, independent of
        // diffuse opacity. The narrow red inlays disappear at coarser mips.
        float4 packed = MaterialMap.SampleLevel(linearWrap, input.uv, 0);
        float3 base = BaseColorMap.Sample(linearWrap, input.uv).rgb * draw.baseColorFactor.rgb;
        float3 n = GetClientNormal(input, frontFace);
        float lit = smoothstep(-0.16, 0.24, dot(n, GetPortraitKeyLight().direction));
        float3 emission = lerp(dot(base, float3(0.3, 0.59, 0.11)), base, EmissionSaturation);
        color.rgb += max(0, emission) * packed.a * lerp(PackedEmission.y, PackedEmission.x, lit);
    }
    if (FlowStrength > 0)
    {
        // Rifle lens PS ECACBA97 uses tangent-space parallax, then a
        // rotation/pan blend about the texture center, then refraction.
        float time = GetViewUniforms().worldTimeSeconds;
        float3 v = GetPortraitView(input);
        float3 n = GetClientNormal(input, frontFace);
        float3 t = normalize(input.tangent.xyz);
        float3 b = cross(normalize(input.normal), t) * input.tangent.w;
        float2 parallax = float2(dot(t, v), dot(b, v)) * ParallaxStrength;
        float2 uv = input.uv * CenterUV.xy + CenterUV.zw + parallax;
        float sine, cosine;
        sincos(0.15 * RotatorSpeed * time, sine, cosine);
        float2 spun = mul(float2x2(cosine, -sine, sine, cosine), uv - 0.5) + 0.5;
        float2 shift = lerp(spun, uv + time * PannerSpeed, UsePanner);
        float3 field = FlowMap.SampleLevel(linearWrap, shift, 0).rgb;
        float luma = dot(field, float3(0.30, 0.59, 0.11));
        field *= saturate(lerp(luma, smoothstep(0, 1, luma), CentralContrast) / max(0.001, luma));
        float facing = saturate(dot(normalize(input.normal), v));
        field = lerp(field * field, field, smoothstep(0, 1, facing));
        float3 ray = refract(-v, n, 0.5);
        float2 lookup = float2(dot(ray, t), dot(ray, b)) * RefractionUV.xy + RefractionUV.zw;
        float3 refracted = RefractionMap.SampleLevel(linearWrap, lookup - input.uv * FlowSpeed, 0).rgb;
        float3 tinted = field * lerp(EdgeTint, CenterTint, facing * facing) * CenterBrightening;
        float fresnel = 0.04 + 0.96 * pow(1 - facing, 3);
        color.rgb += FlowStrength * lerp(tinted, refracted * field * RefractionStrength, fresnel);
    }
    return SurfaceOutput(color.rgb, color.a);
}
