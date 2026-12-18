#ifndef CHARACTER_SHADOW_INCLUDED
#define CHARACTER_SHADOW_INCLUDED

// One Poisson disk per 4x4 tile. Each tap gathers a quad in the live shadow atlas.
static const float2 ShadowDiskOffsets[16] =
{
    float2(-0.942016244, -0.399062157), float2(0.945586085, -0.768907249),
    float2(-0.0941841006, -0.929388702), float2(0.344959378, 0.293877602),
    float2(-0.915885806, 0.457714319), float2(-0.815442324, -0.879124641),
    float2(-0.382775426, 0.276768446), float2(0.974843979, 0.756483793),
    float2(0.443233252, -0.975115538), float2(0.53742981, -0.4737342),
    float2(-0.26496911, -0.418930233), float2(0.791975141, 0.190901875),
    float2(-0.241888404, 0.997065067), float2(-0.81409955, 0.914375901),
    float2(0.199841261, 0.78641367), float2(0.143831611, -0.1410079)
};

static const float2 ShadowTileRotation[16] =
{
    float2(-0.399655908, 0.916665196), float2(0.1245123, -0.992218077),
    float2(0.852354288, 0.522964716), float2(-0.229312494, 0.973352909),
    float2(-0.772406101, 0.635128975), float2(0.792752504, -0.609543681),
    float2(-0.578049719, 0.816001594), float2(-0.831129611, -0.556078792),
    float2(0.807794809, 0.58946377), float2(0.471415401, 0.881911278),
    float2(-0.313973814, -0.949431717), float2(-0.945006728, -0.327051014),
    float2(-0.185037404, -0.982731521), float2(-0.933755875, 0.357910514),
    float2(-0.997614086, 0.0690362975), float2(0.306127787, 0.951990426)
};

bool GetCharacterShadowUV(float3 WorldPosition, float3 Normal, out float3 Shadow)
{
    Shadow = 0;
    if (!GetViewUniforms().hasShadows) { return false; }
    SceneLight ShadowLight = GetSceneLight(GetViewUniforms().shadowLightIndex);
    float3 LightDirection = mul((float3x3)GetWorldToStudioMatrix(), ShadowLight.direction);
    float BiasScale = 1 - clamp(dot(Normal, LightDirection), 0.0, 0.9);
    float2 Bias = ShadowLight.shadowBias.xy * BiasScale;
    float3 Receiver = WorldPosition - LightDirection * Bias.x + Normal * Bias.y;
    Shadow = mul(GetStudioWorldToShadow(), float4(Receiver, 1)).xyz;
    Shadow.z = max(Shadow.z, 0.01);
    if (any(Shadow <= 0) || any(Shadow >= 1) || isnan(Shadow.z)) { return false; }

    float4 Rect = GetViewUniforms().shadowAtlasTransform;
    Shadow.xy = Rect.xy + Shadow.xy * Rect.zw;
    return true;
}

float SampleCharacterShadow(float3 WorldPosition, float3 Normal, uint2 ScreenPixel, bool bFourTap = false)
{
    float3 Shadow;
    if (!GetCharacterShadowUV(WorldPosition, Normal, Shadow)) { return 1; }
    float2 AtlasUV = Shadow.xy;
    if (bFourTap)
    {
        float2 Texel = 0.707 * GetStudioShadowAtlasSize().xy;
        float Visibility = CompareStudioShadow(AtlasUV - float2(Texel.x, 0), Shadow.z);
        Visibility += CompareStudioShadow(AtlasUV + float2(Texel.x, 0), Shadow.z);
        Visibility += CompareStudioShadow(AtlasUV - float2(0, Texel.y), Shadow.z);
        Visibility += CompareStudioShadow(AtlasUV + float2(0, Texel.y), Shadow.z);
        return min(1.0, 0.25 * Visibility);
    }
    float2 Axis = ShadowTileRotation[(ScreenPixel.x % 4) * 4 + ScreenPixel.y % 4];
    float2x2 Rotation = float2x2(Axis, float2(-Axis.y, Axis.x));
    ViewUniforms View = GetViewUniforms();
    float2 RadiusUV = View.shadowFilterRadius * GetStudioShadowAtlasSize().xy * float2(View.shadowFilterScaleX, View.shadowFilterScaleY);
    float BlockerCount = 0;
    float DepthSum = 0;
    for (uint Tap = 0; Tap < 16; ++Tap)
    {
        float2 Offset = mul(ShadowDiskOffsets[Tap], Rotation) * RadiusUV;
        float4 Delta = GatherStudioShadow(AtlasUV + Offset) - Shadow.z;
        float4 Blocker = step(0.0, Delta);
        DepthSum += dot(Delta, Blocker);
        BlockerCount += dot(Blocker, 1.0);
    }
    // Close blockers sharpen the cubic profile. Distant blockers give a softer edge.
    float Balance = 2.0 * saturate(BlockerCount / 64.0) - 1.0;
    float Edge = 1.0 - abs(Balance);
    float Penumbra = saturate((DepthSum * rcp(max(1.0, BlockerCount))) * rcp(Shadow.z));
    float Coverage = lerp(Edge * Edge * Edge, Edge, Penumbra);
    return min(1.0, 0.5 - 0.5 * ((1 - Coverage) * sign(Balance)));
}
#endif
