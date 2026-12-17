// @domain Surface
Texture2D OutlineAlbedo; // @default(baseColor) @group("Textures")
Texture2D DiffuseRamp;
Texture2D ShadowColorLUT;
Texture2D FaceControl;
float OutlineSaturation = 1.5; // @group("Ink") @range(0, 3) @label("Saturation")
float3 SkinEdgeTint = float3(0.3813261, 0.12477184, 0.13843162); // @group("Contour") @color @label("Grazing tint")
float EdgeTintStrength = 0.7; // @range(0, 1) @label("Grazing tint amount")
float3 SkinKeyTint = float3(1.0, 0.926182, 0.8666667); // @color @label("Key tint")
float3 SkinSkyTint = float3(1.18701, 0.9272287, 0.8129899); // @color @label("Ambient tint")
#include "ShellAttributes.hlsli" // @parameters

#include "OutlineParameters.hlsli" // @parameters

#include "../../../Shaders/Common/Character/CharacterParameters.hlsli" // @parameters
#include "../../../Shaders/Common/Character/HeadParameters.hlsli" // @parameters

#include "CharacterOutline.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FOutlinePixel Pixel = GetOutlinePixel(Input, LightingPivot);
    float3 BaseColor = OutlineAlbedo.SampleBias(linearMipPointWrap, Input.uv, -1).rgb * draw.baseColorFactor.rgb;
    float3 Ink = AdjustSaturation(BaseColor * OutlineBrightness, OutlineSaturation) * OutlineTint;
    float4 Control = FaceControl.SampleBias(linearMipPointClamp, Input.uv, -1);
    float3 View = mul(Pixel.Surface.ViewAxis, GetStudioHeadBasis(Input, HeadBasisX, HeadBasisY, HeadBasisZ));
    Pixel.HeadFacing = normalize(normalize(View).xz).y;
    Pixel.FaceMask = Control.g;
    Pixel.FaceRim = Control.a;
    float Facing = Control.r * lerp(saturate(Pixel.HeadFacing + 0.5), 1.0, Control.g);
    Pixel.LitColor = Ink * GetOutlineSkinTint(Pixel, SkinEdgeTint, Facing * lerp(1.0, EdgeTintStrength, Control.b)) * DiffuseReflectance;
    Pixel.ShadeColor = SampleCharacterColorLUT(ShadowColorLUT, Ink) * DiffuseReflectance;
    return ShadeOutline(Pixel, DiffuseRamp, true, true, false, SkinKeyTint, SkinSkyTint);
}
