// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCaster.hlsli"
float DirectionalReception = 1; // @group("Directional shadow") @label("Receiver strength") @range(0, 1)
// Generated from DXIL. See the material program manifest for stage and resource bindings.
Texture2D BaseColorMap; // @default(baseColor)
Texture2D SurfaceMasks; // @default(black)
Texture2D NormalMap; // @default(normal)
Texture2D DitherNoise; // @default(black)
Texture2D BlackMask; // @default(black)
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
    float _53 = 1.0f / P.Screen.w;
    float _55 = P.Tangent.z * P.Normal.y;
    float _56 = P.Tangent.y * P.Normal.z;
    float _57 = _55 - _56;
    float _58 = P.Normal.w * _57;
    float _59 = P.Tangent.x * P.Normal.z;
    float _60 = P.Tangent.z * P.Normal.x;
    float _61 = _59 - _60;
    float _62 = P.Normal.w * _61;
    float _63 = P.Tangent.y * P.Normal.x;
    float _64 = P.Tangent.x * P.Normal.y;
    float _65 = _63 - _64;
    float _66 = _65 * P.Normal.w;
    float _80 = P.Screen.x * 0.0f;
    float _82 = P.Screen.y * 0.0f;
    float _83 = _82 + _80;
    float _84 = P.Screen.z * 0.0f;
    float _85 = _84 + _83;
    float _90 = _85 + P.RelativePosition.x;
    float _92 = _85 + P.RelativePosition.y;
    float _94 = _85 + P.RelativePosition.z;
    float _95 = _85 + 1.0f;
    float _96 = _90 / _95;
    float _97 = _92 / _95;
    float _98 = _94 / _95;
    float _105 = (-0.0f) - _96;
    float _107 = (-0.0f) - _97;
    float _108 = (-0.0f) - _98;
    float _114 = rsqrt(dot(float3(_105, _107, _108), float3(_105, _107, _108)));
    float _119 = P.Projection.w * 0.0f;
    bool _121 = _119 >= 1.0f;
    float _134;
    float _135;
    float _136;
    if (_121)
    {
        float _126 = (-0.0f) - P.ViewForward.x;
        float _128 = (-0.0f) - P.ViewForward.y;
        float _130 = (-0.0f) - P.ViewForward.z;
        _134 = _128;
        _135 = _126;
        _136 = _130;
    }
    else
    {
        float _131 = _114 * _105;
        float _132 = _114 * _107;
        float _133 = _114 * _108;
        _134 = _132;
        _135 = _131;
        _136 = _133;
    }
    float4 _146 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _151 = _146.x * 2.0f;
    float _153 = _151 + (-1.0f);
    float _155 = _146.y * 2.0f;
    float _156 = _155 + (-1.0f);
    float _160 = 1.0f - dot(float2(_153, _156), float2(_153, _156));
    float _163 = sqrt(min(max(_160, 0.0f), 1.0f));
    float _167 = rsqrt(dot(float3(_153, _156, _163), float3(_153, _156, _163)));
    float _168 = _153 * _167;
    float _169 = _156 * _167;
    float _170 = _163 * _167;
    float _171 = P.Tangent.x * _168;
    float _172 = _169 * _58;
    float _173 = _172 + _171;
    float _174 = _170 * P.Normal.x;
    float _175 = _174 + _173;
    float _176 = P.Tangent.y * _168;
    float _177 = _169 * _62;
    float _178 = _177 + _176;
    float _179 = _170 * P.Normal.y;
    float _180 = _179 + _178;
    float _181 = P.Tangent.z * _168;
    float _182 = _169 * _66;
    float _183 = _182 + _181;
    float _184 = _170 * P.Normal.z;
    float _185 = _184 + _183;
    float _189 = rsqrt(dot(float3(_175, _180, _185), float3(_175, _180, _185)));
    float _190 = _175 * _189;
    float _191 = _180 * _189;
    float _192 = _185 * _189;
    float _197 = P.Model1.x * 0.00999999978f;
    float _207 = min(max((min(max(_197 + (-0.25f), 0.0f), 1.0f) + (-0.25f)) * 1.33333337f, 0.0f), 1.0f);
    float _208 = _190 * _191;
    float _209 = _191 * _192;
    float _210 = _192 * _192;
    float _211 = _192 * _190;
    float _214 = (_190 * _190) - (_191 * _191);
    float _229 = _214 * 0.0175211839f;
    float _234 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_208, _209, _210, _211)) + _229) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_190, _191, _192, 1.0f))) * 1.10589826f;
    float _251 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_208, _209, _210, _211)) + _229) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_190, _191, _192, 1.0f))) * 1.20000005f;
    float _270 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_208, _209, _210, _211)) + (_214 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_190, _191, _192, 1.0f))) * 1.07552326f;
    float4 _279 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _281 = _279.x;
    float _282 = _279.y;
    float _283 = _279.z;
    float _284 = _279.w;
    float4 _292 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _297 = max(_292.y, 0.00700000022f);
    float _300 = min(max(_292.x, 0.0f), 1.0f);
    float _302 = min(max(_300, 0.0f), 1.0f);
    float _303 = 1.0f - _302;
    float _304 = _303 * _281;
    float _305 = _303 * _282;
    float _306 = _303 * _283;
    float _307 = _304 * 0.959999979f;
    float _309 = _305 * 0.959999979f;
    float _310 = _306 * 0.959999979f;
    float _316 = P.Visibility.z * P.Visibility.z;
    float _317 = P.Visibility.x * P.Visibility.x;
    bool _321 = dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f;
    float _328;
    float _330;
    float _331;
    float _332;
    float _334;
    float _336;
    float _338;
    float _339;
    float _340;
    if (_321)
    {
        float _323 = _317 + (-1.0f);
        float _324 = P.KeyDirection.w * _323;
        float _325 = _324 + 1.0f;
        float _326 = P.KeyDirection.w * 0.0f;
        float _327 = _326 + 1.0f;
        _328 = P.KeyEnergy.x;
        _330 = P.KeyEnergy.y;
        _331 = P.KeyEnergy.z;
        _332 = P.KeyDirection.x;
        _334 = P.KeyDirection.y;
        _336 = P.KeyDirection.z;
        _338 = _325;
        _339 = _327;
        _340 = 2.0f;
    }
    else
    {
        _328 = 3.5f;
        _330 = 3.5f;
        _331 = 3.5f;
        _332 = -0.383022219f;
        _334 = -0.178606197f;
        _336 = 0.906307817f;
        _338 = _317;
        _339 = 1.0f;
        _340 = 1.0f;
    }
    float _341 = 1.0f - _339;
    float _345 = max(min(max(_341, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _353;
    if (_121)
    {
        _353 = 1.0f / (((P.Screen.z * 0.5f) * _53) + 9.99999994e-09f);
    }
    else
    {
        _353 = _53;
    }
    float _365 = (_345 * (1.0f - _340)) + _340;
    float _366 = _365 * _251;
    float _367 = _365 * _234;
    float _368 = _365 * _270;
    float _369 = min(_338, _316);
    float _370 = _369 * _328;
    float _371 = _369 * _330;
    float _372 = _369 * _331;
    float _379 = 1.0f - dot(float3(_307, _309, _310), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _383 = ((_379 * _379) * 0.449999988f) + 0.550000012f;
    float _385 = _383 * _251;
    float _386 = _383 * _234;
    float _387 = _383 * _270;
    float _389 = max(_385, max(_386, _387));
    float _394;
    float _395;
    float _396;
    if (_389 > 0.0f)
    {
        _394 = _386 / _389;
        _395 = _385 / _389;
        _396 = _387 / _389;
    }
    else
    {
        _394 = _386;
        _395 = _385;
        _396 = _387;
    }
    float _397 = _395 * _395;
    float _398 = _394 * _394;
    float _399 = _396 * _396;
    float _402 = min(min(_292.z, (min(max((_353 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f), 1.0f);
    float _406 = (((_402 * _402) + (-1.0f)) * 0.5f) + 1.0f;
    float _450;
    float _451;
    float _452;
    if (_406 < 1.0f)
    {
        _450 = max(_406, (((_397 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_397 * 4.79510021f)) + (_406 * ((_397 * 2.04040003f) + (-0.332399994f)))) * _406)) * _406);
        _451 = max(_406, (((_398 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_398 * 4.79510021f)) + (_406 * ((_398 * 2.04040003f) + (-0.332399994f)))) * _406)) * _406);
        _452 = max(_406, (((_399 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_399 * 4.79510021f)) + (_406 * ((_399 * 2.04040003f) + (-0.332399994f)))) * _406)) * _406);
    }
    else
    {
        _450 = _406;
        _451 = _406;
        _452 = _406;
    }
    float _453 = _450 * _385;
    float _454 = _451 * _386;
    float _455 = _452 * _387;
    float _458 = ((_453 - _370) * _345) + _370;
    float _461 = ((_454 - _371) * _345) + _371;
    float _464 = ((_455 - _372) * _345) + _372;
    float _465 = _458 * 0.318319261f;
    float _467 = _461 * 0.318319261f;
    float _468 = _464 * 0.318319261f;
    float _469 = dot(float3(_465, _467, _468), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _475 = P.ViewForward.x * (-0.707106769f);
    float _477 = _475 - _332;
    float _478 = _345 * _477;
    float _479 = _332 + _478;
    float _481 = P.ViewForward.y * (-0.707106769f);
    float _482 = _481 - _334;
    float _483 = _345 * _482;
    float _484 = _334 + _483;
    float _485 = 0.707106769f - _336;
    float _487 = _485 * _345;
    float _488 = _336 + _487;
    float _492 = rsqrt(dot(float3(_479, _484, _488), float3(_479, _484, _488)));
    float _493 = _492 * _479;
    float _494 = _492 * _484;
    float _495 = _488 * _492;
    float _499 = rsqrt(dot(float3(_493, _494, _495), float3(_493, _494, _495)));
    float _500 = _499 * _493;
    float _501 = _499 * _494;
    float _502 = _495 * _499;
    float _503 = dot(float3(_135, _134, _136), float3(_500, _501, _502));
    float _508 = min(max(_503, 0.0f), 1.0f) * 0.200000018f;
    float _510 = _508 + 0.400000006f;
    float _512 = _510 + (-0.5f);
    float _515 = abs(_503) * _512;
    float _516 = _515 + 0.5f;
    float _517 = _516 + 0.0f;
    float _519 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _521 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _525 = dot(float3(_500, _501, _502), float3(_190, _191, _192)) * 0.5f;
    float _526 = _525 + 0.5f;
    float _527 = 0.100000001f - _517;
    float _529 = _526 + _527;
    float _530 = _529 / 0.200000003f;
    float _533 = min(max(_530, 0.0f), 1.0f);
    float _534 = _533 * _533;
    float _535 = _533 * 2.0f;
    float _536 = 3.0f - _535;
    float _538 = _534 * _536;
    float _541 = (_345 * (1.0f - _316)) + _316;
    float _542 = _538 * _541;
    float _543 = 1.0f - _542;
    float _544 = _543 * _543;
    float _545 = 1.0f - _338;
    float _546 = _545 * _345;
    float _547 = _338 + _546;
    float _548 = min(_547, _541);
    float _551 = (1.0f - (_544 * _544)) * _548;
    float _552 = (-0.0f) - P.ViewForward.x;
    float _553 = (-0.0f) - P.ViewForward.y;
    float _555 = (-0.0f) - P.ViewForward.z;
    float _559 = rsqrt(dot(float3(_552, _553, _555), float3(_552, _553, _555)));
    float _560 = _559 * _552;
    float _561 = _559 * _553;
    float _562 = _559 * _555;
    float _570 = min(max((dot(float3(_560, _561, _562), float3(_500, _501, _502)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _574 = (_570 * _570) * (3.0f - (_570 * 2.0f));
    float _582 = (((((2.0f - _574) * 0.699999988f) + (-0.699999988f)) * _551) + 0.699999988f) * 0.200000003f;
    float _588 = 1.0f - dot(1.0f.xx, float2(abs(_519), abs(_521)));
    float _590 = max((-0.0f) - _588, 0.0f);
    float _591 = (-0.0f) - _590;
    float _594 = ((_519 >= 0.0f) ? _591 : _590) + _519;
    float _597 = ((_521 >= 0.0f) ? _591 : _590) + _521;
    float _601 = rsqrt(dot(float3(_594, _597, _588), float3(_594, _597, _588)));
    float _602 = _594 * _601;
    float _603 = _597 * _601;
    float _604 = _601 * _588;
    float _607 = mad(_604, P.Normal.x, mad(_603, _58, _602 * P.Tangent.x));
    float _610 = mad(_604, P.Normal.y, mad(_603, _62, _602 * P.Tangent.y));
    float _613 = mad(_604, P.Normal.z, mad(_603, _66, _602 * P.Tangent.z));
    float _640 = (((((P.Projection.z / _353) * _582) * mad(_613, P.ViewRight.z, mad(_610, P.ViewRight.y, P.ViewRight.x * _607))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _648 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _664 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _648.x;
    float _665 = _664 * 0.166649997f;
    float _718 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_640 * 0.300000012f)) + ((_640 * 1.29999995f) * _665), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _353) * _582) * (0.300000012f - (_664 * 0.216644987f))) * mad(_613, P.ViewUp.z, mad(_610, P.ViewUp.y, P.ViewUp.x * _607))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _353;
    float _722 = max((_718 < 1.5f) ? 0.0f : 1.0f, _574);
    float _732 = min(max((min(max(_197 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _740 = ((((_732 * _732) * (1.0f - _722)) * (3.0f - (_732 * 2.0f))) + _722) * _551;
    bool _741 = _282 < _283;
    float _742 = _741 ? _283 : _282;
    float _743 = _741 ? _282 : _283;
    bool _744 = _281 < _742;
    float _745 = _744 ? _742 : _281;
    float _746 = _744 ? _281 : _742;
    float _748 = _745 - min(_746, _743);
    float _752 = (_748 / (_745 + 1.00000001e-10f)) * 0.699999988f;
    float _753 = dot(float3(_190, _191, _192), float3(_135, _134, _136));
    float _763 = min(max((min(max(1.0f - _753, 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _768 = P.Center.x - P.Camera.x;
    float _770 = P.Center.y - P.Camera.y;
    float _772 = P.Center.z - P.Camera.z;
    float _815 = (((((_740 * (0.399999976f - (_574 * 0.400000006f))) + 1.0f) * (((_745 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_763 * _763) * 0.800000012f) * (3.0f - (_763 * 2.0f)), (_718 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_574 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_560, _561, _562)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_770 * _770) + (_768 * _768)) + (_772 * _772)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _828 = abs(((_746 - _743) / ((_748 * 6.0f) + 1.00000001e-10f)) + (_744 ? (_741 ? 0.666666687f : (-0.333333343f)) : (_741 ? (-1.0f) : 0.0f))) * 6.0f;
    float _834 = (((_207 * _207) * 0.5f) * (3.0f - (_207 * 2.0f))) + 0.5f;
    float4 _841 = SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _843 = _841.w;
    float _844 = _538 * _548;
    float _845 = _844 + 1.0f;
    float _855 = dot(float3(((_453 - _328) * _345) + _328, ((_454 - _330) * _345) + _330, ((_455 - _331) * _345) + _331), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _859 = max(_366, max(_367, _368));
    float _864;
    float _865;
    float _866;
    if (_859 > 0.0f)
    {
        _864 = _367 / _859;
        _865 = _366 / _859;
        _866 = _368 / _859;
    }
    else
    {
        _864 = _367;
        _865 = _366;
        _866 = _368;
    }
    float _876 = min(max(((dot(float3(_366, _367, _368), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _855)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _855;
    float _879 = (_402 * 0.125f) + 0.125f;
    float _881 = (_865 * _879) * _876;
    float _883 = (_864 * _879) * _876;
    float _885 = (_866 * _879) * _876;
    float _889 = 0.600000024f - _515;
    float _894 = min(_547, min(max(((_525 + 0.600000024f) - _516) / _889, 0.0f), 1.0f) * _542);
    float _912 = (((min(max(((_515 + 0.099999994f) * 2.0f) + 0.5f, 0.0f), 1.0f) * 0.25f) + (-0.25f)) * min(1.0f - min(max(dot(float3(_500, _501, _502), float3(_135, _134, _136)), 0.0f), 1.0f), 1.0f)) + 1.0f;
    float _913 = 0.0f - _153;
    float _914 = _913 * 0.0f;
    float _915 = _153 + _914;
    float _916 = 0.0f - _156;
    float _917 = _916 * 0.0f;
    float _918 = _156 + _917;
    float _919 = 1.0f - _163;
    float _920 = _919 * 0.0f;
    float _921 = _163 + _920;
    float _925 = rsqrt(dot(float3(_915, _918, _921), float3(_915, _918, _921)));
    float _926 = _915 * _925;
    float _927 = _918 * _925;
    float _928 = _921 * _925;
    float _929 = P.Tangent.x * _926;
    float _930 = _927 * _58;
    float _931 = _930 + _929;
    float _932 = _928 * P.Normal.x;
    float _933 = _932 + _931;
    float _934 = P.Tangent.y * _926;
    float _935 = _927 * _62;
    float _936 = _935 + _934;
    float _937 = _928 * P.Normal.y;
    float _938 = _937 + _936;
    float _939 = P.Tangent.z * _926;
    float _940 = _927 * _66;
    float _941 = _940 + _939;
    float _942 = _928 * P.Normal.z;
    float _943 = _942 + _941;
    float _947 = rsqrt(dot(float3(_933, _938, _943), float3(_933, _938, _943)));
    float _948 = _933 * _947;
    float _949 = _938 * _947;
    float _950 = _943 * _947;
    float4 _958 = BlackMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _960 = _958.x;
    float _961 = _958.y;
    float _962 = _135 + _500;
    float _963 = _134 + _501;
    float _964 = _136 + _502;
    float _968 = rsqrt(dot(float3(_962, _963, _964), float3(_962, _963, _964)));
    float _969 = _962 * _968;
    float _970 = _963 * _968;
    float _971 = _964 * _968;
    float _976 = min(max(dot(float3(_135, _134, _136), float3(_969, _970, _971)), -1.0f), 1.0f);
    float _977 = _135 * _976;
    float _978 = _969 - _977;
    float _979 = _134 * _976;
    float _980 = _970 - _979;
    float _981 = _136 * _976;
    float _982 = _971 - _981;
    float _988 = rsqrt(max(dot(float3(_978, _980, _982), float3(_978, _980, _982)), 9.99999997e-07f));
    float _989 = _547 * _538;
    float _991 = _989 * acos(_976);
    float _992 = sin(_991);
    float _993 = cos(_991);
    float _994 = _135 * _993;
    float _995 = _978 * _988;
    float _996 = _995 * _992;
    float _997 = _996 + _994;
    float _998 = _134 * _993;
    float _999 = _980 * _988;
    float _1000 = _999 * _992;
    float _1001 = _1000 + _998;
    float _1002 = _136 * _993;
    float _1003 = _982 * _988;
    float _1004 = _1003 * _992;
    float _1005 = _1004 + _1002;
    float _1009 = rsqrt(dot(float3(_997, _1001, _1005), float3(_997, _1001, _1005)));
    float _1010 = _997 * _1009;
    float _1011 = _1001 * _1009;
    float _1012 = _1005 * _1009;
    float _1016 = rsqrt(dot(float3(_1010, _1011, _1012), float3(_1010, _1011, _1012)));
    float _1017 = _1016 * _1010;
    float _1018 = _1016 * _1011;
    float _1019 = _1016 * _1012;
    float _1021 = (_297 * _297) * 2.14159203f;
    float _1023 = _366 * _1021;
    float _1024 = _367 * _1021;
    float _1025 = _368 * _1021;
    float _1026 = dot(float3(_281, _282, _283), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1031 = (_1023 + _366) - (_1026 * _1023);
    float _1034 = (_1024 + _367) - (_1026 * _1024);
    float _1037 = (_1025 + _368) - (_1026 * _1025);
    float _1040 = min(max(_458, 0.0f), 1.0f) * 0.318309963f;
    float _1044 = min(max(_461, 0.0f), 1.0f) * 0.318309963f;
    float _1047 = min(max(_464, 0.0f), 1.0f) * 0.318309963f;
    float _1048 = dot(float3(_1040, _1044, _1047), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1051 = 1.0f - _1026;
    float _1054 = (_297 * 0.150000006f) * _1051;
    float _1060 = (((_1040 - _1031) + ((_1048 - _1040) * 0.800000012f)) * _1054) + _1031;
    float _1066 = (((_1044 - _1034) + ((_1048 - _1044) * 0.800000012f)) * _1054) + _1034;
    float _1072 = (((_1047 - _1037) + ((_1048 - _1047) * 0.800000012f)) * _1054) + _1037;
    float _1076 = ((_297 * 1.07079601f) * _345) + 1.0f;
    float _1077 = _458 * _1076;
    float _1078 = _461 * _1076;
    float _1079 = _464 * _1076;
    float _1092 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_366, _367, _368)) / max(dot(float3(_1077, _1078, _1079), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _1093 = _1092 * _1077;
    float _1094 = _1092 * _1078;
    float _1095 = _1092 * _1079;
    float _1096 = _282 + (-0.0399999991f);
    float _1099 = (_302 * _1096) + 0.0399999991f;
    float _1105 = min(max(dot(float3(_948, _949, _950), float3(_1017, _1018, _1019)), 0.0f), 1.0f);
    float _1106 = max(_297, 0.0199999996f);
    float _1115 = min(max(abs(dot(float3(_948, _949, _950), float3(_135, _134, _136))) + 9.99999975e-06f, 0.0f), 1.0f);
    float _1116 = _1017 + _135;
    float _1117 = _1018 + _134;
    float _1118 = _1019 + _136;
    float _1122 = rsqrt(dot(float3(_1116, _1117, _1118), float3(_1116, _1117, _1118)));
    float _1123 = _1122 * _1116;
    float _1124 = _1122 * _1117;
    float _1125 = _1122 * _1118;
    float _1130 = min(max(dot(float3(_948, _949, _950), float3(_1123, _1124, _1125)), 0.0f), 1.0f);
    float _1131 = _1106 * _1106;
    float _1132 = _1131 * _1131;
    float _1136 = (((_1130 * _1132) - _1130) * _1130) + 1.0f;
    float _1138 = sqrt(max(9.99999975e-06f, _1132));
    float _1139 = 1.0f - _1138;
    float _1145 = 1.0f - min(max(dot(float3(_135, _134, _136), float3(_1123, _1124, _1125)), 0.0f), 1.0f);
    float _1146 = _1145 * _1145;
    float _1148 = (_1146 * _1146) * _1145;
    float _1153 = _1148 * min(max(_1099 * 50.0f, 0.0f), 1.0f);
    float _1154 = 1.0f - _1148;
    float _1167 = (_1132 / ((_1136 * _1136) * 3.14159274f)) * (0.5f / ((((_1139 * _1115) + _1138) * _1105) + (((_1139 * _1105) + _1138) * _1115)));
    float _1176 = _281 + (-0.0399999991f);
    float _1181 = ((((((_366 - _1060) + ((_1093 - _366) * _844)) * _844) + _1060) * _1105) * _1167) * ((_1154 * ((_302 * _1176) + 0.0399999991f)) + _1153);
    float _1192 = ((((((_367 - _1066) + ((_1094 - _367) * _844)) * _844) + _1066) * _1105) * _1167) * ((_1154 * _1099) + _1153);
    float _1201 = _283 + (-0.0399999991f);
    float _1206 = ((((((_368 - _1072) + ((_1095 - _368) * _844)) * _844) + _1072) * _1105) * _1167) * ((_1154 * ((_302 * _1201) + 0.0399999991f)) + _1153);
    float _1292;
    float _1293;
    if (((_960 < 0.00100000005f) ? 0.0f : 1.0f) != 0.0f)
    {
        float _1210 = (-0.0f) - _926;
        float _1211 = (-0.0f) - _927;
        float _1215 = rsqrt(dot(float3(1.0f, 0.0f, _1210), float3(1.0f, 0.0f, _1210)));
        float _1216 = _1215 * _1210;
        float _1220 = rsqrt(dot(float3(0.0f, 1.0f, _1211), float3(0.0f, 1.0f, _1211)));
        float _1221 = _1220 * _1211;
        float _1222 = P.Tangent.x * _1215;
        float _1223 = _1216 * P.Normal.x;
        float _1224 = _1223 + _1222;
        float _1225 = P.Tangent.y * _1215;
        float _1226 = _1216 * P.Normal.y;
        float _1227 = _1226 + _1225;
        float _1228 = P.Tangent.z * _1215;
        float _1229 = _1216 * P.Normal.z;
        float _1230 = _1229 + _1228;
        float _1231 = _1220 * _58;
        float _1232 = _1231 + 0.0f;
        float _1233 = _1221 * P.Normal.x;
        float _1234 = _1233 + _1232;
        float _1235 = _1220 * _62;
        float _1236 = _1235 + 0.0f;
        float _1237 = _1221 * P.Normal.y;
        float _1238 = _1237 + _1236;
        float _1239 = _1220 * _66;
        float _1240 = _1239 + 0.0f;
        float _1241 = _1221 * P.Normal.z;
        float _1242 = _1241 + _1240;
        float _1243 = _135 + _1010;
        float _1244 = _134 + _1011;
        float _1245 = _136 + _1012;
        float _1249 = rsqrt(dot(float3(_1243, _1244, _1245), float3(_1243, _1244, _1245)));
        float _1250 = _1243 * _1249;
        float _1251 = _1244 * _1249;
        float _1252 = _1245 * _1249;
        float _1257 = min(max(dot(float3(_1250, _1251, _1252), float3(_948, _949, _950)), 0.0f), 1.0f);
        float _1263 = _961 * 2.0f;
        float _1264 = _1263 * 0.0f;
        float _1265 = _1264 + 1.0f;
        float _1266 = _1265 * 0.25f;
        float _1267 = max(_1266, 0.00100000005f);
        float _1268 = 1.0f - _1264;
        float _1269 = _1268 * 0.25f;
        float _1270 = max(_1269, 0.00100000005f);
        float _1271 = dot(float3(_1224, _1227, _1230), float3(_1250, _1251, _1252));
        float _1274 = dot(float3(_1234, _1238, _1242), float3(_1250, _1251, _1252));
        float _1277 = _1271 * _1271;
        float _1278 = _1267 * _1267;
        float _1279 = _1277 / _1278;
        float _1280 = _1257 * _1257;
        float _1281 = _1280 + _1279;
        float _1282 = _1274 * _1274;
        float _1283 = _1270 * _1270;
        float _1284 = _1282 / _1283;
        float _1285 = _1281 + _1284;
        float _1286 = min(max(dot(float3(_135, _134, _136), float3(_1250, _1251, _1252)), 0.0f), 1.0f) * _1285;
        float _1287 = _1286 * _1286;
        _1292 = 0.0253299996f / ((_1270 * _1267) * _1287);
        _1293 = _1264;
    }
    else
    {
        _1292 = 0.0f;
        _1293 = 0.0f;
    }
    float _1297 = (abs(_1293) * 2.0f) - (_1293 * _1293);
    float _1300 = (_1297 * (-1.28495526f)) + 2.49911451f;
    float _1302 = _1300 * _366;
    float _1303 = _1300 * _367;
    float _1304 = _1300 * _368;
    float _1307 = ((_366 - _1302) * _1026) + _1302;
    float _1310 = ((_367 - _1303) * _1026) + _1303;
    float _1313 = ((_368 - _1304) * _1026) + _1304;
    float _1316 = min(max(_1093, 0.0f), 1.0f) * 0.318309963f;
    float _1319 = min(max(_1094, 0.0f), 1.0f) * 0.318309963f;
    float _1322 = min(max(_1095, 0.0f), 1.0f) * 0.318309963f;
    float _1323 = dot(float3(_1316, _1319, _1322), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1332 = (_1051 * 0.150000006f) * ((1.0f - _1297) + ((_1297 + (-0.75f)) * 0.400000006f));
    float _1338 = (((((_1323 - _1316) * 0.800000012f) + _1316) - _1307) * _1332) + _1307;
    float _1344 = (((((_1323 - _1319) * 0.800000012f) + _1319) - _1310) * _1332) + _1310;
    float _1350 = (((((_1323 - _1322) * 0.800000012f) + _1322) - _1313) * _1332) + _1313;
    float _1351 = _321 ? P.KeyEnergy.x : 3.5f;
    float _1352 = _321 ? P.KeyEnergy.y : 3.5f;
    float _1353 = _321 ? P.KeyEnergy.z : 3.5f;
    float _1354 = _345 * 0.0f;
    float _1355 = max(0.0f, _1354);
    float _1356 = _321 ? P.KeyDirection.x : (-0.383022219f);
    float _1357 = _321 ? P.KeyDirection.y : (-0.178606197f);
    float _1358 = _321 ? P.KeyDirection.z : 0.906307817f;
    float _1362 = P.Visibility.x * P.Visibility.x;
    float _1366;
    if (_321)
    {
        _1366 = ((_1362 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _1366 = _1362;
    }
    float _1368 = P.Visibility.z * P.Visibility.z;
    float _1635;
    float _1636;
    float _1637;
    float _1638;
    float _1639;
    float _1640;
    if (_1355 > 0.00100000005f)
    {
        float _1370 = dot(float3(_190, _191, _192), float3(_1356, _1357, _1358));
        float _1375 = ((_1370 * 0.5f) - _515) + 0.099999994f;
        float _1379 = min(max(_1375 * 5.0f, 0.0f), 1.0f);
        float _1383 = (_1379 * _1379) * (3.0f - (_1379 * 2.0f));
        float _1385 = _1383 * min(_1366, _1368);
        float _1391 = (_1383 * _1368) * min(max(_1375 / max(_889, 9.99999975e-05f), 0.0f), 1.0f);
        float _1394 = (_1355 * 0.318309993f) * _1366;
        float _1398 = dot(float3(_135, _134, _136), float3(_1356, _1357, _1358)) + 1.0f;
        float _1401 = min(max(_1398, 0.0f), 1.0f) * 5.0f;
        float _1403 = min(max(_1401, 0.0f), 1.0f);
        float _1404 = _1403 * _1403;
        float _1405 = _1403 * 2.0f;
        float _1406 = 3.0f - _1405;
        float _1407 = _1404 * _1406;
        float _1417 = _1385 * _1351;
        float _1421 = min(max(_1370, 0.0f), 1.0f);
        float _1422 = _1356 + _135;
        float _1423 = _1357 + _134;
        float _1424 = _1358 + _136;
        float _1425 = dot(float3(_1422, _1423, _1424), float3(_1422, _1423, _1424));
        float _1429 = min(max(_960, 0.0f), 1.0f);
        float _1431 = rsqrt(max(_1425, 9.99999975e-05f));
        float _1435 = min(max(abs(_753) + 9.99999975e-05f, 0.0f), 1.0f);
        float _1437 = (_753 + _1370) * _1431;
        float _1440 = min(max(_1398 * _1431, 0.0f), 1.0f);
        float _1442 = (_300 * _1096) + 0.0399999991f;
        float _1444 = min(max(_1437, 0.0f), 1.0f);
        float _1448 = (((_1132 * _1444) - _1444) * _1444) + 1.0f;
        float _1450 = sqrt(max(_1132, 9.99999975e-06f));
        float _1451 = 1.0f - _1450;
        float _1463 = (_1132 / ((_1448 * _1448) * 3.14159274f)) * (0.5f / ((((_1451 * _1435) + _1450) * _1421) + (((_1451 * _1421) + _1450) * _1435)));
        float _1464 = 1.0f - _1440;
        float _1465 = _1464 * _1464;
        float _1467 = (_1465 * _1465) * _1464;
        float _1471 = min(max(_1442 * 50.0f, 0.0f), 1.0f) * _1467;
        float _1472 = 1.0f - _1467;
        float _1473 = _1421 * _1385;
        float _1474 = _960 * 10.0f;
        float _1477 = min(max(_1474, 0.0f), 1.0f);
        float _1478 = _1477 * _1477;
        float _1479 = _961 * 2.0f;
        float _1480 = _1479 + (-1.0f);
        float _1481 = _1480 * 0.0f;
        float _1482 = _1481 * _1478;
        float _1483 = _1477 * 2.0f;
        float _1484 = 3.0f - _1483;
        float _1485 = _1482 * _1484;
        float _1486 = dot(float3(P.Tangent.xyz), float3(_190, _191, _192));
        float _1489 = _1486 * _1486;
        float _1490 = _1489 + 1.0f;
        float _1491 = rsqrt(_1490);
        float _1492 = P.Normal.x * _1486;
        float _1493 = P.Tangent.x - _1492;
        float _1494 = _1491 * _1493;
        float _1495 = P.Normal.y * _1486;
        float _1496 = P.Tangent.y - _1495;
        float _1497 = _1491 * _1496;
        float _1498 = P.Normal.z * _1486;
        float _1499 = P.Tangent.z - _1498;
        float _1500 = _1491 * _1499;
        float _1501 = _191 * _1500;
        float _1502 = _192 * _1497;
        float _1503 = _1501 - _1502;
        float _1504 = _192 * _1494;
        float _1505 = _190 * _1500;
        float _1506 = _1504 - _1505;
        float _1507 = _190 * _1497;
        float _1508 = _191 * _1494;
        float _1509 = _1507 - _1508;
        float _1514 = rsqrt(max(dot(float3(_1503, _1506, _1509), float3(_1503, _1506, _1509)), 9.99999975e-05f));
        float _1515 = _1514 * _1503;
        float _1516 = _1514 * _1506;
        float _1517 = _1514 * _1509;
        float _1518 = dot(float3(_1494, _1497, _1500), float3(_135, _134, _136));
        float _1521 = dot(float3(_1494, _1497, _1500), float3(_1356, _1357, _1358));
        float _1524 = dot(float3(_1515, _1516, _1517), float3(_135, _134, _136));
        float _1527 = dot(float3(_1515, _1516, _1517), float3(_1356, _1357, _1358));
        float _1532 = max((_1485 + 1.0f) * 0.25f, 0.00100000005f);
        float _1533 = 1.0f - _1485;
        float _1534 = _1533 * 0.25f;
        float _1535 = max(_1534, 0.00100000005f);
        float _1536 = 1.0f / _1532;
        float _1539 = ((_1521 + _1518) * _1431) * _1536;
        float _1540 = 1.0f / _1535;
        float _1543 = ((_1527 + _1524) * _1431) * _1540;
        float _1550 = 1.0f / max(((_1539 * _1539) + (_1437 * _1437)) + (_1543 * _1543), 9.99999975e-05f);
        float _1551 = _1532 * _1518;
        float _1552 = _1524 * _1535;
        float _1553 = _1552 * _1552;
        float _1554 = _1532 * _1521;
        float _1555 = _1527 * _1535;
        float _1556 = _1555 * _1555;
        float _1559 = min((_1431 * _1431) * _1425, 1.0f);
        float _1593 = (((_1559 * _1559) * (_1407 * 0.0625f)) * rsqrt((0.4375f / (_1440 + 0.00100000005f)) + 0.0625f)) * min(((_1550 * _1550) * ((_1536 * 0.318309873f) * _1540)) * (0.5f / max((sqrt(((_1551 * _1551) + (_1435 * _1435)) + _1553) * _1421) + (sqrt(((_1554 * _1554) + (_1421 * _1421)) + _1556) * _1435), 9.99999975e-05f)), 4096.0f);
        float _1594 = 1.0f - _1429;
        float _1607 = _1385 * _1385;
        _1635 = ((_1353 * _310) * _1394) * _1391;
        _1636 = ((_1352 * _309) * _1394) * _1391;
        _1637 = ((_1351 * _307) * _1394) * _1391;
        _1638 = (_1417 * _1355) * ((_1593 * _1429) + (((_1594 * _1473) * _1463) * (_1471 + (_1472 * ((_300 * _1176) + 0.0399999991f)))));
        _1639 = (((_1429 * ((_1607 * (_1352 - _1351)) + _1417)) * _1593) + (((((_1385 * _1352) * _1473) * _1594) * _1463) * (_1471 + (_1472 * _1442)))) * _1355;
        _1640 = (((_1429 * ((_1607 * (_1353 - _1351)) + _1417)) * _1593) + (((((_1385 * _1353) * _1473) * _1594) * _1463) * (_1471 + (_1472 * ((_300 * _1201) + 0.0399999991f))))) * _1355;
    }
    else
    {
        _1635 = 0.0f;
        _1636 = 0.0f;
        _1637 = 0.0f;
        _1638 = 0.0f;
        _1639 = 0.0f;
        _1640 = 0.0f;
    }
    float _1646 = exp2(log2(1.0f - min(max(_753, 0.0f), 1.0f)) * 4.0f);
    float _1652 = min(max((_1646 * 1.91999996f) + 0.0799999982f, 0.0f), 1.0f);
    float _1658 = min(max((_1646 * 2.39999986f) + (-0.400000006f), 0.0f), 1.0f);
    float _1667 = ((_1658 * _1658) * (3.0f - (_1658 * 2.0f))) + ((_1652 * _1652) * (3.0f - (_1652 * 2.0f)));
    float _1818 = _665 + _284;
    if (((_1818 + (-0.833299994f)) + ((1.5f - _1818) * ((_284 < 0.99000001f) ? 0.0f : 1.0f))) < 0.0f)
    {
        discard;
    }
    float _1831 = max((((((((((_845 * _281) * _843) + ((_366 * _307) * _402)) + (((_304 * 0.305577576f) * ((_894 * (_458 - _881)) + _881)) * _912)) + _1181) + ((((((_1093 - _1338) * _844) + _1338) * _1292) - _1181) * _960)) + _1637) + _1638) + min(max(min(max(_1667 * 4.35683489f, 0.0f), 3.0f), 0.0f), 10000.0f)) + (((((_740 * ((_465 - _366) + ((_469 - _465) * 0.200000003f))) + _366) * _834) * _815) * (((min(max(abs(_828 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _752) + 1.0f)), 0.0f);
    float _1834 = max((((((((((_845 * _282) * _843) + ((_367 * _309) * _402)) + (((_305 * 0.305577576f) * ((_894 * (_461 - _883)) + _883)) * _912)) + _1192) + ((((((_1094 - _1344) * _844) + _1344) * _1292) - _1192) * _960)) + _1636) + _1639) + min(max(min(max(_1667 * 1.19547498f, 0.0f), 3.0f), 0.0f), 10000.0f)) + ((((_834 * 0.533334017f) * ((_740 * ((_467 - _367) + ((_469 - _467) * 0.200000003f))) + _367)) * _815) * (((min(max(2.0f - abs(_828 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _752) + 1.0f)), 0.0f);
    float _1836 = max((((((((((_845 * _283) * _843) + ((_368 * _310) * _402)) + (((_306 * 0.305577576f) * ((_894 * (_464 - _885)) + _885)) * _912)) + _1206) + ((((((_1095 - _1350) * _844) + _1350) * _1292) - _1206) * _960)) + _1635) + _1640) + min(max(min(max(_1667 * 0.262084991f, 0.0f), 3.0f), 0.0f), 10000.0f)) + ((((_834 * 0.199999988f) * ((_740 * ((_468 - _368) + ((_469 - _468) * 0.200000003f))) + _368)) * _815) * (((min(max(2.0f - abs(_828 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _752) + 1.0f)), 0.0f);
    Result.x = min(_1831, 32256.0f);
    Result.y = min(_1834, 32256.0f);
    Result.z = min(_1836, 32256.0f);
    Result.w = 0.0f;
    return Result.rgb;
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace, DirectionalReception);
    FSurfaceChannels Channels = EvaluateChannels(P);
    SurfaceMask = PortraitSurfaceMask(Channels.Material.r);
    return EncodeSurfaceProfile(Channels);
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace, 0);
    P.Visibility.z = lerp(1, SamplePortraitVisibility(Input, false), DirectionalReception);
    float3 Color = scenePass.surfaceLayerPass == SurfaceLayerBase ? 0 : EvaluateBody(P);
    if (scenePass.surfaceLayerPass != SurfaceLayerColor)
    {
        Color += EvaluateSurfaceLighting(Input, EvaluateChannels(P), EvaluateAnisotropy(P));
    }
    return SurfaceOutput(ApplySurfaceFog(Input, Color), 1);
}
