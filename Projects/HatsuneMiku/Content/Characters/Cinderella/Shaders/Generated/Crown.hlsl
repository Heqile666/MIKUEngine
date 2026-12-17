// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCasterBias.hlsli"
// Generated from DXIL. See the material program manifest for stage and resource bindings.
Texture2D BaseColorMap; // @default(baseColor)
Texture2D SurfaceMasks; // @default(black)
Texture2D DetailNoise; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D ShadingMask; // @default(black)
Texture2D NormalMap; // @default(normal)
Texture2D DitherNoise; // @default(black)
Texture2D BlackMask; // @default(black)
Texture2D ColorNoise; // @default(black)
Texture2D DetailMask; // @default(black)
float PhaseSeconds = 0; // @group("Animation") @label("Playback offset (s)")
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
float3 HeadOrigin = float3(0, 0, 0); // @group("Accessory") @label("Anchor (m)")
float3 HeadUp = float3(0, 1, 0); // @group("Accessory")
float4 AccessoryExpansion = float4(0.6, 0.2, 0.15, 0.005); // @group("Accessory")
float4 AccessoryProjection = float4(0.001, -0.0012, 0.001, 0.01); // @group("Accessory")
#include "../../../../Shaders/Surfaces/Portrait/PortraitAccessory.hlsli"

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
    float4 _45 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _52 = (_45.x * 2.0f) + (-1.0f);
    float _55 = (_45.y * 2.0f) + (-1.0f);
    float _64 = sqrt(min(max(1.0f - dot(float2(_52, _55), float2(_52, _55)), 0.0f), 1.0f));
    float _69 = rsqrt(dot(float3(_52, _55, _64), float3(_52, _55, _64)));
    float _70 = _69 * _52;
    float _71 = _69 * _55;
    float _72 = _69 * _64;
    float _79 = mad(_72, P.Normal.x, mad(_71, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _70 * P.Tangent.x));
    float _86 = mad(_72, P.Normal.y, mad(_71, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _70 * P.Tangent.y));
    float _93 = mad(_72, P.Normal.z, mad(_71, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _70 * P.Tangent.z));
    float _97 = rsqrt(dot(float3(_79, _86, _93), float3(_79, _86, _93)));
    float _98 = _97 * _79;
    float _99 = _97 * _86;
    float _100 = _97 * _93;
    float _104 = rsqrt(dot(float3(P.Tangent.xyz), float3(P.Tangent.xyz)));
    float _105 = _104 * P.Tangent.x;
    float _106 = _104 * P.Tangent.y;
    float _107 = _104 * P.Tangent.z;
    float _110 = (_107 * _99) - (_106 * _100);
    float _113 = (_105 * _100) - (_107 * _98);
    float _116 = (_106 * _98) - (_105 * _99);
    float _119 = (_113 * _100) - (_116 * _99);
    float _122 = (_116 * _98) - (_110 * _100);
    float _125 = (_110 * _99) - (_113 * _98);
    float _130 = rsqrt(dot(float3(_119, _122, _125), float3(_119, _122, _125))) * 0.5f;
    Result.x = (_119 * _130) + 0.5f;
    Result.y = (_122 * _130) + 0.5f;
    Result.z = (_125 * _130) + 0.5f;
    Result.w = 0.5f;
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
    float _237 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_211, _212, _213, _214)) + _232) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_193, _194, _195, 1.0f))) * 1.10589826f;
    float _254 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_211, _212, _213, _214)) + _232) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_193, _194, _195, 1.0f))) * 1.20000005f;
    float _273 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_211, _212, _213, _214)) + (_217 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_193, _194, _195, 1.0f))) * 1.07552326f;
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
        _343 = 2.0f;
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
    float _344 = 1.0f - _342;
    float _348 = max(min(max(_344, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _356;
    if (_124)
    {
        _356 = 1.0f / (((P.Screen.z * 0.5f) * _56) + 9.99999994e-09f);
    }
    else
    {
        _356 = _56;
    }
    float _368 = (_348 * (1.0f - _343)) + _343;
    float _369 = _368 * _254;
    float _370 = _368 * _237;
    float _371 = _368 * _273;
    float _372 = min(_341, _319);
    float _373 = _372 * _331;
    float _374 = _372 * _333;
    float _375 = _372 * _334;
    float _382 = 1.0f - dot(float3(_310, _312, _313), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _386 = ((_382 * _382) * 0.449999988f) + 0.550000012f;
    float _388 = _386 * _254;
    float _389 = _386 * _237;
    float _390 = _386 * _273;
    float _392 = max(_388, max(_389, _390));
    float _397;
    float _398;
    float _399;
    if (_392 > 0.0f)
    {
        _397 = _389 / _392;
        _398 = _388 / _392;
        _399 = _390 / _392;
    }
    else
    {
        _397 = _389;
        _398 = _388;
        _399 = _390;
    }
    float _400 = _398 * _398;
    float _401 = _397 * _397;
    float _402 = _399 * _399;
    float _405 = min(min(_295.z, (min(max((_356 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f), 1.0f);
    float _409 = (((_405 * _405) + (-1.0f)) * 0.5f) + 1.0f;
    float _453;
    float _454;
    float _455;
    if (_409 < 1.0f)
    {
        _453 = max(_409, (((_400 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_400 * 4.79510021f)) + (_409 * ((_400 * 2.04040003f) + (-0.332399994f)))) * _409)) * _409);
        _454 = max(_409, (((_401 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_401 * 4.79510021f)) + (_409 * ((_401 * 2.04040003f) + (-0.332399994f)))) * _409)) * _409);
        _455 = max(_409, (((_402 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_402 * 4.79510021f)) + (_409 * ((_402 * 2.04040003f) + (-0.332399994f)))) * _409)) * _409);
    }
    else
    {
        _453 = _409;
        _454 = _409;
        _455 = _409;
    }
    float _456 = _453 * _388;
    float _457 = _454 * _389;
    float _458 = _455 * _390;
    float _461 = ((_456 - _373) * _348) + _373;
    float _464 = ((_457 - _374) * _348) + _374;
    float _467 = ((_458 - _375) * _348) + _375;
    float _468 = _461 * 0.318319261f;
    float _470 = _464 * 0.318319261f;
    float _471 = _467 * 0.318319261f;
    float _472 = dot(float3(_468, _470, _471), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _478 = P.ViewForward.x * (-0.707106769f);
    float _480 = _478 - _335;
    float _481 = _348 * _480;
    float _482 = _335 + _481;
    float _484 = P.ViewForward.y * (-0.707106769f);
    float _485 = _484 - _337;
    float _486 = _348 * _485;
    float _487 = _337 + _486;
    float _488 = 0.707106769f - _339;
    float _490 = _488 * _348;
    float _491 = _339 + _490;
    float _495 = rsqrt(dot(float3(_482, _487, _491), float3(_482, _487, _491)));
    float _496 = _495 * _482;
    float _497 = _495 * _487;
    float _498 = _491 * _495;
    float _502 = rsqrt(dot(float3(_496, _497, _498), float3(_496, _497, _498)));
    float _503 = _502 * _496;
    float _504 = _502 * _497;
    float _505 = _498 * _502;
    float _506 = dot(float3(_138, _137, _139), float3(_503, _504, _505));
    float4 _516 = ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _519 = _516.y;
    float _522 = min(max(_506, 0.0f), 1.0f) * 0.200000018f;
    float _524 = _522 + 0.400000006f;
    float _526 = _524 + (-0.5f);
    float _529 = abs(_506) * _526;
    float _530 = _529 + 0.5f;
    float _531 = 1.0f - _519;
    float _532 = _531 + _530;
    float _534 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _536 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _540 = dot(float3(_503, _504, _505), float3(_193, _194, _195)) * 0.5f;
    float _541 = _540 + 0.5f;
    float _542 = 0.100000001f - _532;
    float _544 = _541 + _542;
    float _545 = _544 / 0.200000003f;
    float _548 = min(max(_545, 0.0f), 1.0f);
    float _549 = _548 * _548;
    float _550 = _548 * 2.0f;
    float _551 = 3.0f - _550;
    float _553 = _549 * _551;
    float _556 = (_348 * (1.0f - _319)) + _319;
    float _560 = min(max(_519 * 5.0f, 0.0f), 1.0f);
    float _564 = (_560 * _560) * (3.0f - (_560 * 2.0f));
    float _566 = (_553 * _556) * _564;
    float _567 = 1.0f - _566;
    float _568 = _567 * _567;
    float _569 = 1.0f - _341;
    float _570 = _569 * _348;
    float _571 = _341 + _570;
    float _572 = min(_571, _556);
    float _575 = (1.0f - (_568 * _568)) * _572;
    float _579 = (-0.0f) - P.ViewForward.x;
    float _581 = (-0.0f) - P.ViewForward.y;
    float _583 = (-0.0f) - P.ViewForward.z;
    float _587 = rsqrt(dot(float3(_579, _581, _583), float3(_579, _581, _583)));
    float _588 = _587 * _579;
    float _589 = _587 * _581;
    float _590 = _587 * _583;
    float _598 = min(max((dot(float3(_588, _589, _590), float3(_503, _504, _505)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _602 = (_598 * _598) * (3.0f - (_598 * 2.0f));
    float _610 = (((((2.0f - _602) * 0.699999988f) + (-0.699999988f)) * _575) + 0.699999988f) * 0.200000003f;
    float _616 = 1.0f - dot(1.0f.xx, float2(abs(_534), abs(_536)));
    float _618 = max((-0.0f) - _616, 0.0f);
    float _619 = (-0.0f) - _618;
    float _622 = ((_534 >= 0.0f) ? _619 : _618) + _534;
    float _625 = ((_536 >= 0.0f) ? _619 : _618) + _536;
    float _629 = rsqrt(dot(float3(_622, _625, _616), float3(_622, _625, _616)));
    float _630 = _622 * _629;
    float _631 = _625 * _629;
    float _632 = _629 * _616;
    float _635 = mad(_632, P.Normal.x, mad(_631, _61, _630 * P.Tangent.x));
    float _638 = mad(_632, P.Normal.y, mad(_631, _65, _630 * P.Tangent.y));
    float _641 = mad(_632, P.Normal.z, mad(_631, _69, _630 * P.Tangent.z));
    float _670 = (((((P.Projection.z / _356) * _610) * mad(_641, P.ViewRight.z, mad(_638, P.ViewRight.y, P.ViewRight.x * _635))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _678 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _694 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _678.x;
    float _695 = _694 * 0.166649997f;
    float _748 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_670 * 0.300000012f)) + ((_670 * 1.29999995f) * _695), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _356) * _610) * (0.300000012f - (_694 * 0.216644987f))) * mad(_641, P.ViewUp.z, mad(_638, P.ViewUp.y, P.ViewUp.x * _635))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _356;
    float _752 = max((_748 < 1.5f) ? 0.0f : 1.0f, _602);
    float _762 = min(max((min(max(_200 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _770 = ((((_762 * _762) * (1.0f - _752)) * (3.0f - (_762 * 2.0f))) + _752) * _575;
    bool _771 = _285 < _286;
    float _772 = _771 ? _286 : _285;
    float _773 = _771 ? _285 : _286;
    bool _774 = _284 < _772;
    float _775 = _774 ? _772 : _284;
    float _776 = _774 ? _284 : _772;
    float _778 = _775 - min(_776, _773);
    float _782 = (_778 / (_775 + 1.00000001e-10f)) * 0.699999988f;
    float _783 = dot(float3(_193, _194, _195), float3(_138, _137, _139));
    float _793 = min(max((min(max(1.0f - _783, 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _798 = P.Center.x - P.Camera.x;
    float _800 = P.Center.y - P.Camera.y;
    float _802 = P.Center.z - P.Camera.z;
    float _845 = (((((_770 * (0.399999976f - (_602 * 0.400000006f))) + 1.0f) * (((_775 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_793 * _793) * 0.800000012f) * (3.0f - (_793 * 2.0f)), (_748 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_602 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_588, _589, _590)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_800 * _800) + (_798 * _798)) + (_802 * _802)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _858 = abs(((_776 - _773) / ((_778 * 6.0f) + 1.00000001e-10f)) + (_774 ? (_771 ? 0.666666687f : (-0.333333343f)) : (_771 ? (-1.0f) : 0.0f))) * 6.0f;
    float _865 = _516.x * ((((_210 * _210) * 0.5f) * (3.0f - (_210 * 2.0f))) + 0.5f);
    float4 _872 = SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _874 = _872.w;
    float _876 = (_553 * _572) * _564;
    float _877 = _876 + 1.0f;
    float _887 = dot(float3(((_456 - _331) * _348) + _331, ((_457 - _333) * _348) + _333, ((_458 - _334) * _348) + _334), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _891 = max(_369, max(_370, _371));
    float _896;
    float _897;
    float _898;
    if (_891 > 0.0f)
    {
        _896 = _370 / _891;
        _897 = _369 / _891;
        _898 = _371 / _891;
    }
    else
    {
        _896 = _370;
        _897 = _369;
        _898 = _371;
    }
    float _908 = min(max(((dot(float3(_369, _370, _371), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _887)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _887;
    float _911 = (_405 * 0.125f) + 0.125f;
    float _913 = (_897 * _911) * _908;
    float _915 = (_896 * _911) * _908;
    float _917 = (_898 * _911) * _908;
    float _921 = 1.10000002f - _532;
    float _927 = min(_571, min(max(((_540 + 0.600000024f) - _532) / _921, 0.0f), 1.0f) * _566);
    float _945 = (((min(max(((_532 + (-0.400000006f)) * 2.0f) + 0.5f, 0.0f), 1.0f) * 0.25f) + (-0.25f)) * min(1.0f - min(max(dot(float3(_503, _504, _505), float3(_138, _137, _139)), 0.0f), 1.0f), 1.0f)) + 1.0f;
    float _946 = _156 + 0.0f;
    float _947 = 0.0f - _156;
    float _948 = _947 * 0.0f;
    float _949 = _946 + _948;
    float _950 = _159 + 0.0f;
    float _951 = 0.0f - _159;
    float _952 = _951 * 0.0f;
    float _953 = _950 + _952;
    float _954 = _166 + 0.0f;
    float _955 = 1.0f - _166;
    float _956 = _955 * 0.0f;
    float _957 = _954 + _956;
    float _961 = rsqrt(dot(float3(_949, _953, _957), float3(_949, _953, _957)));
    float _962 = _949 * _961;
    float _963 = _953 * _961;
    float _964 = _957 * _961;
    float _965 = P.Tangent.x * _962;
    float _966 = _963 * _61;
    float _967 = _966 + _965;
    float _968 = _964 * P.Normal.x;
    float _969 = _968 + _967;
    float _970 = P.Tangent.y * _962;
    float _971 = _963 * _65;
    float _972 = _971 + _970;
    float _973 = _964 * P.Normal.y;
    float _974 = _973 + _972;
    float _975 = P.Tangent.z * _962;
    float _976 = _963 * _69;
    float _977 = _976 + _975;
    float _978 = _964 * P.Normal.z;
    float _979 = _978 + _977;
    float _983 = rsqrt(dot(float3(_969, _974, _979), float3(_969, _974, _979)));
    float _984 = _969 * _983;
    float _985 = _974 * _983;
    float _986 = _979 * _983;
    float4 _994 = BlackMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _996 = _994.x;
    float _997 = _994.y;
    float _998 = _138 + _503;
    float _999 = _137 + _504;
    float _1000 = _139 + _505;
    float _1004 = rsqrt(dot(float3(_998, _999, _1000), float3(_998, _999, _1000)));
    float _1005 = _998 * _1004;
    float _1006 = _999 * _1004;
    float _1007 = _1000 * _1004;
    float _1012 = min(max(dot(float3(_138, _137, _139), float3(_1005, _1006, _1007)), -1.0f), 1.0f);
    float _1013 = _138 * _1012;
    float _1014 = _1005 - _1013;
    float _1015 = _137 * _1012;
    float _1016 = _1006 - _1015;
    float _1017 = _139 * _1012;
    float _1018 = _1007 - _1017;
    float _1024 = rsqrt(max(dot(float3(_1014, _1016, _1018), float3(_1014, _1016, _1018)), 9.99999997e-07f));
    float _1025 = _571 * _553;
    float _1027 = _1025 * acos(_1012);
    float _1028 = sin(_1027);
    float _1029 = cos(_1027);
    float _1030 = _138 * _1029;
    float _1031 = _1014 * _1024;
    float _1032 = _1031 * _1028;
    float _1033 = _1032 + _1030;
    float _1034 = _137 * _1029;
    float _1035 = _1016 * _1024;
    float _1036 = _1035 * _1028;
    float _1037 = _1036 + _1034;
    float _1038 = _139 * _1029;
    float _1039 = _1018 * _1024;
    float _1040 = _1039 * _1028;
    float _1041 = _1040 + _1038;
    float _1045 = rsqrt(dot(float3(_1033, _1037, _1041), float3(_1033, _1037, _1041)));
    float _1046 = _1033 * _1045;
    float _1047 = _1037 * _1045;
    float _1048 = _1041 * _1045;
    float _1052 = rsqrt(dot(float3(_1046, _1047, _1048), float3(_1046, _1047, _1048)));
    float _1053 = _1052 * _1046;
    float _1054 = _1052 * _1047;
    float _1055 = _1052 * _1048;
    float _1057 = (_300 * _300) * 2.14159203f;
    float _1059 = _369 * _1057;
    float _1060 = _370 * _1057;
    float _1061 = _371 * _1057;
    float _1062 = dot(float3(_284, _285, _286), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1067 = (_1059 + _369) - (_1062 * _1059);
    float _1070 = (_1060 + _370) - (_1062 * _1060);
    float _1073 = (_1061 + _371) - (_1062 * _1061);
    float _1076 = min(max(_461, 0.0f), 1.0f) * 0.318309963f;
    float _1080 = min(max(_464, 0.0f), 1.0f) * 0.318309963f;
    float _1083 = min(max(_467, 0.0f), 1.0f) * 0.318309963f;
    float _1084 = dot(float3(_1076, _1080, _1083), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1087 = 1.0f - _1062;
    float _1090 = (_300 * 0.150000006f) * _1087;
    float _1096 = (((_1076 - _1067) + ((_1084 - _1076) * 0.800000012f)) * _1090) + _1067;
    float _1102 = (((_1080 - _1070) + ((_1084 - _1080) * 0.800000012f)) * _1090) + _1070;
    float _1108 = (((_1083 - _1073) + ((_1084 - _1083) * 0.800000012f)) * _1090) + _1073;
    float _1112 = ((_300 * 1.07079601f) * _348) + 1.0f;
    float _1113 = _461 * _1112;
    float _1114 = _464 * _1112;
    float _1115 = _467 * _1112;
    float _1128 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_369, _370, _371)) / max(dot(float3(_1113, _1114, _1115), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _1129 = _1128 * _1113;
    float _1130 = _1128 * _1114;
    float _1131 = _1128 * _1115;
    float _1132 = _285 + (-0.0399999991f);
    float _1135 = (_305 * _1132) + 0.0399999991f;
    float _1141 = min(max(dot(float3(_984, _985, _986), float3(_1053, _1054, _1055)), 0.0f), 1.0f);
    float _1142 = max(_300, 0.0199999996f);
    float _1151 = min(max(abs(dot(float3(_984, _985, _986), float3(_138, _137, _139))) + 9.99999975e-06f, 0.0f), 1.0f);
    float _1152 = _1053 + _138;
    float _1153 = _1054 + _137;
    float _1154 = _1055 + _139;
    float _1158 = rsqrt(dot(float3(_1152, _1153, _1154), float3(_1152, _1153, _1154)));
    float _1159 = _1158 * _1152;
    float _1160 = _1158 * _1153;
    float _1161 = _1158 * _1154;
    float _1166 = min(max(dot(float3(_984, _985, _986), float3(_1159, _1160, _1161)), 0.0f), 1.0f);
    float _1167 = _1142 * _1142;
    float _1168 = _1167 * _1167;
    float _1172 = (((_1166 * _1168) - _1166) * _1166) + 1.0f;
    float _1174 = sqrt(max(9.99999975e-06f, _1168));
    float _1175 = 1.0f - _1174;
    float _1181 = 1.0f - min(max(dot(float3(_138, _137, _139), float3(_1159, _1160, _1161)), 0.0f), 1.0f);
    float _1182 = _1181 * _1181;
    float _1184 = (_1182 * _1182) * _1181;
    float _1189 = _1184 * min(max(_1135 * 50.0f, 0.0f), 1.0f);
    float _1190 = 1.0f - _1184;
    float _1203 = (_1168 / ((_1172 * _1172) * 3.14159274f)) * (0.5f / ((((_1175 * _1151) + _1174) * _1141) + (((_1175 * _1141) + _1174) * _1151)));
    float _1212 = _284 + (-0.0399999991f);
    float _1217 = ((((((_369 - _1096) + ((_1129 - _369) * _876)) * _876) + _1096) * _1141) * _1203) * ((_1190 * ((_305 * _1212) + 0.0399999991f)) + _1189);
    float _1228 = ((((((_370 - _1102) + ((_1130 - _370) * _876)) * _876) + _1102) * _1141) * _1203) * ((_1190 * _1135) + _1189);
    float _1237 = _286 + (-0.0399999991f);
    float _1242 = ((((((_371 - _1108) + ((_1131 - _371) * _876)) * _876) + _1108) * _1141) * _1203) * ((_1190 * ((_305 * _1237) + 0.0399999991f)) + _1189);
    float _1328;
    float _1329;
    if (((_996 < 0.00100000005f) ? 0.0f : 1.0f) != 0.0f)
    {
        float _1246 = (-0.0f) - _962;
        float _1247 = (-0.0f) - _963;
        float _1251 = rsqrt(dot(float3(1.0f, 0.0f, _1246), float3(1.0f, 0.0f, _1246)));
        float _1252 = _1251 * _1246;
        float _1256 = rsqrt(dot(float3(0.0f, 1.0f, _1247), float3(0.0f, 1.0f, _1247)));
        float _1257 = _1256 * _1247;
        float _1258 = P.Tangent.x * _1251;
        float _1259 = _1252 * P.Normal.x;
        float _1260 = _1259 + _1258;
        float _1261 = P.Tangent.y * _1251;
        float _1262 = _1252 * P.Normal.y;
        float _1263 = _1262 + _1261;
        float _1264 = P.Tangent.z * _1251;
        float _1265 = _1252 * P.Normal.z;
        float _1266 = _1265 + _1264;
        float _1267 = _1256 * _61;
        float _1268 = _1267 + 0.0f;
        float _1269 = _1257 * P.Normal.x;
        float _1270 = _1269 + _1268;
        float _1271 = _1256 * _65;
        float _1272 = _1271 + 0.0f;
        float _1273 = _1257 * P.Normal.y;
        float _1274 = _1273 + _1272;
        float _1275 = _1256 * _69;
        float _1276 = _1275 + 0.0f;
        float _1277 = _1257 * P.Normal.z;
        float _1278 = _1277 + _1276;
        float _1279 = _138 + _1046;
        float _1280 = _137 + _1047;
        float _1281 = _139 + _1048;
        float _1285 = rsqrt(dot(float3(_1279, _1280, _1281), float3(_1279, _1280, _1281)));
        float _1286 = _1279 * _1285;
        float _1287 = _1280 * _1285;
        float _1288 = _1281 * _1285;
        float _1293 = min(max(dot(float3(_1286, _1287, _1288), float3(_984, _985, _986)), 0.0f), 1.0f);
        float _1299 = _997 * 2.0f;
        float _1300 = _1299 * 0.0f;
        float _1301 = _1300 + 1.0f;
        float _1302 = _1301 * 0.25f;
        float _1303 = max(_1302, 0.00100000005f);
        float _1304 = 1.0f - _1300;
        float _1305 = _1304 * 0.25f;
        float _1306 = max(_1305, 0.00100000005f);
        float _1307 = dot(float3(_1260, _1263, _1266), float3(_1286, _1287, _1288));
        float _1310 = dot(float3(_1270, _1274, _1278), float3(_1286, _1287, _1288));
        float _1313 = _1307 * _1307;
        float _1314 = _1303 * _1303;
        float _1315 = _1313 / _1314;
        float _1316 = _1293 * _1293;
        float _1317 = _1316 + _1315;
        float _1318 = _1310 * _1310;
        float _1319 = _1306 * _1306;
        float _1320 = _1318 / _1319;
        float _1321 = _1317 + _1320;
        float _1322 = min(max(dot(float3(_138, _137, _139), float3(_1286, _1287, _1288)), 0.0f), 1.0f) * _1321;
        float _1323 = _1322 * _1322;
        _1328 = 0.0253299996f / ((_1306 * _1303) * _1323);
        _1329 = _1300;
    }
    else
    {
        _1328 = 0.0f;
        _1329 = 0.0f;
    }
    float _1333 = (abs(_1329) * 2.0f) - (_1329 * _1329);
    float _1336 = (_1333 * (-1.28495526f)) + 2.49911451f;
    float _1338 = _1336 * _369;
    float _1339 = _1336 * _370;
    float _1340 = _1336 * _371;
    float _1343 = ((_369 - _1338) * _1062) + _1338;
    float _1346 = ((_370 - _1339) * _1062) + _1339;
    float _1349 = ((_371 - _1340) * _1062) + _1340;
    float _1352 = min(max(_1129, 0.0f), 1.0f) * 0.318309963f;
    float _1355 = min(max(_1130, 0.0f), 1.0f) * 0.318309963f;
    float _1358 = min(max(_1131, 0.0f), 1.0f) * 0.318309963f;
    float _1359 = dot(float3(_1352, _1355, _1358), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1368 = (_1087 * 0.150000006f) * ((1.0f - _1333) + ((_1333 + (-0.75f)) * 0.400000006f));
    float _1374 = (((((_1359 - _1352) * 0.800000012f) + _1352) - _1343) * _1368) + _1343;
    float _1380 = (((((_1359 - _1355) * 0.800000012f) + _1355) - _1346) * _1368) + _1346;
    float _1386 = (((((_1359 - _1358) * 0.800000012f) + _1358) - _1349) * _1368) + _1349;
    float _1387 = _324 ? P.KeyEnergy.x : 3.5f;
    float _1388 = _324 ? P.KeyEnergy.y : 3.5f;
    float _1389 = _324 ? P.KeyEnergy.z : 3.5f;
    float _1390 = _348 * 0.0f;
    float _1391 = max(0.0f, _1390);
    float _1392 = _324 ? P.KeyDirection.x : (-0.383022219f);
    float _1393 = _324 ? P.KeyDirection.y : (-0.178606197f);
    float _1394 = _324 ? P.KeyDirection.z : 0.906307817f;
    float _1398 = P.Visibility.x * P.Visibility.x;
    float _1402;
    if (_324)
    {
        _1402 = ((_1398 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _1402 = _1398;
    }
    float _1404 = P.Visibility.z * P.Visibility.z;
    float _1670;
    float _1671;
    float _1672;
    float _1673;
    float _1674;
    float _1675;
    if (_1391 > 0.00100000005f)
    {
        float _1406 = dot(float3(_193, _194, _195), float3(_1392, _1393, _1394));
        float _1411 = _542 + ((_1406 * 0.5f) + 0.5f);
        float _1414 = min(max(_1411 * 5.0f, 0.0f), 1.0f);
        float _1418 = (_1414 * _1414) * (3.0f - (_1414 * 2.0f));
        float _1420 = _1418 * min(_1402, _1404);
        float _1426 = (_1418 * _1404) * min(max(_1411 / max(_921, 9.99999975e-05f), 0.0f), 1.0f);
        float _1429 = (_1391 * 0.318309993f) * _1402;
        float _1433 = dot(float3(_138, _137, _139), float3(_1392, _1393, _1394)) + 1.0f;
        float _1436 = min(max(_1433, 0.0f), 1.0f) * 5.0f;
        float _1438 = min(max(_1436, 0.0f), 1.0f);
        float _1439 = _1438 * _1438;
        float _1440 = _1438 * 2.0f;
        float _1441 = 3.0f - _1440;
        float _1442 = _1439 * _1441;
        float _1452 = _1420 * _1387;
        float _1456 = min(max(_1406, 0.0f), 1.0f);
        float _1457 = _1392 + _138;
        float _1458 = _1393 + _137;
        float _1459 = _1394 + _139;
        float _1460 = dot(float3(_1457, _1458, _1459), float3(_1457, _1458, _1459));
        float _1464 = min(max(_996, 0.0f), 1.0f);
        float _1466 = rsqrt(max(_1460, 9.99999975e-05f));
        float _1470 = min(max(abs(_783) + 9.99999975e-05f, 0.0f), 1.0f);
        float _1472 = (_783 + _1406) * _1466;
        float _1475 = min(max(_1433 * _1466, 0.0f), 1.0f);
        float _1477 = (_303 * _1132) + 0.0399999991f;
        float _1479 = min(max(_1472, 0.0f), 1.0f);
        float _1483 = (((_1168 * _1479) - _1479) * _1479) + 1.0f;
        float _1485 = sqrt(max(_1168, 9.99999975e-06f));
        float _1486 = 1.0f - _1485;
        float _1498 = (_1168 / ((_1483 * _1483) * 3.14159274f)) * (0.5f / ((((_1486 * _1470) + _1485) * _1456) + (((_1486 * _1456) + _1485) * _1470)));
        float _1499 = 1.0f - _1475;
        float _1500 = _1499 * _1499;
        float _1502 = (_1500 * _1500) * _1499;
        float _1506 = min(max(_1477 * 50.0f, 0.0f), 1.0f) * _1502;
        float _1507 = 1.0f - _1502;
        float _1508 = _1456 * _1420;
        float _1509 = _996 * 10.0f;
        float _1512 = min(max(_1509, 0.0f), 1.0f);
        float _1513 = _1512 * _1512;
        float _1514 = _997 * 2.0f;
        float _1515 = _1514 + (-1.0f);
        float _1516 = _1515 * 0.0f;
        float _1517 = _1516 * _1513;
        float _1518 = _1512 * 2.0f;
        float _1519 = 3.0f - _1518;
        float _1520 = _1517 * _1519;
        float _1521 = dot(float3(P.Tangent.xyz), float3(_193, _194, _195));
        float _1524 = _1521 * _1521;
        float _1525 = _1524 + 1.0f;
        float _1526 = rsqrt(_1525);
        float _1527 = P.Normal.x * _1521;
        float _1528 = P.Tangent.x - _1527;
        float _1529 = _1526 * _1528;
        float _1530 = P.Normal.y * _1521;
        float _1531 = P.Tangent.y - _1530;
        float _1532 = _1526 * _1531;
        float _1533 = P.Normal.z * _1521;
        float _1534 = P.Tangent.z - _1533;
        float _1535 = _1526 * _1534;
        float _1536 = _194 * _1535;
        float _1537 = _195 * _1532;
        float _1538 = _1536 - _1537;
        float _1539 = _195 * _1529;
        float _1540 = _193 * _1535;
        float _1541 = _1539 - _1540;
        float _1542 = _193 * _1532;
        float _1543 = _194 * _1529;
        float _1544 = _1542 - _1543;
        float _1549 = rsqrt(max(dot(float3(_1538, _1541, _1544), float3(_1538, _1541, _1544)), 9.99999975e-05f));
        float _1550 = _1549 * _1538;
        float _1551 = _1549 * _1541;
        float _1552 = _1549 * _1544;
        float _1553 = dot(float3(_1529, _1532, _1535), float3(_138, _137, _139));
        float _1556 = dot(float3(_1529, _1532, _1535), float3(_1392, _1393, _1394));
        float _1559 = dot(float3(_1550, _1551, _1552), float3(_138, _137, _139));
        float _1562 = dot(float3(_1550, _1551, _1552), float3(_1392, _1393, _1394));
        float _1567 = max((_1520 + 1.0f) * 0.25f, 0.00100000005f);
        float _1568 = 1.0f - _1520;
        float _1569 = _1568 * 0.25f;
        float _1570 = max(_1569, 0.00100000005f);
        float _1571 = 1.0f / _1567;
        float _1574 = ((_1556 + _1553) * _1466) * _1571;
        float _1575 = 1.0f / _1570;
        float _1578 = ((_1562 + _1559) * _1466) * _1575;
        float _1585 = 1.0f / max(((_1574 * _1574) + (_1472 * _1472)) + (_1578 * _1578), 9.99999975e-05f);
        float _1586 = _1567 * _1553;
        float _1587 = _1559 * _1570;
        float _1588 = _1587 * _1587;
        float _1589 = _1567 * _1556;
        float _1590 = _1562 * _1570;
        float _1591 = _1590 * _1590;
        float _1594 = min((_1466 * _1466) * _1460, 1.0f);
        float _1628 = (((_1594 * _1594) * (_1442 * 0.0625f)) * rsqrt((0.4375f / (_1475 + 0.00100000005f)) + 0.0625f)) * min(((_1585 * _1585) * ((_1571 * 0.318309873f) * _1575)) * (0.5f / max((sqrt(((_1586 * _1586) + (_1470 * _1470)) + _1588) * _1456) + (sqrt(((_1589 * _1589) + (_1456 * _1456)) + _1591) * _1470), 9.99999975e-05f)), 4096.0f);
        float _1629 = 1.0f - _1464;
        float _1642 = _1420 * _1420;
        _1670 = ((_1389 * _313) * _1429) * _1426;
        _1671 = ((_1388 * _312) * _1429) * _1426;
        _1672 = ((_1387 * _310) * _1429) * _1426;
        _1673 = (_1452 * _1391) * ((_1628 * _1464) + (((_1629 * _1508) * _1498) * (_1506 + (_1507 * ((_303 * _1212) + 0.0399999991f)))));
        _1674 = (((_1464 * ((_1642 * (_1388 - _1387)) + _1452)) * _1628) + (((((_1420 * _1388) * _1508) * _1629) * _1498) * (_1506 + (_1507 * _1477)))) * _1391;
        _1675 = (((_1464 * ((_1642 * (_1389 - _1387)) + _1452)) * _1628) + (((((_1420 * _1389) * _1508) * _1629) * _1498) * (_1506 + (_1507 * ((_303 * _1237) + 0.0399999991f))))) * _1391;
    }
    else
    {
        _1670 = 0.0f;
        _1671 = 0.0f;
        _1672 = 0.0f;
        _1673 = 0.0f;
        _1674 = 0.0f;
        _1675 = 0.0f;
    }
    float _1680 = (P.UVPair.x * 6.0f) + (-0.5f);
    float _1683 = (P.UVPair.y * 4.0f) + (-0.5f);
    float _1687 = P.Animation.z * (-1.3888889e-05f);
    float _1689 = P.Animation.z * (-2.77777781e-06f);
    float _1692 = frac(abs(_1687));
    float _1694 = frac(abs(_1689));
    float _1695 = P.Animation.z * 6.94444452e-06f;
    float _1697 = P.Animation.z * 1.3888889e-05f;
    float _1700 = frac(abs(_1695));
    float _1702 = frac(abs(_1697));
    float4 _1721 = ColorNoise.SampleBias(anisotropicWrap, float2((P.UVPair.x * 4.0f) + (((_1695 >= ((-0.0f) - _1695)) ? _1700 : ((-0.0f) - _1700)) * 7200.0f), (P.UVPair.y * 2.0f) + (((_1697 >= ((-0.0f) - _1697)) ? _1702 : ((-0.0f) - _1702)) * 7200.0f)), MaterialMipBias());
    float _1737 = (((((_1687 >= ((-0.0f) - _1687)) ? _1692 : ((-0.0f) - _1692)) * 7200.0f) + 0.5f) + dot(float2(_1680, _1683), float2(1.0f, 0.0f))) + ((_1721.x + (-0.5f)) * 0.300000012f);
    float _1750 = (((((_1689 >= ((-0.0f) - _1689)) ? _1694 : ((-0.0f) - _1694)) * 7200.0f) + 0.5f) + dot(float2(_1680, _1683), float2(0.0f, 1.0f))) + ((_1721.z + (-0.5f)) * 0.5f);
    float _1754 = P.Animation.z * 2.77777781e-05f;
    float _1757 = frac(abs(_1754));
    float _1762 = ((_1754 >= ((-0.0f) - _1754)) ? _1757 : ((-0.0f) - _1757)) * 7200.0f;
    float _1764 = mad(-1.0f, _1762, mad(0.5f, _1750, _1737));
    float _1767 = mad(0.5f, _1762, mad(-1.0f, _1750, _1737 * 1.5f));
    float _1770 = (_1750 + (_1737 * 0.5f)) + _1762;
    float _1773 = mad(-0.800000012f, _1770, mad(0.400000006f, _1767, _1764 * 0.800000012f));
    float _1776 = mad(0.400000006f, _1770, mad(-0.800000012f, _1767, _1764 * 1.20000005f));
    float _1779 = mad(0.800000012f, _1770, mad(0.800000012f, _1767, _1764 * 0.400000006f));
    float _1781 = frac(_1773) + (-0.5f);
    float _1783 = frac(_1776) + (-0.5f);
    float _1785 = frac(_1779) + (-0.5f);
    float _1787 = frac(_1764) + (-0.5f);
    float _1789 = frac(_1767) + (-0.5f);
    float _1791 = frac(_1770) + (-0.5f);
    float _1796 = frac(mad(-0.600000024f, _1779, mad(0.300000012f, _1776, _1773 * 0.600000024f))) + (-0.5f);
    float _1802 = frac(mad(0.300000012f, _1779, mad(-0.600000024f, _1776, _1773 * 0.900000036f))) + (-0.5f);
    float _1807 = frac(mad(0.600000024f, _1779, mad(0.600000024f, _1776, _1773 * 0.300000012f))) + (-0.5f);
    float _1832 = min(max((0.699999988f - min(min(sqrt(((_1789 * _1789) + (_1787 * _1787)) + (_1791 * _1791)), sqrt(((_1783 * _1783) + (_1781 * _1781)) + (_1785 * _1785))), sqrt(((_1802 * _1802) + (_1796 * _1796)) + (_1807 * _1807)))) * 1.42857146f, 0.0f), 1.0f);
    float _1836 = (_1832 * _1832) * (3.0f - (_1832 * 2.0f));
    float _1837 = _1836 * 0.631583989f;
    float _1841 = _1836 * 0.0919319987f;
    float _1847 = (_1836 * 0.0100529995f) + 0.00439100014f;
    float _1849 = _1836 * _1836;
    float _1850 = _1849 * _1849;
    float _1851 = _876 + 2.0f;
    float4 _1859 = DetailMask.SampleBias(anisotropicClamp, float2(P.UVPair.xy), MaterialMipBias());
    float _1861 = _1859.x;
    float _2009 = _695 + _287;
    if (((_2009 + (-0.833299994f)) + ((1.5f - _2009) * ((_287 < 0.99000001f) ? 0.0f : 1.0f))) < 0.0f)
    {
        discard;
    }
    float _2022 = max((((((((((_877 * _284) * _874) + ((_369 * _310) * _405)) + (((_307 * 0.305577576f) * ((_927 * (_461 - _913)) + _913)) * _945)) + _1217) + ((((((_1129 - _1374) * _876) + _1374) * _1328) - _1217) * _996)) + _1672) + _1673) + ((((_1837 + 0.191202f) + (_1850 * (2.80879807f - _1837))) * _1851) * _1861)) + (((((_770 * ((_468 - _369) + ((_472 - _468) * 0.200000003f))) + _369) * _865) * _845) * (((min(max(abs(_858 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _782) + 1.0f)), 0.0f);
    float _2025 = max((((((((((_877 * _285) * _874) + ((_370 * _312) * _405)) + (((_308 * 0.305577576f) * ((_927 * (_464 - _915)) + _915)) * _945)) + _1228) + ((((((_1130 - _1380) * _876) + _1380) * _1328) - _1228) * _996)) + _1671) + _1674) + ((((_1841 + 0.0382039994f) + (_1850 * (0.961795986f - _1841))) * _1851) * _1861)) + ((((_865 * 0.533334017f) * ((_770 * ((_470 - _370) + ((_472 - _470) * 0.200000003f))) + _370)) * _845) * (((min(max(2.0f - abs(_858 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _782) + 1.0f)), 0.0f);
    float _2027 = max((((((((((_877 * _286) * _874) + ((_371 * _313) * _405)) + (((_309 * 0.305577576f) * ((_927 * (_467 - _917)) + _917)) * _945)) + _1242) + ((((((_1131 - _1386) * _876) + _1386) * _1328) - _1242) * _996)) + _1670) + _1675) + (((_1847 - (_1847 * _1850)) * _1851) * _1861)) + ((((_865 * 0.199999988f) * ((_770 * ((_471 - _371) + ((_472 - _471) * 0.200000003f))) + _371)) * _845) * (((min(max(2.0f - abs(_858 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _782) + 1.0f)), 0.0f);
    Result.x = min(_2022, 32256.0f);
    Result.y = min(_2025, 32256.0f);
    Result.z = min(_2027, 32256.0f);
    Result.w = 0.0f;
    return Result.rgb;
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace);
    P.Animation.z += PhaseSeconds;
    FSurfaceChannels Channels = EvaluateChannels(P);
    SurfaceMask = PortraitSurfaceMask(Channels.Material.r);
    return EncodeSurfaceProfile(Channels);
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, false);
    P.Animation.z += PhaseSeconds;
    float3 Color = scenePass.surfaceLayerPass == SurfaceLayerBase ? 0 : EvaluateBody(P);
    if (scenePass.surfaceLayerPass != SurfaceLayerColor)
    {
        Color += EvaluateSurfaceLighting(Input, EvaluateChannels(P), EvaluateAnisotropy(P));
    }
    return SurfaceOutput(ApplySurfaceFog(Input, Color), 1);
}

void CustomDepthPSMain(VertexOutput Input)
{
    clip(PortraitDitherCoverage(Input, BaseColorMap.Sample(anisotropicWrap, Input.uv).a));
}
