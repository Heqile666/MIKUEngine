// @domain Surface
Texture2D VisibilityLUT; // @group("Textures")
float3 ShadowCenter = float3(0, 0, 0); // @label("Shadow center (local)")
float ContactRadius = 1.257; // @group("Contact shadow") @range(0, 10) @label("Radius")
float ContactFalloff = 2.141; // @range(0.001, 10) @label("Falloff")
float ContactThreshold = 0.95; // @range(0, 1) @label("Threshold")
float ContactBrightness = 0.44530618; // @range(0, 1) @label("Shadow brightness")
float AmbientBrightness = 0.050876077; // @range(0, 1) @label("Ambient brightness")

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"
#include "../../../Shaders/Common/Character/CharacterShadow.hlsli"

// Three bilinear comparison taps per axis implement a 5x5 tent filter.
void GetTentWeights(float Delta, out float3 Weights, out float3 Offsets)
{
    float Square = (Delta + 0.5) * (Delta + 0.5);
    float Left = min(Delta, 0.0);
    float Right = max(Delta, 0.0);
    float3 Upper = float3(0.16 * (1 - Delta), 0.16 * ((1 + Delta - Right * Right) + 1), 0.08 * Square);
    float3 Lower = float3(0.16 * (Square * 0.5 - Delta), 0.16 * ((1 - Delta - Left * Left) + 1), 0.16 * (1 + Delta));
    Weights = Lower + Upper;
    Offsets = (Upper / Weights) + float3(-2.5, -0.5, 1.5);
}

float SampleContactShadow(float3 Position, float3 Normal)
{
    float3 Shadow;
    if (!GetCharacterShadowUV(Position, Normal, Shadow)) { return 1; }
    float4 Atlas = GetStudioShadowAtlasSize();
    float2 Texel = Shadow.xy * Atlas.zw;
    float2 Center = floor(Texel + 0.5);
    float3 WeightsX, WeightsY, OffsetX, OffsetY;
    GetTentWeights(Texel.x - Center.x, WeightsX, OffsetX);
    GetTentWeights(Texel.y - Center.y, WeightsY, OffsetY);
    float Visibility = 0;
    [unroll] for (int Y = 0; Y < 3; ++Y)
    {
        [unroll] for (int X = 0; X < 3; ++X)
        {
            float2 UV = Center * Atlas.xy + float2(OffsetX[X], OffsetY[Y]) * Atlas.xy;
            Visibility += (WeightsX[X] * WeightsY[Y]) * CompareStudioShadow(UV, Shadow.z);
        }
    }
    return min(Visibility, 1);
}

// Exponentiate a first-order spherical harmonic in log space by scaling and squaring.
float GetAmbientVisibility(float4 LogSH)
{
    if (all(abs(LogSH) <= 0.0001)) { return 1; }
    uint Squarings = 0;
    [loop] while (length(LogSH.yzw) > 4.6 && Squarings < 128)
    {
        LogSH *= 0.5;
        ++Squarings;
    }
    float U = (length(LogSH.yzw) * 0.21420202 * 255 + 0.5) / 256;
    float2 Scale = VisibilityLUT.SampleLevel(linearMipPointClamp, float2(U, 0.5), 0).rg * float2(1, 0.31519) + 1;
    const float Y00 = 0.28209478;
    float4 SH = float4(Scale.x * 3.5449078, LogSH.yzw * Scale.y) * exp(LogSH.x * Y00);
    [loop] for (uint Step = 0; Step < Squarings; ++Step)
    {
        SH = float4(dot(SH * Y00, SH), 2 * (SH.x * Y00) * SH.yzw);
    }
    float4 Irradiance = SH * Y00 * 1.1283791;
    return saturate(Irradiance.x * 0.88622695 - Irradiance.y * 1.0233268);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float3 Position = mul(GetWorldToStudioMatrix(), float4(Input.worldPosition, 1)).xyz;
    float Visibility = SampleContactShadow(Position, GetStudioNormal(Input));
    float Fade = smoothstep(ContactRadius + ContactFalloff, ContactRadius, distance(Position, GetStudioLocalPosition(Input, ShadowCenter)));
    float Contact = saturate(ContactThreshold - Visibility) * Fade;
    float4 Lighting = SampleStudioTexture(scenePass.sceneLightingTextureIndex, GetStudioScreenUV(Input.position.xy), 0);
    float Shadow = lerp(1, ContactBrightness, Contact);
    float Multiplier = lerp(Shadow, AmbientBrightness, 1 - GetAmbientVisibility(Lighting));
    return float4(Multiplier.xxx, 1);
}
