// @domain Surface
// @vertexModifier ModifySurfaceVertex
// Generated from DXIL. See the material program manifest for stage and resource bindings.
float3 OutlineSettings = float3(10, 0.04, 0.5); // @group("Outline")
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
#include "../../../../Shaders/Surfaces/Portrait/PortraitOutline.hlsli"

// Only the depth draw tests coverage. Color uses the resulting equal depth.
float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    clip(PortraitDitherCoverage(Input, BaseColorMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()).a));
    SurfaceMask = float4(1, 1, 1, 1);
    return 0;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, false, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, true);
    P.Animation.z += PhaseSeconds;
    float4 Result = 0;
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
    float _69 = P.Normal.w * _68;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _99 = Expanded.x;
    float _100 = Expanded.y;
    float _101 = Expanded.z;
    float _102 = (-0.0f) - _99;
    float _104 = (-0.0f) - _100;
    float _105 = (-0.0f) - _101;
    float _111 = rsqrt(dot(float3(_102, _104, _105), float3(_102, _104, _105)));
    float _116 = P.Projection.w * 0.0f;
    float _130;
    float _131;
    float _132;
    if (!(_116 >= 1.0f))
    {
        float _118 = _111 * _102;
        float _119 = _111 * _104;
        float _120 = _111 * _105;
        _130 = _119;
        _131 = _118;
        _132 = _120;
    }
    else
    {
        float _125 = (-0.0f) - P.ViewForward.x;
        float _127 = (-0.0f) - P.ViewForward.y;
        float _129 = (-0.0f) - P.ViewForward.z;
        _130 = _127;
        _131 = _125;
        _132 = _129;
    }
    float _137 = P.Animation.z * 0.000138888892f;
    float _140 = frac(abs(_137));
    float _141 = (-0.0f) - _137;
    float _143 = (-0.0f) - _140;
    float _144 = (_137 >= _141) ? _140 : _143;
    float _145 = _144 * (-7200.0f);
    float _147 = _145 * 0.5f;
    float _149 = float(P.FaceSign.x > 0.0f);
    float _150 = _149 * 0.0f;
    float _155 = ddx_coarse(P.UVPair.z);
    float _159 = ddx_coarse(P.UVPair.w);
    float _163 = ddy_coarse(P.UVPair.z);
    float _167 = ddy_coarse(P.UVPair.w);
    float _255;
    float _256;
    if (max(_150, _150) > 0.5f)
    {
        float _173 = ddx_coarse(P.RelativePosition.x);
        float _175 = ddx_coarse(P.RelativePosition.y);
        float _177 = ddx_coarse(P.RelativePosition.z);
        float _178 = ddy_coarse(P.RelativePosition.x);
        float _179 = ddy_coarse(P.RelativePosition.y);
        float _180 = ddy_coarse(P.RelativePosition.z);
        float _181 = dot(float2(_155, _159), float2(_155, _159));
        float _185 = dot(float2(_163, _167), float2(_163, _167));
        float _189 = max(max(_181, _185), 9.99999968e-21f);
        float _199 = _189 * max(max(dot(float3(_173, _175, _177), float3(_173, _175, _177)), dot(float3(_178, _179, _180), float3(_178, _179, _180))), 9.99999968e-21f);
        float _200 = _155 * _167;
        float _201 = _159 * _163;
        float _202 = _200 - _201;
        float _203 = _155 * _178;
        float _204 = _163 * _173;
        float _205 = _203 - _204;
        float _206 = _155 * _179;
        float _207 = _163 * _175;
        float _208 = _206 - _207;
        float _209 = _155 * _180;
        float _210 = _163 * _177;
        float _211 = _209 - _210;
        float _212 = dot(float3(_205, _208, _211), float3(_205, _208, _211));
        float _215 = _189 * _189;
        float _216 = _215 * 9.99999996e-13f;
        float _218 = _181 * _185;
        float _222 = rsqrt(max(_218, _216)) * abs(_202);
        float _223 = _222 + (-0.00499999989f);
        float _225 = _223 * 40.0000038f;
        float _228 = min(max(_225, 0.0f), 1.0f);
        float _229 = _199 * 1.00000001e-10f;
        float _231 = _212 - _229;
        float _232 = _199 * 9.89999993e-09f;
        float _234 = _231 / _232;
        float _236 = min(max(_234, 0.0f), 1.0f);
        float _237 = _228 * _236;
        float _238 = _237 * _237;
        float _242 = ((_202 >= 0.0f) ? (-1.0f) : 1.0f) * _211;
        float _243 = _199 * 9.99999996e-13f;
        float _246 = _242 * rsqrt(max(_212, _243));
        float _247 = _236 * 2.0f;
        float _249 = 3.0f - _247;
        float _251 = _228 * 2.0f;
        float _252 = 3.0f - _251;
        float _253 = _252 * _249;
        float _254 = _238 * _253;
        _255 = _246;
        _256 = _254;
    }
    else
    {
        _255 = 0.0f;
        _256 = 0.0f;
    }
    bool _257 = _150 > 0.5f;
    float _637;
    float _638;
    float _639;
    if (_257)
    {
        float _264 = ((_255 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_256, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _268 = P.UVPair.w * (-2.0f);
        float _270 = _268 * _264;
        float _271 = P.UVPair.w + _270;
        float _273 = P.UVPair.z * 2.0f;
        float _274 = _273 * 75.0f;
        float _276 = _147 * 0.25f;
        float _278 = _271 * 50.0f;
        float _280 = _276 + _278;
        float _281 = floor(_274);
        float _282 = floor(_280);
        float _283 = _280 - _282;
        float _284 = _281 * 123.449997f;
        float _286 = frac(_284);
        float _287 = _282 * 345.559998f;
        float _289 = frac(_287);
        float _290 = _286 + 34.5600014f;
        float _292 = _289 + 34.5600014f;
        float _293 = dot(float2(_286, _289), float2(_290, _292));
        float _296 = _286 + _293;
        float _297 = _289 + _293;
        float _298 = _296 * _297;
        float _299 = frac(_298);
        float _303 = dot(float2(_286, _289), float2(_286 + 39.5600014f, _289 + 39.5600014f));
        float _306 = _144 * (-360.0f);
        float _317 = min(max(min(max(cos(frac((_303 + _286) * (_303 + _289)) * _306), 0.0f), 1.0f), 0.0f), 1.0f);
        float _321 = (_317 * _317) * (3.0f - (_317 * 2.0f));
        float _322 = _299 * 6.28310013f;
        float _324 = _147 + _322;
        float _326 = sin(_324) * 0.5f;
        float _327 = _324 + _326;
        float _329 = _324 + sin(_327);
        float _330 = sin(_329);
        float _331 = _274 - _281;
        float _332 = _331 + (-0.5f);
        float _334 = _271 * 30.0f;
        float _337 = sin(_334) * 0.5f;
        float _338 = _299 + (-0.5f);
        float _340 = abs(_338) * 0.800000012f;
        float _342 = 0.400000006f - _340;
        float _344 = _337 * _342;
        float _345 = _332 - _344;
        float _346 = _345 * _345;
        float _347 = _330 * 0.430000007f;
        float _349 = _346 - _347;
        float _350 = _283 + (-0.5f);
        float _351 = _350 - _349;
        float _352 = _345 * 0.5f;
        float _362 = min(max((sqrt((_351 * _351) + (_352 * _352)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _363 = _349 + 0.5f;
        float _364 = _283 / _363;
        float _366 = min(max(_364, 0.0f), 1.0f);
        float _367 = _351 * (-20.0f);
        float _370 = min(max(_367, 0.0f), 1.0f);
        float _372 = abs(_352) + (-0.0500000007f);
        float _373 = _372 * (-25.0f);
        float _376 = min(max(_373, 0.0f), 1.0f);
        float _377 = _366 * _370;
        float _378 = _377 * _376;
        float _379 = _378 * _378;
        float _380 = _264 * 11.3400002f;
        float _382 = 5.67000008f - _380;
        float _384 = _271 + _382;
        float _385 = P.UVPair.z + 5.67000008f;
        float _386 = _385 * 2.0f;
        float _387 = _386 * 75.0f;
        float _388 = _384 * 50.0f;
        float _389 = _276 + _388;
        float _390 = floor(_387);
        float _391 = floor(_389);
        float _392 = _389 - _391;
        float _393 = _390 * 123.449997f;
        float _394 = frac(_393);
        float _395 = _391 * 345.559998f;
        float _396 = frac(_395);
        float _397 = _394 + 34.5600014f;
        float _398 = _396 + 34.5600014f;
        float _399 = dot(float2(_394, _396), float2(_397, _398));
        float _402 = _394 + _399;
        float _403 = _396 + _399;
        float _404 = _402 * _403;
        float _405 = frac(_404);
        float _408 = dot(float2(_394, _396), float2(_394 + 39.5600014f, _396 + 39.5600014f));
        float _420 = min(max(min(max(cos(frac((_408 + _394) * (_408 + _396)) * _306), 0.0f), 1.0f), 0.0f), 1.0f);
        float _424 = (_420 * _420) * (3.0f - (_420 * 2.0f));
        float _425 = _405 * 6.28310013f;
        float _426 = _147 + _425;
        float _428 = sin(_426) * 0.5f;
        float _429 = _426 + _428;
        float _431 = _426 + sin(_429);
        float _432 = sin(_431);
        float _433 = _387 - _390;
        float _434 = _433 + (-0.5f);
        float _435 = _384 * 30.0f;
        float _437 = sin(_435) * 0.5f;
        float _438 = _405 + (-0.5f);
        float _440 = abs(_438) * 0.800000012f;
        float _441 = 0.400000006f - _440;
        float _442 = _437 * _441;
        float _443 = _434 - _442;
        float _444 = _443 * _443;
        float _445 = _432 * 0.430000007f;
        float _446 = _444 - _445;
        float _447 = _392 + (-0.5f);
        float _448 = _447 - _446;
        float _449 = _443 * 0.5f;
        float _457 = min(max((sqrt((_448 * _448) + (_449 * _449)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _458 = _446 + 0.5f;
        float _459 = _392 / _458;
        float _461 = min(max(_459, 0.0f), 1.0f);
        float _462 = _448 * (-20.0f);
        float _464 = min(max(_462, 0.0f), 1.0f);
        float _466 = abs(_449) + (-0.0500000007f);
        float _467 = _466 * (-25.0f);
        float _469 = min(max(_467, 0.0f), 1.0f);
        float _470 = _461 * _464;
        float _471 = _470 * _469;
        float _472 = _471 * _471;
        float _473 = _264 * 24.6800003f;
        float _475 = 12.3400002f - _473;
        float _477 = _271 + _475;
        float _478 = P.UVPair.z + 12.3400002f;
        float _479 = _478 * 2.0f;
        float _480 = _479 * 75.0f;
        float _481 = _477 * 50.0f;
        float _482 = _276 + _481;
        float _483 = floor(_480);
        float _484 = floor(_482);
        float _485 = _482 - _484;
        float _486 = _483 * 123.449997f;
        float _487 = frac(_486);
        float _488 = _484 * 345.559998f;
        float _489 = frac(_488);
        float _490 = _487 + 34.5600014f;
        float _491 = _489 + 34.5600014f;
        float _492 = dot(float2(_487, _489), float2(_490, _491));
        float _495 = _487 + _492;
        float _496 = _489 + _492;
        float _497 = _495 * _496;
        float _498 = frac(_497);
        float _501 = dot(float2(_487, _489), float2(_487 + 39.5600014f, _489 + 39.5600014f));
        float _513 = min(max(min(max(cos(frac((_501 + _487) * (_501 + _489)) * _306), 0.0f), 1.0f), 0.0f), 1.0f);
        float _517 = (_513 * _513) * (3.0f - (_513 * 2.0f));
        float _518 = _498 * 6.28310013f;
        float _519 = _147 + _518;
        float _521 = sin(_519) * 0.5f;
        float _522 = _519 + _521;
        float _524 = _519 + sin(_522);
        float _525 = sin(_524);
        float _526 = _480 - _483;
        float _527 = _526 + (-0.5f);
        float _528 = _477 * 30.0f;
        float _530 = sin(_528) * 0.5f;
        float _531 = _498 + (-0.5f);
        float _533 = abs(_531) * 0.800000012f;
        float _534 = 0.400000006f - _533;
        float _535 = _530 * _534;
        float _536 = _527 - _535;
        float _537 = _536 * _536;
        float _538 = _525 * 0.430000007f;
        float _539 = _537 - _538;
        float _540 = _485 + (-0.5f);
        float _541 = _540 - _539;
        float _542 = _536 * 0.5f;
        float _550 = min(max((sqrt((_541 * _541) + (_542 * _542)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _551 = _539 + 0.5f;
        float _552 = _485 / _551;
        float _554 = min(max(_552, 0.0f), 1.0f);
        float _555 = _541 * (-20.0f);
        float _557 = min(max(_555, 0.0f), 1.0f);
        float _559 = abs(_542) + (-0.0500000007f);
        float _560 = _559 * (-25.0f);
        float _562 = min(max(_560, 0.0f), 1.0f);
        float _563 = _554 * _557;
        float _564 = _563 * _562;
        float _565 = _564 * _564;
        float _598 = (((((((3.0f - (_461 * 2.0f)) * _424) * (3.0f - (_464 * 2.0f))) * (3.0f - (_469 * 2.0f))) * _472) + (((((3.0f - (_366 * 2.0f)) * _321) * (3.0f - (_370 * 2.0f))) * (3.0f - (_376 * 2.0f))) * _379)) + (((((3.0f - (_554 * 2.0f)) * _517) * (3.0f - (_557 * 2.0f))) * (3.0f - (_562 * 2.0f))) * _565)) * 0.5f;
        float _627 = (((((_362 * _362) * _321) * (3.0f - (_362 * 2.0f))) * min(max(_330 * (-2.0f), 0.0f), 1.0f)) + ((((_457 * _457) * _424) * (3.0f - (_457 * 2.0f))) * min(max(_432 * (-2.0f), 0.0f), 1.0f))) + ((((_550 * _550) * _517) * (3.0f - (_550 * 2.0f))) * min(max(_525 * (-2.0f), 0.0f), 1.0f));
        float _635 = min(max(_598, 0.0f), 1.0f) * 0.300000012f;
        _637 = _635;
        _638 = min(max(_627, 0.0f), 1.0f);
        _639 = min(max(_627 + _598, 0.0f), 1.0f);
    }
    else
    {
        _637 = 0.0f;
        _638 = 0.0f;
        _639 = 0.0f;
    }
    bool _644 = _150 != 0.0f;
    float _823;
    if (_644)
    {
        float _648 = P.UVPair.z * 450.0f;
        float _651 = P.UVPair.w * 350.0f;
        float _653 = floor(_648);
        float _654 = floor(_651);
        float _655 = frac(_648);
        float _656 = frac(_651);
        float _657 = _655 + (-0.5f);
        float _659 = min(_657 * _657, 0.100000001f);
        float _662 = (_655 < 0.5f) ? (-1.0f) : 1.0f;
        float _664 = (_656 < 0.5f) ? (-1.0f) : 1.0f;
        float _666 = frac(_653 * 123.449997f);
        float _668 = frac(_654 * 345.559998f);
        float _669 = _666 + 34.7600021f;
        float _671 = _668 + 34.7600021f;
        float _672 = dot(float2(_666, _668), float2(_669, _671));
        float _678 = frac((_672 + _666) * (_672 + _668));
        float _679 = _678 * _678;
        float _684 = frac(_678 * 123.0f) - (_678 * _659);
        float _685 = _655 - _678;
        float _686 = _656 - _684;
        float _687 = dot(float2(_685, _686), float2(_685, _686));
        float _690 = mad(_679, 0.200000003f, 0.160000011f);
        float _707 = ((((frac((_679 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_687 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_687 - (_690 * _690)) : 10000.0f;
        float _711 = frac((_662 + _653) * 123.449997f);
        float _712 = _711 + 34.7600021f;
        float _713 = dot(float2(_711, _668), float2(_712, _671));
        float _719 = frac((_713 + _711) * (_713 + _668));
        float _720 = _719 * _719;
        float _724 = frac(_719 * 123.0f) - (_719 * _659);
        float _725 = _719 + _662;
        float _726 = _655 - _725;
        float _727 = _656 - _724;
        float _728 = dot(float2(_726, _727), float2(_726, _727));
        float _731 = mad(_720, 0.200000003f, 0.160000011f);
        float _743 = ((((frac((_720 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_728 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_728 - (_731 * _731)) : 10000.0f;
        float _746 = frac((_664 + _654) * 345.559998f);
        float _747 = _746 + 34.7600021f;
        float _748 = dot(float2(_666, _746), float2(_669, _747));
        float _754 = frac((_748 + _666) * (_748 + _746));
        float _755 = _754 * _754;
        float _760 = (frac(_754 * 123.0f) - (_754 * _659)) + _664;
        float _761 = _655 - _754;
        float _762 = _656 - _760;
        float _763 = dot(float2(_761, _762), float2(_761, _762));
        float _766 = mad(_755, 0.200000003f, 0.160000011f);
        float _778 = ((((frac((_755 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_763 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_763 - (_766 * _766)) : 10000.0f;
        float _779 = dot(float2(_711, _746), float2(_712, _747));
        float _785 = frac((_779 + _711) * (_779 + _746));
        float _786 = _785 * _785;
        float _787 = _785 + _662;
        float _792 = (frac(_785 * 123.0f) - (_785 * _659)) + _664;
        float _793 = _655 - _787;
        float _794 = _656 - _792;
        float _795 = dot(float2(_793, _794), float2(_793, _794));
        float _798 = mad(_786, 0.200000003f, 0.160000011f);
        float _810 = ((((frac((_786 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_795 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_795 - (_798 * _798)) : 10000.0f;
        bool _811 = _743 < _707;
        float _812 = _811 ? _743 : _707;
        bool _813 = _778 < _812;
        float _814 = _813 ? _778 : _812;
        bool _815 = _810 < _814;
        bool _816 = _813 || _815;
        float _819 = _816 ? (_815 ? _786 : _755) : (_811 ? _720 : _679);
        float frontier_phi_9_8_ladder;
        if (!((_815 ? _810 : _814) >= 9999.0f))
        {
            float _854 = _655 - (_816 ? (_815 ? _787 : _754) : (_811 ? _725 : _678));
            float _855 = _656 - (_816 ? (_815 ? _792 : _760) : (_811 ? _724 : _684));
            float _857 = atan(_855 / _854);
            bool _858 = _854 < 0.0f;
            bool _859 = _854 == 0.0f;
            bool _860 = _855 >= 0.0f;
            bool _861 = _855 < 0.0f;
            float _888;
            if (_859 && _860)
            {
                _888 = 1.57079637f;
            }
            else
            {
                float frontier_phi_13_14_ladder;
                if (_859 && _861)
                {
                    frontier_phi_13_14_ladder = -1.57079637f;
                }
                else
                {
                    float frontier_phi_13_14_ladder_17_ladder;
                    if (_858 && _861)
                    {
                        frontier_phi_13_14_ladder_17_ladder = _857 + (-3.14159274f);
                    }
                    else
                    {
                        frontier_phi_13_14_ladder_17_ladder = (_858 && _860) ? (_857 + 3.14159274f) : _857;
                    }
                    frontier_phi_13_14_ladder = frontier_phi_13_14_ladder_17_ladder;
                }
                _888 = frontier_phi_13_14_ladder;
            }
            float _920 = min(max((((((sin(((_819 * 10.0f) + (P.Animation.z * 0.450000018f)) + (_888 * 5.0f)) * 0.0299999993f) + 1.0f) + (sin((_888 * 3.0f) + (P.Animation.z * 0.300000012f)) * 0.0500000007f)) * sqrt((_854 * _854) + (_855 * _855))) - mad(_819, 0.200000003f, 0.160000011f)) * (-3.12499976f), 0.0f), 1.0f);
            float _927 = min(max(((_920 * _920) * 5.0f) * (3.0f - (_920 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_9_8_ladder = min(max(((_927 * _927) * (3.0f - (_927 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _819) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_9_8_ladder = 0.0f;
        }
        _823 = frontier_phi_9_8_ladder;
    }
    else
    {
        _823 = 0.0f;
    }
    float4 _833 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _835 = _833.x;
    float _836 = _833.y;
    float _837 = _833.z;
    float4 _845 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _885;
    if (_257)
    {
        _885 = StreakMasks.SampleGrad(anisotropicWrap, float2((P.UVPair.z * 20.0f) + 0.100000001f, (P.UVPair.w * 10.0f) + 0.100000001f), float2(_155 * 20.0f, _159 * 10.0f), float2(_163 * 20.0f, _167 * 10.0f)).z;
    }
    else
    {
        _885 = 0.0f;
    }
    float _1025;
    float _1026;
    float _1027;
    if (_644)
    {
        float4 _949 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _952 = _949.y;
        float _953 = _949.z;
        float _956 = _952 * _639;
        float _959 = (max(_885, 0.600000024f) * _885) * _949.w;
        float _964 = min(max((1.0f - _956) * _823, 0.0f), 1.0f) * _949.x;
        float _969 = min(max(((_956 + _953) + _959) + _964, 0.0f), 1.0f);
        float _970 = _952 * _637;
        float _975 = (min(max(_952 * _638, 0.0f), 1.0f) * (0.300000012f - _970)) + _970;
        float _980 = ((0.300000012f - _975) * min(max(_964, 0.0f), 1.0f)) + _975;
        float _985 = ((0.800000012f - _980) * min(max(_953, 0.0f), 1.0f)) + _980;
        float _1000 = (1.0f - min(dot(float3(_835, _836, _837), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _985) * min(max(_959, 0.0f), 1.0f)) + _985, 0.0f), 1.0f);
        float _1004 = ((_969 * 1.20000005f) * _1000) + 1.0f;
        float _1005 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_835, _836, _837));
        float _1012 = 1.0f - min(_1000, _969);
        _1025 = ((_1004 * (_835 - _1005)) + _1005) * _1012;
        _1026 = ((_1004 * (_836 - _1005)) + _1005) * _1012;
        _1027 = ((_1004 * (_837 - _1005)) + _1005) * _1012;
    }
    else
    {
        _1025 = _835;
        _1026 = _836;
        _1027 = _837;
    }
    float _1031 = dot(float3(_1025, _1026, _1027), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _1037 = (_1031 + 1.0f) + (((-0.819999993f) - _1031) * min(max(_845.x, 0.0f), 1.0f));
    float _1038 = _1037 * _1025;
    float _1039 = _1037 * _1026;
    float _1040 = _1037 * _1027;
    float _1046 = P.Visibility.z * P.Visibility.z;
    float _1047 = P.Visibility.x * P.Visibility.x;
    float _1059;
    float _1061;
    float _1062;
    float _1063;
    float _1065;
    float _1067;
    float _1069;
    float _1070;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _1057 = P.KeyDirection.w * 0.0f;
        float _1058 = _1057 + 1.0f;
        _1059 = P.KeyEnergy.x;
        _1061 = P.KeyEnergy.y;
        _1062 = P.KeyEnergy.z;
        _1063 = P.KeyDirection.x;
        _1065 = P.KeyDirection.y;
        _1067 = P.KeyDirection.z;
        _1069 = ((_1047 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _1070 = _1058;
    }
    else
    {
        _1059 = 3.5f;
        _1061 = 3.5f;
        _1062 = 3.5f;
        _1063 = -0.383022219f;
        _1065 = -0.178606197f;
        _1067 = 0.906307817f;
        _1069 = _1047;
        _1070 = 1.0f;
    }
    float _1071 = 1.0f - _1070;
    float _1075 = max(min(max(_1071, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1076 = min(_1069, _1046);
    float _1077 = _1076 * _1059;
    float _1078 = _1076 * _1061;
    float _1079 = _1076 * _1062;
    float _1082 = (_1077 - (_1077 * _1075)) * 0.318309993f;
    float _1086 = (_1078 - (_1078 * _1075)) * 0.318309993f;
    float _1089 = (_1079 - (_1079 * _1075)) * 0.318309993f;
    float _1090 = dot(float3(_1082, _1086, _1089), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1096 = P.ViewForward.x * (-0.707106769f);
    float _1098 = _1096 - _1063;
    float _1099 = _1075 * _1098;
    float _1100 = _1063 + _1099;
    float _1102 = P.ViewForward.y * (-0.707106769f);
    float _1103 = _1102 - _1065;
    float _1104 = _1075 * _1103;
    float _1105 = _1065 + _1104;
    float _1106 = 0.707106769f - _1067;
    float _1108 = _1106 * _1075;
    float _1109 = _1067 + _1108;
    float _1113 = rsqrt(dot(float3(_1100, _1105, _1109), float3(_1100, _1105, _1109)));
    float _1114 = _1113 * _1100;
    float _1115 = _1113 * _1105;
    float _1116 = _1109 * _1113;
    float _1120 = rsqrt(dot(float3(_1114, _1115, _1116), float3(_1114, _1115, _1116)));
    float _1121 = _1120 * _1114;
    float _1122 = _1120 * _1115;
    float _1123 = _1116 * _1120;
    float _1124 = dot(float3(_131, _130, _132), float3(_1121, _1122, _1123));
    float4 _1134 = DetailMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1136 = _1134.y;
    float _1137 = P.Weights.z + (-0.5f);
    float _1138 = _1137 * 2.0f;
    float _1139 = P.Weights.w + (-0.5f);
    float _1140 = _1139 * 2.0f;
    float _1146 = 1.0f - dot(1.0f.xx, float2(abs(_1138), abs(_1140)));
    float _1147 = (-0.0f) - _1146;
    float _1148 = max(_1147, 0.0f);
    float _1149 = (-0.0f) - _1148;
    float _1152 = _1138 + ((_1138 >= 0.0f) ? _1149 : _1148);
    float _1155 = _1140 + ((_1140 >= 0.0f) ? _1149 : _1148);
    float _1159 = rsqrt(dot(float3(_1152, _1155, _1146), float3(_1152, _1155, _1146)));
    float _1160 = _1152 * _1159;
    float _1161 = _1155 * _1159;
    float _1162 = _1146 * _1159;
    float _1163 = P.Tangent.x * _1160;
    float _1164 = _1161 * _61;
    float _1165 = _1164 + _1163;
    float _1166 = _1162 * P.Normal.x;
    float _1167 = _1166 + _1165;
    float _1168 = P.Tangent.y * _1160;
    float _1169 = _1161 * _65;
    float _1170 = _1169 + _1168;
    float _1171 = _1162 * P.Normal.y;
    float _1172 = _1171 + _1170;
    float _1173 = P.Tangent.z * _1160;
    float _1174 = _1161 * _69;
    float _1175 = _1174 + _1173;
    float _1176 = _1162 * P.Normal.z;
    float _1177 = _1176 + _1175;
    float _1182 = _1167 * P.ViewRight.x;
    float _1184 = _1172 * P.ViewRight.y;
    float _1185 = _1184 + _1182;
    float _1187 = _1177 * P.ViewRight.z;
    float _1188 = _1187 + _1185;
    float _1193 = _1167 * P.ViewUp.x;
    float _1195 = _1172 * P.ViewUp.y;
    float _1196 = _1195 + _1193;
    float _1198 = _1177 * P.ViewUp.z;
    float _1199 = _1198 + _1196;
    float _1200 = _1188 * P.ViewRight.x;
    float _1201 = _1199 * P.ViewUp.x;
    float _1202 = _1201 + _1200;
    float _1203 = _1188 * P.ViewRight.y;
    float _1204 = _1199 * P.ViewUp.y;
    float _1205 = _1204 + _1203;
    float _1206 = _1188 * P.ViewRight.z;
    float _1207 = _1199 * P.ViewUp.z;
    float _1208 = _1207 + _1206;
    float _1209 = dot(float3(_1121, _1122, _1123), float3(_1202, _1205, _1208));
    float _1213 = min(max(_1209, 0.0f), 1.0f);
    float _1216 = min(max(_1124, 0.0f), 1.0f) * 0.200000018f;
    float _1218 = _1216 + 0.400000006f;
    float _1219 = _1218 + (-0.5f);
    float _1221 = abs(_1124) * _1219;
    float _1222 = (-1.5f) - _1221;
    float _1224 = _1136 + _1222;
    float _1225 = _1224 + 0.075000003f;
    float _1227 = _1213 + _1225;
    float _1228 = _1209 * 0.5f;
    float _1229 = _1228 + 0.5f;
    float _1230 = _1229 - _1213;
    float _1231 = _149 * _1230;
    float _1232 = _1231 + _1227;
    float _1233 = _1232 / 0.150000006f;
    float _1236 = min(max(_1233, 0.0f), 1.0f);
    float _1239 = (_1075 * (1.0f - _1069)) + _1069;
    float _1240 = _1136 * 5.0f;
    float _1242 = min(max(_1240, 0.0f), 1.0f);
    float _1243 = _1236 * _1242;
    float _1244 = _1243 * _1243;
    float _1256 = min(((min(_1239, (_1075 * (1.0f - _1046)) + _1046) * (3.0f - (_1236 * 2.0f))) * (3.0f - (_1242 * 2.0f))) * _1244, _1239);
    float _1260 = _1256 * (((_1090 - _1082) * 0.5f) + _1082);
    float _1264 = _1256 * (((_1090 - _1086) * 0.5f) + _1086);
    float _1268 = _1256 * (((_1090 - _1089) * 0.5f) + _1089);
    float _1270 = max(_1260, max(_1264, _1268));
    float _1273 = 0.5f - (_1239 * 0.400000006f);
    float _1281;
    float _1282;
    float _1283;
    if (_1270 > 1.0f)
    {
        _1281 = _1264 / _1270;
        _1282 = _1260 / _1270;
        _1283 = _1268 / _1270;
    }
    else
    {
        _1281 = _1264;
        _1282 = _1260;
        _1283 = _1268;
    }
    float _1284 = _1038 * _1282;
    float _1285 = _1039 * _1281;
    float _1286 = _1284 - _1038;
    float _1287 = _1285 - _1039;
    float _1288 = _1273 * _1286;
    float _1289 = _1273 * _1287;
    float _1290 = _1038 + _1288;
    float _1291 = _1039 + _1289;
    float _1295 = (((_1283 * _1040) - _1040) * _1273) + _1040;
    bool _1296 = _1291 < _1295;
    float _1297 = _1296 ? _1295 : _1291;
    float _1298 = _1296 ? _1291 : _1295;
    bool _1299 = _1290 < _1297;
    float _1300 = _1299 ? _1297 : _1290;
    float _1301 = _1299 ? _1290 : _1297;
    float _1303 = _1300 - min(_1301, _1298);
    float _1306 = (_1303 / (_1300 + 1.00000001e-10f)) * 1.20000005f;
    float _1311 = _1300 * ((_1256 * 0.099999994f) + 0.349999994f);
    float _1324 = abs((_1299 ? (_1296 ? 0.666666687f : (-0.333333343f)) : (_1296 ? (-1.0f) : 0.0f)) + ((_1301 - _1298) / ((_1303 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_1311 * _1260) * (((min(max(abs(_1324 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1306) + 1.0f);
    Result.y = (_1311 * _1264) * (((min(max(2.0f - abs(_1324 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1306) + 1.0f);
    Result.z = (_1311 * _1268) * (((min(max(2.0f - abs(_1324 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1306) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
