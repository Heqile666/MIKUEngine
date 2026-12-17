// @domain PostProcess
// @colorGrading static
float DisplayNeighborWeight; // @range(0, 1)
float VignetteRadius = 0.90000004; // @range(0, 2) @label("Vignette scale")
float VignetteShape = 1.3; // @range(0.01, 5) @label("Vignette shape")
float VignettePower = 2.05; // @range(0.01, 8) @label("Vignette falloff")
float3 VignetteTint = float3(0.06666667, 0.067174576, 0.07450981); // @color @label("Vignette color")
float DitherStrength = 0.35; // @range(0, 1) @label("Dither strength")

#include "../../Common/Studio/StudioScene.hlsli"

#include "StudioGrade.hlsli"

// Render the 32^3 log-RGB lattice into a 1024 by 32 strip.
float4 ColorGradingPSMain(VertexOutput Input) : SV_Target0
{
    uint2 Pixel = uint2(Input.position.xy);
    const uint Side = ColorGradingLUTSide;
    float3 Lattice = float3(Pixel.x % Side, Side - 1 - Pixel.y, Pixel.x / Side);
    return float4(GetStudioGrade(Lattice / (Side - 1.0)), 1);
}

float4 FilterSceneColor(float2 UV)
{
    float2 Texel = GetViewUniforms().viewportSize.zw;
    float2 X = float2(Texel.x, 0);
    float2 Y = float2(0, Texel.y);
    float4 Center = SampleStudioTexture(scenePass.sceneColorTextureIndex, UV, 1);
    float3 Neighbors = SampleStudioTexture(scenePass.sceneColorTextureIndex, UV + Y, 1).rgb;
    Neighbors += SampleStudioTexture(scenePass.sceneColorTextureIndex, UV - X, 1).rgb;
    Neighbors += SampleStudioTexture(scenePass.sceneColorTextureIndex, UV - Y, 1).rgb;
    Neighbors += SampleStudioTexture(scenePass.sceneColorTextureIndex, UV + X, 1).rgb;
    float Weight = saturate(DisplayNeighborWeight);
    return float4((Weight * Neighbors + Center.rgb) * rcp(4 * Weight + 1), Center.a);
}

float3 GetDisplayBloom(float2 UV)
{
    float3 Bloom = SampleStudioTexture(scenePass.sceneBloomTextureIndex, UV, 0).rgb;
    float3 Shoulder = pow(Bloom, 0.33) * 1.4938 - 0.7;
    return float3(Bloom.r > 0.3 ? Shoulder.r : Bloom.r,
                  Bloom.g > 0.3 ? Shoulder.g : Bloom.g,
                  Bloom.b > 0.3 ? Shoulder.b : Bloom.b);
}

float3 GetVignette(float2 UV)
{
    float2 Radius = pow(saturate(abs(UV - 0.5) * VignetteRadius), VignetteShape);
    float Weight = pow(saturate(1 - dot(Radius, Radius)), VignettePower);
    return lerp(VignetteTint, 1, Weight);
}

float3 EncodeDisplayColor(float3 Color)
{
    float3 Low = Color * 12.92;
    float3 High = pow(abs(Color), 1.0 / 2.4) * 1.055 - 0.055;
    return float3(Color.r <= 0.0031308 ? Low.r : High.r,
                  Color.g <= 0.0031308 ? Low.g : High.g,
                  Color.b <= 0.0031308 ? Low.b : High.b);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float2 UV = float2(Input.uv.x, 1 - Input.uv.y);
    float4 Scene = FilterSceneColor(UV);
    float3 Bloom = GetDisplayBloom(UV);
    float3 Composite = lerp(Scene.rgb, Scene.rgb + Bloom, GetViewUniforms().bloomIntensity);
    float3 Display = EncodeDisplayColor(SampleStudioGrade(Composite * GetVignette(UV)));
    float Seed = dot(float2(171, 231), UV * GetViewUniforms().viewportSize.xy);
    float3 Dither = frac(Seed * float3(0.009708738, 0.014084507, 0.010309278)) - 0.5;
    return float4(Display + (Dither / 255) * DitherStrength, min(Scene.a, 1));
}
