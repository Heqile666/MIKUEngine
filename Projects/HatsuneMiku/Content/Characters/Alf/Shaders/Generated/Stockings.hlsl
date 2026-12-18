// @domain Surface
// @gbuffer Layer
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCaster.hlsli"
// Generated from Alf PC SM6 07D23275AD1C95D24AD80B0ED3E8503472B1C1D0
float3 SilkTint = float3(1, 1, 1); // @group("Silk") @color
float SilkNormalStrength = 1; // @group("Silk")
float2 SilkWidth = float2(1, 1); // @group("Silk") @label("Width (light / shade)")
float2 SilkSmooth = float2(1, 1); // @group("Silk") @label("Smoothness (light / shade)")
float2 SilkStrength = float2(1, 1); // @group("Silk") @label("Strength (light / shade)")
float2 DetailScale = float2(1, 1); // @group("Weave")
float DetailStrength = 1; // @group("Weave")
float3 HighlightTint = float3(1, 1, 1); // @group("Weave") @color
float3 HighlightTint2 = float3(1, 1, 1); // @group("Weave") @color
float2 AnisotropyDirection = float2(0, 0); // @group("Weave")
float2 AnisotropyRoughness = float2(0.5, 0.5); // @group("Weave")
float AnisotropyOffset = 0; // @group("Weave")
float AnisotropyIntensity = 1; // @group("Weave")
float HighlightBaseBlend = 1; // @group("Weave")
float4 DividingLine = float4(0.6, 0.4, 0.5, 0.1); // @group("Lighting")
float4 LightResponse = float4(1, 1, 1, 1); // @group("Lighting")
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap; // @srgb
Texture2D SurfaceMasks; // @default(black)
Texture2D DetailMask; // @default(black)
Texture2D StreakMasks; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D DetailNormal; // @default(black)
Texture2D DitherNoise; // @default(black)
float3 ProbeCenter = float3(0, 0, 0); // @label("Local probe center (m)")
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 1, 1);
// @vertexAttribute("MATERIAL_DATA")
float4 ModelData = float4(0, 0, 0, 0);
#include "../../../../Shaders/Surfaces/Portrait/PortraitSpotParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
#include "Lighting/SurfaceView.hlsli"
#include "Lighting/Portrait/PortraitSpot.hlsli"
#include "Lighting/Portrait/PortraitProbe.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitSurfaceInputs.hlsli"

float GetMaterialCoverage(VertexOutput Input)
{
    return PortraitDitherCoverage(Input, BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, -1).a);
}

float3 EvaluateSilk(float3 base, float3 meshN, float3 N, float3 V, float light)
{
    float2 lower = SilkWidth * (1 - SilkSmooth);
    float2 floorValue = 1 - SilkStrength;
    float _1399 = N.x - meshN.x;
    float _1400 = N.y - meshN.y;
    float _1401 = N.z - meshN.z;
    float _1411 = clamp(dot(float3(V.x, V.y, V.z), float3((SilkNormalStrength * _1399) + meshN.x, (SilkNormalStrength * _1400) + meshN.y, (SilkNormalStrength * _1401) + meshN.z)), 0.0f, 1.0f);
    float _1412 = _1411 * _1411;
    float _1421 = clamp((_1412 - lower.y) / (SilkWidth.y - lower.y), 0.0f, 1.0f);
    float _1429 = (((_1421 * _1421) * (3.0f - (_1421 * 2.0f))) * (1.0f - floorValue.y)) + floorValue.y;
    float _1437 = clamp((_1412 - lower.x) / (SilkWidth.x - lower.x), 0.0f, 1.0f);
    float _2694 = (((1.0f - 0.0f) * ((floorValue.x - _1429) + (((_1437 * _1437) * (3.0f - (_1437 * 2.0f))) * (1.0f - floorValue.x)))) * light) + _1429;
    float _2707 = (_2694 * (base.x - SilkTint.x)) + SilkTint.x;
    float _2708 = (_2694 * (base.y - SilkTint.y)) + SilkTint.y;
    float _2709 = (_2694 * (base.z - SilkTint.z)) + SilkTint.z;
    return float3(_2707, _2708, _2709);
}

FSurfaceChannels EvaluateChannels(FPortraitInputs P)
{
    FSurfaceChannels G = (FSurfaceChannels)0;
    float _46 = P.Screen.x * 0.0f;
    float _48 = P.Screen.y * 0.0f;
    float _49 = _48 + _46;
    float _50 = P.Screen.z * 0.0f;
    float _51 = _50 + _49;
    float _56 = P.RelativePosition.x + _51;
    float _58 = _51 + P.RelativePosition.y;
    float _60 = _51 + P.RelativePosition.z;
    float _61 = _51 + 1.0f;
    float _63 = _56 / _61;
    float _64 = _58 / _61;
    float _65 = _60 / _61;
    float _66 = (-0.0f) - _63;
    float _68 = (-0.0f) - _64;
    float _69 = (-0.0f) - _65;
    float _75 = rsqrt(dot(float3(_66, _68, _69), float3(_66, _68, _69)));
    float _76 = _75 * _66;
    float _77 = _75 * _68;
    float _78 = _75 * _69;
    float4 _88 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _95 = (_88.x * 2.0f) + (-1.0f);
    float _98 = (_88.y * 2.0f) + (-1.0f);
    float _105 = sqrt(min(max(1.0f - dot(float2(_95, _98), float2(_95, _98)), 0.0f), 1.0f));
    float _109 = rsqrt(dot(float3(_95, _98, _105), float3(_95, _98, _105)));
    float _110 = _109 * _95;
    float _111 = _109 * _98;
    float _112 = _109 * _105;
    float _119 = mad(_112, P.Normal.x, mad(_111, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _110 * P.Tangent.x));
    float _126 = mad(_112, P.Normal.y, mad(_111, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _110 * P.Tangent.y));
    float _133 = mad(_112, P.Normal.z, mad(_111, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _110 * P.Tangent.z));
    float _137 = rsqrt(dot(float3(_119, _126, _133), float3(_119, _126, _133)));
    float _138 = _137 * _119;
    float _139 = _137 * _126;
    float _140 = _137 * _133;
    float4 _147 = BaseColorMap.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float3 silk = saturate(EvaluateSilk(_147.rgb, P.Normal.xyz, float3(_138, _139, _140),
                                         float3(_76, _77, _78), 0));
    float _245 = silk.x;
    float _247 = silk.y;
    float _249 = silk.z;
    float _253 = min(max(min(max(SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f).x, 0.0f), 1.0f), 0.0f), 1.0f);
    G.NormalBloom.x = (_138 * 0.5f) + 0.5f;
    G.NormalBloom.y = (_139 * 0.5f) + 0.5f;
    G.NormalBloom.z = (_140 * 0.5f) + 0.5f;
    G.NormalBloom.w = 0.500351548f;
    G.Material.x = _253;
    G.Material.y = 0.0625f;
    G.Material.z = 0.800000012f;
    G.Material.w = 0.109803922f;
    G.Albedo.x = _245;
    G.Albedo.y = _247;
    G.Albedo.z = _249;
    G.Albedo.w = max(1.0f, (dot(float3((_253 * (_245 + (-0.0399999991f))) + 0.0399999991f, (_253 * (_247 + (-0.0399999991f))) + 0.0399999991f, (_253 * (_249 + (-0.0399999991f))) + 0.0399999991f), float3(0.300000012f, 0.589999974f, 0.109999999f)) * 0.000499725342f) + 0.999600053f);
    return G;
}

float4 EvaluateAnisotropy(FPortraitInputs P)
{
    float4 Result = 0;
    float4 _46 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _53 = (_46.x * 2.0f) + (-1.0f);
    float _56 = (_46.y * 2.0f) + (-1.0f);
    float _65 = sqrt(min(max(1.0f - dot(float2(_53, _56), float2(_53, _56)), 0.0f), 1.0f));
    float _70 = rsqrt(dot(float3(_53, _56, _65), float3(_53, _56, _65)));
    float _71 = _70 * _53;
    float _72 = _70 * _56;
    float _73 = _70 * _65;
    float _80 = mad(_73, P.Normal.x, mad(_72, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _71 * P.Tangent.x));
    float _87 = mad(_73, P.Normal.y, mad(_72, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _71 * P.Tangent.y));
    float _94 = mad(_73, P.Normal.z, mad(_72, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _71 * P.Tangent.z));
    float _98 = rsqrt(dot(float3(_80, _87, _94), float3(_80, _87, _94)));
    float _99 = _98 * _80;
    float _100 = _98 * _87;
    float _101 = _98 * _94;
    float4 _108 = SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _110 = _108.y;
    float _114 = rsqrt(dot(float3(P.Tangent.xyz), float3(P.Tangent.xyz)));
    float _115 = _114 * P.Tangent.x;
    float _116 = _114 * P.Tangent.y;
    float _117 = _114 * P.Tangent.z;
    float _120 = (_117 * _100) - (_116 * _101);
    float _123 = (_115 * _101) - (_117 * _99);
    float _126 = (_116 * _99) - (_115 * _100);
    float _129 = (_123 * _101) - (_126 * _100);
    float _132 = (_126 * _99) - (_120 * _101);
    float _135 = (_120 * _100) - (_123 * _99);
    float _140 = rsqrt(dot(float3(_129, _132, _135), float3(_129, _132, _135))) * 0.5f;
    Result.x = (_129 * _140) + 0.5f;
    Result.y = (_132 * _140) + 0.5f;
    Result.z = (_135 * _140) + 0.5f;
    Result.w = (min(max((AnisotropyDirection.x * (2 * _110 - 1)) * _110, -1.0f), 1.0f) * 0.5f) + 0.5f;
    return Result;
}

float3 EvaluateBody(FPortraitInputs P)
{
    float4 Result = 0;
    float _54 = 1.0f / P.Screen.w;
    float _59 = ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w;
    float _63 = ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w;
    float _67 = ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w;
    float _77 = P.Screen.x * 0.0f;
    float _79 = P.Screen.y * 0.0f;
    float _80 = _79 + _77;
    float _81 = P.Screen.z * 0.0f;
    float _82 = _81 + _80;
    float _87 = _82 + P.RelativePosition.x;
    float _89 = _82 + P.RelativePosition.y;
    float _91 = _82 + P.RelativePosition.z;
    float _92 = _82 + 1.0f;
    float _93 = _87 / _92;
    float _94 = _89 / _92;
    float _95 = _91 / _92;
    float _102 = (-0.0f) - _93;
    float _104 = (-0.0f) - _94;
    float _105 = (-0.0f) - _95;
    float _111 = rsqrt(dot(float3(_102, _104, _105), float3(_102, _104, _105)));
    float _112 = _111 * _102;
    float _113 = _111 * _104;
    float _114 = _111 * _105;
    float4 _124 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _131 = (_124.x * 2.0f) + (-1.0f);
    float _134 = (_124.y * 2.0f) + (-1.0f);
    float _141 = sqrt(min(max(1.0f - dot(float2(_131, _134), float2(_131, _134)), 0.0f), 1.0f));
    float _145 = rsqrt(dot(float3(_131, _134, _141), float3(_131, _134, _141)));
    float _146 = _145 * _131;
    float _147 = _145 * _134;
    float _148 = _145 * _141;
    float _151 = mad(_148, P.Normal.x, mad(_147, _59, _146 * P.Tangent.x));
    float _154 = mad(_148, P.Normal.y, mad(_147, _63, _146 * P.Tangent.y));
    float _157 = mad(_148, P.Normal.z, mad(_147, _67, _146 * P.Tangent.z));
    float _161 = rsqrt(dot(float3(_151, _154, _157), float3(_151, _154, _157)));
    float _162 = _161 * _151;
    float _163 = _161 * _154;
    float _164 = _161 * _157;
    float4 _171 = BaseColorMap.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _211 = P.Visibility.z * P.Visibility.z;
    float _212 = P.Visibility.x * P.Visibility.x;
    float _226;
    float _228;
    float _229;
    float _230;
    float _232;
    float _234;
    float _236;
    float _237;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        _226 = P.KeyEnergy.x;
        _228 = P.KeyEnergy.y;
        _229 = P.KeyEnergy.z;
        _230 = P.KeyDirection.x;
        _232 = P.KeyDirection.y;
        _234 = P.KeyDirection.z;
        _236 = ((_212 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _237 = 1.79999995f;
    }
    else
    {
        _226 = 3.5f;
        _228 = 3.5f;
        _229 = 3.5f;
        _230 = -0.383022219f;
        _232 = -0.178606197f;
        _234 = 0.906307817f;
        _236 = _212;
        _237 = 1.0f;
    }
    float _239 = min(_236, _211);
    float _240 = _239 * _226;
    float _241 = _239 * _228;
    float _242 = _239 * _229;
    float _243 = _162 * _163;
    float _244 = _163 * _164;
    float _245 = _164 * _164;
    float _246 = _164 * _162;
    float _249 = (_162 * _162) - (_163 * _163);
    float _281 = _249 * 0.0175211839f;
    float4 _303 = SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _306 = _303.y;
    float _325 = rsqrt(dot(float3(_230, _232, _234), float3(_230, _232, _234)));
    float _326 = _325 * _230;
    float _327 = _325 * _232;
    float _328 = _325 * _234;
    float _332 = rsqrt(dot(float3(_326, _327, _328), float3(_326, _327, _328)));
    float _333 = _332 * _326;
    float _334 = _332 * _327;
    float _335 = _332 * _328;
    float _336 = dot(float3(_112, _113, _114), float3(_333, _334, _335));
    float4 _342 = DetailMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _356 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _358 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _359 = dot(float3(_162, _163, _164), float3(_333, _334, _335));
    float shift = lerp(DividingLine.z, lerp(DividingLine.y, DividingLine.x, saturate(_336)), abs(_336));
    float _370 = saturate((DividingLine.w - 0.5 + _342.y - shift + _359 * 0.5) / (2 * DividingLine.w));
    float _374 = (_370 * _370) * (3.0f - (_370 * 2.0f));
    float _375 = _374 * _211;
    float _376 = _375 * _236;
    float3 silk = EvaluateSilk(_171.rgb, P.Normal.xyz, float3(_162, _163, _164),
                               float3(_112, _113, _114), _376);
    float _387 = silk.x;
    float _391 = silk.y;
    float _394 = silk.z;
    float _399 = 1.0f - min(max(min(max(_303.x, 0.0f), 1.0f), 0.0f), 1.0f);
    float _400 = _387 * _399;
    float _401 = _391 * _399;
    float _402 = _394 * _399;
    float _403 = _400 * 0.305577576f;
    float _405 = _401 * 0.305577576f;
    float _406 = _402 * 0.305577576f;
    float _409 = (_237 * 1.20000005f) * max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_243, _244, _245, _246)) + _281) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_162, _163, _164, 1.0f)));
    float _412 = (_237 * 1.02295589f) * max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_243, _244, _245, _246)) + _281) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_162, _163, _164, 1.0f)));
    float _415 = (_237 * 0.967970908f) * max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_243, _244, _245, _246)) + (_249 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_162, _163, _164, 1.0f)));
    float _416 = dot(float3(_226, _228, _229), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _423 = max(_409, max(_412, _415));
    float _428;
    float _429;
    float _430;
    if (_423 > 0.0f)
    {
        _428 = _412 / _423;
        _429 = _409 / _423;
        _430 = _415 / _423;
    }
    else
    {
        _428 = _412;
        _429 = _409;
        _430 = _415;
    }
    float _440 = min(max(((dot(float3(_409, _412, _415), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _416)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _416;
    float _441 = min(1.0f, (min(max((_54 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f) * 0.25f;
    float _445 = ((_441 * _403) * _429) * _440;
    float _448 = ((_441 * _405) * _428) * _440;
    float _451 = ((_441 * _406) * _430) * _440;
    float4 _463 = DetailNormal.SampleBias(anisotropicWrap, float2(P.UVPair.xy * DetailScale), MaterialMipBias());
    float _468 = (_463.x * 2.0f) + (-1.0f);
    float _470 = (_463.y * 2.0f) + (-1.0f);
    float _471 = _468 + _131;
    float _472 = _470 + _134;
    float _480 = sqrt(min(max(1.0f - dot(float2(_468, _470), float2(_468, _470)), 0.0f), 1.0f)) * _141;
    float _484 = rsqrt(dot(float3(_471, _472, _480), float3(_471, _472, _480)));
    float _485 = _484 * _471;
    float _486 = _484 * _472;
    float _487 = _484 * _480;
    float _490 = mad(_487, P.Normal.x, mad(_486, _59, _485 * P.Tangent.x));
    float _493 = mad(_487, P.Normal.y, mad(_486, _63, _485 * P.Tangent.y));
    float _496 = mad(_487, P.Normal.z, mad(_486, _67, _485 * P.Tangent.z));
    float _511 = _375;
    float _520 = 1 - (1 - saturate(_336)) * (0.5 - 0.25 * LightResponse.w);
    float _525 = _333 + _112;
    float _526 = _334 + _113;
    float _530 = rsqrt(dot(float3(_525, _526, _114), float3(_525, _526, _114)));
    float _532 = (_530 * _525) + _112;
    float _534 = (_530 * _526) + _113;
    float _536 = (_530 * _114) + _114;
    float _540 = rsqrt(dot(float3(_532, _534, _536), float3(_532, _534, _536)));
    float _541 = _532 * _540;
    float _542 = _534 * _540;
    float _543 = _536 * _540;
    float _548 = min(max(dot(float3(_112, _113, _114), float3(_541, _542, _543)), -1.0f), 1.0f);
    float _550 = _541 - (_548 * _112);
    float _552 = _542 - (_548 * _113);
    float _554 = _543 - (_548 * _114);
    float _560 = rsqrt(max(dot(float3(_550, _552, _554), float3(_550, _552, _554)), 9.99999997e-07f));
    float _563 = (_374 * _236) * acos(_548);
    float _564 = sin(_563);
    float _565 = cos(_563);
    float _569 = (_565 * _112) + ((_560 * _550) * _564);
    float _573 = (_565 * _113) + ((_560 * _552) * _564);
    float _577 = (_565 * _114) + ((_560 * _554) * _564);
    float _581 = rsqrt(dot(float3(_569, _573, _577), float3(_569, _573, _577)));
    float _582 = _569 * _581;
    float _583 = _573 * _581;
    float _584 = _577 * _581;
    float _589 = min(max(dot(float3(_112, _113, _114), float3(_582, _583, _584)), 0.0f), 1.0f);
    float _594 = -DetailStrength * mad(P.Tangent.z, _496, mad(P.Tangent.y, _493, _490 * P.Tangent.x));
    float _598 = -DetailStrength * mad(_67, _496, mad(_63, _493, _490 * _59));
    float _602 = rsqrt(dot(float3(1.0f, 0.0f, _594), float3(1.0f, 0.0f, _594)));
    float _603 = _602 * _594;
    float _605 = mad(_603, P.Normal.x, _602 * P.Tangent.x);
    float _607 = mad(_603, P.Normal.y, _602 * P.Tangent.y);
    float _609 = mad(_603, P.Normal.z, _602 * P.Tangent.z);
    float _613 = rsqrt(dot(float3(0.0f, 1.0f, _598), float3(0.0f, 1.0f, _598)));
    float _614 = _613 * _598;
    float _616 = mad(_614, P.Normal.x, mad(_613, _59, 0.0f));
    float _618 = mad(_614, P.Normal.y, mad(_613, _63, 0.0f));
    float _620 = mad(_614, P.Normal.z, mad(_613, _67, 0.0f));
    float3 weave = float3(_490, _493, _496);
    float3 V = float3(_112, _113, _114);
    float3 H = float3(_582, _583, _584);
    float vh2 = max(_589 * _589, 1e-8);
    float _3596 = clamp(dot(float3(weave.x, weave.y, weave.z), float3(V.x, V.y, V.z)), 0.0f, 1.0f);
    float _3597 = AnisotropyRoughness.x * AnisotropyRoughness.x;
    float _3598 = max(_3597, 0.004999999888241291046142578125f);
    float _3606 = ((AnisotropyDirection.x - (-AnisotropyDirection.x)) * _306) + (-AnisotropyDirection.x);
    float _3609 = false ? (_3606 - (_3606 * 0.0f)) : _3606;
    float _3612 = max((_3609 + 1.0f) * _3598, 0.001000000047497451305389404296875f);
    float _3615 = max((1.0f - _3609) * _3598, 0.001000000047497451305389404296875f);
    float _3616 = dot(float3(_605, _607, _609), float3(H.x, H.y, H.z));
    float _3619 = dot(float3(_616, _618, _620), float3(H.x, H.y, H.z));
    float _3628 = _3596 * _3596;
    float _3630 = (((_3616 * _3616) / (_3612 * _3612)) + _3628) + ((_3619 * _3619) / (_3615 * _3615));
    float _3637 = (0.07957749068737030029296875f / ((AnisotropyRoughness.x + 0.5f) * vh2)) * (0.3183098733425140380859375f / ((_3630 * _3630) * (_3615 * _3612)));
    float _3652 = AnisotropyOffset * weave.x;
    float _3653 = AnisotropyOffset * weave.y;
    float _3654 = AnisotropyOffset * weave.z;
    float _3655 = _3652 + _605;
    float _3656 = _3653 + _607;
    float _3657 = _3654 + _609;
    float _3661 = rsqrt(dot(float3(_3655, _3656, _3657), float3(_3655, _3656, _3657)));
    float _3665 = _3652 + _616;
    float _3666 = _3653 + _618;
    float _3667 = _3654 + _620;
    float _3671 = rsqrt(dot(float3(_3665, _3666, _3667), float3(_3665, _3666, _3667)));
    float _3676 = max(AnisotropyRoughness.y * AnisotropyRoughness.y, 0.004999999888241291046142578125f);
    float _3684 = ((AnisotropyDirection.y - (-AnisotropyDirection.y)) * _306) + (-AnisotropyDirection.y);
    float _3687 = false ? (_3684 - (_3684 * 0.0f)) : _3684;
    float _3690 = max((_3687 + 1.0f) * _3676, 0.001000000047497451305389404296875f);
    float _3693 = max((1.0f - _3687) * _3676, 0.001000000047497451305389404296875f);
    float _3694 = dot(float3(_3655 * _3661, _3656 * _3661, _3657 * _3661), float3(H.x, H.y, H.z));
    float _3697 = dot(float3(_3671 * _3665, _3671 * _3666, _3671 * _3667), float3(H.x, H.y, H.z));
    float _3707 = (((_3694 * _3694) / (_3690 * _3690)) + _3628) + ((_3697 * _3697) / (_3693 * _3693));
    float _3713 = (0.07957749068737030029296875f / ((AnisotropyRoughness.y + 0.5f) * vh2)) * (0.3183098733425140380859375f / ((_3707 * _3707) * (_3693 * _3690)));
    float _628 = _3606;
    float3 specular = lerp(1, silk, HighlightBaseBlend)
                    * (_3637 * HighlightTint + _3713 * HighlightTint2 * AnisotropyIntensity);
    float _718 = (abs(_628) * 2.0f) - (_628 * _628);
    float _723 = ((_718 * (-1.28495526f)) + 2.70470715f) * _409;
    float _724 = dot(float3(_387, _391, _394), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _729 = ((_409 - _723) * _724) + _723;
    float _730 = dot(float3(_240, _241, _242), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _733 = min(_236, _375);
    float _740 = (((_240 - _409) + ((_730 - _240) * 0.400000006f)) * _733) + _409;
    float _746 = (((_241 - _412) + ((_730 - _241) * 0.400000006f)) * _733) + _412;
    float _752 = (((_242 - _415) + ((_730 - _242) * 0.400000006f)) * _733) + _415;
    float _764 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_409, _412, _415)) / max(dot(float3(_740, _746, _752), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _765 = _764 * _740;
    float _766 = _764 * _746;
    float _767 = _764 * _752;
    float _770 = min(max(_765, 0.0f), 1.0f) * 0.318309963f;
    float _774 = min(max(_766, 0.0f), 1.0f) * 0.318309963f;
    float _777 = min(max(_767, 0.0f), 1.0f) * 0.318309963f;
    float _778 = dot(float3(_770, _774, _777), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _789 = ((1.0f - _724) * 0.150000006f) * ((1.0f - _718) + ((_718 + (-0.50999999f)) * 0.400000006f));
    float _808 = ((((_770 - _729) + ((_778 - _770) * 0.800000012f)) * _789) + _729) * 3.0f;
    float _809 = ((((_774 - _729) + ((_778 - _774) * 0.800000012f)) * _789) + _729) * 3.0f;
    float _810 = ((((_777 - _729) + ((_778 - _777) * 0.800000012f)) * _789) + _729) * 3.0f;
    float _825 = P.Model1.z * 0.00999999978f;
    float _834 = min(max((min(max(_825 + (-0.25f), 0.0f), 1.0f) + (-0.25f)) * 1.33333337f, 0.0f), 1.0f);
    float _835 = _240 * 0.318319261f;
    float _837 = _241 * 0.318319261f;
    float _838 = _242 * 0.318319261f;
    float _839 = dot(float3(_835, _837, _838), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _842 = 1.0f - _376;
    float _843 = _842 * _842;
    float _846 = _239 * (1.0f - (_843 * _843));
    float _851 = (-0.0f) - P.ViewForward.x;
    float _853 = (-0.0f) - P.ViewForward.y;
    float _855 = (-0.0f) - P.ViewForward.z;
    float _859 = rsqrt(dot(float3(_851, _853, _855), float3(_851, _853, _855)));
    float _860 = _859 * _851;
    float _861 = _859 * _853;
    float _862 = _859 * _855;
    float _870 = min(max((dot(float3(_860, _861, _862), float3(_333, _334, _335)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _874 = (_870 * _870) * (3.0f - (_870 * 2.0f));
    float _882 = (((((2.0f - _874) * 0.699999988f) + (-0.699999988f)) * _846) + 0.699999988f) * 0.200000003f;
    float _889 = 1.0f - dot(1.0f.xx, float2(abs(_356), abs(_358)));
    float _891 = max((-0.0f) - _889, 0.0f);
    float _892 = (-0.0f) - _891;
    float _895 = ((_356 >= 0.0f) ? _892 : _891) + _356;
    float _898 = ((_358 >= 0.0f) ? _892 : _891) + _358;
    float _902 = rsqrt(dot(float3(_895, _898, _889), float3(_895, _898, _889)));
    float _903 = _895 * _902;
    float _904 = _898 * _902;
    float _905 = _902 * _889;
    float _908 = mad(_905, P.Normal.x, mad(_904, _59, _903 * P.Tangent.x));
    float _911 = mad(_905, P.Normal.y, mad(_904, _63, _903 * P.Tangent.y));
    float _914 = mad(_905, P.Normal.z, mad(_904, _67, _903 * P.Tangent.z));
    float _943 = (((((P.Projection.z / _54) * _882) * mad(_914, P.ViewRight.z, mad(_911, P.ViewRight.y, P.ViewRight.x * _908))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float _967 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias()).x;
    float _968 = _967 * 0.166649997f;
    float _1022 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_943 * 0.300000012f)) + ((_943 * 1.29999995f) * _968), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _54) * _882) * (0.300000012f - (_967 * 0.216644987f))) * mad(_914, P.ViewUp.z, mad(_911, P.ViewUp.y, P.ViewUp.x * _908))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _54;
    float _1026 = max((_1022 < 1.5f) ? 0.0f : 1.0f, _874);
    float _1036 = min(max((min(max(_825 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _1044 = ((((_1036 * _1036) * (1.0f - _1026)) * (3.0f - (_1036 * 2.0f))) + _1026) * _846;
    bool _1045 = _391 < _394;
    float _1046 = _1045 ? _394 : _391;
    float _1047 = _1045 ? _391 : _394;
    bool _1048 = _387 < _1046;
    float _1049 = _1048 ? _1046 : _387;
    float _1050 = _1048 ? _387 : _1046;
    float _1052 = _1049 - min(_1050, _1047);
    float _1056 = (_1052 / (_1049 + 1.00000001e-10f)) * 0.699999988f;
    float _1067 = min(max((min(max(1.0f - dot(float3(_162, _163, _164), float3(_112, _113, _114)), 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _1072 = P.Center.x - P.Camera.x;
    float _1074 = P.Center.y - P.Camera.y;
    float _1076 = P.Center.z - P.Camera.z;
    float _1117 = (((((_1044 * (0.400000006f - (_874 * 0.400000006f))) + 0.5f) * (((_1049 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_1067 * _1067) * 0.800000012f) * (3.0f - (_1067 * 2.0f)), (_1022 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_874 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_860, _861, _862)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_1074 * _1074) + (_1072 * _1072)) + (_1076 * _1076)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _1129 = abs(((_1050 - _1047) / ((_1052 * 6.0f) + 1.00000001e-10f)) + (_1048 ? (_1045 ? 0.666666687f : (-0.333333343f)) : (_1045 ? (-1.0f) : 0.0f))) * 6.0f;
    float _1136 = ((((_834 * _834) * 0.5f) * (3.0f - (_834 * 2.0f))) + 0.5f) * _342.x;
    float _1170 = lerp(LightResponse.x, 1, _306) * lerp(LightResponse.z, LightResponse.y, _376);
    float _1175 = 1;
    Result.x = min(max(((((_1170 * specular.x) * (((_765 - _808) * _376) + _808)) + ((((((_403 * _240) - _445) * _236) * _511) + _445) * _520)) + (((((_1044 * ((_835 - _409) + ((_839 - _835) * 0.200000003f))) + _409) * _1136) * _1117) * (((min(max(abs(_1129 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1056) + 1.0f))) + (((_409 * 0.959999979f) * _400) * _1175), 0.0f), 32256.0f);
    Result.y = min(max(((((_1170 * specular.y) * (((_766 - _809) * _376) + _809)) + ((((((_405 * _241) - _448) * _236) * _511) + _448) * _520)) + (((((_1044 * ((_837 - _412) + ((_839 - _837) * 0.200000003f))) + _412) * _1136) * _1117) * (((min(max(2.0f - abs(_1129 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1056) + 1.0f))) + (((_412 * 0.959999979f) * _401) * _1175), 0.0f), 32256.0f);
    Result.z = min(max(((((_1170 * specular.z) * (((_767 - _810) * _376) + _810)) + ((((((_406 * _242) - _451) * _236) * _511) + _451) * _520)) + (((((_1044 * ((_838 - _415) + ((_839 - _838) * 0.200000003f))) + _415) * _1136) * _1117) * (((min(max(2.0f - abs(_1129 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1056) + 1.0f))) + (((_415 * 0.959999979f) * _402) * _1175), 0.0f), 32256.0f);
    Result.w = 0.0f;
    return Result.rgb;
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    FSurfaceChannels Channels = EvaluateChannels(GetSurfaceGeometry(Input, FrontFace));
    SurfaceMask = PortraitSurfaceMask(Channels.Material.r);
    return EncodeSurfaceProfile(Channels);
}

GBufferOutput GBufferPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace)
{
    FPortraitInputs P = GetSurfaceGeometry(Input, FrontFace);
    return EncodePortraitSurface(Input, EvaluateChannels(P), EvaluateAnisotropy(P));
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, false);
    float3 Color = EvaluateBody(P);
    if (scenePass.cartoonPass != CartoonBasePass)
    {
        Color += EvaluateSurfaceLighting(Input, EvaluateChannels(P), EvaluateAnisotropy(P));
    }
    return SurfaceOutput(ApplySurfaceFog(Input, Color), 1);
}
