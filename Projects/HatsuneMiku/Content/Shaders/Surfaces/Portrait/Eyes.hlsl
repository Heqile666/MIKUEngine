// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "PortraitCaster.hlsli"
#include "PortraitParameters.hlsli" // @parameters
Texture2D DitherNoise; // @default(gray)
Texture2D RadialMask; // @group("Iris") @default(black)
float IrisBrightness = 1; // @range(0, 4)
float IrisShade = 0; // @range(0, 1)
float2 SecondaryOffset = float2(0.14, -0.05); // @group("Catchlights")
float2 CatchlightOffset = float2(-0.15, -0.2);
float CatchlightSize = 0.06; // @range(0.01, 0.2)
float2 CatchlightLobes = float2(0, 0); // @label("Lobe separation and slope")
float ReflectionTravel = 0.06; // @range(0, 0.3)
float3 ReflectionTint = float3(0, 0, 0); // @color
float3 IrisGlow = float3(0.2, 0.12, 0.09); // @color

#include "PortraitLighting.hlsli"

float GetMaterialCoverage(VertexOutput Input)
{
    return SamplePortraitBase(Input).a - draw.alphaThreshold;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float4 Base = SamplePortraitBase(Input);
    float Radial = RadialMask.Sample(linearClamp, Input.uv).g;
    FPortraitLighting Light = EvaluatePortraitLighting(Input, normalize(Input.normal), 64, 0.4);
    float3 Color = Base.rgb * IrisBrightness * (0.52 + 0.48 * Light.Diffuse);
    Color += Radial * IrisGlow + Light.Specular * 0.07;
    if (!any(ReflectionTint)) { return SurfaceOutput(Color, Base.a); }

    // Tangent handedness keeps reflected light consistent across mirrored UV islands.
    float2 UV = (Input.uv - 0.5) * float2(-Input.tangent.w, 1);
    SceneLight Key = GetPortraitKeyLight();
    float3 HalfVector = NormalizePortraitVector(Key.direction + GetPortraitView(Input));
    float3 ViewHalf = mul((float3x3)GetViewUniforms().worldToView, HalfVector);
    float2 Travel = (ViewHalf.xy - NormalizePortraitVector(Input.viewNormal).xy) * float2(1, -1);
    float2 Offset = CatchlightOffset + ReflectionTravel * Travel;
    float2 Local = (UV - Offset) / max(CatchlightSize, 0.001);
    float2 Lobe = float2(abs(Local.x), Local.y);
    Lobe.y += CatchlightLobes.y * (Lobe.x - 0.7 * CatchlightLobes.x);
    Lobe.x -= CatchlightLobes.x;
    float Core = dot(Lobe, Lobe);
    float Blur = clamp(fwidth(Core), 0.08, 1.1);
    float Glint = 1 - smoothstep(0.45 - Blur, 0.68 + Blur, Core);
    float2 Pin = UV - Offset - SecondaryOffset;
    float Sparkle = 0.065 * exp2(-1.3 * Core) + 0.18 * exp2(-1100 * dot(Pin, Pin));
    float IrisLight = smoothstep(-0.36, 0.18, UV.y);
    Color *= lerp(1 - IrisShade, 1, IrisLight);
    Color += ReflectionTint * (Glint + Sparkle) * Key.color * Key.intensity * Key.specularScale;
    return SurfaceOutput(Color, Base.a);
}

#include "PortraitDither.hlsli"

void CustomDepthPSMain(VertexOutput Input)
{
    float Alpha = BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, -1).a;
    clip(PortraitDitherCoverage(Input, Alpha));
}
