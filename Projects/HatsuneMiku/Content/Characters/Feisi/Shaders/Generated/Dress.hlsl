// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCaster.hlsli"
// Generated from DXIL. See the material program manifest for stage and resource bindings.
Texture2D BaseColorMap; // @default(baseColor)
Texture2D SurfaceMasks; // @default(black)
Texture2D StreakMasks; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D DetailMask; // @default(black)
Texture2D NormalMap; // @default(normal)
Texture2D DetailNormal; // @default(black)
Texture2D DitherNoise; // @default(black)
Texture2D HighlightMatCap; // @default(black)
Texture2D LayerMasks; // @default(black)
float3 ProbeCenter = float3(0, 0, 0); // @label("Local probe center (m)")
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 1, 1);
// @vertexAttribute("MATERIAL_DATA")
float4 ModelData = float4(0, 0, 0, 0);
#include "../../../../Shaders/Surfaces/Portrait/PortraitSpotParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
#include "../../../../Shaders/Common/Surface/SurfaceView.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitSpot.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitProbe.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitSurfaceInputs.hlsli"

float GetMaterialCoverage(VertexOutput Input)
{
    return PortraitDitherCoverage(Input, BaseColorMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()).a);
}

FSurfaceChannels EvaluateChannels(FPortraitInputs P)
{
    FSurfaceChannels G = (FSurfaceChannels)0;
    float4 _49 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _56 = (_49.x * 2.0f) + (-1.0f);
    float _59 = (_49.y * 2.0f) + (-1.0f);
    float _68 = sqrt(min(max(1.0f - dot(float2(_56, _59), float2(_56, _59)), 0.0f), 1.0f));
    float _73 = rsqrt(dot(float3(_56, _59, _68), float3(_56, _59, _68)));
    float _74 = _73 * _56;
    float _75 = _73 * _59;
    float _76 = _73 * _68;
    float _83 = mad(_76, P.Normal.x, mad(_75, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _74 * P.Tangent.x));
    float _90 = mad(_76, P.Normal.y, mad(_75, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _74 * P.Tangent.y));
    float _97 = mad(_76, P.Normal.z, mad(_75, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _74 * P.Tangent.z));
    float _101 = rsqrt(dot(float3(_83, _90, _97), float3(_83, _90, _97)));
    float4 _109 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float4 _121 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _131 = min(max(min(max(_121.x, 0.0f), 1.0f), 0.0f), 1.0f);
    float _133 = min(max(_109.x, 0.0f), 1.0f);
    float _135 = min(max(_109.y, 0.0f), 1.0f);
    float _137 = min(max(_109.z, 0.0f), 1.0f);
    float _139 = min(max(_121.z, 0.0f), 1.0f);
    float _151 = dot(float3(((_133 + (-0.0399999991f)) * _131) + 0.0399999991f, ((_135 + (-0.0399999991f)) * _131) + 0.0399999991f, ((_137 + (-0.0399999991f)) * _131) + 0.0399999991f), float3(0.300000012f, 0.589999974f, 0.109999999f));
    G.NormalBloom.x = ((_83 * 0.5f) * _101) + 0.5f;
    G.NormalBloom.y = ((_90 * 0.5f) * _101) + 0.5f;
    G.NormalBloom.z = ((_97 * 0.5f) * _101) + 0.5f;
    G.NormalBloom.w = 0.500351548f;
    G.Material.x = _131;
    G.Material.y = 0.0625f;
    G.Material.z = min(max(max(_121.y, 0.00700000022f), 0.0f), 1.0f);
    G.Material.w = 0.109803922f;
    G.Albedo.x = _133;
    G.Albedo.y = _135;
    G.Albedo.z = _137;
    G.Albedo.w = max(_139, (((_151 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_151 * 4.79510021f)) + (((_151 * 2.04040003f) + (-0.332399994f)) * _139)) * _139)) * _139);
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
    float4 _109 = LayerMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _116 = rsqrt(dot(float3(P.Tangent.xyz), float3(P.Tangent.xyz)));
    float _117 = _116 * P.Tangent.x;
    float _118 = _116 * P.Tangent.y;
    float _119 = _116 * P.Tangent.z;
    float _122 = (_119 * _100) - (_118 * _101);
    float _125 = (_117 * _101) - (_119 * _99);
    float _128 = (_118 * _99) - (_117 * _100);
    float _131 = (_125 * _101) - (_128 * _100);
    float _134 = (_128 * _99) - (_122 * _101);
    float _137 = (_122 * _100) - (_125 * _99);
    float _142 = rsqrt(dot(float3(_131, _134, _137), float3(_131, _134, _137))) * 0.5f;
    Result.x = (_131 * _142) + 0.5f;
    Result.y = (_134 * _142) + 0.5f;
    Result.z = (_137 * _142) + 0.5f;
    Result.w = (min(max((_109.x * 0.5f) * (0.200000003f - (_109.y * 0.400000006f)), -1.0f), 1.0f) * 0.5f) + 0.5f;
    return Result;
}

float3 EvaluateBody(FPortraitInputs P)
{
    float4 Result = 0;
    float _56 = 1.0f / P.Screen.w;
    float _58 = P.Tangent.z * P.Normal.y;
    float _59 = P.Tangent.y * P.Normal.z;
    float _60 = _58 - _59;
    float _61 = P.Normal.w * _60;
    float _62 = P.Tangent.x * P.Normal.z;
    float _63 = P.Tangent.z * P.Normal.x;
    float _64 = _62 - _63;
    float _65 = P.Normal.w * _64;
    float _66 = P.Tangent.y * P.Normal.x;
    float _67 = P.Tangent.x * P.Normal.y;
    float _68 = _66 - _67;
    float _69 = _68 * P.Normal.w;
    float _83 = P.Screen.x * 0.0f;
    float _85 = P.Screen.y * 0.0f;
    float _86 = _85 + _83;
    float _87 = P.Screen.z * 0.0f;
    float _88 = _87 + _86;
    float _93 = _88 + P.RelativePosition.x;
    float _95 = _88 + P.RelativePosition.y;
    float _97 = _88 + P.RelativePosition.z;
    float _98 = _88 + 1.0f;
    float _99 = _93 / _98;
    float _100 = _95 / _98;
    float _101 = _97 / _98;
    float _108 = (-0.0f) - _99;
    float _110 = (-0.0f) - _100;
    float _111 = (-0.0f) - _101;
    float _117 = rsqrt(dot(float3(_108, _110, _111), float3(_108, _110, _111)));
    float _122 = P.Projection.w * 0.0f;
    bool _124 = _122 >= 1.0f;
    float _137;
    float _138;
    float _139;
    if (_124)
    {
        float _129 = (-0.0f) - P.ViewForward.x;
        float _131 = (-0.0f) - P.ViewForward.y;
        float _133 = (-0.0f) - P.ViewForward.z;
        _137 = _131;
        _138 = _129;
        _139 = _133;
    }
    else
    {
        float _134 = _117 * _108;
        float _135 = _117 * _110;
        float _136 = _117 * _111;
        _137 = _135;
        _138 = _134;
        _139 = _136;
    }
    float4 _149 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _154 = _149.x * 2.0f;
    float _156 = _154 + (-1.0f);
    float _158 = _149.y * 2.0f;
    float _159 = _158 + (-1.0f);
    float _163 = 1.0f - dot(float2(_156, _159), float2(_156, _159));
    float _166 = sqrt(min(max(_163, 0.0f), 1.0f));
    float _170 = rsqrt(dot(float3(_156, _159, _166), float3(_156, _159, _166)));
    float _171 = _156 * _170;
    float _172 = _159 * _170;
    float _173 = _166 * _170;
    float _174 = P.Tangent.x * _171;
    float _175 = _172 * _61;
    float _176 = _175 + _174;
    float _177 = _173 * P.Normal.x;
    float _178 = _177 + _176;
    float _179 = P.Tangent.y * _171;
    float _180 = _172 * _65;
    float _181 = _180 + _179;
    float _182 = _173 * P.Normal.y;
    float _183 = _182 + _181;
    float _184 = P.Tangent.z * _171;
    float _185 = _172 * _69;
    float _186 = _185 + _184;
    float _187 = _173 * P.Normal.z;
    float _188 = _187 + _186;
    float _192 = rsqrt(dot(float3(_178, _183, _188), float3(_178, _183, _188)));
    float _193 = _178 * _192;
    float _194 = _183 * _192;
    float _195 = _188 * _192;
    float _200 = P.Model1.z * 0.00999999978f;
    float _210 = min(max((min(max(_200 + (-0.25f), 0.0f), 1.0f) + (-0.25f)) * 1.33333337f, 0.0f), 1.0f);
    float _211 = _193 * _194;
    float _212 = _194 * _195;
    float _213 = _195 * _195;
    float _214 = _195 * _193;
    float _217 = (_193 * _193) - (_194 * _194);
    float _232 = _217 * 0.0175211839f;
    float _236 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_211, _212, _213, _214)) + _232) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_193, _194, _195, 1.0f)));
    float _253 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_211, _212, _213, _214)) + _232) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_193, _194, _195, 1.0f)));
    float _254 = _253 * 1.20000005f;
    float _272 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_211, _212, _213, _214)) + (_217 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_193, _194, _195, 1.0f)));
    float4 _282 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _284 = _282.x;
    float _285 = _282.y;
    float _286 = _282.z;
    float _287 = _282.w;
    float4 _295 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _300 = max(_295.y, 0.00700000022f);
    float _303 = min(max(_295.x, 0.0f), 1.0f);
    float _305 = min(max(_303, 0.0f), 1.0f);
    float _306 = 1.0f - _305;
    float _307 = _306 * _284;
    float _308 = _306 * _285;
    float _309 = _306 * _286;
    float _310 = _307 * 0.959999979f;
    float _312 = _308 * 0.959999979f;
    float _313 = _309 * 0.959999979f;
    float _319 = P.Visibility.z * P.Visibility.z;
    float _320 = P.Visibility.x * P.Visibility.x;
    bool _324 = dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f;
    float _331;
    float _333;
    float _334;
    float _335;
    float _337;
    float _339;
    float _341;
    float _342;
    float _343;
    if (_324)
    {
        float _326 = _320 + (-1.0f);
        float _327 = P.KeyDirection.w * _326;
        float _328 = _327 + 1.0f;
        float _329 = P.KeyDirection.w * 0.0f;
        float _330 = _329 + 1.0f;
        _331 = P.KeyEnergy.x;
        _333 = P.KeyEnergy.y;
        _334 = P.KeyEnergy.z;
        _335 = P.KeyDirection.x;
        _337 = P.KeyDirection.y;
        _339 = P.KeyDirection.z;
        _341 = _328;
        _342 = _330;
        _343 = 1.79999995f;
    }
    else
    {
        _331 = 3.5f;
        _333 = 3.5f;
        _334 = 3.5f;
        _335 = -0.383022219f;
        _337 = -0.178606197f;
        _339 = 0.906307817f;
        _341 = _320;
        _342 = 1.0f;
        _343 = 1.0f;
    }
    float _345 = 1.0f - _342;
    float _349 = max(min(max(_345, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _357;
    if (_124)
    {
        _357 = 1.0f / (((P.Screen.z * 0.5f) * _56) + 9.99999994e-09f);
    }
    else
    {
        _357 = _56;
    }
    float4 _374 = DetailNormal.SampleBias(anisotropicClamp, float2(P.UVPair.xy), MaterialMipBias());
    float _378 = _374.z;
    float _379 = _374.w;
    float _382 = (_374.x + (-0.5f)) * 2.0f;
    float _384 = (_374.y + (-0.5f)) * 2.0f;
    float _389 = sqrt((1.0f - (_384 * _384)) - (_382 * _382));
    float _392 = mad(_389, P.Normal.x, mad(_384, _61, _382 * P.Tangent.x));
    float _395 = mad(_389, P.Normal.y, mad(_384, _65, _382 * P.Tangent.y));
    float _398 = mad(_389, P.Normal.z, mad(_384, _69, _382 * P.Tangent.z));
    float _402 = rsqrt(dot(float3(_392, _395, _398), float3(_392, _395, _398)));
    float _403 = _402 * _392;
    float _404 = _402 * _395;
    float _405 = _402 * _398;
    float _409 = rsqrt(dot(float3(_403, _404, _405), float3(_403, _404, _405)));
    float _421 = min(max((0.5f - min(max(dot(float3(_409 * _403, _409 * _404, _409 * _405), float3(_138, _137, _139)), 0.0f), 1.0f)) / 0.0f, 0.0f), 1.0f);
    float _431 = max(min(max(1.0f - (((_421 * _421) * 0.5f) * (3.0f - (_421 * 2.0f))), 0.0f), 1.0f), 0.0500000007f);
    float _444 = (_349 * (1.0f - _343)) + _343;
    float _445 = _444 * _254;
    float _446 = (1.0f - (_342 * 0.0749999881f)) * (_236 * 1.10589826f);
    float _447 = _446 * _444;
    float _448 = (1.0f - (_342 * 0.100000024f)) * (_272 * 1.07552326f);
    float _449 = _448 * _444;
    float _450 = min(_341, _319);
    float _451 = _450 * _331;
    float _452 = _450 * _333;
    float _453 = _450 * _334;
    float _460 = 1.0f - dot(float3(_310, _312, _313), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _464 = ((_460 * _460) * 0.449999988f) + 0.550000012f;
    float _466 = _464 * _254;
    float _467 = _446 * _464;
    float _468 = _448 * _464;
    float _470 = max(_466, max(_467, _468));
    float _475;
    float _476;
    float _477;
    if (_470 > 0.0f)
    {
        _475 = _467 / _470;
        _476 = _466 / _470;
        _477 = _468 / _470;
    }
    else
    {
        _475 = _467;
        _476 = _466;
        _477 = _468;
    }
    float _478 = _476 * _476;
    float _479 = _475 * _475;
    float _480 = _477 * _477;
    float _483 = min(min(_295.z, (min(max((_357 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f), ((_431 + (-1.0f)) * _379) + 1.0f);
    float _487 = (((_483 * _483) + (-1.0f)) * 0.5f) + 1.0f;
    float _531;
    float _532;
    float _533;
    if (_487 < 1.0f)
    {
        _531 = max(_487, (((_478 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_478 * 4.79510021f)) + (_487 * ((_478 * 2.04040003f) + (-0.332399994f)))) * _487)) * _487);
        _532 = max(_487, (((_479 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_479 * 4.79510021f)) + (_487 * ((_479 * 2.04040003f) + (-0.332399994f)))) * _487)) * _487);
        _533 = max(_487, (((_480 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_480 * 4.79510021f)) + (_487 * ((_480 * 2.04040003f) + (-0.332399994f)))) * _487)) * _487);
    }
    else
    {
        _531 = _487;
        _532 = _487;
        _533 = _487;
    }
    float _534 = _531 * _466;
    float _535 = _532 * _467;
    float _536 = _533 * _468;
    float _539 = ((_534 - _451) * _349) + _451;
    float _542 = ((_535 - _452) * _349) + _452;
    float _545 = ((_536 - _453) * _349) + _453;
    float _546 = _539 * 0.318319261f;
    float _548 = _542 * 0.318319261f;
    float _549 = _545 * 0.318319261f;
    float _550 = dot(float3(_546, _548, _549), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _556 = P.ViewForward.x * (-0.707106769f);
    float _558 = _556 - _335;
    float _559 = _349 * _558;
    float _560 = _335 + _559;
    float _562 = P.ViewForward.y * (-0.707106769f);
    float _563 = _562 - _337;
    float _564 = _349 * _563;
    float _565 = _337 + _564;
    float _566 = 0.707106769f - _339;
    float _568 = _566 * _349;
    float _569 = _339 + _568;
    float _573 = rsqrt(dot(float3(_560, _565, _569), float3(_560, _565, _569)));
    float _574 = _573 * _560;
    float _575 = _573 * _565;
    float _576 = _569 * _573;
    float _580 = rsqrt(dot(float3(_574, _575, _576), float3(_574, _575, _576)));
    float _581 = _580 * _574;
    float _582 = _580 * _575;
    float _583 = _576 * _580;
    float _584 = dot(float3(_138, _137, _139), float3(_581, _582, _583));
    float4 _594 = DetailMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _597 = _594.y;
    float _600 = min(max(_584, 0.0f), 1.0f) * 0.200000018f;
    float _602 = _600 + 0.400000006f;
    float _604 = _602 + (-0.5f);
    float _606 = abs(_584) * _604;
    float _607 = _606 + 0.5f;
    float _608 = 1.0f - _597;
    float _609 = _608 + _607;
    float _611 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _613 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _617 = dot(float3(_581, _582, _583), float3(_193, _194, _195)) * 0.5f;
    float _618 = _617 + 0.5f;
    float _619 = 0.075000003f - _609;
    float _621 = _618 + _619;
    float _622 = _621 / 0.150000006f;
    float _625 = min(max(_622, 0.0f), 1.0f);
    float _626 = _625 * _625;
    float _627 = _625 * 2.0f;
    float _628 = 3.0f - _627;
    float _629 = _626 * _628;
    float _632 = (_349 * (1.0f - _319)) + _319;
    float _636 = min(max(_597 * 5.0f, 0.0f), 1.0f);
    float _640 = (_636 * _636) * (3.0f - (_636 * 2.0f));
    float _642 = (_629 * _632) * _640;
    float _643 = 1.0f - _642;
    float _644 = _643 * _643;
    float _645 = 1.0f - _341;
    float _646 = _645 * _349;
    float _647 = _341 + _646;
    float _648 = min(_647, _632);
    float _651 = (1.0f - (_644 * _644)) * _648;
    float _655 = (-0.0f) - P.ViewForward.x;
    float _657 = (-0.0f) - P.ViewForward.y;
    float _659 = (-0.0f) - P.ViewForward.z;
    float _663 = rsqrt(dot(float3(_655, _657, _659), float3(_655, _657, _659)));
    float _664 = _663 * _655;
    float _665 = _663 * _657;
    float _666 = _663 * _659;
    float _674 = min(max((dot(float3(_664, _665, _666), float3(_581, _582, _583)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _678 = (_674 * _674) * (3.0f - (_674 * 2.0f));
    float _686 = (((((2.0f - _678) * 0.699999988f) + (-0.699999988f)) * _651) + 0.699999988f) * 0.200000003f;
    float _693 = 1.0f - dot(1.0f.xx, float2(abs(_611), abs(_613)));
    float _695 = max((-0.0f) - _693, 0.0f);
    float _696 = (-0.0f) - _695;
    float _699 = ((_611 >= 0.0f) ? _696 : _695) + _611;
    float _702 = ((_613 >= 0.0f) ? _696 : _695) + _613;
    float _706 = rsqrt(dot(float3(_699, _702, _693), float3(_699, _702, _693)));
    float _707 = _699 * _706;
    float _708 = _702 * _706;
    float _709 = _706 * _693;
    float _712 = mad(_709, P.Normal.x, mad(_708, _61, _707 * P.Tangent.x));
    float _715 = mad(_709, P.Normal.y, mad(_708, _65, _707 * P.Tangent.y));
    float _718 = mad(_709, P.Normal.z, mad(_708, _69, _707 * P.Tangent.z));
    float _747 = (((((P.Projection.z / _357) * _686) * mad(_718, P.ViewRight.z, mad(_715, P.ViewRight.y, P.ViewRight.x * _712))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _755 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _771 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _755.x;
    float _772 = _771 * 0.166649997f;
    float _825 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_747 * 0.300000012f)) + ((_747 * 1.29999995f) * _772), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _357) * _686) * (0.300000012f - (_771 * 0.216644987f))) * mad(_718, P.ViewUp.z, mad(_715, P.ViewUp.y, P.ViewUp.x * _712))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _357;
    float _829 = max((_825 < 1.5f) ? 0.0f : 1.0f, _678);
    float _839 = min(max((min(max(_200 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _847 = ((((_839 * _839) * (1.0f - _829)) * (3.0f - (_839 * 2.0f))) + _829) * _651;
    bool _848 = _285 < _286;
    float _849 = _848 ? _286 : _285;
    float _850 = _848 ? _285 : _286;
    bool _851 = _284 < _849;
    float _852 = _851 ? _849 : _284;
    float _853 = _851 ? _284 : _849;
    float _855 = _852 - min(_853, _850);
    float _859 = (_855 / (_852 + 1.00000001e-10f)) * 0.699999988f;
    float _860 = dot(float3(_193, _194, _195), float3(_138, _137, _139));
    float _870 = min(max((min(max(1.0f - _860, 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _875 = P.Center.x - P.Camera.x;
    float _877 = P.Center.y - P.Camera.y;
    float _879 = P.Center.z - P.Camera.z;
    float _922 = (((((_847 * (0.400000006f - (_678 * 0.400000006f))) + 0.5f) * (((_852 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_870 * _870) * 0.800000012f) * (3.0f - (_870 * 2.0f)), (_825 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_678 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_664, _665, _666)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_877 * _877) + (_875 * _875)) + (_879 * _879)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _935 = abs(((_853 - _850) / ((_855 * 6.0f) + 1.00000001e-10f)) + (_851 ? (_848 ? 0.666666687f : (-0.333333343f)) : (_848 ? (-1.0f) : 0.0f))) * 6.0f;
    float _942 = _594.x * ((((_210 * _210) * 0.5f) * (3.0f - (_210 * 2.0f))) + 0.5f);
    float _943 = _138 + _581;
    float _944 = _137 + _582;
    float _945 = _139 + _583;
    float _949 = rsqrt(dot(float3(_943, _944, _945), float3(_943, _944, _945)));
    float _950 = _943 * _949;
    float _951 = _944 * _949;
    float _952 = _945 * _949;
    float _954 = (_444 * 1.20000005f) * _253;
    float _959 = ((1.10589826f - (_342 * 0.0829423591f)) * _444) * _236;
    float _964 = ((1.07552326f - (_342 * 0.10755235f)) * _444) * _272;
    float _967 = ((_254 - _451) * _349) + _451;
    float _970 = ((_446 - _452) * _349) + _452;
    float _973 = ((_448 - _453) * _349) + _453;
    float _977 = 1.07500005f - _609;
    float _983 = min(_647, min(max(((_617 + 0.574999988f) - _609) / _977, 0.0f), 1.0f) * _642);
    float _991 = min(max(min(max(dot(float3(_403, _404, _405), float3(_138, _137, _139)), 0.0f), 1.0f) / (-0.0f), 0.0f), 1.0f);
    float _995 = (_991 * _991) * (3.0f - (_991 * 2.0f));
    float _996 = (-0.0f) - _138;
    float _997 = (-0.0f) - _137;
    float _998 = (-0.0f) - _139;
    float _1001 = (P.ViewUp.y * _998) - (P.ViewUp.z * _997);
    float _1004 = (P.ViewUp.z * _996) - (P.ViewUp.x * _998);
    float _1007 = (P.ViewUp.x * _997) - (P.ViewUp.y * _996);
    float _1011 = rsqrt(dot(float3(_1001, _1004, _1007), float3(_1001, _1004, _1007)));
    float _1012 = _1011 * _1001;
    float _1013 = _1011 * _1004;
    float _1014 = _1007 * _1011;
    float _1017 = (_1014 * _997) - (_1013 * _998);
    float _1020 = (_1012 * _998) - (_1014 * _996);
    float _1023 = (_1013 * _996) - (_1012 * _997);
    float _1027 = rsqrt(dot(float3(_1017, _1020, _1023), float3(_1017, _1020, _1023)));
    float _1028 = dot(float3(_1012, _1013, _1014), float3(_403, _404, _405));
    float _1034 = dot(float3(_1017 * _1027, _1020 * _1027, _1023 * _1027), float3(_403, _404, _405));
    float _1037 = dot(float3(_996, _997, _998), float3(_403, _404, _405));
    float _1043 = rsqrt(dot(float3(_1028, _1034, _1037), float3(_1028, _1034, _1037)));
    float4 _1056 = HighlightMatCap.SampleLevel(anisotropicWrap, float2(((_1028 * 0.5f) * _1043) + 0.5f, 0.5f - ((_1034 * 0.5f) * _1043)), (_995 * 6.0f) + (_378 * 9.0f));
    float _1066 = (_445 * _310) * _483;
    float _1069 = ((_445 - _1066) * 0.5f) + _1066;
    float _1075 = ((_983 * ((_967 * 0.318309963f) - _1069)) + _1069) * 0.800000012f;
    float _1080 = ((_983 * ((_970 * 0.318309963f) - _1069)) + _1069) * 0.800000012f;
    float _1085 = ((_983 * ((_973 * 0.318309963f) - _1069)) + _1069) * 0.800000012f;
    float _1086 = dot(float3(_1075, _1080, _1085), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1089 = _950 + _138;
    float _1090 = _951 + _137;
    float _1091 = _952 + _139;
    float _1095 = rsqrt(dot(float3(_1089, _1090, _1091), float3(_1089, _1090, _1091)));
    float _1096 = _1095 * _1089;
    float _1097 = _1095 * _1090;
    float _1098 = _1095 * _1091;
    float _1103 = min(max(dot(float3(_950, _951, _952), float3(_1096, _1097, _1098)), 0.0f), 1.0f);
    float _1108 = min(max(dot(float3(_403, _404, _405), float3(_1096, _1097, _1098)), 0.0f), 1.0f);
    float _1113 = exp2(log2(1.0f - _1103) * 5.0f) * 0.384000003f;
    float _1117 = max(_378, 0.0890000015f);
    float _1119 = _1117 * _1117;
    float _1120 = _1119 * _1119;
    float _1124 = (((_1120 * _1108) - _1108) * _1108) + 1.0f;
    float _1141 = (((_1113 + 0.0160000008f) * (_1120 / ((_1124 * _1124) * 3.14159274f))) * min(max(dot(float3(_403, _404, _405), float3(_950, _951, _952)), 0.0f), 1.0f)) * (0.25f / ((_1103 * _1103) + 9.99999997e-07f));
    float _1143 = 0.984000027f - _1113;
    float _1148 = (((_1143 * _431) + (-1.0f)) * _379) + 1.0f;
    float _1158 = dot(float3(((_534 - _331) * _349) + _331, ((_535 - _333) * _349) + _333, ((_536 - _334) * _349) + _334), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1162 = max(_445, max(_447, _449));
    float _1167;
    float _1168;
    float _1169;
    if (_1162 > 0.0f)
    {
        _1167 = _447 / _1162;
        _1168 = _445 / _1162;
        _1169 = _449 / _1162;
    }
    else
    {
        _1167 = _447;
        _1168 = _445;
        _1169 = _449;
    }
    float _1179 = min(max(((dot(float3(_445, _447, _449), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _1158)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _1158;
    float _1182 = (_483 * 0.125f) + 0.125f;
    float _1184 = (_1168 * _1182) * _1179;
    float _1186 = (_1167 * _1182) * _1179;
    float _1188 = (_1169 * _1182) * _1179;
    float _1205 = (((min(max(((_609 + (-0.425000012f)) * 2.0f) + 0.5f, 0.0f), 1.0f) * 0.25f) + (-0.25f)) * min(1.0f - min(max(dot(float3(_581, _582, _583), float3(_138, _137, _139)), 0.0f), 1.0f), 1.0f)) + 1.0f;
    float _1209 = (((_1143 * _1143) + (-1.0f)) * _379) + 1.0f;
    float _1210 = 0.0f - _156;
    float _1211 = _1210 * 0.0f;
    float _1212 = _156 + _1211;
    float _1213 = 0.0f - _159;
    float _1214 = _1213 * 0.0f;
    float _1215 = _159 + _1214;
    float _1216 = 1.0f - _166;
    float _1217 = _1216 * 0.0f;
    float _1218 = _166 + _1217;
    float _1219 = _379 * 0.0f;
    float _1220 = _1212 + 0.0f;
    float _1221 = _1212 * _1219;
    float _1222 = _1220 - _1221;
    float _1223 = _1215 + 0.0f;
    float _1224 = _1215 * _1219;
    float _1225 = _1223 - _1224;
    float _1226 = _1218 + 0.0f;
    float _1227 = _1218 * _1219;
    float _1228 = _1226 - _1227;
    float _1232 = rsqrt(dot(float3(_1222, _1225, _1228), float3(_1222, _1225, _1228)));
    float _1233 = _1222 * _1232;
    float _1234 = _1225 * _1232;
    float _1235 = _1228 * _1232;
    float _1236 = P.Tangent.x * _1233;
    float _1237 = _1234 * _61;
    float _1238 = _1237 + _1236;
    float _1239 = _1235 * P.Normal.x;
    float _1240 = _1239 + _1238;
    float _1241 = P.Tangent.y * _1233;
    float _1242 = _1234 * _65;
    float _1243 = _1242 + _1241;
    float _1244 = _1235 * P.Normal.y;
    float _1245 = _1244 + _1243;
    float _1246 = P.Tangent.z * _1233;
    float _1247 = _1234 * _69;
    float _1248 = _1247 + _1246;
    float _1249 = _1235 * P.Normal.z;
    float _1250 = _1249 + _1248;
    float _1254 = rsqrt(dot(float3(_1240, _1245, _1250), float3(_1240, _1245, _1250)));
    float _1255 = _1240 * _1254;
    float _1256 = _1245 * _1254;
    float _1257 = _1250 * _1254;
    float4 _1265 = LayerMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1267 = _1265.x;
    float _1268 = _1265.y;
    float _1273 = min(max(dot(float3(_138, _137, _139), float3(_950, _951, _952)), -1.0f), 1.0f);
    float _1274 = _138 * _1273;
    float _1275 = _950 - _1274;
    float _1276 = _137 * _1273;
    float _1277 = _951 - _1276;
    float _1278 = _139 * _1273;
    float _1279 = _952 - _1278;
    float _1284 = rsqrt(max(dot(float3(_1275, _1277, _1279), float3(_1275, _1277, _1279)), 9.99999997e-07f));
    float _1285 = _647 * _629;
    float _1287 = _1285 * acos(_1273);
    float _1288 = sin(_1287);
    float _1289 = cos(_1287);
    float _1290 = _138 * _1289;
    float _1291 = _1275 * _1284;
    float _1292 = _1291 * _1288;
    float _1293 = _1292 + _1290;
    float _1294 = _137 * _1289;
    float _1295 = _1277 * _1284;
    float _1296 = _1295 * _1288;
    float _1297 = _1296 + _1294;
    float _1298 = _139 * _1289;
    float _1299 = _1279 * _1284;
    float _1300 = _1299 * _1288;
    float _1301 = _1300 + _1298;
    float _1305 = rsqrt(dot(float3(_1293, _1297, _1301), float3(_1293, _1297, _1301)));
    float _1306 = _1293 * _1305;
    float _1307 = _1297 * _1305;
    float _1308 = _1301 * _1305;
    float _1312 = rsqrt(dot(float3(_1306, _1307, _1308), float3(_1306, _1307, _1308)));
    float _1313 = _1312 * _1306;
    float _1314 = _1312 * _1307;
    float _1315 = _1312 * _1308;
    float _1317 = (_300 * _300) * 2.14159203f;
    float _1319 = _445 * _1317;
    float _1320 = _447 * _1317;
    float _1321 = _449 * _1317;
    float _1322 = dot(float3(_284, _285, _286), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1327 = (_1319 + _445) - (_1322 * _1319);
    float _1330 = (_1320 + _447) - (_1322 * _1320);
    float _1333 = (_1321 + _449) - (_1322 * _1321);
    float _1336 = min(max(_539, 0.0f), 1.0f) * 0.318309963f;
    float _1339 = min(max(_542, 0.0f), 1.0f) * 0.318309963f;
    float _1342 = min(max(_545, 0.0f), 1.0f) * 0.318309963f;
    float _1343 = dot(float3(_1336, _1339, _1342), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1346 = 1.0f - _1322;
    float _1348 = (_300 * 0.150000006f) * _1346;
    float _1367 = ((((_1336 - _1327) + ((_1343 - _1336) * 0.800000012f)) * _1348) + _1327) * 3.0f;
    float _1368 = ((((_1339 - _1330) + ((_1343 - _1339) * 0.800000012f)) * _1348) + _1330) * 3.0f;
    float _1369 = ((((_1342 - _1333) + ((_1343 - _1342) * 0.800000012f)) * _1348) + _1333) * 3.0f;
    float _1373 = ((_300 * 1.07079601f) * _349) + 1.0f;
    float _1374 = _539 * _1373;
    float _1375 = _542 * _1373;
    float _1376 = _545 * _1373;
    float _1389 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_445, _447, _449)) / max(dot(float3(_1374, _1375, _1376), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _1390 = _1389 * _1374;
    float _1391 = _1389 * _1375;
    float _1392 = _1389 * _1376;
    float _1394 = (_629 * _648) * _640;
    float _1395 = _285 + (-0.0399999991f);
    float _1398 = (_305 * _1395) + 0.0399999991f;
    float _1404 = min(max(dot(float3(_1255, _1256, _1257), float3(_1313, _1314, _1315)), 0.0f), 1.0f);
    float _1405 = max(_300, 0.0199999996f);
    float _1414 = min(max(abs(dot(float3(_1255, _1256, _1257), float3(_138, _137, _139))) + 9.99999975e-06f, 0.0f), 1.0f);
    float _1415 = _1313 + _138;
    float _1416 = _1314 + _137;
    float _1417 = _1315 + _139;
    float _1421 = rsqrt(dot(float3(_1415, _1416, _1417), float3(_1415, _1416, _1417)));
    float _1422 = _1421 * _1415;
    float _1423 = _1421 * _1416;
    float _1424 = _1421 * _1417;
    float _1429 = min(max(dot(float3(_1255, _1256, _1257), float3(_1422, _1423, _1424)), 0.0f), 1.0f);
    float _1430 = _1405 * _1405;
    float _1431 = _1430 * _1430;
    float _1435 = (((_1429 * _1431) - _1429) * _1429) + 1.0f;
    float _1437 = sqrt(max(9.99999975e-06f, _1431));
    float _1438 = 1.0f - _1437;
    float _1444 = 1.0f - min(max(dot(float3(_138, _137, _139), float3(_1422, _1423, _1424)), 0.0f), 1.0f);
    float _1445 = _1444 * _1444;
    float _1447 = (_1445 * _1445) * _1444;
    float _1452 = _1447 * min(max(_1398 * 50.0f, 0.0f), 1.0f);
    float _1453 = 1.0f - _1447;
    float _1465 = (_1431 / ((_1435 * _1435) * 3.14159274f)) * (0.5f / ((((_1438 * _1414) + _1437) * _1404) + (((_1438 * _1404) + _1437) * _1414)));
    float _1474 = _284 + (-0.0399999991f);
    float _1479 = ((((((_445 - _1367) + ((_1390 - _445) * _1394)) * _1394) + _1367) * _1404) * _1465) * ((_1453 * ((_305 * _1474) + 0.0399999991f)) + _1452);
    float _1490 = ((((((_447 - _1368) + ((_1391 - _447) * _1394)) * _1394) + _1368) * _1404) * _1465) * ((_1453 * _1398) + _1452);
    float _1499 = _286 + (-0.0399999991f);
    float _1504 = ((((((_449 - _1369) + ((_1392 - _449) * _1394)) * _1394) + _1369) * _1404) * _1465) * ((_1453 * ((_305 * _1499) + 0.0399999991f)) + _1452);
    bool _1507 = ((_1267 < 0.00100000005f) ? 0.0f : 1.0f) != 0.0f;
    float _1625;
    float _1626;
    float _1627;
    float _1628;
    float _1629;
    float _1630;
    float _1631;
    float _1632;
    float _1633;
    float _1634;
    float _1635;
    float _1636;
    float _1637;
    float _1638;
    float _1639;
    if (_1507)
    {
        float _1508 = (-0.0f) - _1233;
        float _1509 = (-0.0f) - _1234;
        float _1513 = rsqrt(dot(float3(1.0f, 0.0f, _1508), float3(1.0f, 0.0f, _1508)));
        float _1514 = _1513 * _1508;
        float _1518 = rsqrt(dot(float3(0.0f, 1.0f, _1509), float3(0.0f, 1.0f, _1509)));
        float _1519 = _1518 * _1509;
        float _1520 = P.Tangent.x * _1513;
        float _1521 = _1514 * P.Normal.x;
        float _1522 = _1521 + _1520;
        float _1523 = P.Tangent.y * _1513;
        float _1524 = _1514 * P.Normal.y;
        float _1525 = _1524 + _1523;
        float _1526 = P.Tangent.z * _1513;
        float _1527 = _1514 * P.Normal.z;
        float _1528 = _1527 + _1526;
        float _1529 = _1518 * _61;
        float _1530 = _1529 + 0.0f;
        float _1531 = _1519 * P.Normal.x;
        float _1532 = _1531 + _1530;
        float _1533 = _1518 * _65;
        float _1534 = _1533 + 0.0f;
        float _1535 = _1519 * P.Normal.y;
        float _1536 = _1535 + _1534;
        float _1537 = _1518 * _69;
        float _1538 = _1537 + 0.0f;
        float _1539 = _1519 * P.Normal.z;
        float _1540 = _1539 + _1538;
        float _1541 = _138 + _1306;
        float _1542 = _137 + _1307;
        float _1543 = _139 + _1308;
        float _1547 = rsqrt(dot(float3(_1541, _1542, _1543), float3(_1541, _1542, _1543)));
        float _1548 = _1541 * _1547;
        float _1549 = _1542 * _1547;
        float _1550 = _1543 * _1547;
        float _1555 = min(max(dot(float3(_1548, _1549, _1550), float3(_1255, _1256, _1257)), 0.0f), 1.0f);
        float _1560 = min(max(dot(float3(_138, _137, _139), float3(_1548, _1549, _1550)), 0.0f), 1.0f);
        float _1561 = _1268 * 2.0f;
        float _1562 = _1561 * 0.200000003f;
        float _1563 = 0.200000003f - _1562;
        float _1567 = ((_284 + (-0.358630002f)) * 0.800000012f) + 0.358630002f;
        float _1572 = ((_285 + (-0.401722014f)) * 0.800000012f) + 0.401722014f;
        float _1576 = ((_286 + (-1.0f)) * 0.800000012f) + 1.0f;
        float _1577 = _1563 + 1.0f;
        float _1578 = _1577 * 0.25f;
        float _1579 = max(_1578, 0.00100000005f);
        float _1580 = 1.0f - _1563;
        float _1581 = _1580 * 0.25f;
        float _1582 = max(_1581, 0.00100000005f);
        float _1583 = dot(float3(_1522, _1525, _1528), float3(_1548, _1549, _1550));
        float _1586 = dot(float3(_1532, _1536, _1540), float3(_1548, _1549, _1550));
        float _1589 = _1583 * _1583;
        float _1590 = _1579 * _1579;
        float _1591 = _1589 / _1590;
        float _1592 = _1555 * _1555;
        float _1593 = _1592 + _1591;
        float _1594 = _1586 * _1586;
        float _1595 = _1582 * _1582;
        float _1596 = _1594 / _1595;
        float _1597 = _1593 + _1596;
        float _1598 = _1560 * _1597;
        float _1599 = _1598 * _1598;
        float _1602 = 0.0253299996f / ((_1582 * _1579) * _1599);
        float _1605 = max(max(_1567, _1572), _1576);
        float _1607 = 1.0f / max(_1605, 0.00100000005f);
        float _1609 = (_1605 < 0.00100000005f) ? 0.0f : 1.0f;
        _1625 = ((((_1607 * _1567) + (-1.0f)) * _1609) + 1.0f) * _1602;
        _1626 = ((((_1607 * _1572) + (-1.0f)) * _1609) + 1.0f) * _1602;
        _1627 = ((((_1607 * _1576) + (-1.0f)) * _1609) + 1.0f) * _1602;
        _1628 = _1548;
        _1629 = _1549;
        _1630 = _1550;
        _1631 = _1555;
        _1632 = _1560;
        _1633 = _1563;
        _1634 = _1522;
        _1635 = _1525;
        _1636 = _1528;
        _1637 = _1532;
        _1638 = _1536;
        _1639 = _1540;
    }
    else
    {
        _1625 = 0.0f;
        _1626 = 0.0f;
        _1627 = 0.0f;
        _1628 = 0.0f;
        _1629 = 0.0f;
        _1630 = 0.0f;
        _1631 = 0.0f;
        _1632 = 0.0f;
        _1633 = 0.0f;
        _1634 = 0.0f;
        _1635 = 0.0f;
        _1636 = 0.0f;
        _1637 = 0.0f;
        _1638 = 0.0f;
        _1639 = 0.0f;
    }
    float _1735;
    float _1736;
    float _1737;
    if (_1507)
    {
        float _1640 = _1255 * 0.300000012f;
        float _1641 = _1256 * 0.300000012f;
        float _1642 = _1257 * 0.300000012f;
        float _1643 = _1640 + _1634;
        float _1644 = _1641 + _1635;
        float _1645 = _1642 + _1636;
        float _1649 = rsqrt(dot(float3(_1643, _1644, _1645), float3(_1643, _1644, _1645)));
        float _1650 = _1640 + _1637;
        float _1651 = _1641 + _1638;
        float _1652 = _1642 + _1639;
        float _1656 = rsqrt(dot(float3(_1650, _1651, _1652), float3(_1650, _1651, _1652)));
        float _1657 = _1268 * 2.0f;
        float _1658 = _1657 * 0.5f;
        float _1659 = 0.5f - _1658;
        float _1663 = ((_284 + (-0.430052996f)) * 0.800000012f) + 0.430052996f;
        float _1668 = ((_285 + (-0.456066996f)) * 0.800000012f) + 0.456066996f;
        float _1673 = ((_286 + (-0.540179014f)) * 0.800000012f) + 0.540179014f;
        float _1675 = _1659 + 1.0f;
        float _1676 = _1675 * 0.360000014f;
        float _1678 = max(_1676, 0.00100000005f);
        float _1679 = 1.0f - _1659;
        float _1680 = _1679 * 0.360000014f;
        float _1681 = max(_1680, 0.00100000005f);
        float _1682 = _1643 * _1649;
        float _1683 = _1644 * _1649;
        float _1684 = _1645 * _1649;
        float _1685 = dot(float3(_1682, _1683, _1684), float3(_1628, _1629, _1630));
        float _1688 = _1650 * _1656;
        float _1689 = _1651 * _1656;
        float _1690 = _1652 * _1656;
        float _1691 = dot(float3(_1688, _1689, _1690), float3(_1628, _1629, _1630));
        float _1694 = _1685 * _1685;
        float _1695 = _1678 * _1678;
        float _1696 = _1694 / _1695;
        float _1697 = _1631 * _1631;
        float _1698 = _1697 + _1696;
        float _1699 = _1691 * _1691;
        float _1700 = _1681 * _1681;
        float _1701 = _1699 / _1700;
        float _1702 = _1698 + _1701;
        float _1703 = _1632 * _1702;
        float _1704 = _1703 * _1703;
        float _1709 = 0.0253302958f / (((_1678 * 1.10000002f) * _1681) * _1704);
        float _1712 = max(max(_1663, _1668), _1673);
        float _1714 = 1.0f / max(_1712, 0.00100000005f);
        float _1716 = (_1712 < 0.00100000005f) ? 0.0f : 1.0f;
        float _1732 = (_1709 * ((((_1714 * _1663) + (-1.0f)) * _1716) + 1.0f)) * 0.300000012f;
        float _1733 = (_1709 * ((((_1714 * _1668) + (-1.0f)) * _1716) + 1.0f)) * 0.300000012f;
        float _1734 = (_1709 * ((((_1714 * _1673) + (-1.0f)) * _1716) + 1.0f)) * 0.300000012f;
        _1735 = _1732;
        _1736 = _1733;
        _1737 = _1734;
    }
    else
    {
        _1735 = 0.0f;
        _1736 = 0.0f;
        _1737 = 0.0f;
    }
    float _1738 = _1735 + _1625;
    float _1739 = _1736 + _1626;
    float _1740 = _1737 + _1627;
    float _1744 = (abs(_1633) * 2.0f) - (_1633 * _1633);
    float _1747 = (_1744 * (-1.28495526f)) + 2.49911451f;
    float _1749 = _1747 * _445;
    float _1750 = _1747 * _447;
    float _1751 = _1747 * _449;
    float _1754 = ((_445 - _1749) * _1322) + _1749;
    float _1757 = ((_447 - _1750) * _1322) + _1750;
    float _1760 = ((_449 - _1751) * _1322) + _1751;
    float _1763 = min(max(_1390, 0.0f), 1.0f) * 0.318309963f;
    float _1766 = min(max(_1391, 0.0f), 1.0f) * 0.318309963f;
    float _1769 = min(max(_1392, 0.0f), 1.0f) * 0.318309963f;
    float _1770 = dot(float3(_1763, _1766, _1769), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1779 = (_1346 * 0.150000006f) * ((1.0f - _1744) + ((_1744 + (-0.75f)) * 0.400000006f));
    float _1799 = (_1738 * 3.0f) * ((((((_1770 - _1763) * 0.800000012f) + _1763) - _1754) * _1779) + _1754);
    float _1801 = (_1739 * 3.0f) * ((((((_1770 - _1766) * 0.800000012f) + _1766) - _1757) * _1779) + _1757);
    float _1803 = (_1740 * 3.0f) * ((((((_1770 - _1769) * 0.800000012f) + _1769) - _1760) * _1779) + _1760);
    float _1806 = (_1394 * 0.199999988f) + 0.300000012f;
    float _1807 = _324 ? P.KeyEnergy.x : 3.5f;
    float _1808 = _324 ? P.KeyEnergy.y : 3.5f;
    float _1809 = _324 ? P.KeyEnergy.z : 3.5f;
    float _1810 = _349 * 0.0f;
    float _1811 = max(0.0f, _1810);
    float _1812 = _324 ? P.KeyDirection.x : (-0.383022219f);
    float _1813 = _324 ? P.KeyDirection.y : (-0.178606197f);
    float _1814 = _324 ? P.KeyDirection.z : 0.906307817f;
    float _1818 = P.Visibility.x * P.Visibility.x;
    float _1822;
    if (_324)
    {
        _1822 = ((_1818 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _1822 = _1818;
    }
    float _1824 = P.Visibility.z * P.Visibility.z;
    float _2115;
    float _2116;
    float _2117;
    float _2118;
    float _2119;
    float _2120;
    if (_1811 > 0.00100000005f)
    {
        float _1826 = dot(float3(_193, _194, _195), float3(_1812, _1813, _1814));
        float _1831 = _619 + ((_1826 * 0.5f) + 0.5f);
        float _1835 = min(max(_1831 * 6.66666651f, 0.0f), 1.0f);
        float _1839 = (_1835 * _1835) * (3.0f - (_1835 * 2.0f));
        float _1841 = _1839 * min(_1822, _1824);
        float _1847 = (_1839 * _1824) * min(max(_1831 / max(_977, 9.99999975e-05f), 0.0f), 1.0f);
        float _1850 = (_1811 * 0.318309993f) * _1822;
        float _1854 = dot(float3(_138, _137, _139), float3(_1812, _1813, _1814)) + 1.0f;
        float _1857 = min(max(_1854, 0.0f), 1.0f) * 5.0f;
        float _1859 = min(max(_1857, 0.0f), 1.0f);
        float _1860 = _1859 * _1859;
        float _1861 = _1859 * 2.0f;
        float _1862 = 3.0f - _1861;
        float _1863 = _1860 * _1862;
        float _1864 = _1863 * 0.25f;
        float _1874 = _1841 * _1807;
        float _1878 = min(max(_1826, 0.0f), 1.0f);
        float _1879 = _1812 + _138;
        float _1880 = _1813 + _137;
        float _1881 = _1814 + _139;
        float _1882 = dot(float3(_1879, _1880, _1881), float3(_1879, _1880, _1881));
        float _1886 = min(max(_1267, 0.0f), 1.0f);
        float _1888 = rsqrt(max(_1882, 9.99999975e-05f));
        float _1892 = min(max(abs(_860) + 9.99999975e-05f, 0.0f), 1.0f);
        float _1894 = (_860 + _1826) * _1888;
        float _1897 = min(max(_1854 * _1888, 0.0f), 1.0f);
        float _1899 = (_303 * _1395) + 0.0399999991f;
        float _1901 = min(max(_1894, 0.0f), 1.0f);
        float _1905 = (((_1431 * _1901) - _1901) * _1901) + 1.0f;
        float _1907 = sqrt(max(_1431, 9.99999975e-06f));
        float _1908 = 1.0f - _1907;
        float _1920 = (_1431 / ((_1905 * _1905) * 3.14159274f)) * (0.5f / ((((_1908 * _1892) + _1907) * _1878) + (((_1908 * _1878) + _1907) * _1892)));
        float _1921 = 1.0f - _1897;
        float _1922 = _1921 * _1921;
        float _1924 = (_1922 * _1922) * _1921;
        float _1928 = min(max(_1899 * 50.0f, 0.0f), 1.0f) * _1924;
        float _1929 = 1.0f - _1924;
        float _1930 = _1878 * _1841;
        float _1931 = _1267 * 10.0f;
        float _1934 = min(max(_1931, 0.0f), 1.0f);
        float _1935 = _1934 * _1934;
        float _1936 = _1268 * 2.0f;
        float _1937 = _1936 + (-1.0f);
        float _1938 = _1937 * (-0.200000003f);
        float _1940 = _1938 * _1935;
        float _1941 = _1934 * 2.0f;
        float _1942 = 3.0f - _1941;
        float _1943 = _1940 * _1942;
        float _1944 = dot(float3(P.Tangent.xyz), float3(_193, _194, _195));
        float _1947 = _1944 * _1944;
        float _1948 = _1947 + 1.0f;
        float _1949 = rsqrt(_1948);
        float _1950 = P.Normal.x * _1944;
        float _1951 = P.Tangent.x - _1950;
        float _1952 = _1949 * _1951;
        float _1953 = P.Normal.y * _1944;
        float _1954 = P.Tangent.y - _1953;
        float _1955 = _1949 * _1954;
        float _1956 = P.Normal.z * _1944;
        float _1957 = P.Tangent.z - _1956;
        float _1958 = _1949 * _1957;
        float _1959 = _194 * _1958;
        float _1960 = _195 * _1955;
        float _1961 = _1959 - _1960;
        float _1962 = _195 * _1952;
        float _1963 = _193 * _1958;
        float _1964 = _1962 - _1963;
        float _1965 = _193 * _1955;
        float _1966 = _194 * _1952;
        float _1967 = _1965 - _1966;
        float _1972 = rsqrt(max(dot(float3(_1961, _1964, _1967), float3(_1961, _1964, _1967)), 9.99999975e-05f));
        float _1973 = _1972 * _1961;
        float _1974 = _1972 * _1964;
        float _1975 = _1972 * _1967;
        float _1976 = dot(float3(_1952, _1955, _1958), float3(_138, _137, _139));
        float _1979 = dot(float3(_1952, _1955, _1958), float3(_1812, _1813, _1814));
        float _1982 = dot(float3(_1973, _1974, _1975), float3(_138, _137, _139));
        float _1985 = dot(float3(_1973, _1974, _1975), float3(_1812, _1813, _1814));
        float _1990 = max((_1943 + 1.0f) * 0.25f, 0.00100000005f);
        float _1991 = 1.0f - _1943;
        float _1992 = _1991 * 0.25f;
        float _1993 = max(_1992, 0.00100000005f);
        float _1994 = 1.0f / _1990;
        float _1997 = ((_1979 + _1976) * _1888) * _1994;
        float _1998 = 1.0f / _1993;
        float _2001 = ((_1985 + _1982) * _1888) * _1998;
        float _2008 = 1.0f / max(((_1997 * _1997) + (_1894 * _1894)) + (_2001 * _2001), 9.99999975e-05f);
        float _2009 = _1990 * _1976;
        float _2010 = _1982 * _1993;
        float _2011 = _2010 * _2010;
        float _2012 = _1990 * _1979;
        float _2013 = _1985 * _1993;
        float _2014 = _2013 * _2013;
        float _2017 = ((_284 + (-0.358630002f)) * 0.800000012f) + 0.358630002f;
        float _2020 = ((_285 + (-0.401722014f)) * 0.800000012f) + 0.401722014f;
        float _2023 = ((_286 + (-1.0f)) * 0.800000012f) + 1.0f;
        float _2027 = 1.0f / max(max(max(_2017, _2020), _2023), 0.00100000005f);
        float _2030 = min((_1888 * _1888) * _1882, 1.0f);
        float _2067 = (((_2030 * _2030) * (((_1841 * 0.049999997f) + 0.075000003f) * _1864)) * rsqrt((0.4375f / (_1897 + 0.00100000005f)) + 0.0625f)) * min(((_2008 * _2008) * ((_1994 * 0.318309873f) * _1998)) * (0.5f / max((sqrt(((_2009 * _2009) + (_1892 * _1892)) + _2011) * _1878) + (sqrt(((_2012 * _2012) + (_1878 * _1878)) + _2014) * _1892), 9.99999975e-05f)), 4096.0f);
        float _2068 = 1.0f - _1886;
        float _2083 = _1841 * _1841;
        _2115 = ((_1809 * _313) * _1850) * _1847;
        _2116 = ((_1808 * _312) * _1850) * _1847;
        _2117 = ((_1807 * _310) * _1850) * _1847;
        _2118 = (_1874 * _1811) * ((((_1886 * _2017) * _2027) * _2067) + (((_2068 * _1930) * _1920) * (_1928 + (_1929 * ((_303 * _1474) + 0.0399999991f)))));
        _2119 = (((((((_2083 * (_1808 - _1807)) + _1874) * _2020) * _1886) * _2027) * _2067) + (((((_1841 * _1808) * _1930) * _2068) * _1920) * (_1928 + (_1929 * _1899)))) * _1811;
        _2120 = (((((((_2083 * (_1809 - _1807)) + _1874) * _2023) * _1886) * _2027) * _2067) + (((((_1841 * _1809) * _1930) * _2068) * _1920) * (_1928 + (_1929 * ((_303 * _1499) + 0.0399999991f))))) * _1811;
    }
    else
    {
        _2115 = 0.0f;
        _2116 = 0.0f;
        _2117 = 0.0f;
        _2118 = 0.0f;
        _2119 = 0.0f;
        _2120 = 0.0f;
    }
    float _2132 = (((((1.0f - _349) * 0.5f) * _983) + 0.5f) * 0.400000006f) * (_995 + 1.0f);
    float _2223 = _772 + _287;
    if (((_2223 + (-0.833299994f)) + ((1.5f - _2223) * ((_287 < 0.99000001f) ? 0.0f : 1.0f))) < 0.0f)
    {
        discard;
    }
    float _2257 = max((((((((_379 * 0.846726f) * ((_1141 * ((_983 * (_967 - _954)) + _954)) + ((_2132 * _1056.x) * (((_1086 - _1075) * 0.899999976f) + _1075)))) + _1066) + ((((_307 * 0.305577576f) * _1148) * (((_539 - _1184) * _983) + _1184)) * _1205)) + (((((((((_1738 * _1390) - _1799) * _1394) + _1799) * _1806) - _1479) * _1267) + _1479) * _1209)) + _2117) + _2118) + (((((_847 * ((_546 - _445) + ((_550 - _546) * 0.200000003f))) + _445) * _942) * _922) * (((min(max(abs(_935 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _859) + 1.0f)), 0.0f);
    float _2281 = max((((((((_379 * 0.878174007f) * ((_1141 * ((_983 * (_970 - _959)) + _959)) + ((_2132 * _1056.y) * (((_1086 - _1080) * 0.899999976f) + _1080)))) + ((_447 * _312) * _483)) + ((((_308 * 0.305577576f) * _1148) * (((_542 - _1186) * _983) + _1186)) * _1205)) + (((((((((_1739 * _1391) - _1801) * _1394) + _1801) * _1806) - _1490) * _1267) + _1490) * _1209)) + _2116) + _2119) + (((((_847 * ((_548 - _447) + ((_550 - _548) * 0.200000003f))) + _447) * _942) * _922) * (((min(max(2.0f - abs(_935 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _859) + 1.0f)), 0.0f);
    float _2304 = max(((((((((_1141 * ((_983 * (_973 - _964)) + _964)) + ((_2132 * _1056.z) * (((_1086 - _1085) * 0.899999976f) + _1085))) * _379) + ((_449 * _313) * _483)) + ((((_309 * 0.305577576f) * _1148) * (((_545 - _1188) * _983) + _1188)) * _1205)) + (((((((((_1740 * _1392) - _1803) * _1394) + _1803) * _1806) - _1504) * _1267) + _1504) * _1209)) + _2115) + _2120) + (((((_847 * ((_549 - _449) + ((_550 - _549) * 0.200000003f))) + _449) * _942) * _922) * (((min(max(2.0f - abs(_935 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _859) + 1.0f)), 0.0f);
    Result.x = min(_2257, 32256.0f);
    Result.y = min(_2281, 32256.0f);
    Result.z = min(_2304, 32256.0f);
    Result.w = 0.0f;
    return Result.rgb;
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace);
    FSurfaceChannels Channels = EvaluateChannels(P);
    SurfaceMask = PortraitSurfaceMask(Channels.Material.r);
    return EncodeSurfaceProfile(Channels);
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, false);
    float3 Color = scenePass.surfaceLayerPass == SurfaceLayerBase ? 0 : EvaluateBody(P);
    if (scenePass.surfaceLayerPass != SurfaceLayerColor)
    {
        Color += EvaluateSurfaceLighting(Input, EvaluateChannels(P), EvaluateAnisotropy(P));
    }
    return SurfaceOutput(ApplySurfaceFog(Input, Color), 1);
}
