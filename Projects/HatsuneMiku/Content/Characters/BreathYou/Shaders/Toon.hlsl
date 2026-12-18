// @domain Surface
Texture2D BaseColorMap; // @srgb
Texture2D ToonRamp; // @srgb @group("Shading") @label("Toon ramp")
float UseRamp = 0; // @range(0, 1) @label("Use ramp")
float3 ToonShade = float3(0.50, 0.54, 0.64); // @color @label("Shade color")
float ToonThreshold = 0.08; // @range(-1, 1) @label("Threshold")
float ToonFeather = 0.012; // @range(0.001, 0.5) @label("Edge softness")
Texture2D SphereMap; // @srgb @group("Reflection") @label("Sphere map")
float SphereMode = 0; // @range(0, 2) @label("Sphere mode (off, multiply, add)")

#include "Lighting.hlsli"

float3 Ramp(float cosine)
{
    if (UseRamp > 0.5)
    {
        return ToonRamp.SampleLevel(linearClamp, float2(0.5, 0.5 * (1.0 - cosine)), 0).rgb;
    }
    float width = max(ToonFeather, fwidth(cosine));
    return lerp(ToonShade, 1.0, smoothstep(ToonThreshold - width, ToonThreshold + width, cosine));
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float3 normal = normalize(input.normal);
    float3 shade = Ramp(-1.0);
    float3 illumination = shade;
    for (uint i = 0; i < scenePass.lightCount; ++i)
    {
        float cosine;
        float3 radiance = AccumulateLight(input, normal, i, cosine);
        illumination += radiance * (Ramp(cosine) - shade);
    }
    return ShadeCharacter(input, illumination);
}
