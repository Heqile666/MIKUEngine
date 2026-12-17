// @domain Surface
Texture2D OcclusionMap; // @group("Textures")
float3 OcclusionTint = float3(0.64447975, 0.51204526, 0.47180292); // @group("Occlusion") @color @label("Tint")
float OcclusionStrength = 1; // @range(0, 1) @label("Opacity")
#include "ShellAttributes.hlsli" // @parameters

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"
#include "../../../Shaders/Common/Character/CharacterLighting.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FCharacterPixel Pixel = GetCharacterPixel(Input, GetStudioRelativePosition(Input.ReferencePosition), 0);
    float Relief = 0;
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        FCharacterLight Light = GetCharacterLight(Pixel, Index);
        if (Light.Style.model == 4u && Light.Attenuation > 0.0001)
        {
            Relief = saturate(Relief + Light.Attenuation * Light.Style.threshold);
        }
    }
    float Category = LoadStudioNormal(int3(GetCharacterScreenPixel(Input), 0)).w;
    float Mask = OcclusionMap.SampleBias(linearMipPointWrap, Input.uv, -1).r;
    float Opacity = Category == 1.0 ? 0 : Mask * (1 - Relief) * OcclusionStrength;
    return float4(lerp(1, OcclusionTint, Opacity), Opacity);
}
