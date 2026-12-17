// @domain Surface
#include "../../../Shaders/Surfaces/Portrait/PortraitParameters.hlsli" // @parameters
Texture2D NormalMap; // @group("Gilding") @default(normal)
Texture2D SurfaceMasks; // @default(gray)
Texture2D HighlightMatCap; // @default(black)
Texture2D GoldRamp; // @default(gray)
float MatCapRotation = 0; // @range(-180, 180) @label("Reflection rotation (deg)")
float FacetContrast = 0; // @range(0, 1)
float NormalStrength = 0.85; // @range(0, 1)
float3 MetalTint = float3(1, 0.78, 0.5); // @color
float SpecularStrength = 0.18; // @range(0, 3)
float RampStrength = 0; // @range(0, 1)
float3 EmissionTint = float3(1, 0.19, 0.015); // @group("Emission") @color
float3 GlowMask = float3(0, 0, 1);
float DiffuseMetal = 0.5; // @group("Metal response") @range(0, 1)
float GlintPower = 80; // @range(1, 256)
float KeyReflection = 1; // @range(0, 4)
float PolishedGlint = 0; // @range(0, 4) @label("Polished edges")
float EmberStrength = 0; // @range(0, 6)

#include "../../../Shaders/Surfaces/Portrait/PortraitLighting.hlsli"

float GetMaterialCoverage(VertexOutput Input)
{
    return SamplePortraitBase(Input).a - draw.alphaThreshold;
}

float3 GetMetalNormal(VertexOutput Input, bool bFrontFace)
{
    return GetPortraitNormal(Input, NormalMap.Sample(linearWrap, Input.uv).rg, NormalStrength, bFrontFace);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    SurfaceMask = PortraitSurfaceMask(SurfaceMasks.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()).r);
    return float4(GetMetalNormal(Input, bFrontFace) * 0.5 + 0.5, 1);
}

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    float3 N = GetMetalNormal(Input, bFrontFace);
    float4 Base = SamplePortraitBase(Input);
    float3 Masks = SurfaceMasks.Sample(linearWrap, Input.uv).rgb;
    FPortraitLighting Light = EvaluatePortraitLighting(Input, N, GlintPower, 0.05);
    float3 ViewN = mul((float3x3)GetViewUniforms().worldToView, N);
    float S, C;
    sincos(radians(MatCapRotation), S, C);
    float2 Disc = mul(float2x2(C, -S, S, C), ViewN.xy);
    float2 MatCapUV = Disc * float2(0.5, -0.5) + 0.5;
    float3 Reflection = HighlightMatCap.Sample(linearClamp, MatCapUV).rgb;
    float3 Ramp = GoldRamp.Sample(linearClamp, float2(0.5, saturate(0.5 - ViewN.y * 0.5))).rgb;
    float3 Alloy = lerp(MetalTint, Ramp * MetalTint, RampStrength);
    float3 Color = Base.rgb * Alloy * Light.Diffuse;
    float Metallic = saturate(Masks.r);
    float Gloss = 1 - saturate(Masks.g);
    Color *= lerp(1, DiffuseMetal, Metallic);
    float Glint = smoothstep(0.28, 0.9, max(Reflection.r, Light.Specular.r));
    Color += Glint * Alloy * RampStrength * Metallic * Light.Diffuse;
    float3 Highlight = Reflection * Light.Diffuse + Light.Specular * KeyReflection;
    Color += Highlight * MetalTint * SpecularStrength * (Gloss + Metallic);
    // Narrow the brightest part of the captured reflection on polished metal.
    // Filter the threshold across the pixel footprint at oblique angles.
    float Peak = dot(Reflection, float3(0.2126, 0.7152, 0.0722));
    float Width = max(fwidth(Peak), 0.04);
    float Band = smoothstep(0.68 - Width, 0.84 + Width, Peak);
    Color += PolishedGlint * Band * Metallic * Reflection * MetalTint * Light.Diffuse;
    float Facing = saturate(dot(N, GetPortraitView(Input)));
    Color *= exp2(FacetContrast * (Facing - 0.68));
    float Emission = saturate(dot(Masks, GlowMask)) * saturate(Base.r - Base.g);
    Color += EmissionTint * EmberStrength * Emission;
    return SurfaceOutput(Color + Light.Rim * Alloy, Base.a);
}
