// @domain Surface
Texture2D OutlineAlbedo; // @default(baseColor) @group("Textures")
Texture2D DiffuseRamp;
Texture2D HairCoverage;
float CoverageCutoff = 0.5; // @group("Coverage") @range(0, 1) @label("Alpha cutoff")
float OutlineSaturation = 1.2; // @group("Ink") @range(0, 3) @label("Saturation")
float FringeShade = 0.55; // @group("Fringe") @range(0, 1) @label("Shadow level")
float FringeSaturation = 1.1; // @range(0, 3) @label("Shadow saturation")
#include "ShellAttributes.hlsli" // @parameters

#include "OutlineParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters

#include "CharacterOutline.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FOutlinePixel Pixel = GetOutlinePixel(Input, LightingPivot);
    float3 BaseColor = OutlineAlbedo.SampleBias(linearMipPointWrap, Input.uv, -1).rgb * draw.baseColorFactor.rgb;
    clip(HairCoverage.SampleBias(linearMipPointWrap, Input.uv, -1).r - CoverageCutoff);
    float3 Ink = AdjustSaturation(BaseColor * OutlineBrightness, OutlineSaturation) * OutlineTint;
    Pixel.LitColor = Ink * DiffuseReflectance;
    Pixel.ShadeColor = AdjustSaturation(Ink * FringeShade, FringeSaturation) * DiffuseReflectance;
    return ShadeOutline(Pixel, DiffuseRamp, false, false, true);
}
