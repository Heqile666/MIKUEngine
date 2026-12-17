// @domain Surface
// @vertexModifier ModifySurfaceVertex
Texture2D BaseColorMap; // @group("Eye overlay") @default(baseColor)
float3 Tint = float3(1, 1, 1); // @color
float FogHeight = 0; // @group("Atmosphere") @label("Base height (m)")
#include "../NightStage/HeightFog.hlsli"

// The source vertex shader computes height fog before interpolation.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = float4(0, 0, 0, StageHeightFog(Input.worldPosition, FogHeight, 1).a);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    // Source material opacity is one. The stochastic coverage test therefore
    // always passes. Modulation fades to the multiplicative identity in fog.
    float4 Atlas = BaseColorMap.SampleLevel(linearWrap, Input.uv, 0);
    float Transmission = Input.color.a;
    float3 Color = lerp(1, Tint * Atlas.rgb, Atlas.a);
    return SurfaceOutput(lerp(1, max(Color, 0), Transmission * Transmission), 1);
}
