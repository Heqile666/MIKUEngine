// @domain Surface
Texture2D StarNoise; // @group("Night sky") @default(black)
Texture2D SpeckleMask; // @default(black)
Texture2D SkyPalette; // @default(black)
float3 SkyTint = float3(0.43924, 0.5591, 1); // @color
float PaletteRow = 0.0098039; // @range(0, 1)
float2 StarTiling = float2(10, 4.091);
float3 WorldOffset = float3(0, 0, 0);
float PhaseSeconds = 0;
float MipBias = 0; // @range(-3, 1)
float FogHeight = 0; // @group("Atmosphere") @label("Base height (m)")

#include "../../Common/Surface/MaterialSampling.hlsli"
#include "Lighting/HeightFog.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Time = GetViewUniforms().worldTimeSeconds + PhaseSeconds;
    float2 UV = Input.uv1 * StarTiling;
    float3 Stars = SpeckleMask.SampleLevel(linearWrap, UV, 0).rgb;
    float Background = SpeckleMask.SampleLevel(linearWrap, UV, 5).r * 1.3;
    float Noise = StarNoise.SampleBias(linearWrap, UV * 0.25 + float2(Time, 0), MaterialMipBias() + MipBias).r;
    float Sparkle = (29.006 * Noise + 0.5) * saturate(Stars.r - Background) + min(Stars.r, Background);
    float3 Ray = normalize(Input.worldPosition + WorldOffset);
    float Visibility = saturate((Stars.b - 0.67088) * 10 * sqrt(saturate(Ray.y)));
    float3 Sky = SkyPalette.Sample(linearClamp, float2(1 - Ray.y, PaletteRow)).rgb;
    Sky += Visibility * (Sparkle * float3(0.16146, 0.082314, 0.062734) + Stars.g * float3(1, 0.5961, 0.020852));
    float4 Fog = StageOpaqueFog(Input.worldPosition, FogHeight);
    return SurfaceOutput(Sky * SkyTint * Fog.a + Fog.rgb, 1);
}
