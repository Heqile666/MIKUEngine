// @domain ScreenPass
// @pass ShadingMask

#include "../../Common/Studio/StudioScene.hlsli"
#include "../../Common/Character/CharacterShadow.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    ViewUniforms View = GetViewUniforms();
    uint2 Pixel = uint2(Input.position.x, View.viewportSize.y - Input.position.y);
    float2 Texel = View.viewportSize.zw;
    float2 UV = (float2(Pixel) + 0.5) * Texel;
    float Depth = SampleStudioDepth(UV);
    float2 NDC = (float2(Pixel) * Texel) * 2.0 - 1.0;
    float4 Position = mul(GetStudioClipToWorld(), float4(NDC.x, -NDC.y, Depth, 1));
    float2 Encoded = LoadStudioNormal(int3(Pixel, 0)).xy;
    float3 Normal = DecodeOctahedralNormal(Encoded);
    float Visibility = SampleCharacterShadow(Position.xyz / Position.w, Normal, Pixel);
    return float4(1, lerp(1, Visibility, View.shadowStrength), 0, 1);
}
