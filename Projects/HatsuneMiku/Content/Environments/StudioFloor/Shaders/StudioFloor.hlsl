// @domain Surface
Texture2D MarkingMap;
Texture2D FloorMap; // @default(baseColor)
float2 MarkingOffset = float2(0.72, 0.45); // @label("Marking UV offset")
float MarkingStrength = 0.011764706; // @range(0, 1) @label("Marking strength")
float FloorBrightness = 0.79115117; // @range(0, 4) @label("Floor brightness")
float FadeStart = 14.1; // @range(0, 100) @label("Fade start")
float FadeEnd = 30.7; // @range(0, 200) @label("Fade end")

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"
#include "../../../Shaders/Common/Character/CharacterNormals.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float4 Base = FloorMap.SampleBias(linearMipPointWrap, Input.uv, -1);
    float4 Decal = MarkingMap.SampleBias(linearMipPointWrap, Input.uv + MarkingOffset, -1);
    // Use the screen-space width for nearby marks and the filtered map at distance.
    float Distance = 0.5 - Decal.r;
    float Width = length(float2(ddx(Distance), ddy(Distance)));
    float NearFade = saturate((GetStudioViewDepth(Input.position) - FadeEnd) / min(FadeStart - FadeEnd, -0.001));
    float Coverage = saturate(0.5 - lerp(Distance, Distance / max(Width, 1e-8), NearFade));
    float Marking = Coverage * saturate((Base.a + Decal.a) * MarkingStrength) * Decal.a;
    return float4(Base.rgb * FloorBrightness + Marking, Base.a);
}

float4 DepthNormalsPSMain(VertexOutput Input) : SV_Target0
{
    return EncodeCharacterNormal(float3(0, 1, 0), 0);
}
