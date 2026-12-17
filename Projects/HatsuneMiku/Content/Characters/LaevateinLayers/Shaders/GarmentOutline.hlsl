// @domain Surface
Texture2D OutlineAlbedo; // @default(baseColor) @group("Textures")
Texture2D DiffuseRamp;
float OutlineSaturation = 1.5; // @group("Ink") @range(0, 3) @label("Saturation")
float ShadowLevel = 0.5; // @group("Shade") @range(0, 1) @label("Shadow level")
#include "ShellAttributes.hlsli" // @parameters

#include "OutlineParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters

#include "CharacterOutline.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FOutlinePixel Pixel = GetOutlinePixel(Input, LightingPivot);
    float3 BaseColor = OutlineAlbedo.SampleBias(linearMipPointWrap, Input.uv, -1).rgb * draw.baseColorFactor.rgb;
    float3 Ink = AdjustSaturation(BaseColor * OutlineBrightness, OutlineSaturation) * OutlineTint;
    Pixel.LitColor = Ink * DiffuseReflectance;
    Pixel.ShadeColor = Ink * ShadowLevel * DiffuseReflectance;
    return ShadeOutline(Pixel, DiffuseRamp, false, false, false);
}
