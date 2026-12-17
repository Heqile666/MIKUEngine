// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCaster.hlsli"
// Generated from DXIL. See the material program manifest for stage and resource bindings.
Texture2D BaseColorMap; // @default(baseColor)
Texture2D SurfaceMasks; // @default(black)
Texture2D DetailNoise; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D ColorRamp; // @default(black)
Texture2D NormalMap; // @default(normal)
Texture2D DitherNoise; // @default(black)
Texture2D BlueMask; // @default(black)
Texture2D HighlightMatCap; // @default(black)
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

float GetMaterialCoverage(VertexOutput Input)
{
    return PortraitCasterCoverage(Input, BaseColorMap);
}

// GetMaterialCoverage supplies the directional alpha test on its own.
void ShadowDepthPSMain(VertexOutput Input)
{
    if (!IsPortraitDirectionalCaster()) { SampleSurface(Input); }
}

FSurfaceChannels EvaluateChannels(FPortraitInputs P)
{
    FSurfaceChannels G = (FSurfaceChannels)0;
    float _56 = P.Screen.x * 0.0f;
    float _57 = P.Screen.y * 0.0f;
    float _58 = _57 + _56;
    float _59 = P.Screen.z * 0.0f;
    float _60 = _59 + _58;
    float _65 = _60 + P.RelativePosition.y;
    float _67 = _60 + P.RelativePosition.z;
    float _68 = _60 + 1.0f;
    float _70 = _65 / _68;
    float _71 = _67 / _68;
    float _72 = (P.FaceSign.x > 0.0f) ? 1.0f : (-1.0f);
    float4 _83 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _90 = (_83.x * 2.0f) + (-1.0f);
    float _92 = (_83.y * 2.0f) + (-1.0f);
    float _100 = sqrt(min(max(1.0f - dot(float2(_90, _92), float2(_90, _92)), 0.0f), 1.0f));
    float _105 = rsqrt(dot(float3(_90, _92, _100), float3(_90, _92, _100)));
    float _106 = _105 * _90;
    float _107 = _105 * _92;
    float _108 = _105 * _100;
    float _115 = mad(_108, P.Normal.x, mad(_107, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _106 * P.Tangent.x));
    float _122 = mad(_108, P.Normal.y, mad(_107, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _106 * P.Tangent.y));
    float _129 = mad(_108, P.Normal.z, mad(_107, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _106 * P.Tangent.z));
    float _133 = rsqrt(dot(float3(_115, _122, _129), float3(_115, _122, _129)));
    float _138 = P.Animation.z * 0.000138888892f;
    float _141 = frac(abs(_138));
    float _142 = (-0.0f) - _138;
    float _145 = (-0.0f) - _141;
    float _146 = (_138 >= _142) ? _141 : _145;
    float _147 = _146 * (-7200.0f);
    float _149 = _147 * 0.5f;
    float _151 = _72 + 1.0f;
    float _152 = _151 * 0.5f;
    float _153 = _152 * 0.0f;
    float _157 = ddx_coarse(P.UVPair.z);
    float _161 = ddx_coarse(P.UVPair.w);
    float _165 = ddy_coarse(P.UVPair.z);
    float _169 = ddy_coarse(P.UVPair.w);
    float _254;
    float _255;
    if (max(_153, _153) > 0.5f)
    {
        float _175 = ddx_coarse(P.RelativePosition.x);
        float _177 = ddx_coarse(P.RelativePosition.y);
        float _179 = ddx_coarse(P.RelativePosition.z);
        float _180 = ddy_coarse(P.RelativePosition.x);
        float _181 = ddy_coarse(P.RelativePosition.y);
        float _182 = ddy_coarse(P.RelativePosition.z);
        float _183 = dot(float2(_157, _161), float2(_157, _161));
        float _186 = dot(float2(_165, _169), float2(_165, _169));
        float _190 = max(max(_183, _186), 9.99999968e-21f);
        float _200 = _190 * max(max(dot(float3(_175, _177, _179), float3(_175, _177, _179)), dot(float3(_180, _181, _182), float3(_180, _181, _182))), 9.99999968e-21f);
        float _201 = _157 * _169;
        float _202 = _161 * _165;
        float _203 = _201 - _202;
        float _204 = _157 * _180;
        float _205 = _165 * _175;
        float _206 = _204 - _205;
        float _207 = _157 * _181;
        float _208 = _165 * _177;
        float _209 = _207 - _208;
        float _210 = _157 * _182;
        float _211 = _165 * _179;
        float _212 = _210 - _211;
        float _213 = dot(float3(_206, _209, _212), float3(_206, _209, _212));
        float _216 = _190 * _190;
        float _217 = _216 * 9.99999996e-13f;
        float _219 = _183 * _186;
        float _223 = rsqrt(max(_219, _217)) * abs(_203);
        float _224 = _223 + (-0.00499999989f);
        float _226 = _224 * 40.0000038f;
        float _229 = min(max(_226, 0.0f), 1.0f);
        float _230 = _200 * 1.00000001e-10f;
        float _232 = _213 - _230;
        float _233 = _200 * 9.89999993e-09f;
        float _235 = _232 / _233;
        float _237 = min(max(_235, 0.0f), 1.0f);
        float _238 = _229 * _237;
        float _239 = _238 * _238;
        float _242 = ((_203 >= 0.0f) ? (-1.0f) : 1.0f) * _212;
        float _243 = _200 * 9.99999996e-13f;
        float _246 = _242 * rsqrt(max(_213, _243));
        float _247 = _237 * 2.0f;
        float _248 = 3.0f - _247;
        float _250 = _229 * 2.0f;
        float _251 = 3.0f - _250;
        float _252 = _251 * _248;
        float _253 = _239 * _252;
        _254 = _246;
        _255 = _253;
    }
    else
    {
        _254 = 0.0f;
        _255 = 0.0f;
    }
    bool _256 = _153 > 0.5f;
    float _636;
    float _637;
    float _638;
    if (_256)
    {
        float _263 = ((_254 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_255, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _267 = P.UVPair.w * (-2.0f);
        float _269 = _267 * _263;
        float _270 = P.UVPair.w + _269;
        float _272 = P.UVPair.z * 2.0f;
        float _273 = _272 * 60.0f;
        float _275 = _149 * 0.25f;
        float _277 = _270 * 40.0f;
        float _279 = _275 + _277;
        float _280 = floor(_273);
        float _281 = floor(_279);
        float _282 = _279 - _281;
        float _283 = _280 * 123.449997f;
        float _285 = frac(_283);
        float _286 = _281 * 345.559998f;
        float _288 = frac(_286);
        float _289 = _285 + 34.5600014f;
        float _291 = _288 + 34.5600014f;
        float _292 = dot(float2(_285, _288), float2(_289, _291));
        float _295 = _285 + _292;
        float _296 = _288 + _292;
        float _297 = _295 * _296;
        float _298 = frac(_297);
        float _302 = dot(float2(_285, _288), float2(_285 + 39.5600014f, _288 + 39.5600014f));
        float _305 = _146 * (-360.0f);
        float _316 = min(max(min(max(cos(frac((_302 + _285) * (_302 + _288)) * _305), 0.0f), 1.0f), 0.0f), 1.0f);
        float _320 = (_316 * _316) * (3.0f - (_316 * 2.0f));
        float _321 = _298 * 6.28310013f;
        float _323 = _149 + _321;
        float _325 = sin(_323) * 0.5f;
        float _326 = _323 + _325;
        float _328 = _323 + sin(_326);
        float _329 = sin(_328);
        float _330 = _273 - _280;
        float _331 = _330 + (-0.5f);
        float _333 = _270 * 30.0f;
        float _336 = sin(_333) * 0.5f;
        float _337 = _298 + (-0.5f);
        float _339 = abs(_337) * 0.800000012f;
        float _341 = 0.400000006f - _339;
        float _343 = _336 * _341;
        float _344 = _331 - _343;
        float _345 = _344 * _344;
        float _346 = _329 * 0.430000007f;
        float _348 = _345 - _346;
        float _349 = _282 + (-0.5f);
        float _350 = _349 - _348;
        float _351 = _344 * 0.5f;
        float _361 = min(max((sqrt((_350 * _350) + (_351 * _351)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _362 = _348 + 0.5f;
        float _363 = _282 / _362;
        float _365 = min(max(_363, 0.0f), 1.0f);
        float _366 = _350 * (-20.0f);
        float _369 = min(max(_366, 0.0f), 1.0f);
        float _371 = abs(_351) + (-0.0500000007f);
        float _372 = _371 * (-25.0f);
        float _375 = min(max(_372, 0.0f), 1.0f);
        float _376 = _365 * _369;
        float _377 = _376 * _375;
        float _378 = _377 * _377;
        float _379 = _263 * 11.3400002f;
        float _381 = 5.67000008f - _379;
        float _383 = _270 + _381;
        float _384 = P.UVPair.z + 5.67000008f;
        float _385 = _384 * 2.0f;
        float _386 = _385 * 60.0f;
        float _387 = _383 * 40.0f;
        float _388 = _275 + _387;
        float _389 = floor(_386);
        float _390 = floor(_388);
        float _391 = _388 - _390;
        float _392 = _389 * 123.449997f;
        float _393 = frac(_392);
        float _394 = _390 * 345.559998f;
        float _395 = frac(_394);
        float _396 = _393 + 34.5600014f;
        float _397 = _395 + 34.5600014f;
        float _398 = dot(float2(_393, _395), float2(_396, _397));
        float _401 = _393 + _398;
        float _402 = _395 + _398;
        float _403 = _401 * _402;
        float _404 = frac(_403);
        float _407 = dot(float2(_393, _395), float2(_393 + 39.5600014f, _395 + 39.5600014f));
        float _419 = min(max(min(max(cos(frac((_407 + _393) * (_407 + _395)) * _305), 0.0f), 1.0f), 0.0f), 1.0f);
        float _423 = (_419 * _419) * (3.0f - (_419 * 2.0f));
        float _424 = _404 * 6.28310013f;
        float _425 = _149 + _424;
        float _427 = sin(_425) * 0.5f;
        float _428 = _425 + _427;
        float _430 = _425 + sin(_428);
        float _431 = sin(_430);
        float _432 = _386 - _389;
        float _433 = _432 + (-0.5f);
        float _434 = _383 * 30.0f;
        float _436 = sin(_434) * 0.5f;
        float _437 = _404 + (-0.5f);
        float _439 = abs(_437) * 0.800000012f;
        float _440 = 0.400000006f - _439;
        float _441 = _436 * _440;
        float _442 = _433 - _441;
        float _443 = _442 * _442;
        float _444 = _431 * 0.430000007f;
        float _445 = _443 - _444;
        float _446 = _391 + (-0.5f);
        float _447 = _446 - _445;
        float _448 = _442 * 0.5f;
        float _456 = min(max((sqrt((_447 * _447) + (_448 * _448)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _457 = _445 + 0.5f;
        float _458 = _391 / _457;
        float _460 = min(max(_458, 0.0f), 1.0f);
        float _461 = _447 * (-20.0f);
        float _463 = min(max(_461, 0.0f), 1.0f);
        float _465 = abs(_448) + (-0.0500000007f);
        float _466 = _465 * (-25.0f);
        float _468 = min(max(_466, 0.0f), 1.0f);
        float _469 = _460 * _463;
        float _470 = _469 * _468;
        float _471 = _470 * _470;
        float _472 = _263 * 24.6800003f;
        float _474 = 12.3400002f - _472;
        float _476 = _270 + _474;
        float _477 = P.UVPair.z + 12.3400002f;
        float _478 = _477 * 2.0f;
        float _479 = _478 * 60.0f;
        float _480 = _476 * 40.0f;
        float _481 = _275 + _480;
        float _482 = floor(_479);
        float _483 = floor(_481);
        float _484 = _481 - _483;
        float _485 = _482 * 123.449997f;
        float _486 = frac(_485);
        float _487 = _483 * 345.559998f;
        float _488 = frac(_487);
        float _489 = _486 + 34.5600014f;
        float _490 = _488 + 34.5600014f;
        float _491 = dot(float2(_486, _488), float2(_489, _490));
        float _494 = _486 + _491;
        float _495 = _488 + _491;
        float _496 = _494 * _495;
        float _497 = frac(_496);
        float _500 = dot(float2(_486, _488), float2(_486 + 39.5600014f, _488 + 39.5600014f));
        float _512 = min(max(min(max(cos(frac((_500 + _486) * (_500 + _488)) * _305), 0.0f), 1.0f), 0.0f), 1.0f);
        float _516 = (_512 * _512) * (3.0f - (_512 * 2.0f));
        float _517 = _497 * 6.28310013f;
        float _518 = _149 + _517;
        float _520 = sin(_518) * 0.5f;
        float _521 = _518 + _520;
        float _523 = _518 + sin(_521);
        float _524 = sin(_523);
        float _525 = _479 - _482;
        float _526 = _525 + (-0.5f);
        float _527 = _476 * 30.0f;
        float _529 = sin(_527) * 0.5f;
        float _530 = _497 + (-0.5f);
        float _532 = abs(_530) * 0.800000012f;
        float _533 = 0.400000006f - _532;
        float _534 = _529 * _533;
        float _535 = _526 - _534;
        float _536 = _535 * _535;
        float _537 = _524 * 0.430000007f;
        float _538 = _536 - _537;
        float _539 = _484 + (-0.5f);
        float _540 = _539 - _538;
        float _541 = _535 * 0.5f;
        float _549 = min(max((sqrt((_540 * _540) + (_541 * _541)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _550 = _538 + 0.5f;
        float _551 = _484 / _550;
        float _553 = min(max(_551, 0.0f), 1.0f);
        float _554 = _540 * (-20.0f);
        float _556 = min(max(_554, 0.0f), 1.0f);
        float _558 = abs(_541) + (-0.0500000007f);
        float _559 = _558 * (-25.0f);
        float _561 = min(max(_559, 0.0f), 1.0f);
        float _562 = _553 * _556;
        float _563 = _562 * _561;
        float _564 = _563 * _563;
        float _597 = (((((((3.0f - (_460 * 2.0f)) * _423) * (3.0f - (_463 * 2.0f))) * (3.0f - (_468 * 2.0f))) * _471) + (((((3.0f - (_365 * 2.0f)) * _320) * (3.0f - (_369 * 2.0f))) * (3.0f - (_375 * 2.0f))) * _378)) + (((((3.0f - (_553 * 2.0f)) * _516) * (3.0f - (_556 * 2.0f))) * (3.0f - (_561 * 2.0f))) * _564)) * 0.5f;
        float _626 = (((((_361 * _361) * _320) * (3.0f - (_361 * 2.0f))) * min(max(_329 * (-2.0f), 0.0f), 1.0f)) + ((((_456 * _456) * _423) * (3.0f - (_456 * 2.0f))) * min(max(_431 * (-2.0f), 0.0f), 1.0f))) + ((((_549 * _549) * _516) * (3.0f - (_549 * 2.0f))) * min(max(_524 * (-2.0f), 0.0f), 1.0f));
        float _634 = min(max(_597, 0.0f), 1.0f) * 0.600000024f;
        _636 = _634;
        _637 = min(max(_626, 0.0f), 1.0f);
        _638 = min(max(_626 + _597, 0.0f), 1.0f);
    }
    else
    {
        _636 = 0.0f;
        _637 = 0.0f;
        _638 = 0.0f;
    }
    bool _642 = _153 != 0.0f;
    float _820;
    if (_642)
    {
        float _646 = P.UVPair.z * 300.0f;
        float _649 = P.UVPair.w * 250.0f;
        float _651 = floor(_646);
        float _652 = floor(_649);
        float _653 = frac(_646);
        float _654 = frac(_649);
        float _655 = _653 + (-0.5f);
        float _657 = min(_655 * _655, 0.100000001f);
        float _660 = (_653 < 0.5f) ? (-1.0f) : 1.0f;
        float _662 = (_654 < 0.5f) ? (-1.0f) : 1.0f;
        float _664 = frac(_651 * 123.449997f);
        float _666 = frac(_652 * 345.559998f);
        float _667 = _664 + 34.5600014f;
        float _668 = _666 + 34.5600014f;
        float _669 = dot(float2(_664, _666), float2(_667, _668));
        float _675 = frac((_669 + _664) * (_669 + _666));
        float _676 = _675 * _675;
        float _681 = frac(_675 * 123.0f) - (_675 * _657);
        float _682 = _653 - _675;
        float _683 = _654 - _681;
        float _684 = dot(float2(_682, _683), float2(_682, _683));
        float _687 = mad(_676, 0.107999995f, 0.108000003f);
        float _704 = ((((frac((_676 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_684 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_684 - (_687 * _687)) : 10000.0f;
        float _708 = frac((_660 + _651) * 123.449997f);
        float _709 = _708 + 34.5600014f;
        float _710 = dot(float2(_708, _666), float2(_709, _668));
        float _716 = frac((_710 + _708) * (_710 + _666));
        float _717 = _716 * _716;
        float _721 = frac(_716 * 123.0f) - (_716 * _657);
        float _722 = _716 + _660;
        float _723 = _653 - _722;
        float _724 = _654 - _721;
        float _725 = dot(float2(_723, _724), float2(_723, _724));
        float _728 = mad(_717, 0.107999995f, 0.108000003f);
        float _740 = ((((frac((_717 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_725 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_725 - (_728 * _728)) : 10000.0f;
        float _743 = frac((_662 + _652) * 345.559998f);
        float _744 = _743 + 34.5600014f;
        float _745 = dot(float2(_664, _743), float2(_667, _744));
        float _751 = frac((_745 + _664) * (_745 + _743));
        float _752 = _751 * _751;
        float _757 = (frac(_751 * 123.0f) - (_751 * _657)) + _662;
        float _758 = _653 - _751;
        float _759 = _654 - _757;
        float _760 = dot(float2(_758, _759), float2(_758, _759));
        float _763 = mad(_752, 0.107999995f, 0.108000003f);
        float _775 = ((((frac((_752 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_760 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_760 - (_763 * _763)) : 10000.0f;
        float _776 = dot(float2(_708, _743), float2(_709, _744));
        float _782 = frac((_776 + _708) * (_776 + _743));
        float _783 = _782 * _782;
        float _784 = _782 + _660;
        float _789 = (frac(_782 * 123.0f) - (_782 * _657)) + _662;
        float _790 = _653 - _784;
        float _791 = _654 - _789;
        float _792 = dot(float2(_790, _791), float2(_790, _791));
        float _795 = mad(_783, 0.107999995f, 0.108000003f);
        float _807 = ((((frac((_783 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_792 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_792 - (_795 * _795)) : 10000.0f;
        bool _808 = _740 < _704;
        float _809 = _808 ? _740 : _704;
        bool _810 = _775 < _809;
        float _811 = _810 ? _775 : _809;
        bool _812 = _807 < _811;
        bool _813 = _810 || _812;
        float _816 = _813 ? (_812 ? _783 : _752) : (_808 ? _717 : _676);
        float frontier_phi_6_5_ladder;
        if (!((_812 ? _807 : _811) >= 9999.0f))
        {
            float _854 = _653 - (_813 ? (_812 ? _784 : _751) : (_808 ? _722 : _675));
            float _855 = _654 - (_813 ? (_812 ? _789 : _757) : (_808 ? _721 : _681));
            float _865 = min(max((sqrt((_854 * _854) + (_855 * _855)) - mad(_816, 0.107999995f, 0.108000003f)) * (-5.20833349f), 0.0f), 1.0f);
            float _873 = min(max(((_865 * _865) * 20.0f) * (3.0f - (_865 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_6_5_ladder = min(max(((_873 * _873) * (3.0f - (_873 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _816) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_6_5_ladder = 0.0f;
        }
        _820 = frontier_phi_6_5_ladder;
    }
    else
    {
        _820 = 0.0f;
    }
    float4 _829 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _831 = _829.x;
    float _832 = _829.y;
    float _833 = _829.z;
    float4 _841 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _846 = max(_841.y, 0.00700000022f);
    float _907;
    if (_256)
    {
        _907 = DetailNoise.SampleGrad(anisotropicWrap, float2(P.UVPair.z * 15.0f, P.UVPair.w * 12.0f), float2(_157 * 15.0f, _161 * 12.0f), float2(_165 * 15.0f, _169 * 12.0f)).z;
    }
    else
    {
        _907 = 0.0f;
    }
    float _911 = min(max(min(max(_841.x, 0.0f), 1.0f), 0.0f), 1.0f);
    float _1057;
    float _1058;
    float _1059;
    float _1060;
    if (_642)
    {
        float4 _919 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _922 = _919.y;
        float _923 = _919.z;
        float _925 = _922 * _638;
        float _928 = (max(_907, 0.600000024f) * _907) * _919.w;
        float _933 = min(max((1.0f - _925) * _820, 0.0f), 1.0f) * _919.x;
        float _938 = min(max(((_925 + _923) + _928) + _933, 0.0f), 1.0f);
        float _939 = _922 * _636;
        float _945 = (min(max(_922 * _637, 0.0f), 1.0f) * (0.100000001f - _939)) + _939;
        float _950 = ((0.100000001f - _945) * min(max(_933, 0.0f), 1.0f)) + _945;
        float _956 = ((0.644999981f - _950) * min(max(_923, 0.0f), 1.0f)) + _950;
        float _972 = (1.0f - min(dot(float3(_831, _832, _833), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _956) * min(max(_928, 0.0f), 1.0f)) + _956, 0.0f), 1.0f);
        float _976 = ((_938 * 1.20000005f) * _972) + 1.0f;
        float _977 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_831, _832, _833));
        float _984 = 1.0f - min(_972, _938);
        float _986 = min(max(_846, 0.0f), 1.0f);
        float _987 = _911 * 0.0250000004f;
        float _1000 = min(_986, max(_987 + 0.0549999997f, ((0.680000007f - (_911 * 0.0599999987f)) + (_986 * 0.180000007f)) * _986));
        float _1009 = max((0.180000007f - (_911 * 0.0399999991f)) + (_986 * 0.0799999982f), _987 + 0.075000003f);
        float _1019 = min(max((((_911 * 0.100000001f) + (-0.720000029f)) + _986) * (3.5999999f - (_911 * 0.800000012f)), 0.0f), 1.0f);
        float _1037 = min(min(max((((_1009 - _1000) + (((_1019 * _1019) * ((_986 * (0.779999971f - (_911 * 0.159999996f))) - _1009)) * (3.0f - (_1019 * 2.0f)))) * _938) + _1000, 0.0f), 1.0f), _986);
        _1057 = ((_976 * (_831 - _977)) + _977) * _984;
        _1058 = ((_976 * (_832 - _977)) + _977) * _984;
        _1059 = ((_976 * (_833 - _977)) + _977) * _984;
        _1060 = (((0.219999999f - _1037) - (max(_911, 0.0f) * 0.159999996f)) * _933) + _1037;
    }
    else
    {
        _1057 = _831;
        _1058 = _832;
        _1059 = _833;
        _1060 = _846;
    }
    float4 _1074 = ColorRamp.SampleLevel(anisotropicClamp, float2(0.5f, min(max(1.85000002f - (((_71 + 115.599625f) + mad(_70, -0.0f, 0.0f)) * 0.0122836614f), 0.0f), 1.0f)), -1.0f);
    float _1081 = min(max(_1074.x * _1057, 0.0f), 1.0f);
    float _1084 = min(max(_1074.y * _1058, 0.0f), 1.0f);
    float _1087 = min(max(_1074.z * _1059, 0.0f), 1.0f);
    float _1089 = min(max(_841.z, 0.0f), 1.0f);
    float _1100 = dot(float3(((_1081 + (-0.0399999991f)) * _911) + 0.0399999991f, ((_1084 + (-0.0399999991f)) * _911) + 0.0399999991f, ((_1087 + (-0.0399999991f)) * _911) + 0.0399999991f), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1103 = _72 * 0.5f;
    G.NormalBloom.x = ((_115 * _1103) * _133) + 0.5f;
    G.NormalBloom.y = ((_122 * _1103) * _133) + 0.5f;
    G.NormalBloom.z = ((_129 * _1103) * _133) + 0.5f;
    G.NormalBloom.w = 0.500351548f;
    G.Material.x = _911;
    G.Material.y = 0.0625f;
    G.Material.z = min(max(_1060, 0.0f), 1.0f);
    G.Material.w = 0.109803922f;
    G.Albedo.x = _1081;
    G.Albedo.y = _1084;
    G.Albedo.z = _1087;
    G.Albedo.w = max(_1089, (((_1100 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_1100 * 4.79510021f)) + (((_1100 * 2.04040003f) + (-0.332399994f)) * _1089)) * _1089)) * _1089);
    return G;
}

float4 EvaluateAnisotropy(FPortraitInputs P)
{
    float4 Result = 0;
    float _42 = (P.FaceSign.x > 0.0f) ? 1.0f : (-1.0f);
    float4 _54 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _61 = (_54.x * 2.0f) + (-1.0f);
    float _63 = (_54.y * 2.0f) + (-1.0f);
    float _71 = sqrt(min(max(1.0f - dot(float2(_61, _63), float2(_61, _63)), 0.0f), 1.0f));
    float _76 = rsqrt(dot(float3(_61, _63, _71), float3(_61, _63, _71)));
    float _77 = _76 * _61;
    float _78 = _76 * _63;
    float _79 = _76 * _71;
    float _86 = mad(_79, P.Normal.x, mad(_78, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _77 * P.Tangent.x));
    float _93 = mad(_79, P.Normal.y, mad(_78, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _77 * P.Tangent.y));
    float _100 = mad(_79, P.Normal.z, mad(_78, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _77 * P.Tangent.z));
    float _104 = rsqrt(dot(float3(_86, _93, _100), float3(_86, _93, _100)));
    float _106 = (_86 * _42) * _104;
    float _108 = (_93 * _42) * _104;
    float _110 = (_100 * _42) * _104;
    float _114 = rsqrt(dot(float3(P.Tangent.xyz), float3(P.Tangent.xyz)));
    float _115 = _114 * P.Tangent.x;
    float _116 = _114 * P.Tangent.y;
    float _117 = _114 * P.Tangent.z;
    float _120 = (_117 * _108) - (_116 * _110);
    float _123 = (_115 * _110) - (_117 * _106);
    float _126 = (_116 * _106) - (_115 * _108);
    float _129 = (_123 * _110) - (_126 * _108);
    float _132 = (_126 * _106) - (_120 * _110);
    float _135 = (_120 * _108) - (_123 * _106);
    float _140 = rsqrt(dot(float3(_129, _132, _135), float3(_129, _132, _135))) * 0.5f;
    Result.x = (_129 * _140) + 0.5f;
    Result.y = (_132 * _140) + 0.5f;
    Result.z = (_135 * _140) + 0.5f;
    Result.w = 0.5f;
    return Result;
}

float3 EvaluateBody(FPortraitInputs P)
{
    float4 Result = 0;
    float _64 = 1.0f / P.Screen.w;
    float _66 = P.Tangent.z * P.Normal.y;
    float _67 = P.Tangent.y * P.Normal.z;
    float _68 = _66 - _67;
    float _69 = P.Normal.w * _68;
    float _70 = P.Tangent.x * P.Normal.z;
    float _71 = P.Tangent.z * P.Normal.x;
    float _72 = _70 - _71;
    float _73 = P.Normal.w * _72;
    float _74 = P.Tangent.y * P.Normal.x;
    float _75 = P.Tangent.x * P.Normal.y;
    float _76 = _74 - _75;
    float _77 = _76 * P.Normal.w;
    float _91 = P.Screen.x * 0.0f;
    float _92 = P.Screen.y * 0.0f;
    float _93 = _92 + _91;
    float _94 = P.Screen.z * 0.0f;
    float _95 = _94 + _93;
    float _100 = _95 + P.RelativePosition.x;
    float _102 = _95 + P.RelativePosition.y;
    float _104 = _95 + P.RelativePosition.z;
    float _105 = _95 + 1.0f;
    float _106 = _100 / _105;
    float _107 = _102 / _105;
    float _108 = _104 / _105;
    float _115 = (-0.0f) - _106;
    float _117 = (-0.0f) - _107;
    float _118 = (-0.0f) - _108;
    float _124 = rsqrt(dot(float3(_115, _117, _118), float3(_115, _117, _118)));
    float _129 = P.Projection.w * 0.0f;
    bool _130 = _129 >= 1.0f;
    float _143;
    float _144;
    float _145;
    if (_130)
    {
        float _135 = (-0.0f) - P.ViewForward.x;
        float _137 = (-0.0f) - P.ViewForward.y;
        float _139 = (-0.0f) - P.ViewForward.z;
        _143 = _137;
        _144 = _135;
        _145 = _139;
    }
    else
    {
        float _140 = _124 * _115;
        float _141 = _124 * _117;
        float _142 = _124 * _118;
        _143 = _141;
        _144 = _140;
        _145 = _142;
    }
    float _146 = (P.FaceSign.x > 0.0f) ? 1.0f : (-1.0f);
    float4 _157 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _162 = _157.x * 2.0f;
    float _164 = _162 + (-1.0f);
    float _165 = _157.y * 2.0f;
    float _166 = _165 + (-1.0f);
    float _170 = 1.0f - dot(float2(_164, _166), float2(_164, _166));
    float _173 = sqrt(min(max(_170, 0.0f), 1.0f));
    float _177 = rsqrt(dot(float3(_164, _166, _173), float3(_164, _166, _173)));
    float _178 = _164 * _177;
    float _179 = _166 * _177;
    float _180 = _173 * _177;
    float _181 = P.Tangent.x * _178;
    float _182 = _179 * _69;
    float _183 = _182 + _181;
    float _184 = _180 * P.Normal.x;
    float _185 = _184 + _183;
    float _186 = P.Tangent.y * _178;
    float _187 = _179 * _73;
    float _188 = _187 + _186;
    float _189 = _180 * P.Normal.y;
    float _190 = _189 + _188;
    float _191 = P.Tangent.z * _178;
    float _192 = _179 * _77;
    float _193 = _192 + _191;
    float _194 = _180 * P.Normal.z;
    float _195 = _194 + _193;
    float _199 = rsqrt(dot(float3(_185, _190, _195), float3(_185, _190, _195)));
    float _200 = _146 * _185;
    float _201 = _200 * _199;
    float _202 = _146 * _190;
    float _203 = _202 * _199;
    float _204 = _146 * _195;
    float _205 = _204 * _199;
    float _210 = P.Model1.z * 0.00999999978f;
    float _220 = min(max((min(max(_210 + (-0.25f), 0.0f), 1.0f) + (-0.25f)) * 1.33333337f, 0.0f), 1.0f);
    float _221 = _201 * _203;
    float _222 = _203 * _205;
    float _223 = _205 * _205;
    float _224 = _205 * _201;
    float _227 = (_201 * _201) - (_203 * _203);
    float _242 = _227 * 0.0175211839f;
    float _247 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_221, _222, _223, _224)) + _242) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_201, _203, _205, 1.0f))) * 1.10589826f;
    float _264 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_221, _222, _223, _224)) + _242) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_201, _203, _205, 1.0f))) * 1.20000005f;
    float _283 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_221, _222, _223, _224)) + (_227 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_201, _203, _205, 1.0f))) * 1.07552326f;
    float _289 = P.Animation.z * 0.000138888892f;
    float _292 = frac(abs(_289));
    float _293 = (-0.0f) - _289;
    float _295 = (-0.0f) - _292;
    float _297 = ((_289 >= _293) ? _292 : _295) * (-7200.0f);
    float _299 = _297 * 0.5f;
    float _301 = _146 + 1.0f;
    float _302 = _301 * 0.5f;
    float _303 = _302 * 0.0f;
    float _307 = ddx_coarse(P.UVPair.z);
    float _311 = ddx_coarse(P.UVPair.w);
    float _315 = ddy_coarse(P.UVPair.z);
    float _319 = ddy_coarse(P.UVPair.w);
    float _404;
    float _405;
    if (max(_303, _303) > 0.5f)
    {
        float _325 = ddx_coarse(P.RelativePosition.x);
        float _327 = ddx_coarse(P.RelativePosition.y);
        float _329 = ddx_coarse(P.RelativePosition.z);
        float _330 = ddy_coarse(P.RelativePosition.x);
        float _331 = ddy_coarse(P.RelativePosition.y);
        float _332 = ddy_coarse(P.RelativePosition.z);
        float _333 = dot(float2(_307, _311), float2(_307, _311));
        float _336 = dot(float2(_315, _319), float2(_315, _319));
        float _340 = max(max(_333, _336), 9.99999968e-21f);
        float _350 = _340 * max(max(dot(float3(_325, _327, _329), float3(_325, _327, _329)), dot(float3(_330, _331, _332), float3(_330, _331, _332))), 9.99999968e-21f);
        float _351 = _307 * _319;
        float _352 = _311 * _315;
        float _353 = _351 - _352;
        float _354 = _307 * _330;
        float _355 = _315 * _325;
        float _356 = _354 - _355;
        float _357 = _307 * _331;
        float _358 = _315 * _327;
        float _359 = _357 - _358;
        float _360 = _307 * _332;
        float _361 = _315 * _329;
        float _362 = _360 - _361;
        float _363 = dot(float3(_356, _359, _362), float3(_356, _359, _362));
        float _366 = _340 * _340;
        float _367 = _366 * 9.99999996e-13f;
        float _369 = _333 * _336;
        float _373 = rsqrt(max(_369, _367)) * abs(_353);
        float _374 = _373 + (-0.00499999989f);
        float _376 = _374 * 40.0000038f;
        float _379 = min(max(_376, 0.0f), 1.0f);
        float _380 = _350 * 1.00000001e-10f;
        float _382 = _363 - _380;
        float _383 = _350 * 9.89999993e-09f;
        float _385 = _382 / _383;
        float _387 = min(max(_385, 0.0f), 1.0f);
        float _388 = _379 * _387;
        float _389 = _388 * _388;
        float _392 = ((_353 >= 0.0f) ? (-1.0f) : 1.0f) * _362;
        float _393 = _350 * 9.99999996e-13f;
        float _396 = _392 * rsqrt(max(_363, _393));
        float _397 = _387 * 2.0f;
        float _398 = 3.0f - _397;
        float _400 = _379 * 2.0f;
        float _401 = 3.0f - _400;
        float _402 = _401 * _398;
        float _403 = _389 * _402;
        _404 = _396;
        _405 = _403;
    }
    else
    {
        _404 = 0.0f;
        _405 = 0.0f;
    }
    bool _406 = _303 > 0.5f;
    float _881;
    float _882;
    float _883;
    float _884;
    float _885;
    float _886;
    if (_406)
    {
        float _413 = ((_404 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_405, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _417 = P.UVPair.w * (-2.0f);
        float _419 = _417 * _413;
        float _420 = P.UVPair.w + _419;
        float _422 = P.UVPair.z * 2.0f;
        float _423 = _422 * 60.0f;
        float _425 = _299 * 0.25f;
        float _427 = _420 * 40.0f;
        float _429 = _425 + _427;
        float _430 = floor(_423);
        float _431 = floor(_429);
        float _432 = _429 - _431;
        float _433 = _430 * 123.449997f;
        float _435 = frac(_433);
        float _436 = _431 * 345.559998f;
        float _438 = frac(_436);
        float _439 = _435 + 34.5600014f;
        float _441 = _438 + 34.5600014f;
        float _442 = dot(float2(_435, _438), float2(_439, _441));
        float _445 = _435 + _442;
        float _446 = _438 + _442;
        float _447 = _445 * _446;
        float _448 = frac(_447);
        float _449 = _435 + 39.5600014f;
        float _451 = _438 + 39.5600014f;
        float _452 = dot(float2(_435, _438), float2(_449, _451));
        float _455 = _299 * 0.100000001f;
        float _457 = _435 + _452;
        float _458 = _438 + _452;
        float _459 = _457 * _458;
        float _461 = _455 * frac(_459);
        float _466 = min(max(min(max(cos(_461), 0.0f), 1.0f), 0.0f), 1.0f);
        float _467 = _466 * _466;
        float _468 = _466 * 2.0f;
        float _469 = 3.0f - _468;
        float _470 = _467 * _469;
        float _471 = _448 * 6.28310013f;
        float _473 = _299 + _471;
        float _475 = sin(_473) * 0.5f;
        float _476 = _473 + _475;
        float _478 = _473 + sin(_476);
        float _479 = sin(_478);
        float _480 = _423 - _430;
        float _481 = _480 + (-0.5f);
        float _483 = _420 * 30.0f;
        float _486 = sin(_483) * 0.5f;
        float _487 = _448 + (-0.5f);
        float _489 = abs(_487) * 0.800000012f;
        float _491 = 0.400000006f - _489;
        float _493 = _486 * _491;
        float _494 = _481 - _493;
        float _495 = _494 * _494;
        float _496 = _479 * 0.430000007f;
        float _498 = _495 - _496;
        float _499 = _432 + (-0.5f);
        float _500 = _499 - _498;
        float _501 = _494 * 0.5f;
        float _502 = _500 * _500;
        float _503 = _501 * _501;
        float _504 = _503 + _502;
        float _506 = sqrt(_504) + (-0.0500000007f);
        float _508 = _506 * (-49.9999962f);
        float _511 = min(max(_508, 0.0f), 1.0f);
        float _512 = _498 + 0.5f;
        float _513 = _432 / _512;
        float _515 = min(max(_513, 0.0f), 1.0f);
        float _516 = _500 * (-20.0f);
        float _519 = min(max(_516, 0.0f), 1.0f);
        float _520 = _515 * _519;
        float _521 = _520 * _520;
        float _522 = _519 * 2.0f;
        float _523 = 3.0f - _522;
        float _524 = _515 * 2.0f;
        float _525 = 3.0f - _524;
        float _526 = _525 * _523;
        float _527 = _521 * _526;
        float _529 = abs(_501) + (-0.0500000007f);
        float _530 = _529 * (-20.0f);
        float _532 = min(max(_530, 0.0f), 1.0f);
        float _533 = _529 * (-25.0f);
        float _536 = min(max(_533, 0.0f), 1.0f);
        float _537 = _536 * _536;
        float _538 = _537 * 0.5f;
        float _539 = _527 * _538;
        float _540 = _536 * 2.0f;
        float _541 = 3.0f - _540;
        float _542 = _541 * _539;
        float _543 = _511 * _511;
        float _544 = _511 * 2.0f;
        float _545 = 3.0f - _544;
        float _546 = _543 * _545;
        float _547 = _479 * (-2.0f);
        float _550 = _546 * min(max(_547, 0.0f), 1.0f);
        float _551 = _470 * _550;
        float _552 = _551 * 0.5f;
        float _553 = 3.0f - _552;
        float _554 = _470 * _553;
        float _555 = _550 + _542;
        float _556 = _555 * _554;
        float _557 = _413 * 11.3400002f;
        float _559 = 5.67000008f - _557;
        float _561 = _420 + _559;
        float _562 = P.UVPair.z + 5.67000008f;
        float _563 = _562 * 2.0f;
        float _564 = _563 * 60.0f;
        float _565 = _561 * 40.0f;
        float _566 = _425 + _565;
        float _567 = floor(_564);
        float _568 = floor(_566);
        float _569 = _566 - _568;
        float _570 = _567 * 123.449997f;
        float _571 = frac(_570);
        float _572 = _568 * 345.559998f;
        float _573 = frac(_572);
        float _574 = _571 + 34.5600014f;
        float _575 = _573 + 34.5600014f;
        float _576 = dot(float2(_571, _573), float2(_574, _575));
        float _579 = _571 + _576;
        float _580 = _573 + _576;
        float _581 = _579 * _580;
        float _582 = frac(_581);
        float _583 = _571 + 39.5600014f;
        float _584 = _573 + 39.5600014f;
        float _585 = dot(float2(_571, _573), float2(_583, _584));
        float _588 = _571 + _585;
        float _589 = _573 + _585;
        float _590 = _588 * _589;
        float _592 = _455 * frac(_590);
        float _597 = min(max(min(max(cos(_592), 0.0f), 1.0f), 0.0f), 1.0f);
        float _598 = _597 * _597;
        float _599 = _597 * 2.0f;
        float _600 = 3.0f - _599;
        float _601 = _598 * _600;
        float _602 = _582 * 6.28310013f;
        float _603 = _299 + _602;
        float _605 = sin(_603) * 0.5f;
        float _606 = _603 + _605;
        float _608 = _603 + sin(_606);
        float _609 = sin(_608);
        float _610 = _564 - _567;
        float _611 = _610 + (-0.5f);
        float _612 = _561 * 30.0f;
        float _614 = sin(_612) * 0.5f;
        float _615 = _582 + (-0.5f);
        float _617 = abs(_615) * 0.800000012f;
        float _618 = 0.400000006f - _617;
        float _619 = _614 * _618;
        float _620 = _611 - _619;
        float _621 = _620 * _620;
        float _622 = _609 * 0.430000007f;
        float _623 = _621 - _622;
        float _624 = _569 + (-0.5f);
        float _625 = _624 - _623;
        float _626 = _620 * 0.5f;
        float _627 = _625 * _625;
        float _628 = _626 * _626;
        float _629 = _628 + _627;
        float _631 = sqrt(_629) + (-0.0500000007f);
        float _632 = _631 * (-49.9999962f);
        float _634 = min(max(_632, 0.0f), 1.0f);
        float _635 = _623 + 0.5f;
        float _636 = _569 / _635;
        float _638 = min(max(_636, 0.0f), 1.0f);
        float _639 = _625 * (-20.0f);
        float _641 = min(max(_639, 0.0f), 1.0f);
        float _642 = _638 * _641;
        float _643 = _642 * _642;
        float _644 = _641 * 2.0f;
        float _645 = 3.0f - _644;
        float _646 = _638 * 2.0f;
        float _647 = 3.0f - _646;
        float _648 = _647 * _645;
        float _649 = _643 * _648;
        float _651 = abs(_626) + (-0.0500000007f);
        float _652 = _651 * (-20.0f);
        float _654 = min(max(_652, 0.0f), 1.0f);
        float _655 = _651 * (-25.0f);
        float _657 = min(max(_655, 0.0f), 1.0f);
        float _658 = _657 * _657;
        float _659 = _658 * 0.5f;
        float _660 = _649 * _659;
        float _661 = _657 * 2.0f;
        float _662 = 3.0f - _661;
        float _663 = _662 * _660;
        float _664 = _634 * _634;
        float _665 = _634 * 2.0f;
        float _666 = 3.0f - _665;
        float _667 = _664 * _666;
        float _668 = _609 * (-2.0f);
        float _671 = _667 * min(max(_668, 0.0f), 1.0f);
        float _672 = _601 * _671;
        float _673 = _672 * 0.5f;
        float _674 = 3.0f - _673;
        float _675 = _601 * _674;
        float _676 = _671 + _663;
        float _677 = _676 * _675;
        float _678 = _413 * 24.6800003f;
        float _680 = 12.3400002f - _678;
        float _682 = _420 + _680;
        float _683 = P.UVPair.z + 12.3400002f;
        float _684 = _683 * 2.0f;
        float _685 = _684 * 60.0f;
        float _686 = _682 * 40.0f;
        float _687 = _425 + _686;
        float _688 = floor(_685);
        float _689 = floor(_687);
        float _690 = _687 - _689;
        float _691 = _688 * 123.449997f;
        float _692 = frac(_691);
        float _693 = _689 * 345.559998f;
        float _694 = frac(_693);
        float _695 = _692 + 34.5600014f;
        float _696 = _694 + 34.5600014f;
        float _697 = dot(float2(_692, _694), float2(_695, _696));
        float _700 = _692 + _697;
        float _701 = _694 + _697;
        float _702 = _700 * _701;
        float _703 = frac(_702);
        float _704 = _692 + 39.5600014f;
        float _705 = _694 + 39.5600014f;
        float _706 = dot(float2(_692, _694), float2(_704, _705));
        float _709 = _692 + _706;
        float _710 = _694 + _706;
        float _711 = _709 * _710;
        float _713 = _455 * frac(_711);
        float _718 = min(max(min(max(cos(_713), 0.0f), 1.0f), 0.0f), 1.0f);
        float _719 = _718 * _718;
        float _720 = _718 * 2.0f;
        float _721 = 3.0f - _720;
        float _722 = _719 * _721;
        float _723 = _703 * 6.28310013f;
        float _724 = _299 + _723;
        float _726 = sin(_724) * 0.5f;
        float _727 = _724 + _726;
        float _729 = _724 + sin(_727);
        float _730 = sin(_729);
        float _731 = _685 - _688;
        float _732 = _731 + (-0.5f);
        float _733 = _682 * 30.0f;
        float _735 = sin(_733) * 0.5f;
        float _736 = _703 + (-0.5f);
        float _738 = abs(_736) * 0.800000012f;
        float _739 = 0.400000006f - _738;
        float _740 = _735 * _739;
        float _741 = _732 - _740;
        float _742 = _741 * _741;
        float _743 = _730 * 0.430000007f;
        float _744 = _742 - _743;
        float _745 = _690 + (-0.5f);
        float _746 = _745 - _744;
        float _747 = _741 * 0.5f;
        float _748 = _746 * _746;
        float _749 = _747 * _747;
        float _750 = _749 + _748;
        float _752 = sqrt(_750) + (-0.0500000007f);
        float _753 = _752 * (-49.9999962f);
        float _755 = min(max(_753, 0.0f), 1.0f);
        float _756 = _744 + 0.5f;
        float _757 = _690 / _756;
        float _759 = min(max(_757, 0.0f), 1.0f);
        float _760 = _746 * (-20.0f);
        float _762 = min(max(_760, 0.0f), 1.0f);
        float _763 = _759 * _762;
        float _764 = _763 * _763;
        float _765 = _762 * 2.0f;
        float _766 = 3.0f - _765;
        float _767 = _759 * 2.0f;
        float _768 = 3.0f - _767;
        float _769 = _768 * _766;
        float _770 = _764 * _769;
        float _772 = abs(_747) + (-0.0500000007f);
        float _773 = _772 * (-20.0f);
        float _775 = min(max(_773, 0.0f), 1.0f);
        float _776 = _772 * (-25.0f);
        float _778 = min(max(_776, 0.0f), 1.0f);
        float _779 = _778 * _778;
        float _780 = _779 * 0.5f;
        float _781 = _770 * _780;
        float _782 = _778 * 2.0f;
        float _783 = 3.0f - _782;
        float _784 = _783 * _781;
        float _785 = _755 * _755;
        float _786 = _755 * 2.0f;
        float _787 = 3.0f - _786;
        float _788 = _785 * _787;
        float _789 = _730 * (-2.0f);
        float _792 = _788 * min(max(_789, 0.0f), 1.0f);
        float _793 = _722 * _792;
        float _794 = _793 * 0.5f;
        float _795 = 3.0f - _794;
        float _796 = _722 * _795;
        float _797 = _792 + _784;
        float _798 = _797 * _796;
        float _799 = _601 * _663;
        float _800 = _470 * _542;
        float _801 = _800 + _799;
        float _802 = _722 * _784;
        float _803 = _801 + _802;
        float _804 = _551 + _672;
        float _805 = _804 + _793;
        float _806 = _620 * 10.0f;
        float _810 = _654 * _654;
        float _811 = _810 * 0.800000012f;
        float _812 = _649 * _811;
        float _813 = _654 * 2.0f;
        float _814 = 3.0f - _813;
        float _815 = _814 * _812;
        float _816 = _815 + _671;
        float _817 = _816 * min(max(_806, -1.0f), 1.0f);
        float _818 = _677 * _817;
        float _819 = _494 * 10.0f;
        float _822 = _532 * _532;
        float _823 = _822 * 0.800000012f;
        float _824 = _527 * _823;
        float _825 = _532 * 2.0f;
        float _826 = 3.0f - _825;
        float _827 = _826 * _824;
        float _828 = _827 + _550;
        float _829 = _828 * min(max(_819, -1.0f), 1.0f);
        float _830 = _556 * _829;
        float _831 = _818 + _830;
        float _832 = _741 * 10.0f;
        float _835 = _775 * _775;
        float _836 = _835 * 0.800000012f;
        float _837 = _770 * _836;
        float _838 = _775 * 2.0f;
        float _839 = 3.0f - _838;
        float _840 = _839 * _837;
        float _841 = _840 + _792;
        float _842 = _841 * min(max(_832, -1.0f), 1.0f);
        float _843 = _798 * _842;
        float _844 = _831 + _843;
        float _845 = _844 * 0.333333343f;
        float _847 = _625 * 20.0f;
        float _851 = _671 * min(max(_847, -1.0f), 1.0f);
        float _852 = _677 * _851;
        float _853 = _500 * 20.0f;
        float _856 = _550 * min(max(_853, -1.0f), 1.0f);
        float _857 = _556 * _856;
        float _858 = _852 + _857;
        float _859 = _746 * 20.0f;
        float _862 = _792 * min(max(_859, -1.0f), 1.0f);
        float _863 = _798 * _862;
        float _864 = _858 + _863;
        float _865 = _864 * 0.333333343f;
        float _869 = rsqrt(dot(float3(_845, _865, 1.0f), float3(_845, _865, 1.0f)));
        float _870 = _845 * _869;
        float _871 = _869 * _865;
        float _876 = _805 + _803;
        float _879 = min(max(_803, 0.0f), 1.0f) * 0.600000024f;
        _881 = _870;
        _882 = _871;
        _883 = _869;
        _884 = _879;
        _885 = min(max(_805, 0.0f), 1.0f);
        _886 = min(max(_876, 0.0f), 1.0f);
    }
    else
    {
        _881 = 0.0f;
        _882 = 0.0f;
        _883 = 1.0f;
        _884 = 0.0f;
        _885 = 0.0f;
        _886 = 0.0f;
    }
    float _890 = P.Animation.z * 0.300000012f;
    bool _892 = _303 != 0.0f;
    float _1075;
    float _1077;
    float _1079;
    float _1081;
    if (_892)
    {
        float _896 = P.UVPair.z * 300.0f;
        float _898 = _896 + 0.0f;
        float _900 = P.UVPair.w * 250.0f;
        float _902 = _900 + 0.0f;
        float _903 = floor(_898);
        float _904 = floor(_902);
        float _905 = frac(_898);
        float _906 = frac(_902);
        float _907 = _905 + (-0.5f);
        float _908 = _907 * _907;
        float _909 = min(_908, 0.100000001f);
        float _911 = (_905 < 0.5f) ? (-1.0f) : 1.0f;
        float _913 = (_906 < 0.5f) ? (-1.0f) : 1.0f;
        float _914 = _903 * 123.449997f;
        float _915 = frac(_914);
        float _916 = _904 * 345.559998f;
        float _917 = frac(_916);
        float _918 = _915 + 34.5600014f;
        float _919 = _917 + 34.5600014f;
        float _920 = dot(float2(_915, _917), float2(_918, _919));
        float _923 = _915 + _920;
        float _924 = _917 + _920;
        float _925 = _923 * _924;
        float _926 = frac(_925);
        float _927 = _926 * _926;
        float _928 = _926 * 123.0f;
        float _931 = _909 * _926;
        float _932 = frac(_928) - _931;
        float _933 = _905 - _926;
        float _934 = _906 - _932;
        float _935 = dot(float2(_933, _934), float2(_933, _934));
        float _938 = _927 * 0.107999995f;
        float _940 = _938 + 0.108000003f;
        float _942 = _927 * 13.1300001f;
        float _944 = _942 + 0.730000019f;
        float _952 = ((_935 > 0.0788486376f) ? 0.0f : 1.0f) * ((frac(_944) < 0.0f) ? 0.0f : 1.0f);
        float _954 = _940 * _940;
        float _955 = _935 - _954;
        float _956 = (_952 > 0.5f) ? _955 : 10000.0f;
        float _958 = _903 + _911;
        float _959 = _958 * 123.449997f;
        float _960 = frac(_959);
        float _961 = _960 + 34.5600014f;
        float _962 = dot(float2(_960, _917), float2(_961, _919));
        float _965 = _960 + _962;
        float _966 = _917 + _962;
        float _967 = _965 * _966;
        float _968 = frac(_967);
        float _969 = _968 * _968;
        float _970 = _968 * 123.0f;
        float _972 = _909 * _968;
        float _973 = frac(_970) - _972;
        float _974 = _911 + _968;
        float _975 = _905 - _974;
        float _976 = _906 - _973;
        float _977 = dot(float2(_975, _976), float2(_975, _976));
        float _980 = _969 * 0.107999995f;
        float _981 = _980 + 0.108000003f;
        float _982 = _969 * 13.1300001f;
        float _983 = _982 + 0.730000019f;
        float _989 = ((_977 > 0.0788486376f) ? 0.0f : 1.0f) * ((frac(_983) < 0.0f) ? 0.0f : 1.0f);
        float _991 = _981 * _981;
        float _992 = _977 - _991;
        float _993 = (_989 > 0.5f) ? _992 : 10000.0f;
        float _994 = _904 + _913;
        float _995 = _994 * 345.559998f;
        float _996 = frac(_995);
        float _997 = _996 + 34.5600014f;
        float _998 = dot(float2(_915, _996), float2(_918, _997));
        float _1001 = _915 + _998;
        float _1002 = _996 + _998;
        float _1003 = _1001 * _1002;
        float _1004 = frac(_1003);
        float _1005 = _1004 * _1004;
        float _1006 = _1004 * 123.0f;
        float _1008 = _909 * _1004;
        float _1009 = frac(_1006) - _1008;
        float _1010 = _913 + _1009;
        float _1011 = _905 - _1004;
        float _1012 = _906 - _1010;
        float _1013 = dot(float2(_1011, _1012), float2(_1011, _1012));
        float _1016 = _1005 * 0.107999995f;
        float _1017 = _1016 + 0.108000003f;
        float _1018 = _1005 * 13.1300001f;
        float _1019 = _1018 + 0.730000019f;
        float _1025 = ((_1013 > 0.0788486376f) ? 0.0f : 1.0f) * ((frac(_1019) < 0.0f) ? 0.0f : 1.0f);
        float _1027 = _1017 * _1017;
        float _1028 = _1013 - _1027;
        float _1029 = (_1025 > 0.5f) ? _1028 : 10000.0f;
        float _1030 = dot(float2(_960, _996), float2(_961, _997));
        float _1033 = _960 + _1030;
        float _1034 = _996 + _1030;
        float _1035 = _1033 * _1034;
        float _1036 = frac(_1035);
        float _1037 = _1036 * _1036;
        float _1038 = _911 + _1036;
        float _1039 = _1036 * 123.0f;
        float _1041 = _909 * _1036;
        float _1042 = frac(_1039) - _1041;
        float _1043 = _913 + _1042;
        float _1044 = _905 - _1038;
        float _1045 = _906 - _1043;
        float _1046 = dot(float2(_1044, _1045), float2(_1044, _1045));
        float _1049 = _1037 * 0.107999995f;
        float _1050 = _1049 + 0.108000003f;
        float _1051 = _1037 * 13.1300001f;
        float _1052 = _1051 + 0.730000019f;
        float _1058 = ((_1046 > 0.0788486376f) ? 0.0f : 1.0f) * ((frac(_1052) < 0.0f) ? 0.0f : 1.0f);
        float _1060 = _1050 * _1050;
        float _1061 = _1046 - _1060;
        float _1062 = (_1058 > 0.5f) ? _1061 : 10000.0f;
        bool _1063 = _993 < _956;
        float _1064 = _1063 ? _993 : _956;
        bool _1065 = _1029 < _1064;
        float _1066 = _1065 ? _1029 : _1064;
        bool _1067 = _1062 < _1066;
        bool _1068 = _1065 || _1067;
        float _1071 = _1068 ? (_1067 ? _1037 : _1005) : (_1063 ? _969 : _927);
        float frontier_phi_9_8_ladder;
        float frontier_phi_9_8_ladder_1;
        float frontier_phi_9_8_ladder_2;
        float frontier_phi_9_8_ladder_3;
        if (!((_1067 ? _1062 : _1066) >= 9999.0f))
        {
            float _1116 = _905 - (_1068 ? (_1067 ? _1038 : _1004) : (_1063 ? _974 : _926));
            float _1117 = _906 - (_1068 ? (_1067 ? _1043 : _1010) : (_1063 ? _973 : _932));
            float _1118 = _1117 / _1116;
            float _1119 = atan(_1118);
            bool _1120 = _1116 < 0.0f;
            bool _1121 = _1116 == 0.0f;
            bool _1122 = _1117 >= 0.0f;
            bool _1123 = _1117 < 0.0f;
            float _1225;
            if (_1121 && _1122)
            {
                _1225 = 1.57079637f;
            }
            else
            {
                float frontier_phi_13_14_ladder;
                if (_1121 && _1123)
                {
                    frontier_phi_13_14_ladder = -1.57079637f;
                }
                else
                {
                    float frontier_phi_13_14_ladder_19_ladder;
                    if (_1120 && _1123)
                    {
                        float _1228 = _1119 + (-3.14159274f);
                        frontier_phi_13_14_ladder_19_ladder = _1228;
                    }
                    else
                    {
                        float _1534 = _1119 + 3.14159274f;
                        frontier_phi_13_14_ladder_19_ladder = (_1120 && _1122) ? _1534 : _1119;
                    }
                    frontier_phi_13_14_ladder = frontier_phi_13_14_ladder_19_ladder;
                }
                _1225 = frontier_phi_13_14_ladder;
            }
            float _1230 = _1071 * 0.107999995f;
            float _1231 = _1230 + 0.108000003f;
            float _1232 = 1.0f - _1071;
            float _1233 = _890 * 2.0f;
            float _1234 = _1233 * _1071;
            float _1236 = frac(_1234) * (-1.57000005f);
            float _1239 = _1232 + sin(_1236);
            float _1240 = _1071 + _1239;
            float _1241 = _1071 * 10.0f;
            float _1242 = _890 * 1.5f;
            float _1244 = _1242 + _1241;
            float _1245 = _1225 * 5.0f;
            float _1247 = _1244 + _1245;
            float _1249 = sin(_1247) * 0.0299999993f;
            float _1251 = _1225 * 3.0f;
            float _1252 = _890 + _1251;
            float _1254 = sin(_1252) * 0.0500000007f;
            float _1256 = _1249 + _1254;
            float _1257 = _1256 * 0.0f;
            float _1258 = _1257 + 1.0f;
            float _1259 = _1116 * _1116;
            float _1260 = _1117 * _1117;
            float _1261 = _1259 + _1260;
            float _1263 = sqrt(_1261) * _1258;
            float _1264 = _1263 - _1231;
            float _1265 = _1264 / (-0.192000002f);
            float _1268 = min(max(_1265, 0.0f), 1.0f);
            float _1269 = _1268 * _1268;
            float _1270 = _1268 * 2.0f;
            float _1271 = 3.0f - _1270;
            float _1272 = _1269 * _1271;
            float _1273 = _1272 / 0.0500000007f;
            float _1275 = min(max(_1273, 0.0f), 1.0f);
            float _1276 = _1275 * _1275;
            float _1277 = _1240 * _1276;
            float _1278 = _1275 * 2.0f;
            float _1279 = 3.0f - _1278;
            float _1280 = _1277 * _1279;
            float _1281 = 1.0f - _1240;
            float _1282 = _1281 * _1281;
            float _1283 = _1281 * _1282;
            float _1284 = 1.0f - _1283;
            float _1287 = _1284 / max(_1231, 0.00100000005f);
            float _1288 = _1116 * _1287;
            float _1289 = _1117 * _1287;
            float _1294 = rsqrt(max(dot(float2(_1288, _1289), float2(_1288, _1289)), 1.0f));
            float _1295 = _1288 * _1294;
            float _1296 = _1289 * _1294;
            bool _1297 = _1280 > 0.00100000005f;
            float _1082;
            if (_1297)
            {
                float _1502 = 1.0f - dot(float2(_1295, _1296), float2(_1295, _1296));
                _1082 = sqrt(min(max(_1502, 0.0f), 1.0f));
            }
            else
            {
                _1082 = 1.0f;
            }
            frontier_phi_9_8_ladder = min(max(_1280, 0.0f), 1.0f);
            frontier_phi_9_8_ladder_1 = _1082;
            frontier_phi_9_8_ladder_2 = _1297 ? _1296 : 0.0f;
            frontier_phi_9_8_ladder_3 = _1297 ? _1295 : 0.0f;
        }
        else
        {
            frontier_phi_9_8_ladder = 0.0f;
            frontier_phi_9_8_ladder_1 = 1.0f;
            frontier_phi_9_8_ladder_2 = 0.0f;
            frontier_phi_9_8_ladder_3 = 0.0f;
        }
        _1075 = frontier_phi_9_8_ladder;
        _1077 = frontier_phi_9_8_ladder_3;
        _1079 = frontier_phi_9_8_ladder_2;
        _1081 = frontier_phi_9_8_ladder_1;
    }
    else
    {
        _1075 = 0.0f;
        _1077 = 0.0f;
        _1079 = 0.0f;
        _1081 = 1.0f;
    }
    float4 _1090 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1092 = _1090.x;
    float _1093 = _1090.y;
    float _1094 = _1090.z;
    float _1095 = _1090.w;
    float4 _1103 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1108 = max(_1103.y, 0.00700000022f);
    float _1217;
    float _1218;
    float _1219;
    float _1220;
    if (_406)
    {
        float _1128 = P.UVPair.z * 15.0f;
        float _1130 = _1128 + 0.0f;
        float _1132 = P.UVPair.w * 12.0f;
        float _1134 = _1132 + 0.0f;
        float _1135 = _307 * 15.0f;
        float _1136 = _311 * 12.0f;
        float _1137 = _315 * 15.0f;
        float _1138 = _319 * 12.0f;
        float _1140 = abs(_404) * 5.88235283f;
        float _1143 = min(max(_1140, 0.0f), 1.0f);
        float4 _1146 = DetailNoise.SampleGrad(anisotropicWrap, float2(_1130, _1134), float2(_1135, _1136), float2(_1137, _1138));
        float _1150 = _1146.x;
        float _1151 = _1146.y;
        float _1152 = _1146.z;
        float _1157 = P.Animation.z * (-2.08333349e-05f);
        float _1160 = frac(abs(_1157));
        float _1163 = _1134 * 2.0f;
        float _1164 = 1.0f - _1163;
        float _1165 = float(_404 < 0.0f) * _1164;
        float _1166 = _1134 + _1165;
        float _1167 = (-0.0f) - _1157;
        float _1169 = (-0.0f) - _1160;
        float _1171 = ((_1157 >= _1167) ? _1160 : _1169) * 7200.0f;
        float _1173 = _1166 + _1171;
        float4 _1174 = DetailNoise.SampleGrad(anisotropicWrap, float2(_1130, _1173), float2(_1135, _1136), float2(_1137, _1138));
        float _1182 = _1152 * min(max(_1146.w, 0.0f), 1.0f);
        float _1183 = _1143 * _1143;
        float _1186 = _1183 * min(max(_405, 0.0f), 1.0f);
        float _1187 = _1143 * 2.0f;
        float _1188 = 3.0f - _1187;
        float _1189 = _1188 * _1186;
        float _1190 = _1182 * _1189;
        float _1191 = _1174.x - _1150;
        float _1192 = _1191 * 2.0f;
        float _1193 = _1192 * _1190;
        float _1194 = _1150 * 2.0f;
        float _1195 = _1194 + (-1.0f);
        float _1196 = _1195 + _1193;
        float _1197 = _1174.y - _1151;
        float _1198 = _1197 * 2.0f;
        float _1199 = _1198 * _1190;
        float _1200 = _1151 * 2.0f;
        float _1201 = _1200 + (-1.0f);
        float _1202 = _1201 + _1199;
        float _1203 = _1152 * 0.699999988f;
        float _1205 = _1203 + 0.800000012f;
        float _1206 = _1152 * _1205;
        float _1207 = _1206 * _1196;
        float _1208 = _1206 * _1202;
        float _1212 = 1.0f - dot(float2(_1196, _1202), float2(_1196, _1202));
        float _1216 = sqrt(min(max(_1212, 0.0f), 1.0f)) + (-1.0f);
        _1217 = _1152;
        _1218 = _1207;
        _1219 = _1208;
        _1220 = _1216;
    }
    else
    {
        _1217 = 0.0f;
        _1218 = 0.0f;
        _1219 = 0.0f;
        _1220 = 0.0f;
    }
    float _1222 = min(max(_1103.x, 0.0f), 1.0f);
    float _1224 = min(max(_1222, 0.0f), 1.0f);
    float _1450;
    float _1451;
    float _1452;
    float _1453;
    float _1454;
    float _1455;
    float _1456;
    float _1457;
    if (_892)
    {
        float4 _1305 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _1308 = _1305.y;
        float _1309 = _1305.z;
        float _1310 = _1305.w;
        float _1311 = _885 * _1308;
        float _1312 = _886 * _1308;
        float _1315 = (max(_1217, 0.600000024f) * _1217) * _1310;
        float _1316 = _1217 * _1310;
        float _1317 = 1.0f - _1312;
        float _1318 = _1075 * _1317;
        float _1321 = _1305.x * min(max(_1318, 0.0f), 1.0f);
        float _1326 = min(max(((_1312 + _1309) + _1315) + _1321, 0.0f), 1.0f);
        float _1327 = _1308 * _884;
        float _1332 = (min(max(_1311, 0.0f), 1.0f) * (0.100000001f - _1327)) + _1327;
        float _1337 = ((0.100000001f - _1332) * min(max(_1321, 0.0f), 1.0f)) + _1332;
        float _1343 = ((0.644999981f - _1337) * min(max(_1309, 0.0f), 1.0f)) + _1337;
        float _1358 = (1.0f - min(dot(float3(_1092, _1093, _1094), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _1343) * min(max(_1315, 0.0f), 1.0f)) + _1343, 0.0f), 1.0f);
        float _1361 = ((_1326 * 1.20000005f) * _1358) + 1.0f;
        float _1362 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_1092, _1093, _1094));
        float _1369 = 1.0f - min(_1358, _1326);
        float _1371 = min(max(_1108, 0.0f), 1.0f);
        float _1372 = _1224 * 0.0250000004f;
        float _1385 = min(_1371, max(_1372 + 0.0549999997f, ((0.680000007f - (_1224 * 0.0599999987f)) + (_1371 * 0.180000007f)) * _1371));
        float _1394 = max((0.180000007f - (_1224 * 0.0399999991f)) + (_1371 * 0.0799999982f), _1372 + 0.075000003f);
        float _1404 = min(max((((_1224 * 0.100000001f) + (-0.720000029f)) + _1371) * (3.5999999f - (_1224 * 0.800000012f)), 0.0f), 1.0f);
        float _1422 = min(min(max((((_1394 - _1385) + (((_1404 * _1404) * ((_1371 * (0.779999971f - (_1224 * 0.159999996f))) - _1394)) * (3.0f - (_1404 * 2.0f)))) * _1326) + _1385, 0.0f), 1.0f), _1371);
        float _1442 = _1311 + _1321;
        float _1445 = 1.0f - _1316;
        float _1446 = _1309 * _1445;
        float _1447 = _1316 + _1446;
        _1450 = ((_1361 * (_1092 - _1362)) + _1362) * _1369;
        _1451 = ((_1361 * (_1093 - _1362)) + _1362) * _1369;
        _1452 = ((_1361 * (_1094 - _1362)) + _1362) * _1369;
        _1453 = (((0.219999999f - _1422) - (max(_1224, 0.0f) * 0.159999996f)) * _1321) + _1422;
        _1454 = min(max(_1442, 0.0f), 1.0f);
        _1455 = min(max(_1447, 0.0f), 1.0f);
        _1456 = _1316;
        _1457 = _1310;
    }
    else
    {
        _1450 = _1092;
        _1451 = _1093;
        _1452 = _1094;
        _1453 = _1108;
        _1454 = 0.0f;
        _1455 = 0.0f;
        _1456 = 0.0f;
        _1457 = 0.0f;
    }
    float4 _1471 = ColorRamp.SampleLevel(anisotropicClamp, float2(0.5f, min(max(1.85000002f - (((_108 + 115.599625f) + mad(_107, -0.0f, 0.0f)) * 0.0122836614f), 0.0f), 1.0f)), -1.0f);
    float _1476 = _1471.x * _1450;
    float _1477 = _1471.y * _1451;
    float _1478 = _1471.z * _1452;
    float _1479 = 1.0f - _1224;
    float _1480 = _1476 * _1479;
    float _1481 = _1477 * _1479;
    float _1482 = _1478 * _1479;
    float _1483 = _1480 * 0.959999979f;
    float _1485 = _1481 * 0.959999979f;
    float _1486 = _1482 * 0.959999979f;
    float _1492 = P.Visibility.z * P.Visibility.z;
    float _1493 = P.Visibility.x * P.Visibility.x;
    bool _1497 = dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f;
    float _1513;
    float _1515;
    float _1516;
    float _1517;
    float _1519;
    float _1521;
    float _1523;
    float _1524;
    float _1525;
    if (_1497)
    {
        float _1508 = _1493 + (-1.0f);
        float _1509 = P.KeyDirection.w * _1508;
        float _1510 = _1509 + 1.0f;
        float _1511 = P.KeyDirection.w * 0.0f;
        float _1512 = _1511 + 1.0f;
        _1513 = P.KeyEnergy.x;
        _1515 = P.KeyEnergy.y;
        _1516 = P.KeyEnergy.z;
        _1517 = P.KeyDirection.x;
        _1519 = P.KeyDirection.y;
        _1521 = P.KeyDirection.z;
        _1523 = _1510;
        _1524 = _1512;
        _1525 = 2.0f;
    }
    else
    {
        _1513 = 3.5f;
        _1515 = 3.5f;
        _1516 = 3.5f;
        _1517 = -0.383022219f;
        _1519 = -0.178606197f;
        _1521 = 0.906307817f;
        _1523 = _1493;
        _1524 = 1.0f;
        _1525 = 1.0f;
    }
    float _1526 = 1.0f - _1524;
    float _1530 = max(min(max(_1526, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1541;
    if (_130)
    {
        _1541 = 1.0f / (((P.Screen.z * 0.5f) * _64) + 9.99999994e-09f);
    }
    else
    {
        _1541 = _64;
    }
    float _1553 = (_1530 * (1.0f - _1525)) + _1525;
    float _1554 = _1553 * _264;
    float _1555 = _1553 * _247;
    float _1556 = _1553 * _283;
    float _1557 = min(_1523, _1492);
    float _1558 = _1557 * _1513;
    float _1559 = _1557 * _1515;
    float _1560 = _1557 * _1516;
    float _1564 = 1.0f - dot(float3(_1483, _1485, _1486), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1568 = ((_1564 * _1564) * 0.449999988f) + 0.550000012f;
    float _1570 = _1568 * _264;
    float _1571 = _1568 * _247;
    float _1572 = _1568 * _283;
    float _1574 = max(_1570, max(_1571, _1572));
    float _1579;
    float _1580;
    float _1581;
    if (_1574 > 0.0f)
    {
        _1579 = _1571 / _1574;
        _1580 = _1570 / _1574;
        _1581 = _1572 / _1574;
    }
    else
    {
        _1579 = _1571;
        _1580 = _1570;
        _1581 = _1572;
    }
    float _1582 = _1580 * _1580;
    float _1583 = _1579 * _1579;
    float _1584 = _1581 * _1581;
    float _1587 = min(min(_1103.z, (min(max((_1541 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f), 1.0f);
    float _1591 = (((_1587 * _1587) + (-1.0f)) * 0.5f) + 1.0f;
    float _1635;
    float _1636;
    float _1637;
    if (_1591 < 1.0f)
    {
        _1635 = max(_1591, (((_1582 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_1582 * 4.79510021f)) + (_1591 * ((_1582 * 2.04040003f) + (-0.332399994f)))) * _1591)) * _1591);
        _1636 = max(_1591, (((_1583 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_1583 * 4.79510021f)) + (_1591 * ((_1583 * 2.04040003f) + (-0.332399994f)))) * _1591)) * _1591);
        _1637 = max(_1591, (((_1584 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_1584 * 4.79510021f)) + (_1591 * ((_1584 * 2.04040003f) + (-0.332399994f)))) * _1591)) * _1591);
    }
    else
    {
        _1635 = _1591;
        _1636 = _1591;
        _1637 = _1591;
    }
    float _1638 = _1635 * _1570;
    float _1639 = _1636 * _1571;
    float _1640 = _1637 * _1572;
    float _1643 = ((_1638 - _1558) * _1530) + _1558;
    float _1646 = ((_1639 - _1559) * _1530) + _1559;
    float _1649 = ((_1640 - _1560) * _1530) + _1560;
    float _1650 = _1643 * 0.318319261f;
    float _1652 = _1646 * 0.318319261f;
    float _1653 = _1649 * 0.318319261f;
    float _1654 = dot(float3(_1650, _1652, _1653), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1660 = P.ViewForward.x * (-0.707106769f);
    float _1662 = _1660 - _1517;
    float _1663 = _1530 * _1662;
    float _1664 = _1517 + _1663;
    float _1666 = P.ViewForward.y * (-0.707106769f);
    float _1667 = _1666 - _1519;
    float _1668 = _1530 * _1667;
    float _1669 = _1519 + _1668;
    float _1670 = 0.707106769f - _1521;
    float _1672 = _1670 * _1530;
    float _1673 = _1521 + _1672;
    float _1677 = rsqrt(dot(float3(_1664, _1669, _1673), float3(_1664, _1669, _1673)));
    float _1678 = _1677 * _1664;
    float _1679 = _1677 * _1669;
    float _1680 = _1673 * _1677;
    float _1684 = rsqrt(dot(float3(_1678, _1679, _1680), float3(_1678, _1679, _1680)));
    float _1685 = _1684 * _1678;
    float _1686 = _1684 * _1679;
    float _1687 = _1680 * _1684;
    float _1688 = dot(float3(_144, _143, _145), float3(_1685, _1686, _1687));
    float _1693 = min(max(_1688, 0.0f), 1.0f) * 0.200000018f;
    float _1695 = _1693 + 0.400000006f;
    float _1696 = _1695 + (-0.5f);
    float _1698 = abs(_1688) * _1696;
    float _1699 = _1698 + 0.5f;
    float _1700 = _1699 + 0.0f;
    float _1702 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _1704 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _1705 = dot(float3(_1685, _1686, _1687), float3(_201, _203, _205));
    float _1709 = min(max(_1705, 0.0f), 1.0f);
    float _1710 = _1705 * 0.5f;
    float _1711 = _1710 + 0.5f;
    float _1712 = _1711 - _1709;
    float _1713 = _302 * _1712;
    float _1714 = _1709 + _1713;
    float _1715 = 0.100000001f - _1700;
    float _1716 = _1715 + _1714;
    float _1717 = _1716 / 0.200000003f;
    float _1720 = min(max(_1717, 0.0f), 1.0f);
    float _1721 = _1720 * _1720;
    float _1722 = _1720 * 2.0f;
    float _1723 = 3.0f - _1722;
    float _1724 = _1721 * _1723;
    float _1727 = (_1530 * (1.0f - _1492)) + _1492;
    float _1728 = _1724 * _1727;
    float _1729 = 1.0f - _1728;
    float _1730 = _1729 * _1729;
    float _1731 = 1.0f - _1523;
    float _1732 = _1731 * _1530;
    float _1733 = _1523 + _1732;
    float _1734 = min(_1733, _1727);
    float _1737 = (1.0f - (_1730 * _1730)) * _1734;
    float _1738 = (-0.0f) - P.ViewForward.x;
    float _1739 = (-0.0f) - P.ViewForward.y;
    float _1741 = (-0.0f) - P.ViewForward.z;
    float _1745 = rsqrt(dot(float3(_1738, _1739, _1741), float3(_1738, _1739, _1741)));
    float _1746 = _1745 * _1738;
    float _1747 = _1745 * _1739;
    float _1748 = _1745 * _1741;
    float _1756 = min(max((dot(float3(_1746, _1747, _1748), float3(_1685, _1686, _1687)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _1760 = (_1756 * _1756) * (3.0f - (_1756 * 2.0f));
    float _1767 = (((((2.0f - _1760) * 0.699999988f) + (-0.699999988f)) * _1737) + 0.699999988f) * 0.200000003f;
    float _1773 = 1.0f - dot(1.0f.xx, float2(abs(_1702), abs(_1704)));
    float _1775 = max((-0.0f) - _1773, 0.0f);
    float _1776 = (-0.0f) - _1775;
    float _1779 = ((_1702 >= 0.0f) ? _1776 : _1775) + _1702;
    float _1782 = ((_1704 >= 0.0f) ? _1776 : _1775) + _1704;
    float _1786 = rsqrt(dot(float3(_1779, _1782, _1773), float3(_1779, _1782, _1773)));
    float _1787 = _1779 * _1786;
    float _1788 = _1782 * _1786;
    float _1789 = _1786 * _1773;
    float _1792 = mad(_1789, P.Normal.x, mad(_1788, _69, _1787 * P.Tangent.x));
    float _1795 = mad(_1789, P.Normal.y, mad(_1788, _73, _1787 * P.Tangent.y));
    float _1798 = mad(_1789, P.Normal.z, mad(_1788, _77, _1787 * P.Tangent.z));
    float _1825 = (((((P.Projection.z / _1541) * _1767) * mad(_1798, P.ViewRight.z, mad(_1795, P.ViewRight.y, P.ViewRight.x * _1792))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _1833 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _1848 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _1833.x;
    float _1849 = _1848 * 0.166649997f;
    float _1902 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_1825 * 0.300000012f)) + ((_1825 * 1.29999995f) * _1849), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _1541) * _1767) * (0.300000012f - (_1848 * 0.216644987f))) * mad(_1798, P.ViewUp.z, mad(_1795, P.ViewUp.y, P.ViewUp.x * _1792))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _1541;
    float _1905 = max((_1902 < 1.5f) ? 0.0f : 1.0f, _1760);
    float _1915 = min(max((min(max(_210 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _1923 = ((((_1915 * _1915) * (1.0f - _1905)) * (3.0f - (_1915 * 2.0f))) + _1905) * _1737;
    bool _1924 = _1477 < _1478;
    float _1925 = _1924 ? _1478 : _1477;
    float _1926 = _1924 ? _1477 : _1478;
    bool _1927 = _1476 < _1925;
    float _1928 = _1927 ? _1925 : _1476;
    float _1929 = _1927 ? _1476 : _1925;
    float _1931 = _1928 - min(_1929, _1926);
    float _1934 = (_1931 / (_1928 + 1.00000001e-10f)) * 0.699999988f;
    float _1935 = dot(float3(_201, _203, _205), float3(_144, _143, _145));
    float _1945 = min(max((min(max(1.0f - _1935, 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _1950 = P.Center.x - P.Camera.x;
    float _1952 = P.Center.y - P.Camera.y;
    float _1954 = P.Center.z - P.Camera.z;
    float _1996 = (((((_1923 * (0.399999976f - (_1760 * 0.400000006f))) + 1.0f) * (((_1928 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_1945 * _1945) * 0.800000012f) * (3.0f - (_1945 * 2.0f)), (_1902 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_1760 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_1746, _1747, _1748)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_1952 * _1952) + (_1950 * _1950)) + (_1954 * _1954)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _2009 = abs(((_1929 - _1926) / ((_1931 * 6.0f) + 1.00000001e-10f)) + (_1927 ? (_1924 ? 0.666666687f : (-0.333333343f)) : (_1924 ? (-1.0f) : 0.0f))) * 6.0f;
    float _2011 = min(max(_146, 0.0f), 1.0f);
    float _2017 = (((_220 * _220) * 0.5f) * (3.0f - (_220 * 2.0f))) + 0.5f;
    float _2027 = dot(float3(((_1638 - _1513) * _1530) + _1513, ((_1639 - _1515) * _1530) + _1515, ((_1640 - _1516) * _1530) + _1516), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2031 = max(_1554, max(_1555, _1556));
    float _2036;
    float _2037;
    float _2038;
    if (_2031 > 0.0f)
    {
        _2036 = _1555 / _2031;
        _2037 = _1554 / _2031;
        _2038 = _1556 / _2031;
    }
    else
    {
        _2036 = _1555;
        _2037 = _1554;
        _2038 = _1556;
    }
    float _2048 = min(max(((dot(float3(_1554, _1555, _1556), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _2027)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _2027;
    float _2051 = (_1587 * 0.125f) + 0.125f;
    float _2053 = (_2037 * _2051) * _2048;
    float _2055 = (_2036 * _2051) * _2048;
    float _2057 = (_2038 * _2051) * _2048;
    float _2058 = (-0.400000006f) - _1698;
    float _2061 = 0.600000024f - _1698;
    float _2066 = min(_1733, min(max((_2058 + _1714) / _2061, 0.0f), 1.0f) * _1728);
    float _2083 = (((min(max(((_1698 + 0.099999994f) * 2.0f) + 0.5f, 0.0f), 1.0f) * 0.25f) + (-0.25f)) * min(1.0f - min(max(dot(float3(_1685, _1686, _1687), float3(_144, _143, _145)), 0.0f), 1.0f), 1.0f)) + 1.0f;
    float _2084 = _1077 - _881;
    float _2085 = _1075 * _2084;
    float _2086 = _881 + _2085;
    float _2087 = _1079 - _882;
    float _2088 = _1075 * _2087;
    float _2089 = _882 + _2088;
    float _2090 = _1081 - _883;
    float _2091 = _1075 * _2090;
    float _2092 = _883 + _2091;
    float _2096 = rsqrt(dot(float3(_2086, _2089, _2092), float3(_2086, _2089, _2092)));
    float _2097 = _1218 * _1456;
    float _2098 = _2097 * _1457;
    float _2099 = _164 + _2098;
    float _2100 = _2086 * _2096;
    float _2101 = _2100 - _164;
    float _2102 = _1454 * _2101;
    float _2103 = _2099 + _2102;
    float _2104 = _1219 * _1456;
    float _2105 = _2104 * _1457;
    float _2106 = _166 + _2105;
    float _2107 = _2089 * _2096;
    float _2108 = _2107 - _166;
    float _2109 = _1454 * _2108;
    float _2110 = _2106 + _2109;
    float _2111 = _1220 * _1457;
    float _2112 = _2111 + 1.0f;
    float _2113 = _1456 * _2112;
    float _2114 = _173 + _2113;
    float _2115 = _2092 * _2096;
    float _2116 = _2115 - _173;
    float _2117 = _1454 * _2116;
    float _2118 = _2114 + _2117;
    float _2122 = rsqrt(dot(float3(_2103, _2110, _2118), float3(_2103, _2110, _2118)));
    float _2123 = _2122 * _2103;
    float _2124 = _2122 * _2110;
    float _2125 = _2122 * _2118;
    float _2126 = P.Tangent.x * _2123;
    float _2127 = _2124 * _69;
    float _2128 = _2127 + _2126;
    float _2129 = _2125 * P.Normal.x;
    float _2130 = _2129 + _2128;
    float _2131 = _146 * _2130;
    float _2132 = P.Tangent.y * _2123;
    float _2133 = _2124 * _73;
    float _2134 = _2133 + _2132;
    float _2135 = _2125 * P.Normal.y;
    float _2136 = _2135 + _2134;
    float _2137 = _146 * _2136;
    float _2138 = P.Tangent.z * _2123;
    float _2139 = _2124 * _77;
    float _2140 = _2139 + _2138;
    float _2141 = _2125 * P.Normal.z;
    float _2142 = _2141 + _2140;
    float _2143 = _146 * _2142;
    float _2147 = rsqrt(dot(float3(_2131, _2137, _2143), float3(_2131, _2137, _2143)));
    float _2148 = _2131 * _2147;
    float _2149 = _2137 * _2147;
    float _2150 = _2143 * _2147;
    float4 _2158 = BlueMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _2160 = _2158.x;
    float _2161 = _2158.y;
    float _2163 = _2158.z * 0.600000024f;
    float _2164 = _144 + _1685;
    float _2165 = _143 + _1686;
    float _2166 = _145 + _1687;
    float _2170 = rsqrt(dot(float3(_2164, _2165, _2166), float3(_2164, _2165, _2166)));
    float _2171 = _2164 * _2170;
    float _2172 = _2165 * _2170;
    float _2173 = _2166 * _2170;
    float _2178 = min(max(dot(float3(_144, _143, _145), float3(_2171, _2172, _2173)), -1.0f), 1.0f);
    float _2179 = _144 * _2178;
    float _2180 = _2171 - _2179;
    float _2181 = _143 * _2178;
    float _2182 = _2172 - _2181;
    float _2183 = _145 * _2178;
    float _2184 = _2173 - _2183;
    float _2190 = rsqrt(max(dot(float3(_2180, _2182, _2184), float3(_2180, _2182, _2184)), 9.99999997e-07f));
    float _2191 = _1733 * _1724;
    float _2193 = _2191 * acos(_2178);
    float _2194 = sin(_2193);
    float _2195 = cos(_2193);
    float _2196 = _144 * _2195;
    float _2197 = _2180 * _2190;
    float _2198 = _2197 * _2194;
    float _2199 = _2198 + _2196;
    float _2200 = _143 * _2195;
    float _2201 = _2182 * _2190;
    float _2202 = _2201 * _2194;
    float _2203 = _2202 + _2200;
    float _2204 = _145 * _2195;
    float _2205 = _2184 * _2190;
    float _2206 = _2205 * _2194;
    float _2207 = _2206 + _2204;
    float _2211 = rsqrt(dot(float3(_2199, _2203, _2207), float3(_2199, _2203, _2207)));
    float _2212 = _2199 * _2211;
    float _2213 = _2203 * _2211;
    float _2214 = _2207 * _2211;
    float _2218 = rsqrt(dot(float3(_2212, _2213, _2214), float3(_2212, _2213, _2214)));
    float _2258;
    float _2259;
    float _2260;
    if (_2163 != 0.0f)
    {
        float _2222 = mad(P.Normal.z, _2214, mad(P.Normal.y, _2213, _2212 * P.Normal.x));
        float _2226 = 1.0f - _2163;
        float _2227 = mad(P.Tangent.z, _2214, mad(P.Tangent.y, _2213, _2212 * P.Tangent.x)) * _2226;
        float _2231 = mad(_77, _2214, mad(_73, _2213, _2212 * _69)) * _2226;
        float _2235 = rsqrt(dot(float3(_2227, _2231, _2222), float3(_2227, _2231, _2222)));
        float _2236 = _2235 * _2227;
        float _2237 = _2235 * _2231;
        float _2238 = _2235 * _2222;
        float _2242 = rsqrt(dot(float3(_2236, _2237, _2238), float3(_2236, _2237, _2238)));
        float _2243 = _2242 * _2236;
        float _2244 = _2242 * _2237;
        float _2245 = _2242 * _2238;
        _2258 = mad(_2245, P.Normal.x, mad(_2244, _69, _2243 * P.Tangent.x));
        _2259 = mad(_2245, P.Normal.y, mad(_2244, _73, _2243 * P.Tangent.y));
        _2260 = mad(_2245, P.Normal.z, mad(_2244, _77, _2243 * P.Tangent.z));
    }
    else
    {
        _2258 = _2218 * _2212;
        _2259 = _2218 * _2213;
        _2260 = _2218 * _2214;
    }
    float _2262 = (_1453 * _1453) * 2.14159203f;
    float _2264 = _1554 * _2262;
    float _2265 = _1555 * _2262;
    float _2266 = _1556 * _2262;
    float _2267 = dot(float3(_1476, _1477, _1478), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2272 = (_2264 + _1554) - (_2267 * _2264);
    float _2275 = (_2265 + _1555) - (_2267 * _2265);
    float _2278 = (_2266 + _1556) - (_2267 * _2266);
    float _2281 = min(max(_1643, 0.0f), 1.0f) * 0.318309963f;
    float _2285 = min(max(_1646, 0.0f), 1.0f) * 0.318309963f;
    float _2288 = min(max(_1649, 0.0f), 1.0f) * 0.318309963f;
    float _2289 = dot(float3(_2281, _2285, _2288), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2292 = 1.0f - _2267;
    float _2295 = (_1453 * 0.150000006f) * _2292;
    float _2301 = (((_2281 - _2272) + ((_2289 - _2281) * 0.800000012f)) * _2295) + _2272;
    float _2307 = (((_2285 - _2275) + ((_2289 - _2285) * 0.800000012f)) * _2295) + _2275;
    float _2313 = (((_2288 - _2278) + ((_2289 - _2288) * 0.800000012f)) * _2295) + _2278;
    float _2317 = ((_1453 * 1.07079601f) * _1530) + 1.0f;
    float _2318 = _1643 * _2317;
    float _2319 = _1646 * _2317;
    float _2320 = _1649 * _2317;
    float _2332 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_1554, _1555, _1556)) / max(dot(float3(_2318, _2319, _2320), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _2333 = _2332 * _2318;
    float _2334 = _2332 * _2319;
    float _2335 = _2332 * _2320;
    float _2336 = _1724 * _1734;
    float _2337 = _1477 + (-0.0399999991f);
    float _2340 = (_2337 * _1224) + 0.0399999991f;
    float _2345 = min(max(dot(float3(_2148, _2149, _2150), float3(_2258, _2259, _2260)), 0.0f), 1.0f);
    float _2346 = max(_1453, 0.0199999996f);
    float _2355 = min(max(abs(dot(float3(_2148, _2149, _2150), float3(_144, _143, _145))) + 9.99999975e-06f, 0.0f), 1.0f);
    float _2356 = _2258 + _144;
    float _2357 = _2259 + _143;
    float _2358 = _2260 + _145;
    float _2362 = rsqrt(dot(float3(_2356, _2357, _2358), float3(_2356, _2357, _2358)));
    float _2363 = _2362 * _2356;
    float _2364 = _2362 * _2357;
    float _2365 = _2362 * _2358;
    float _2370 = min(max(dot(float3(_2148, _2149, _2150), float3(_2363, _2364, _2365)), 0.0f), 1.0f);
    float _2371 = _2346 * _2346;
    float _2372 = _2371 * _2371;
    float _2376 = (((_2370 * _2372) - _2370) * _2370) + 1.0f;
    float _2378 = sqrt(max(9.99999975e-06f, _2372));
    float _2379 = 1.0f - _2378;
    float _2385 = 1.0f - min(max(dot(float3(_144, _143, _145), float3(_2363, _2364, _2365)), 0.0f), 1.0f);
    float _2386 = _2385 * _2385;
    float _2388 = (_2386 * _2386) * _2385;
    float _2393 = _2388 * min(max(_2340 * 50.0f, 0.0f), 1.0f);
    float _2394 = 1.0f - _2388;
    float _2406 = (_2372 / ((_2376 * _2376) * 3.14159274f)) * (0.5f / ((((_2379 * _2355) + _2378) * _2345) + (((_2379 * _2345) + _2378) * _2355)));
    float _2415 = _1476 + (-0.0399999991f);
    float _2420 = ((((((_1554 - _2301) + ((_2333 - _1554) * _2336)) * _2336) + _2301) * _2345) * _2406) * ((_2394 * ((_2415 * _1224) + 0.0399999991f)) + _2393);
    float _2431 = ((((((_1555 - _2307) + ((_2334 - _1555) * _2336)) * _2336) + _2307) * _2345) * _2406) * ((_2394 * _2340) + _2393);
    float _2440 = _1478 + (-0.0399999991f);
    float _2445 = ((((((_1556 - _2313) + ((_2335 - _1556) * _2336)) * _2336) + _2313) * _2345) * _2406) * ((_2394 * ((_2440 * _1224) + 0.0399999991f)) + _2393);
    float _2455;
    if (_892)
    {
        float _2448 = min(max(_1455, 0.0f), 1.0f) * 0.0749999881f;
        float _2450 = 0.464999974f - _2448;
        _2455 = min(0.5f, min(max(_2450, 0.0f), 1.0f));
    }
    else
    {
        _2455 = 0.5f;
    }
    float _2459 = _2455 * _2455;
    float _2546;
    float _2547;
    if (((_2160 < 0.00100000005f) ? 0.0f : 1.0f) != 0.0f)
    {
        float _2460 = (-0.0f) - _2123;
        float _2461 = (-0.0f) - _2124;
        float _2465 = rsqrt(dot(float3(1.0f, 0.0f, _2460), float3(1.0f, 0.0f, _2460)));
        float _2466 = _2465 * _2460;
        float _2470 = rsqrt(dot(float3(0.0f, 1.0f, _2461), float3(0.0f, 1.0f, _2461)));
        float _2471 = _2470 * _2461;
        float _2472 = P.Tangent.x * _2465;
        float _2473 = _2466 * P.Normal.x;
        float _2474 = _2473 + _2472;
        float _2475 = P.Tangent.y * _2465;
        float _2476 = _2466 * P.Normal.y;
        float _2477 = _2476 + _2475;
        float _2478 = P.Tangent.z * _2465;
        float _2479 = _2466 * P.Normal.z;
        float _2480 = _2479 + _2478;
        float _2481 = _2470 * _69;
        float _2482 = _2481 + 0.0f;
        float _2483 = _2471 * P.Normal.x;
        float _2484 = _2483 + _2482;
        float _2485 = _2470 * _73;
        float _2486 = _2485 + 0.0f;
        float _2487 = _2471 * P.Normal.y;
        float _2488 = _2487 + _2486;
        float _2489 = _2470 * _77;
        float _2490 = _2489 + 0.0f;
        float _2491 = _2471 * P.Normal.z;
        float _2492 = _2491 + _2490;
        float _2493 = _144 + _2212;
        float _2494 = _143 + _2213;
        float _2495 = _145 + _2214;
        float _2499 = rsqrt(dot(float3(_2493, _2494, _2495), float3(_2493, _2494, _2495)));
        float _2500 = _2493 * _2499;
        float _2501 = _2494 * _2499;
        float _2502 = _2495 * _2499;
        float _2507 = min(max(dot(float3(_2500, _2501, _2502), float3(_2148, _2149, _2150)), 0.0f), 1.0f);
        float _2513 = _2161 * 2.0f;
        float _2514 = _2513 * 0.0f;
        float _2515 = max(_2459, 0.00499999989f);
        float _2517 = _2514 + 1.0f;
        float _2518 = _2517 * _2515;
        float _2519 = max(_2518, 0.00100000005f);
        float _2520 = 1.0f - _2514;
        float _2521 = _2520 * _2515;
        float _2522 = max(_2521, 0.00100000005f);
        float _2523 = dot(float3(_2474, _2477, _2480), float3(_2500, _2501, _2502));
        float _2526 = dot(float3(_2484, _2488, _2492), float3(_2500, _2501, _2502));
        float _2529 = _2523 * _2523;
        float _2530 = _2519 * _2519;
        float _2531 = _2529 / _2530;
        float _2532 = _2507 * _2507;
        float _2533 = _2532 + _2531;
        float _2534 = _2526 * _2526;
        float _2535 = _2522 * _2522;
        float _2536 = _2534 / _2535;
        float _2537 = _2533 + _2536;
        float _2538 = min(max(dot(float3(_144, _143, _145), float3(_2500, _2501, _2502)), 0.0f), 1.0f) * _2537;
        float _2539 = _2538 * _2538;
        _2546 = 0.0253299996f / (((_2519 * (_2455 + 0.5f)) * _2522) * _2539);
        _2547 = _2514;
    }
    else
    {
        _2546 = 0.0f;
        _2547 = 0.0f;
    }
    float _2551 = (abs(_2547) * 2.0f) - (_2547 * _2547);
    float _2553 = 3.14159203f - (_2551 * 2.14159203f);
    float _2555 = _2553 * _1554;
    float _2556 = _2553 * _1555;
    float _2557 = _2553 * _1556;
    float _2563 = (((((_1554 * 2.14159203f) * _2459) + _1554) - _2555) * 0.400000006f) + _2555;
    float _2569 = (((((_1555 * 2.14159203f) * _2459) + _1555) - _2556) * 0.400000006f) + _2556;
    float _2575 = (((((_1556 * 2.14159203f) * _2459) + _1556) - _2557) * 0.400000006f) + _2557;
    float _2578 = ((_1554 - _2563) * _2267) + _2563;
    float _2581 = ((_1555 - _2569) * _2267) + _2569;
    float _2584 = ((_1556 - _2575) * _2267) + _2575;
    float _2587 = min(max(_2333, 0.0f), 1.0f) * 0.318309963f;
    float _2590 = min(max(_2334, 0.0f), 1.0f) * 0.318309963f;
    float _2593 = min(max(_2335, 0.0f), 1.0f) * 0.318309963f;
    float _2594 = dot(float3(_2587, _2590, _2593), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2597 = 1.0f - _2551;
    float _2602 = (_2292 * 0.150000006f) * (((_2459 - _2597) * 0.400000006f) + _2597);
    float _2608 = (((((_2594 - _2587) * 0.800000012f) + _2587) - _2578) * _2602) + _2578;
    float _2614 = (((((_2594 - _2590) * 0.800000012f) + _2590) - _2581) * _2602) + _2581;
    float _2620 = (((((_2594 - _2593) * 0.800000012f) + _2593) - _2584) * _2602) + _2584;
    float _2695;
    float _2697;
    float _2699;
    if (_892)
    {
        float _2624 = rsqrt(dot(float3(_144, _143, _145), float3(_144, _143, _145)));
        float _2625 = _2624 * _144;
        float _2626 = _2624 * _143;
        float _2627 = _2624 * _145;
        float _2628 = (-0.0f) - _2625;
        float _2629 = (-0.0f) - _2626;
        float _2630 = (-0.0f) - _2627;
        float _2639 = rsqrt(dot(float3(P.ViewUp.xyz), float3(P.ViewUp.xyz)));
        float _2640 = P.ViewUp.x * _2639;
        float _2641 = P.ViewUp.y * _2639;
        float _2642 = P.ViewUp.z * _2639;
        float _2645 = (_2641 * _2630) - (_2642 * _2629);
        float _2648 = (_2642 * _2628) - (_2640 * _2630);
        float _2651 = (_2640 * _2629) - (_2641 * _2628);
        float _2655 = rsqrt(dot(float3(_2645, _2648, _2651), float3(_2645, _2648, _2651)));
        float _2656 = _2645 * _2655;
        float _2657 = _2648 * _2655;
        float _2658 = _2651 * _2655;
        float _2661 = (_2658 * _2629) - (_2657 * _2630);
        float _2664 = (_2656 * _2630) - (_2658 * _2628);
        float _2667 = (_2657 * _2628) - (_2656 * _2629);
        float _2671 = rsqrt(dot(float3(_2661, _2664, _2667), float3(_2661, _2664, _2667)));
        float _2672 = _2661 * _2671;
        float _2673 = _2664 * _2671;
        float _2674 = _2667 * _2671;
        float _2678 = rsqrt(dot(float3(P.Normal.xyz), float3(P.Normal.xyz)));
        float _2679 = _2678 * P.Normal.x;
        float _2680 = _2678 * P.Normal.y;
        float _2681 = _2678 * P.Normal.z;
        float _2682 = dot(float3(_2656, _2657, _2658), float3(_2679, _2680, _2681));
        float _2686 = _2656 - (_2679 * _2682);
        float _2688 = _2657 - (_2680 * _2682);
        float _2690 = _2658 - (_2681 * _2682);
        float _2732;
        float _2733;
        float _2734;
        if (dot(float3(_2686, _2688, _2690), float3(_2686, _2688, _2690)) < 9.99999975e-06f)
        {
            float _2723 = dot(float3(_2672, _2673, _2674), float3(_2679, _2680, _2681));
            _2732 = _2672 - (_2723 * _2679);
            _2733 = _2673 - (_2723 * _2680);
            _2734 = _2674 - (_2723 * _2681);
        }
        else
        {
            _2732 = _2686;
            _2733 = _2688;
            _2734 = _2690;
        }
        float _2738 = rsqrt(dot(float3(_2732, _2733, _2734), float3(_2732, _2733, _2734)));
        float _2739 = _2738 * _2732;
        float _2740 = _2738 * _2733;
        float _2741 = _2738 * _2734;
        float _2744 = (_2741 * _2680) - (_2740 * _2681);
        float _2747 = (_2739 * _2681) - (_2741 * _2679);
        float _2750 = (_2740 * _2679) - (_2739 * _2680);
        float _2754 = rsqrt(dot(float3(_2744, _2747, _2750), float3(_2744, _2747, _2750)));
        float _2755 = _2744 * _2754;
        float _2756 = _2747 * _2754;
        float _2757 = _2750 * _2754;
        bool _2761 = dot(float3(_2755, _2756, _2757), float3(_2672, _2673, _2674)) < 0.0f;
        float _2765 = rsqrt(dot(float3(_2148, _2149, _2150), float3(_2148, _2149, _2150)));
        float _2766 = _2765 * _2148;
        float _2767 = _2765 * _2149;
        float _2768 = _2765 * _2150;
        float4 _2792 = HighlightMatCap.Sample(anisotropicWrap, float2(min(max((dot(float3(_2766, _2767, _2768), float3(_2739, _2740, _2741)) * 0.5f) + 0.5f, 0.0f), 1.0f), min(max(0.5f - (dot(float3(_2766, _2767, _2768), float3(_2761 ? ((-0.0f) - _2755) : _2755, _2761 ? ((-0.0f) - _2756) : _2756, _2761 ? ((-0.0f) - _2757) : _2757)) * 0.5f), 0.0f), 1.0f)));
        float _2801 = min(max(dot(float3(_2679, _2680, _2681), float3(_2625, _2626, _2627)), 0.0f), 1.0f);
        float _2802 = _2801 * _2801;
        float _2806 = min(max((_1453 + (-0.300000012f)) * 4.0f, 0.0f), 1.0f);
        float _2811 = min(max((_1454 + (-0.800000012f)) * 5.00000048f, 0.0f), 1.0f);
        float _2822 = (((_2806 * _2806) * (3.0f - (_2806 * 2.0f))) * (((_2811 * _2811) * (3.0f - (_2811 * 2.0f))) - _1454)) + _1454;
        _2695 = (_2802 * _2792.x) * _2822;
        _2697 = (_2802 * _2792.y) * _2822;
        _2699 = (_2802 * _2792.z) * _2822;
    }
    else
    {
        _2695 = 0.0f;
        _2697 = 0.0f;
        _2699 = 0.0f;
    }
    float _2701 = _1643 * 0.318309963f;
    float _2702 = _1646 * 0.318309963f;
    float _2703 = _1649 * 0.318309963f;
    float _2704 = dot(float3(_2701, _2702, _2703), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2707 = _1497 ? P.KeyEnergy.x : 3.5f;
    float _2708 = _1497 ? P.KeyEnergy.y : 3.5f;
    float _2709 = _1497 ? P.KeyEnergy.z : 3.5f;
    float _2710 = _2336 * _1530;
    float _2713 = ((_2267 + (-1.0f)) * 0.150000006f) + 0.5f;
    float _2714 = _1530 * 0.0f;
    float _2715 = max(0.0f, _2714);
    float _2716 = _1497 ? P.KeyDirection.x : (-0.383022219f);
    float _2717 = _1497 ? P.KeyDirection.y : (-0.178606197f);
    float _2718 = _1497 ? P.KeyDirection.z : 0.906307817f;
    float _2722 = P.Visibility.x * P.Visibility.x;
    float _2829;
    if (_1497)
    {
        _2829 = ((_2722 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _2829 = _2722;
    }
    float _2831 = P.Visibility.z * P.Visibility.z;
    float _3106;
    float _3107;
    float _3108;
    float _3109;
    float _3110;
    float _3111;
    if (_2715 > 0.00100000005f)
    {
        float _2833 = dot(float3(_201, _203, _205), float3(_2716, _2717, _2718));
        float _2837 = min(max(_2833, 0.0f), 1.0f);
        float _2843 = (_2837 + _2058) + ((((_2833 * 0.5f) + 0.5f) - _2837) * _302);
        float _2846 = min(max(_2843 * 5.0f, 0.0f), 1.0f);
        float _2850 = (_2846 * _2846) * (3.0f - (_2846 * 2.0f));
        float _2852 = _2850 * min(_2829, _2831);
        float _2858 = (_2850 * _2831) * min(max(_2843 / max(_2061, 9.99999975e-05f), 0.0f), 1.0f);
        float _2861 = (_2715 * 0.318309993f) * _2829;
        float _2865 = dot(float3(_144, _143, _145), float3(_2716, _2717, _2718)) + 1.0f;
        float _2868 = min(max(_2865, 0.0f), 1.0f) * 5.0f;
        float _2870 = min(max(_2868, 0.0f), 1.0f);
        float _2871 = _2870 * _2870;
        float _2872 = _2870 * 2.0f;
        float _2873 = 3.0f - _2872;
        float _2874 = _2871 * _2873;
        float _2875 = _2874 * 0.25f;
        float _2885 = _2852 * _2707;
        float _2888 = _2716 + _144;
        float _2889 = _2717 + _143;
        float _2890 = _2718 + _145;
        float _2891 = dot(float3(_2888, _2889, _2890), float3(_2888, _2889, _2890));
        float _2895 = min(max(_2160, 0.0f), 1.0f);
        float _2897 = rsqrt(max(_2891, 9.99999975e-05f));
        float _2901 = min(max(abs(_1935) + 9.99999975e-05f, 0.0f), 1.0f);
        float _2903 = (_1935 + _2833) * _2897;
        float _2906 = min(max(_2865 * _2897, 0.0f), 1.0f);
        float _2908 = (_2337 * _1222) + 0.0399999991f;
        float _2910 = min(max(_2903, 0.0f), 1.0f);
        float _2914 = (((_2372 * _2910) - _2910) * _2910) + 1.0f;
        float _2916 = sqrt(max(_2372, 9.99999975e-06f));
        float _2917 = 1.0f - _2916;
        float _2929 = (_2372 / ((_2914 * _2914) * 3.14159274f)) * (0.5f / ((((_2917 * _2901) + _2916) * _2837) + (((_2917 * _2837) + _2916) * _2901)));
        float _2930 = 1.0f - _2906;
        float _2931 = _2930 * _2930;
        float _2933 = (_2931 * _2931) * _2930;
        float _2937 = min(max(_2908 * 50.0f, 0.0f), 1.0f) * _2933;
        float _2938 = 1.0f - _2933;
        float _2939 = _2837 * _2852;
        float _2940 = _2160 * 10.0f;
        float _2942 = min(max(_2940, 0.0f), 1.0f);
        float _2943 = _2942 * _2942;
        float _2944 = _2161 * 2.0f;
        float _2945 = _2944 + (-1.0f);
        float _2946 = _2945 * 0.0f;
        float _2947 = _2946 * _2943;
        float _2948 = _2942 * 2.0f;
        float _2949 = 3.0f - _2948;
        float _2950 = _2947 * _2949;
        float _2951 = dot(float3(P.Tangent.xyz), float3(_201, _203, _205));
        float _2954 = _2951 * _2951;
        float _2955 = _2954 + 1.0f;
        float _2956 = rsqrt(_2955);
        float _2957 = P.Normal.x * _2951;
        float _2958 = P.Tangent.x - _2957;
        float _2959 = _2956 * _2958;
        float _2960 = P.Normal.y * _2951;
        float _2961 = P.Tangent.y - _2960;
        float _2962 = _2956 * _2961;
        float _2963 = P.Normal.z * _2951;
        float _2964 = P.Tangent.z - _2963;
        float _2965 = _2956 * _2964;
        float _2966 = _203 * _2965;
        float _2967 = _205 * _2962;
        float _2968 = _2966 - _2967;
        float _2969 = _205 * _2959;
        float _2970 = _201 * _2965;
        float _2971 = _2969 - _2970;
        float _2972 = _201 * _2962;
        float _2973 = _203 * _2959;
        float _2974 = _2972 - _2973;
        float _2979 = rsqrt(max(dot(float3(_2968, _2971, _2974), float3(_2968, _2971, _2974)), 9.99999975e-05f));
        float _2980 = _2979 * _2968;
        float _2981 = _2979 * _2971;
        float _2982 = _2979 * _2974;
        float _2983 = dot(float3(_2959, _2962, _2965), float3(_144, _143, _145));
        float _2986 = dot(float3(_2959, _2962, _2965), float3(_2716, _2717, _2718));
        float _2989 = dot(float3(_2980, _2981, _2982), float3(_144, _143, _145));
        float _2992 = dot(float3(_2980, _2981, _2982), float3(_2716, _2717, _2718));
        float _2996 = min(max(_2455, 0.0f), 1.0f);
        float _2997 = _2996 * _2996;
        float _3000 = max(_2997 * (_2950 + 1.0f), 0.00100000005f);
        float _3001 = 1.0f - _2950;
        float _3002 = _3001 * _2997;
        float _3003 = max(_3002, 0.00100000005f);
        float _3004 = 1.0f / _3000;
        float _3007 = ((_2986 + _2983) * _2897) * _3004;
        float _3008 = 1.0f / _3003;
        float _3011 = ((_2992 + _2989) * _2897) * _3008;
        float _3018 = 1.0f / max(((_3007 * _3007) + (_2903 * _2903)) + (_3011 * _3011), 9.99999975e-05f);
        float _3019 = _3000 * _2983;
        float _3020 = _2989 * _3003;
        float _3021 = _3020 * _3020;
        float _3022 = _3000 * _2986;
        float _3023 = _2992 * _3003;
        float _3024 = _3023 * _3023;
        float _3027 = min((_2897 * _2897) * _2891, 1.0f);
        float _3064 = (((_3027 * _3027) * (_2997 * _2875)) * rsqrt(((1.0f / (_2906 + 0.00100000005f)) * ((_2997 * 0.75f) + 0.25f)) + (_2997 * _2997))) * min(((_3018 * _3018) * ((_3004 * 0.318309873f) * _3008)) * (0.5f / max((sqrt(((_3019 * _3019) + (_2901 * _2901)) + _3021) * _2837) + (sqrt(((_3022 * _3022) + (_2837 * _2837)) + _3024) * _2901), 9.99999975e-05f)), 4096.0f);
        float _3065 = 1.0f - _2895;
        float _3078 = _2852 * _2852;
        _3106 = ((_2709 * _1486) * _2861) * _2858;
        _3107 = ((_2708 * _1485) * _2861) * _2858;
        _3108 = ((_2707 * _1483) * _2861) * _2858;
        _3109 = (_2885 * _2715) * ((_3064 * _2895) + (((_3065 * _2939) * _2929) * (_2937 + (_2938 * ((_2415 * _1222) + 0.0399999991f)))));
        _3110 = (((_2895 * ((_3078 * (_2708 - _2707)) + _2885)) * _3064) + (((((_2852 * _2708) * _2939) * _3065) * _2929) * (_2937 + (_2938 * _2908)))) * _2715;
        _3111 = (((_2895 * ((_3078 * (_2709 - _2707)) + _2885)) * _3064) + (((((_2852 * _2709) * _2939) * _3065) * _2929) * (_2937 + (_2938 * ((_2440 * _1222) + 0.0399999991f))))) * _2715;
    }
    else
    {
        _3106 = 0.0f;
        _3107 = 0.0f;
        _3108 = 0.0f;
        _3109 = 0.0f;
        _3110 = 0.0f;
        _3111 = 0.0f;
    }
    float _3260 = _1849 + _1095;
    if (((_3260 + (-0.833299994f)) + ((1.5f - _3260) * ((_1095 < 0.99000001f) ? 0.0f : 1.0f))) < 0.0f)
    {
        discard;
    }
    float _3273 = max((((((((((_1480 * 0.305577576f) * ((_2066 * (_1643 - _2053)) + _2053)) * _2083) + ((_1554 * _1483) * _1587)) + _2420) + ((((((_2333 - _2608) * _2336) + _2608) * _2546) - _2420) * _2160)) + ((_2695 * _2713) * ((((_2701 - _1554) + ((_2704 - _2701) * 0.5f)) * _2710) + _1554))) + _3108) + _3109) + ((((((_1923 * ((_1650 - _1554) + ((_1654 - _1650) * 0.200000003f))) + _1554) * _2017) * _1996) * _2011) * (((min(max(abs(_2009 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1934) + 1.0f)), 0.0f);
    float _3276 = max((((((((((_1481 * 0.305577576f) * ((_2066 * (_1646 - _2055)) + _2055)) * _2083) + ((_1555 * _1485) * _1587)) + _2431) + ((((((_2334 - _2614) * _2336) + _2614) * _2546) - _2431) * _2160)) + ((_2697 * _2713) * ((((_2702 - _1555) + ((_2704 - _2702) * 0.5f)) * _2710) + _1555))) + _3107) + _3110) + (((((_2017 * 0.533334017f) * ((_1923 * ((_1652 - _1555) + ((_1654 - _1652) * 0.200000003f))) + _1555)) * _1996) * _2011) * (((min(max(2.0f - abs(_2009 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1934) + 1.0f)), 0.0f);
    float _3278 = max((((((((((_1482 * 0.305577576f) * ((_2066 * (_1649 - _2057)) + _2057)) * _2083) + ((_1556 * _1486) * _1587)) + _2445) + ((((((_2335 - _2620) * _2336) + _2620) * _2546) - _2445) * _2160)) + ((_2699 * _2713) * ((((_2703 - _1556) + ((_2704 - _2703) * 0.5f)) * _2710) + _1556))) + _3106) + _3111) + (((((_2017 * 0.199999988f) * ((_1923 * ((_1653 - _1556) + ((_1654 - _1653) * 0.200000003f))) + _1556)) * _1996) * _2011) * (((min(max(2.0f - abs(_2009 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1934) + 1.0f)), 0.0f);
    Result.x = min(_3273, 32256.0f);
    Result.y = min(_3276, 32256.0f);
    Result.z = min(_3278, 32256.0f);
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
