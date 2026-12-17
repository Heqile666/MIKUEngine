// @domain Surface
Texture2D FringeColor; // @default(baseColor) @group("Textures")
Texture2D DiffuseRamp;
Texture2D FringeCoverage;
float CoverageCutoff = 0.5; // @group("Coverage") @range(0, 1) @label("Alpha cutoff")
float OutlineSaturation = 1.2; // @group("Ink") @range(0, 3) @label("Saturation")
float FringeShade = 0.55; // @group("Fringe") @range(0, 1) @label("Shadow level")
float FringeSaturation = 1.1; // @range(0, 3) @label("Shadow saturation")
float OpacityScale = 2; // @group("Opacity") @range(0, 4) @label("Fringe opacity")
#include "ShellAttributes.hlsli" // @parameters

#include "OutlineParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters

#include "CharacterOutline.hlsli"
#include "../../../Shaders/Common/Character/CharacterShadow.hlsli"

// Front-facing fringe uses radial lighting and a separate coverage mask.
float4 PSMain(VertexOutput Input) : SV_Target0
{
    float4 Base = FringeColor.SampleBias(linearMipPointWrap, Input.uv, -1) * draw.baseColorFactor;
    float3 Ink = AdjustSaturation(Base.rgb * OutlineBrightness, OutlineSaturation) * OutlineTint;
    float3 Position = GetStudioRelativePosition(Input.ReferencePosition);
    FOutlinePixel Pixel = (FOutlinePixel)0;
    Pixel.Surface = GetCharacterPixel(Input, Position, LightingPivot);
    Pixel.Normal = Pixel.Surface.RadialNormal;
    uint2 ScreenPixel = uint2(Input.position.x, GetViewUniforms().viewportSize.y - Input.position.y);
    Pixel.KeyShadow = SampleCharacterShadow(Pixel.Surface.WorldPosition, normalize(GetStudioNormal(Input)), ScreenPixel, true);
    Pixel.LitColor = Ink * DiffuseReflectance;
    Pixel.ShadeColor = AdjustSaturation(Ink * FringeShade, FringeSaturation) * DiffuseReflectance;
    float3 Color = ShadeOutline(Pixel, DiffuseRamp, false, false, false).rgb;
    return float4(Color, saturate(Base.a * OpacityScale));
}

float4 DepthNormalsPSMain(VertexOutput Input) : SV_Target0
{
    clip(FringeCoverage.SampleBias(linearMipPointWrap, Input.uv, -1).r - CoverageCutoff);
    // The front layer marks depth coverage with the downward pole of the octahedron.
    float3 Reference = mul((float3x3)GetStudioToWorldMatrix(), float3(0, -1, 0));
    float3 Normal = normalize(mul((float3x3)GetDrawTransform(Input).normalToWorld, Reference));
    return float4(Normal * 0.5 + 0.5, 1.0);
}
