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
Texture2D ReflectionMatCap; // @default(black)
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
    float4 _53 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _60 = (_53.x * 2.0f) + (-1.0f);
    float _63 = (_53.y * 2.0f) + (-1.0f);
    float _72 = sqrt(min(max(1.0f - dot(float2(_60, _63), float2(_60, _63)), 0.0f), 1.0f));
    float _77 = rsqrt(dot(float3(_60, _63, _72), float3(_60, _63, _72)));
    float _78 = _77 * _60;
    float _79 = _77 * _63;
    float _80 = _77 * _72;
    float _87 = mad(_80, P.Normal.x, mad(_79, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _78 * P.Tangent.x));
    float _94 = mad(_80, P.Normal.y, mad(_79, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _78 * P.Tangent.y));
    float _101 = mad(_80, P.Normal.z, mad(_79, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _78 * P.Tangent.z));
    float _105 = rsqrt(dot(float3(_87, _94, _101), float3(_87, _94, _101)));
    float4 _113 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float4 _125 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _135 = min(max(min(max(_125.x, 0.0f), 1.0f), 0.0f), 1.0f);
    float _137 = min(max(_113.x, 0.0f), 1.0f);
    float _139 = min(max(_113.y, 0.0f), 1.0f);
    float _141 = min(max(_113.z, 0.0f), 1.0f);
    float _143 = min(max(_125.z, 0.0f), 1.0f);
    float _165 = dot(float3(((_137 + (-0.0399999991f)) * _135) + 0.0399999991f, ((_139 + (-0.0399999991f)) * _135) + 0.0399999991f, ((_141 + (-0.0399999991f)) * _135) + 0.0399999991f), float3(0.300000012f, 0.589999974f, 0.109999999f));
    G.NormalBloom.x = ((_87 * 0.5f) * _105) + 0.5f;
    G.NormalBloom.y = ((_94 * 0.5f) * _105) + 0.5f;
    G.NormalBloom.z = ((_101 * 0.5f) * _105) + 0.5f;
    G.NormalBloom.w = (log2((((min(max(0.00124999997f / P.Screen.w, 0.0f), 1.0f) * 3.0f) + 1.0f) * SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias()).w) + 1.00390625f) * 0.0625f) + 0.5f;
    G.Material.x = _135;
    G.Material.y = 0.0625f;
    G.Material.z = min(max(max(_125.y, 0.00700000022f), 0.0f), 1.0f);
    G.Material.w = 0.109803922f;
    G.Albedo.x = _137;
    G.Albedo.y = _139;
    G.Albedo.z = _141;
    G.Albedo.w = max(_143, (((_165 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_165 * 4.79510021f)) + (((_165 * 2.04040003f) + (-0.332399994f)) * _143)) * _143)) * _143);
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
    Result.w = (min(max((_109.x * 0.5f) * (_109.y + (-0.5f)), -1.0f), 1.0f) * 0.5f) + 0.5f;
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
    float _380 = _374.x + (-0.5f);
    float _382 = _380 * 2.0f;
    float _383 = _374.y + (-0.5f);
    float _384 = _383 * 2.0f;
    float _389 = sqrt((1.0f - (_384 * _384)) - (_382 * _382));
    float _390 = _380 * 1.60000002f;
    float _392 = _383 * 1.60000002f;
    float _396 = ((1.0f - _389) * 0.199999988f) + _389;
    float _399 = mad(_396, P.Normal.x, mad(_392, _61, _390 * P.Tangent.x));
    float _402 = mad(_396, P.Normal.y, mad(_392, _65, _390 * P.Tangent.y));
    float _405 = mad(_396, P.Normal.z, mad(_392, _69, _390 * P.Tangent.z));
    float _409 = rsqrt(dot(float3(_399, _402, _405), float3(_399, _402, _405)));
    float _410 = _409 * _399;
    float _411 = _409 * _402;
    float _412 = _409 * _405;
    float _416 = rsqrt(dot(float3(_410, _411, _412), float3(_410, _411, _412)));
    float _428 = min(max((0.5f - min(max(dot(float3(_416 * _410, _416 * _411, _416 * _412), float3(_138, _137, _139)), 0.0f), 1.0f)) / 0.0f, 0.0f), 1.0f);
    float _438 = max(min(max(1.0f - (((_428 * _428) * 0.5f) * (3.0f - (_428 * 2.0f))), 0.0f), 1.0f), 0.0500000007f);
    float _451 = (_349 * (1.0f - _343)) + _343;
    float _452 = _451 * _254;
    float _453 = (1.0f - (_342 * 0.0749999881f)) * (_236 * 1.10589826f);
    float _454 = _453 * _451;
    float _455 = (1.0f - (_342 * 0.100000024f)) * (_272 * 1.07552326f);
    float _456 = _455 * _451;
    float _457 = min(_341, _319);
    float _458 = _457 * _331;
    float _459 = _457 * _333;
    float _460 = _457 * _334;
    float _467 = 1.0f - dot(float3(_310, _312, _313), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _471 = ((_467 * _467) * 0.449999988f) + 0.550000012f;
    float _473 = _471 * _254;
    float _474 = _453 * _471;
    float _475 = _455 * _471;
    float _477 = max(_473, max(_474, _475));
    float _482;
    float _483;
    float _484;
    if (_477 > 0.0f)
    {
        _482 = _474 / _477;
        _483 = _473 / _477;
        _484 = _475 / _477;
    }
    else
    {
        _482 = _474;
        _483 = _473;
        _484 = _475;
    }
    float _485 = _483 * _483;
    float _486 = _482 * _482;
    float _487 = _484 * _484;
    float _490 = min(min(_295.z, (min(max((_357 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f), ((_438 + (-1.0f)) * _379) + 1.0f);
    float _494 = (((_490 * _490) + (-1.0f)) * 0.5f) + 1.0f;
    float _538;
    float _539;
    float _540;
    if (_494 < 1.0f)
    {
        _538 = max(_494, (((_485 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_485 * 4.79510021f)) + (_494 * ((_485 * 2.04040003f) + (-0.332399994f)))) * _494)) * _494);
        _539 = max(_494, (((_486 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_486 * 4.79510021f)) + (_494 * ((_486 * 2.04040003f) + (-0.332399994f)))) * _494)) * _494);
        _540 = max(_494, (((_487 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_487 * 4.79510021f)) + (_494 * ((_487 * 2.04040003f) + (-0.332399994f)))) * _494)) * _494);
    }
    else
    {
        _538 = _494;
        _539 = _494;
        _540 = _494;
    }
    float _541 = _538 * _473;
    float _542 = _539 * _474;
    float _543 = _540 * _475;
    float _546 = ((_541 - _458) * _349) + _458;
    float _549 = ((_542 - _459) * _349) + _459;
    float _552 = ((_543 - _460) * _349) + _460;
    float _553 = _546 * 0.318319261f;
    float _555 = _549 * 0.318319261f;
    float _556 = _552 * 0.318319261f;
    float _557 = dot(float3(_553, _555, _556), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _563 = P.ViewForward.x * (-0.707106769f);
    float _565 = _563 - _335;
    float _566 = _349 * _565;
    float _567 = _335 + _566;
    float _569 = P.ViewForward.y * (-0.707106769f);
    float _570 = _569 - _337;
    float _571 = _349 * _570;
    float _572 = _337 + _571;
    float _573 = 0.707106769f - _339;
    float _575 = _573 * _349;
    float _576 = _339 + _575;
    float _580 = rsqrt(dot(float3(_567, _572, _576), float3(_567, _572, _576)));
    float _581 = _580 * _567;
    float _582 = _580 * _572;
    float _583 = _576 * _580;
    float _587 = rsqrt(dot(float3(_581, _582, _583), float3(_581, _582, _583)));
    float _588 = _587 * _581;
    float _589 = _587 * _582;
    float _590 = _583 * _587;
    float _591 = dot(float3(_138, _137, _139), float3(_588, _589, _590));
    float4 _601 = DetailMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _604 = _601.y;
    float _607 = min(max(_591, 0.0f), 1.0f) * 0.200000018f;
    float _609 = _607 + 0.400000006f;
    float _611 = _609 + (-0.5f);
    float _613 = abs(_591) * _611;
    float _614 = _613 + 0.5f;
    float _615 = 1.0f - _604;
    float _616 = _615 + _614;
    float _618 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _620 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _624 = dot(float3(_588, _589, _590), float3(_193, _194, _195)) * 0.5f;
    float _625 = _624 + 0.5f;
    float _626 = 0.075000003f - _616;
    float _628 = _625 + _626;
    float _629 = _628 / 0.150000006f;
    float _632 = min(max(_629, 0.0f), 1.0f);
    float _633 = _632 * _632;
    float _634 = _632 * 2.0f;
    float _635 = 3.0f - _634;
    float _636 = _633 * _635;
    float _639 = (_349 * (1.0f - _319)) + _319;
    float _643 = min(max(_604 * 5.0f, 0.0f), 1.0f);
    float _647 = (_643 * _643) * (3.0f - (_643 * 2.0f));
    float _649 = (_636 * _639) * _647;
    float _650 = 1.0f - _649;
    float _651 = _650 * _650;
    float _652 = 1.0f - _341;
    float _653 = _652 * _349;
    float _654 = _341 + _653;
    float _655 = min(_654, _639);
    float _658 = (1.0f - (_651 * _651)) * _655;
    float _662 = (-0.0f) - P.ViewForward.x;
    float _664 = (-0.0f) - P.ViewForward.y;
    float _666 = (-0.0f) - P.ViewForward.z;
    float _670 = rsqrt(dot(float3(_662, _664, _666), float3(_662, _664, _666)));
    float _671 = _670 * _662;
    float _672 = _670 * _664;
    float _673 = _670 * _666;
    float _681 = min(max((dot(float3(_671, _672, _673), float3(_588, _589, _590)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _685 = (_681 * _681) * (3.0f - (_681 * 2.0f));
    float _693 = (((((2.0f - _685) * 0.699999988f) + (-0.699999988f)) * _658) + 0.699999988f) * 0.200000003f;
    float _700 = 1.0f - dot(1.0f.xx, float2(abs(_618), abs(_620)));
    float _702 = max((-0.0f) - _700, 0.0f);
    float _703 = (-0.0f) - _702;
    float _706 = ((_618 >= 0.0f) ? _703 : _702) + _618;
    float _709 = ((_620 >= 0.0f) ? _703 : _702) + _620;
    float _713 = rsqrt(dot(float3(_706, _709, _700), float3(_706, _709, _700)));
    float _714 = _706 * _713;
    float _715 = _709 * _713;
    float _716 = _713 * _700;
    float _719 = mad(_716, P.Normal.x, mad(_715, _61, _714 * P.Tangent.x));
    float _722 = mad(_716, P.Normal.y, mad(_715, _65, _714 * P.Tangent.y));
    float _725 = mad(_716, P.Normal.z, mad(_715, _69, _714 * P.Tangent.z));
    float _754 = (((((P.Projection.z / _357) * _693) * mad(_725, P.ViewRight.z, mad(_722, P.ViewRight.y, P.ViewRight.x * _719))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _762 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _778 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _762.x;
    float _779 = _778 * 0.166649997f;
    float _832 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_754 * 0.300000012f)) + ((_754 * 1.29999995f) * _779), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _357) * _693) * (0.300000012f - (_778 * 0.216644987f))) * mad(_725, P.ViewUp.z, mad(_722, P.ViewUp.y, P.ViewUp.x * _719))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _357;
    float _836 = max((_832 < 1.5f) ? 0.0f : 1.0f, _685);
    float _846 = min(max((min(max(_200 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _854 = ((((_846 * _846) * (1.0f - _836)) * (3.0f - (_846 * 2.0f))) + _836) * _658;
    bool _855 = _285 < _286;
    float _856 = _855 ? _286 : _285;
    float _857 = _855 ? _285 : _286;
    bool _858 = _284 < _856;
    float _859 = _858 ? _856 : _284;
    float _860 = _858 ? _284 : _856;
    float _862 = _859 - min(_860, _857);
    float _866 = (_862 / (_859 + 1.00000001e-10f)) * 0.699999988f;
    float _867 = dot(float3(_193, _194, _195), float3(_138, _137, _139));
    float _877 = min(max((min(max(1.0f - _867, 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _882 = P.Center.x - P.Camera.x;
    float _884 = P.Center.y - P.Camera.y;
    float _886 = P.Center.z - P.Camera.z;
    float _929 = (((((_854 * (0.400000006f - (_685 * 0.400000006f))) + 0.5f) * (((_859 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_877 * _877) * 0.800000012f) * (3.0f - (_877 * 2.0f)), (_832 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_685 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_671, _672, _673)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_884 * _884) + (_882 * _882)) + (_886 * _886)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _942 = abs(((_860 - _857) / ((_862 * 6.0f) + 1.00000001e-10f)) + (_858 ? (_855 ? 0.666666687f : (-0.333333343f)) : (_855 ? (-1.0f) : 0.0f))) * 6.0f;
    float _949 = _601.x * ((((_210 * _210) * 0.5f) * (3.0f - (_210 * 2.0f))) + 0.5f);
    float4 _956 = SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _958 = _956.w;
    float _960 = (_636 * _655) * _647;
    float _961 = _960 + 1.0f;
    float _962 = _138 + _588;
    float _963 = _137 + _589;
    float _964 = _139 + _590;
    float _968 = rsqrt(dot(float3(_962, _963, _964), float3(_962, _963, _964)));
    float _969 = _962 * _968;
    float _970 = _963 * _968;
    float _971 = _964 * _968;
    float _973 = (_451 * 1.20000005f) * _253;
    float _978 = ((1.10589826f - (_342 * 0.0829423591f)) * _451) * _236;
    float _983 = ((1.07552326f - (_342 * 0.10755235f)) * _451) * _272;
    float _986 = ((_254 - _458) * _349) + _458;
    float _989 = ((_453 - _459) * _349) + _459;
    float _992 = ((_455 - _460) * _349) + _460;
    float _996 = 1.07500005f - _616;
    float _1002 = min(_654, min(max(((_624 + 0.574999988f) - _616) / _996, 0.0f), 1.0f) * _649);
    float _1003 = (-0.0f) - _138;
    float _1004 = (-0.0f) - _137;
    float _1005 = (-0.0f) - _139;
    float _1008 = (P.ViewUp.y * _1005) - (P.ViewUp.z * _1004);
    float _1011 = (P.ViewUp.z * _1003) - (P.ViewUp.x * _1005);
    float _1014 = (P.ViewUp.x * _1004) - (P.ViewUp.y * _1003);
    float _1018 = rsqrt(dot(float3(_1008, _1011, _1014), float3(_1008, _1011, _1014)));
    float _1019 = _1018 * _1008;
    float _1020 = _1018 * _1011;
    float _1021 = _1014 * _1018;
    float _1024 = (_1021 * _1004) - (_1020 * _1005);
    float _1027 = (_1019 * _1005) - (_1021 * _1003);
    float _1030 = (_1020 * _1003) - (_1019 * _1004);
    float _1034 = rsqrt(dot(float3(_1024, _1027, _1030), float3(_1024, _1027, _1030)));
    float _1035 = dot(float3(_1019, _1020, _1021), float3(_410, _411, _412));
    float _1041 = dot(float3(_1024 * _1034, _1027 * _1034, _1030 * _1034), float3(_410, _411, _412));
    float _1044 = dot(float3(_1003, _1004, _1005), float3(_410, _411, _412));
    float _1050 = rsqrt(dot(float3(_1035, _1041, _1044), float3(_1035, _1041, _1044)));
    float4 _1059 = ReflectionMatCap.SampleLevel(anisotropicWrap, float2((_1035 * _1050) + 0.5f, 0.5f - (_1041 * _1050)), _378 * 9.0f);
    float _1069 = (_452 * _310) * _490;
    float _1072 = ((_452 - _1069) * 0.5f) + _1069;
    float _1078 = ((_1002 * ((_986 * 0.318309963f) - _1072)) + _1072) * 0.800000012f;
    float _1083 = ((_1002 * ((_989 * 0.318309963f) - _1072)) + _1072) * 0.800000012f;
    float _1088 = ((_1002 * ((_992 * 0.318309963f) - _1072)) + _1072) * 0.800000012f;
    float _1089 = dot(float3(_1078, _1083, _1088), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1092 = _969 + _138;
    float _1093 = _970 + _137;
    float _1094 = _971 + _139;
    float _1098 = rsqrt(dot(float3(_1092, _1093, _1094), float3(_1092, _1093, _1094)));
    float _1099 = _1098 * _1092;
    float _1100 = _1098 * _1093;
    float _1101 = _1098 * _1094;
    float _1106 = min(max(dot(float3(_969, _970, _971), float3(_1099, _1100, _1101)), 0.0f), 1.0f);
    float _1111 = min(max(dot(float3(_410, _411, _412), float3(_1099, _1100, _1101)), 0.0f), 1.0f);
    float _1116 = exp2(log2(1.0f - _1106) * 5.0f) * 0.288000017f;
    float _1120 = max(_378, 0.0890000015f);
    float _1122 = _1120 * _1120;
    float _1123 = _1122 * _1122;
    float _1127 = (((_1123 * _1111) - _1111) * _1111) + 1.0f;
    float _1144 = (((_1116 + 0.0120000001f) * (_1123 / ((_1127 * _1127) * 3.14159274f))) * min(max(dot(float3(_410, _411, _412), float3(_969, _970, _971)), 0.0f), 1.0f)) * (0.25f / ((_1106 * _1106) + 9.99999997e-07f));
    float _1145 = 0.987999976f - _1116;
    float _1150 = (((_1145 * _438) + (-1.0f)) * _379) + 1.0f;
    float _1160 = dot(float3(((_541 - _331) * _349) + _331, ((_542 - _333) * _349) + _333, ((_543 - _334) * _349) + _334), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1164 = max(_452, max(_454, _456));
    float _1169;
    float _1170;
    float _1171;
    if (_1164 > 0.0f)
    {
        _1169 = _454 / _1164;
        _1170 = _452 / _1164;
        _1171 = _456 / _1164;
    }
    else
    {
        _1169 = _454;
        _1170 = _452;
        _1171 = _456;
    }
    float _1181 = min(max(((dot(float3(_452, _454, _456), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _1160)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _1160;
    float _1184 = (_490 * 0.125f) + 0.125f;
    float _1186 = (_1170 * _1184) * _1181;
    float _1188 = (_1169 * _1184) * _1181;
    float _1190 = (_1171 * _1184) * _1181;
    float _1207 = (((min(max(((_616 + (-0.425000012f)) * 2.0f) + 0.5f, 0.0f), 1.0f) * 0.25f) + (-0.25f)) * min(1.0f - min(max(dot(float3(_588, _589, _590), float3(_138, _137, _139)), 0.0f), 1.0f), 1.0f)) + 1.0f;
    float _1211 = (((_1145 * _1145) + (-1.0f)) * _379) + 1.0f;
    float _1212 = 0.0f - _156;
    float _1213 = _1212 * 0.0f;
    float _1214 = _156 + _1213;
    float _1215 = 0.0f - _159;
    float _1216 = _1215 * 0.0f;
    float _1217 = _159 + _1216;
    float _1218 = 1.0f - _166;
    float _1219 = _1218 * 0.0f;
    float _1220 = _166 + _1219;
    float _1221 = _379 * 0.0f;
    float _1222 = _1214 + 0.0f;
    float _1223 = _1214 * _1221;
    float _1224 = _1222 - _1223;
    float _1225 = _1217 + 0.0f;
    float _1226 = _1217 * _1221;
    float _1227 = _1225 - _1226;
    float _1228 = _1220 + 0.0f;
    float _1229 = _1220 * _1221;
    float _1230 = _1228 - _1229;
    float _1234 = rsqrt(dot(float3(_1224, _1227, _1230), float3(_1224, _1227, _1230)));
    float _1235 = _1224 * _1234;
    float _1236 = _1227 * _1234;
    float _1237 = _1230 * _1234;
    float _1238 = P.Tangent.x * _1235;
    float _1239 = _1236 * _61;
    float _1240 = _1239 + _1238;
    float _1241 = _1237 * P.Normal.x;
    float _1242 = _1241 + _1240;
    float _1243 = P.Tangent.y * _1235;
    float _1244 = _1236 * _65;
    float _1245 = _1244 + _1243;
    float _1246 = _1237 * P.Normal.y;
    float _1247 = _1246 + _1245;
    float _1248 = P.Tangent.z * _1235;
    float _1249 = _1236 * _69;
    float _1250 = _1249 + _1248;
    float _1251 = _1237 * P.Normal.z;
    float _1252 = _1251 + _1250;
    float _1256 = rsqrt(dot(float3(_1242, _1247, _1252), float3(_1242, _1247, _1252)));
    float _1257 = _1242 * _1256;
    float _1258 = _1247 * _1256;
    float _1259 = _1252 * _1256;
    float4 _1267 = LayerMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1269 = _1267.x;
    float _1270 = _1267.y;
    float _1275 = min(max(dot(float3(_138, _137, _139), float3(_969, _970, _971)), -1.0f), 1.0f);
    float _1276 = _138 * _1275;
    float _1277 = _969 - _1276;
    float _1278 = _137 * _1275;
    float _1279 = _970 - _1278;
    float _1280 = _139 * _1275;
    float _1281 = _971 - _1280;
    float _1286 = rsqrt(max(dot(float3(_1277, _1279, _1281), float3(_1277, _1279, _1281)), 9.99999997e-07f));
    float _1287 = _654 * _636;
    float _1289 = _1287 * acos(_1275);
    float _1290 = sin(_1289);
    float _1291 = cos(_1289);
    float _1292 = _138 * _1291;
    float _1293 = _1277 * _1286;
    float _1294 = _1293 * _1290;
    float _1295 = _1294 + _1292;
    float _1296 = _137 * _1291;
    float _1297 = _1279 * _1286;
    float _1298 = _1297 * _1290;
    float _1299 = _1298 + _1296;
    float _1300 = _139 * _1291;
    float _1301 = _1281 * _1286;
    float _1302 = _1301 * _1290;
    float _1303 = _1302 + _1300;
    float _1307 = rsqrt(dot(float3(_1295, _1299, _1303), float3(_1295, _1299, _1303)));
    float _1308 = _1295 * _1307;
    float _1309 = _1299 * _1307;
    float _1310 = _1303 * _1307;
    float _1314 = rsqrt(dot(float3(_1308, _1309, _1310), float3(_1308, _1309, _1310)));
    float _1315 = _1314 * _1308;
    float _1316 = _1314 * _1309;
    float _1317 = _1314 * _1310;
    float _1319 = (_300 * _300) * 2.14159203f;
    float _1321 = _452 * _1319;
    float _1322 = _454 * _1319;
    float _1323 = _456 * _1319;
    float _1324 = dot(float3(_284, _285, _286), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1329 = (_1321 + _452) - (_1324 * _1321);
    float _1332 = (_1322 + _454) - (_1324 * _1322);
    float _1335 = (_1323 + _456) - (_1324 * _1323);
    float _1338 = min(max(_546, 0.0f), 1.0f) * 0.318309963f;
    float _1341 = min(max(_549, 0.0f), 1.0f) * 0.318309963f;
    float _1344 = min(max(_552, 0.0f), 1.0f) * 0.318309963f;
    float _1345 = dot(float3(_1338, _1341, _1344), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1348 = 1.0f - _1324;
    float _1350 = (_300 * 0.150000006f) * _1348;
    float _1369 = ((((_1338 - _1329) + ((_1345 - _1338) * 0.800000012f)) * _1350) + _1329) * 3.0f;
    float _1370 = ((((_1341 - _1332) + ((_1345 - _1341) * 0.800000012f)) * _1350) + _1332) * 3.0f;
    float _1371 = ((((_1344 - _1335) + ((_1345 - _1344) * 0.800000012f)) * _1350) + _1335) * 3.0f;
    float _1375 = ((_300 * 1.07079601f) * _349) + 1.0f;
    float _1376 = _546 * _1375;
    float _1377 = _549 * _1375;
    float _1378 = _552 * _1375;
    float _1391 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_452, _454, _456)) / max(dot(float3(_1376, _1377, _1378), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _1392 = _1391 * _1376;
    float _1393 = _1391 * _1377;
    float _1394 = _1391 * _1378;
    float _1395 = _285 + (-0.0399999991f);
    float _1398 = (_305 * _1395) + 0.0399999991f;
    float _1404 = min(max(dot(float3(_1257, _1258, _1259), float3(_1315, _1316, _1317)), 0.0f), 1.0f);
    float _1405 = max(_300, 0.0199999996f);
    float _1414 = min(max(abs(dot(float3(_1257, _1258, _1259), float3(_138, _137, _139))) + 9.99999975e-06f, 0.0f), 1.0f);
    float _1415 = _1315 + _138;
    float _1416 = _1316 + _137;
    float _1417 = _1317 + _139;
    float _1421 = rsqrt(dot(float3(_1415, _1416, _1417), float3(_1415, _1416, _1417)));
    float _1422 = _1421 * _1415;
    float _1423 = _1421 * _1416;
    float _1424 = _1421 * _1417;
    float _1429 = min(max(dot(float3(_1257, _1258, _1259), float3(_1422, _1423, _1424)), 0.0f), 1.0f);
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
    float _1479 = ((((((_452 - _1369) + ((_1392 - _452) * _960)) * _960) + _1369) * _1404) * _1465) * ((_1453 * ((_305 * _1474) + 0.0399999991f)) + _1452);
    float _1490 = ((((((_454 - _1370) + ((_1393 - _454) * _960)) * _960) + _1370) * _1404) * _1465) * ((_1453 * _1398) + _1452);
    float _1499 = _286 + (-0.0399999991f);
    float _1504 = ((((((_456 - _1371) + ((_1394 - _456) * _960)) * _960) + _1371) * _1404) * _1465) * ((_1453 * ((_305 * _1499) + 0.0399999991f)) + _1452);
    bool _1507 = ((_1269 < 0.00100000005f) ? 0.0f : 1.0f) != 0.0f;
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
    float _1640;
    float _1641;
    float _1642;
    float _1643;
    float _1644;
    if (_1507)
    {
        float _1508 = (-0.0f) - _1235;
        float _1509 = (-0.0f) - _1236;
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
        float _1541 = _138 + _1308;
        float _1542 = _137 + _1309;
        float _1543 = _139 + _1310;
        float _1547 = rsqrt(dot(float3(_1541, _1542, _1543), float3(_1541, _1542, _1543)));
        float _1548 = _1541 * _1547;
        float _1549 = _1542 * _1547;
        float _1550 = _1543 * _1547;
        float _1555 = min(max(dot(float3(_1548, _1549, _1550), float3(_1257, _1258, _1259)), 0.0f), 1.0f);
        float _1560 = min(max(dot(float3(_138, _137, _139), float3(_1548, _1549, _1550)), 0.0f), 1.0f);
        float _1561 = _1270 * 2.0f;
        float _1562 = _1561 * 0.5f;
        float _1563 = _1562 + (-0.5f);
        float _1568 = ((_284 + (-0.414887995f)) * 0.899999976f) + 0.414887995f;
        float _1573 = ((_285 + (-0.460501999f)) * 0.899999976f) + 0.460501999f;
        float _1578 = ((_286 + (-0.661459029f)) * 0.899999976f) + 0.661459029f;
        float _1580 = _1563 + 1.0f;
        float _1581 = _1580 * 0.640000045f;
        float _1583 = max(_1581, 0.00100000005f);
        float _1584 = 1.0f - _1563;
        float _1585 = _1584 * 0.640000045f;
        float _1586 = max(_1585, 0.00100000005f);
        float _1587 = dot(float3(_1522, _1525, _1528), float3(_1548, _1549, _1550));
        float _1590 = dot(float3(_1532, _1536, _1540), float3(_1548, _1549, _1550));
        float _1593 = _1587 * _1587;
        float _1594 = _1583 * _1583;
        float _1595 = _1593 / _1594;
        float _1596 = _1555 * _1555;
        float _1597 = _1596 + _1595;
        float _1598 = _1590 * _1590;
        float _1599 = _1586 * _1586;
        float _1600 = _1598 / _1599;
        float _1601 = _1597 + _1600;
        float _1602 = _1560 * _1601;
        float _1603 = _1602 * _1602;
        float _1607 = 0.0253299996f / (((_1583 * 1.29999995f) * _1586) * _1603);
        float _1610 = max(max(_1568, _1573), _1578);
        float _1612 = 1.0f / max(_1610, 0.00100000005f);
        float _1614 = (_1610 < 0.00100000005f) ? 0.0f : 1.0f;
        _1630 = ((((_1612 * _1568) + (-1.0f)) * _1614) + 1.0f) * _1607;
        _1631 = ((((_1612 * _1573) + (-1.0f)) * _1614) + 1.0f) * _1607;
        _1632 = ((((_1612 * _1578) + (-1.0f)) * _1614) + 1.0f) * _1607;
        _1633 = _1548;
        _1634 = _1549;
        _1635 = _1550;
        _1636 = _1555;
        _1637 = _1560;
        _1638 = _1563;
        _1639 = _1522;
        _1640 = _1525;
        _1641 = _1528;
        _1642 = _1532;
        _1643 = _1536;
        _1644 = _1540;
    }
    else
    {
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
        _1640 = 0.0f;
        _1641 = 0.0f;
        _1642 = 0.0f;
        _1643 = 0.0f;
        _1644 = 0.0f;
    }
    float _1737;
    float _1738;
    float _1739;
    if (_1507)
    {
        float _1645 = _1257 * 0.300000012f;
        float _1646 = _1258 * 0.300000012f;
        float _1647 = _1259 * 0.300000012f;
        float _1648 = _1645 + _1639;
        float _1649 = _1646 + _1640;
        float _1650 = _1647 + _1641;
        float _1654 = rsqrt(dot(float3(_1648, _1649, _1650), float3(_1648, _1649, _1650)));
        float _1655 = _1645 + _1642;
        float _1656 = _1646 + _1643;
        float _1657 = _1647 + _1644;
        float _1661 = rsqrt(dot(float3(_1655, _1656, _1657), float3(_1655, _1656, _1657)));
        float _1662 = _1270 * 2.0f;
        float _1663 = _1662 * 0.0f;
        float _1667 = ((_284 + (-0.521200001f)) * 0.899999976f) + 0.521200001f;
        float _1672 = ((_285 + (-0.544734001f)) * 0.899999976f) + 0.544734001f;
        float _1676 = ((_286 + (-1.0f)) * 0.899999976f) + 1.0f;
        float _1677 = _1663 + 1.0f;
        float _1678 = _1677 * 0.360000014f;
        float _1680 = max(_1678, 0.00100000005f);
        float _1681 = 1.0f - _1663;
        float _1682 = _1681 * 0.360000014f;
        float _1683 = max(_1682, 0.00100000005f);
        float _1684 = _1648 * _1654;
        float _1685 = _1649 * _1654;
        float _1686 = _1650 * _1654;
        float _1687 = dot(float3(_1684, _1685, _1686), float3(_1633, _1634, _1635));
        float _1690 = _1655 * _1661;
        float _1691 = _1656 * _1661;
        float _1692 = _1657 * _1661;
        float _1693 = dot(float3(_1690, _1691, _1692), float3(_1633, _1634, _1635));
        float _1696 = _1687 * _1687;
        float _1697 = _1680 * _1680;
        float _1698 = _1696 / _1697;
        float _1699 = _1636 * _1636;
        float _1700 = _1699 + _1698;
        float _1701 = _1693 * _1693;
        float _1702 = _1683 * _1683;
        float _1703 = _1701 / _1702;
        float _1704 = _1700 + _1703;
        float _1705 = _1637 * _1704;
        float _1706 = _1705 * _1705;
        float _1711 = 0.0253302958f / (((_1680 * 1.10000002f) * _1683) * _1706);
        float _1714 = max(max(_1667, _1672), _1676);
        float _1716 = 1.0f / max(_1714, 0.00100000005f);
        float _1718 = (_1714 < 0.00100000005f) ? 0.0f : 1.0f;
        float _1734 = (_1711 * ((((_1716 * _1667) + (-1.0f)) * _1718) + 1.0f)) * 0.300000012f;
        float _1735 = (_1711 * ((((_1716 * _1672) + (-1.0f)) * _1718) + 1.0f)) * 0.300000012f;
        float _1736 = (_1711 * ((((_1716 * _1676) + (-1.0f)) * _1718) + 1.0f)) * 0.300000012f;
        _1737 = _1734;
        _1738 = _1735;
        _1739 = _1736;
    }
    else
    {
        _1737 = 0.0f;
        _1738 = 0.0f;
        _1739 = 0.0f;
    }
    float _1740 = _1737 + _1630;
    float _1741 = _1738 + _1631;
    float _1742 = _1739 + _1632;
    float _1746 = (abs(_1638) * 2.0f) - (_1638 * _1638);
    float _1749 = (_1746 * (-1.28495526f)) + 2.83320284f;
    float _1751 = _1749 * _452;
    float _1752 = _1749 * _454;
    float _1753 = _1749 * _456;
    float _1756 = ((_452 - _1751) * _1324) + _1751;
    float _1759 = ((_454 - _1752) * _1324) + _1752;
    float _1762 = ((_456 - _1753) * _1324) + _1753;
    float _1765 = min(max(_1392, 0.0f), 1.0f) * 0.318309963f;
    float _1768 = min(max(_1393, 0.0f), 1.0f) * 0.318309963f;
    float _1771 = min(max(_1394, 0.0f), 1.0f) * 0.318309963f;
    float _1772 = dot(float3(_1765, _1768, _1771), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1781 = (_1348 * 0.150000006f) * ((1.0f - _1746) + ((_1746 + (-0.359999955f)) * 0.400000006f));
    float _1801 = (_1740 * 3.0f) * ((((((_1772 - _1765) * 0.800000012f) + _1765) - _1756) * _1781) + _1756);
    float _1803 = (_1741 * 3.0f) * ((((((_1772 - _1768) * 0.800000012f) + _1768) - _1759) * _1781) + _1759);
    float _1805 = (_1742 * 3.0f) * ((((((_1772 - _1771) * 0.800000012f) + _1771) - _1762) * _1781) + _1762);
    float _1807 = (_960 * 0.25f) + 0.25f;
    float _1808 = _324 ? P.KeyEnergy.x : 3.5f;
    float _1809 = _324 ? P.KeyEnergy.y : 3.5f;
    float _1810 = _324 ? P.KeyEnergy.z : 3.5f;
    float _1811 = _349 * 0.0f;
    float _1812 = max(0.0f, _1811);
    float _1813 = _324 ? P.KeyDirection.x : (-0.383022219f);
    float _1814 = _324 ? P.KeyDirection.y : (-0.178606197f);
    float _1815 = _324 ? P.KeyDirection.z : 0.906307817f;
    float _1819 = P.Visibility.x * P.Visibility.x;
    float _1823;
    if (_324)
    {
        _1823 = ((_1819 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _1823 = _1819;
    }
    float _1825 = P.Visibility.z * P.Visibility.z;
    float _2115;
    float _2116;
    float _2117;
    float _2118;
    float _2119;
    float _2120;
    if (_1812 > 0.00100000005f)
    {
        float _1827 = dot(float3(_193, _194, _195), float3(_1813, _1814, _1815));
        float _1832 = _626 + ((_1827 * 0.5f) + 0.5f);
        float _1836 = min(max(_1832 * 6.66666651f, 0.0f), 1.0f);
        float _1840 = (_1836 * _1836) * (3.0f - (_1836 * 2.0f));
        float _1842 = _1840 * min(_1823, _1825);
        float _1848 = (_1840 * _1825) * min(max(_1832 / max(_996, 9.99999975e-05f), 0.0f), 1.0f);
        float _1851 = (_1812 * 0.318309993f) * _1823;
        float _1855 = dot(float3(_138, _137, _139), float3(_1813, _1814, _1815)) + 1.0f;
        float _1858 = min(max(_1855, 0.0f), 1.0f) * 5.0f;
        float _1860 = min(max(_1858, 0.0f), 1.0f);
        float _1861 = _1860 * _1860;
        float _1862 = _1860 * 2.0f;
        float _1863 = 3.0f - _1862;
        float _1864 = _1861 * _1863;
        float _1865 = _1864 * 0.25f;
        float _1875 = _1842 * _1808;
        float _1879 = min(max(_1827, 0.0f), 1.0f);
        float _1880 = _1813 + _138;
        float _1881 = _1814 + _137;
        float _1882 = _1815 + _139;
        float _1883 = dot(float3(_1880, _1881, _1882), float3(_1880, _1881, _1882));
        float _1887 = min(max(_1269, 0.0f), 1.0f);
        float _1889 = rsqrt(max(_1883, 9.99999975e-05f));
        float _1893 = min(max(abs(_867) + 9.99999975e-05f, 0.0f), 1.0f);
        float _1895 = (_867 + _1827) * _1889;
        float _1898 = min(max(_1855 * _1889, 0.0f), 1.0f);
        float _1900 = (_303 * _1395) + 0.0399999991f;
        float _1902 = min(max(_1895, 0.0f), 1.0f);
        float _1906 = (((_1431 * _1902) - _1902) * _1902) + 1.0f;
        float _1908 = sqrt(max(_1431, 9.99999975e-06f));
        float _1909 = 1.0f - _1908;
        float _1921 = (_1431 / ((_1906 * _1906) * 3.14159274f)) * (0.5f / ((((_1909 * _1893) + _1908) * _1879) + (((_1909 * _1879) + _1908) * _1893)));
        float _1922 = 1.0f - _1898;
        float _1923 = _1922 * _1922;
        float _1925 = (_1923 * _1923) * _1922;
        float _1929 = min(max(_1900 * 50.0f, 0.0f), 1.0f) * _1925;
        float _1930 = 1.0f - _1925;
        float _1931 = _1879 * _1842;
        float _1932 = _1269 * 10.0f;
        float _1935 = min(max(_1932, 0.0f), 1.0f);
        float _1936 = _1935 * _1935;
        float _1937 = _1270 * 2.0f;
        float _1938 = _1937 + (-1.0f);
        float _1939 = _1938 * 0.5f;
        float _1940 = _1939 * _1936;
        float _1941 = _1935 * 2.0f;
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
        float _1979 = dot(float3(_1952, _1955, _1958), float3(_1813, _1814, _1815));
        float _1982 = dot(float3(_1973, _1974, _1975), float3(_138, _137, _139));
        float _1985 = dot(float3(_1973, _1974, _1975), float3(_1813, _1814, _1815));
        float _1990 = max((_1943 + 1.0f) * 0.640000045f, 0.00100000005f);
        float _1991 = 1.0f - _1943;
        float _1992 = _1991 * 0.640000045f;
        float _1993 = max(_1992, 0.00100000005f);
        float _1994 = 1.0f / _1990;
        float _1997 = ((_1979 + _1976) * _1889) * _1994;
        float _1998 = 1.0f / _1993;
        float _2001 = ((_1985 + _1982) * _1889) * _1998;
        float _2008 = 1.0f / max(((_1997 * _1997) + (_1895 * _1895)) + (_2001 * _2001), 9.99999975e-05f);
        float _2009 = _1990 * _1976;
        float _2010 = _1982 * _1993;
        float _2011 = _2010 * _2010;
        float _2012 = _1990 * _1979;
        float _2013 = _1985 * _1993;
        float _2014 = _2013 * _2013;
        float _2017 = ((_284 + (-0.414887995f)) * 0.899999976f) + 0.414887995f;
        float _2020 = ((_285 + (-0.460501999f)) * 0.899999976f) + 0.460501999f;
        float _2023 = ((_286 + (-0.661459029f)) * 0.899999976f) + 0.661459029f;
        float _2027 = 1.0f / max(max(max(_2017, _2020), _2023), 0.00100000005f);
        float _2030 = min((_1889 * _1889) * _1883, 1.0f);
        float _2067 = (((_2030 * _2030) * (((_1842 * 0.160000011f) + 0.160000011f) * _1865)) * rsqrt((0.730000019f / (_1898 + 0.00100000005f)) + 0.409600049f)) * min(((_2008 * _2008) * ((_1994 * 0.318309873f) * _1998)) * (0.5f / max((sqrt(((_2009 * _2009) + (_1893 * _1893)) + _2011) * _1879) + (sqrt(((_2012 * _2012) + (_1879 * _1879)) + _2014) * _1893), 9.99999975e-05f)), 4096.0f);
        float _2068 = 1.0f - _1887;
        float _2083 = _1842 * _1842;
        _2115 = ((_1810 * _313) * _1851) * _1848;
        _2116 = ((_1809 * _312) * _1851) * _1848;
        _2117 = ((_1808 * _310) * _1851) * _1848;
        _2118 = (_1875 * _1812) * ((((_1887 * _2017) * _2027) * _2067) + (((_2068 * _1931) * _1921) * (_1929 + (_1930 * ((_303 * _1474) + 0.0399999991f)))));
        _2119 = (((((((_2083 * (_1809 - _1808)) + _1875) * _2020) * _1887) * _2027) * _2067) + (((((_1842 * _1809) * _1931) * _2068) * _1921) * (_1929 + (_1930 * _1900)))) * _1812;
        _2120 = (((((((_2083 * (_1810 - _1808)) + _1875) * _2023) * _1887) * _2027) * _2067) + (((((_1842 * _1810) * _1931) * _2068) * _1921) * (_1929 + (_1930 * ((_303 * _1499) + 0.0399999991f))))) * _1812;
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
    float _2130 = ((((1.0f - _349) * 0.5f) * _1002) + 0.5f) * 0.300000012f;
    float _2212 = _779 + _287;
    if (((_2212 + (-0.833299994f)) + ((1.5f - _2212) * ((_287 < 0.99000001f) ? 0.0f : 1.0f))) < 0.0f)
    {
        discard;
    }
    float _2252 = max(((((((((_961 * _284) * _958) + _1069) + ((_379 * 0.846726f) * ((_1144 * ((_1002 * (_986 - _973)) + _973)) + ((_2130 * _1059.x) * (((_1089 - _1078) * 0.899999976f) + _1078))))) + ((((_307 * 0.305577576f) * _1150) * (((_546 - _1186) * _1002) + _1186)) * _1207)) + (((((((((_1740 * _1392) - _1801) * _960) + _1801) * _1807) - _1479) * _1269) + _1479) * _1211)) + _2117) + _2118) + (((((_854 * ((_553 - _452) + ((_557 - _553) * 0.200000003f))) + _452) * _949) * _929) * (((min(max(abs(_942 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _866) + 1.0f)), 0.0f);
    float _2277 = ((((((_961 * _285) * _958) + ((_454 * _312) * _490)) + ((_379 * 0.878174007f) * ((_1144 * ((_1002 * (_989 - _978)) + _978)) + ((_2130 * _1059.y) * (((_1089 - _1083) * 0.899999976f) + _1083))))) + ((((_308 * 0.305577576f) * _1150) * (((_549 - _1188) * _1002) + _1188)) * _1207)) + (((((((((_1741 * _1393) - _1803) * _960) + _1803) * _1807) - _1490) * _1269) + _1490) * _1211)) + _2116;
    float _2306 = (((((((_961 * _286) * _958) + ((_456 * _313) * _490)) + (((_1144 * ((_1002 * (_992 - _983)) + _983)) + ((_2130 * _1059.z) * (((_1089 - _1088) * 0.899999976f) + _1088))) * _379)) + ((((_309 * 0.305577576f) * _1150) * (((_552 - _1190) * _1002) + _1190)) * _1207)) + (((((((((_1742 * _1394) - _1805) * _960) + _1805) * _1807) - _1504) * _1269) + _1504) * _1211)) + _2115) + _2120;
    Result.x = min(_2252, 32256.0f);
    Result.y = min(max((_2277 + _2119) + (((((_854 * ((_555 - _454) + ((_557 - _555) * 0.200000003f))) + _454) * _949) * _929) * (((min(max(2.0f - abs(_942 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _866) + 1.0f)), 0.0f), 32256.0f);
    Result.z = min(max(_2306 + (((((_854 * ((_556 - _456) + ((_557 - _556) * 0.200000003f))) + _456) * _949) * _929) * (((min(max(2.0f - abs(_942 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _866) + 1.0f)), 0.0f), 32256.0f);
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
