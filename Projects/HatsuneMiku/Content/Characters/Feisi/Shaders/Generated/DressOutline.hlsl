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
Texture2D HighlightMatCap; // @default(black)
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
    float _645;
    float _646;
    float _647;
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
        float _321 = min(max((min(max(cos(frac((_303 + _286) * (_303 + _289)) * _306), 0.0f), 1.0f) + (-0.300000012f)) * 1.42857146f, 0.0f), 1.0f);
        float _325 = (_321 * _321) * (3.0f - (_321 * 2.0f));
        float _326 = _299 * 6.28310013f;
        float _328 = _147 + _326;
        float _330 = sin(_328) * 0.5f;
        float _331 = _328 + _330;
        float _333 = _328 + sin(_331);
        float _334 = sin(_333);
        float _335 = _274 - _281;
        float _336 = _335 + (-0.5f);
        float _338 = _271 * 30.0f;
        float _341 = sin(_338) * 0.5f;
        float _342 = _299 + (-0.5f);
        float _344 = abs(_342) * 0.800000012f;
        float _346 = 0.400000006f - _344;
        float _348 = _341 * _346;
        float _349 = _336 - _348;
        float _350 = _349 * _349;
        float _351 = _334 * 0.430000007f;
        float _353 = _350 - _351;
        float _354 = _283 + (-0.5f);
        float _355 = _354 - _353;
        float _356 = _349 * 0.5f;
        float _366 = min(max((sqrt((_355 * _355) + (_356 * _356)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _367 = _353 + 0.5f;
        float _368 = _283 / _367;
        float _370 = min(max(_368, 0.0f), 1.0f);
        float _371 = _355 * (-20.0f);
        float _374 = min(max(_371, 0.0f), 1.0f);
        float _376 = abs(_356) + (-0.0500000007f);
        float _377 = _376 * (-25.0f);
        float _380 = min(max(_377, 0.0f), 1.0f);
        float _381 = _370 * _374;
        float _382 = _381 * _380;
        float _383 = _382 * _382;
        float _384 = _264 * 11.3400002f;
        float _386 = 5.67000008f - _384;
        float _388 = _271 + _386;
        float _389 = P.UVPair.z + 5.67000008f;
        float _390 = _389 * 2.0f;
        float _391 = _390 * 75.0f;
        float _392 = _388 * 50.0f;
        float _393 = _276 + _392;
        float _394 = floor(_391);
        float _395 = floor(_393);
        float _396 = _393 - _395;
        float _397 = _394 * 123.449997f;
        float _398 = frac(_397);
        float _399 = _395 * 345.559998f;
        float _400 = frac(_399);
        float _401 = _398 + 34.5600014f;
        float _402 = _400 + 34.5600014f;
        float _403 = dot(float2(_398, _400), float2(_401, _402));
        float _406 = _398 + _403;
        float _407 = _400 + _403;
        float _408 = _406 * _407;
        float _409 = frac(_408);
        float _412 = dot(float2(_398, _400), float2(_398 + 39.5600014f, _400 + 39.5600014f));
        float _426 = min(max((min(max(cos(frac((_412 + _398) * (_412 + _400)) * _306), 0.0f), 1.0f) + (-0.300000012f)) * 1.42857146f, 0.0f), 1.0f);
        float _430 = (_426 * _426) * (3.0f - (_426 * 2.0f));
        float _431 = _409 * 6.28310013f;
        float _432 = _147 + _431;
        float _434 = sin(_432) * 0.5f;
        float _435 = _432 + _434;
        float _437 = _432 + sin(_435);
        float _438 = sin(_437);
        float _439 = _391 - _394;
        float _440 = _439 + (-0.5f);
        float _441 = _388 * 30.0f;
        float _443 = sin(_441) * 0.5f;
        float _444 = _409 + (-0.5f);
        float _446 = abs(_444) * 0.800000012f;
        float _447 = 0.400000006f - _446;
        float _448 = _443 * _447;
        float _449 = _440 - _448;
        float _450 = _449 * _449;
        float _451 = _438 * 0.430000007f;
        float _452 = _450 - _451;
        float _453 = _396 + (-0.5f);
        float _454 = _453 - _452;
        float _455 = _449 * 0.5f;
        float _463 = min(max((sqrt((_454 * _454) + (_455 * _455)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _464 = _452 + 0.5f;
        float _465 = _396 / _464;
        float _467 = min(max(_465, 0.0f), 1.0f);
        float _468 = _454 * (-20.0f);
        float _470 = min(max(_468, 0.0f), 1.0f);
        float _472 = abs(_455) + (-0.0500000007f);
        float _473 = _472 * (-25.0f);
        float _475 = min(max(_473, 0.0f), 1.0f);
        float _476 = _467 * _470;
        float _477 = _476 * _475;
        float _478 = _477 * _477;
        float _479 = _264 * 24.6800003f;
        float _481 = 12.3400002f - _479;
        float _483 = _271 + _481;
        float _484 = P.UVPair.z + 12.3400002f;
        float _485 = _484 * 2.0f;
        float _486 = _485 * 75.0f;
        float _487 = _483 * 50.0f;
        float _488 = _276 + _487;
        float _489 = floor(_486);
        float _490 = floor(_488);
        float _491 = _488 - _490;
        float _492 = _489 * 123.449997f;
        float _493 = frac(_492);
        float _494 = _490 * 345.559998f;
        float _495 = frac(_494);
        float _496 = _493 + 34.5600014f;
        float _497 = _495 + 34.5600014f;
        float _498 = dot(float2(_493, _495), float2(_496, _497));
        float _501 = _493 + _498;
        float _502 = _495 + _498;
        float _503 = _501 * _502;
        float _504 = frac(_503);
        float _507 = dot(float2(_493, _495), float2(_493 + 39.5600014f, _495 + 39.5600014f));
        float _521 = min(max((min(max(cos(frac((_507 + _493) * (_507 + _495)) * _306), 0.0f), 1.0f) + (-0.300000012f)) * 1.42857146f, 0.0f), 1.0f);
        float _525 = (_521 * _521) * (3.0f - (_521 * 2.0f));
        float _526 = _504 * 6.28310013f;
        float _527 = _147 + _526;
        float _529 = sin(_527) * 0.5f;
        float _530 = _527 + _529;
        float _532 = _527 + sin(_530);
        float _533 = sin(_532);
        float _534 = _486 - _489;
        float _535 = _534 + (-0.5f);
        float _536 = _483 * 30.0f;
        float _538 = sin(_536) * 0.5f;
        float _539 = _504 + (-0.5f);
        float _541 = abs(_539) * 0.800000012f;
        float _542 = 0.400000006f - _541;
        float _543 = _538 * _542;
        float _544 = _535 - _543;
        float _545 = _544 * _544;
        float _546 = _533 * 0.430000007f;
        float _547 = _545 - _546;
        float _548 = _491 + (-0.5f);
        float _549 = _548 - _547;
        float _550 = _544 * 0.5f;
        float _558 = min(max((sqrt((_549 * _549) + (_550 * _550)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _559 = _547 + 0.5f;
        float _560 = _491 / _559;
        float _562 = min(max(_560, 0.0f), 1.0f);
        float _563 = _549 * (-20.0f);
        float _565 = min(max(_563, 0.0f), 1.0f);
        float _567 = abs(_550) + (-0.0500000007f);
        float _568 = _567 * (-25.0f);
        float _570 = min(max(_568, 0.0f), 1.0f);
        float _571 = _562 * _565;
        float _572 = _571 * _570;
        float _573 = _572 * _572;
        float _606 = (((((((3.0f - (_467 * 2.0f)) * _430) * (3.0f - (_470 * 2.0f))) * (3.0f - (_475 * 2.0f))) * _478) + (((((3.0f - (_370 * 2.0f)) * _325) * (3.0f - (_374 * 2.0f))) * (3.0f - (_380 * 2.0f))) * _383)) + (((((3.0f - (_562 * 2.0f)) * _525) * (3.0f - (_565 * 2.0f))) * (3.0f - (_570 * 2.0f))) * _573)) * 0.5f;
        float _635 = (((((_366 * _366) * _325) * (3.0f - (_366 * 2.0f))) * min(max(_334 * (-2.0f), 0.0f), 1.0f)) + ((((_463 * _463) * _430) * (3.0f - (_463 * 2.0f))) * min(max(_438 * (-2.0f), 0.0f), 1.0f))) + ((((_558 * _558) * _525) * (3.0f - (_558 * 2.0f))) * min(max(_533 * (-2.0f), 0.0f), 1.0f));
        float _643 = min(max(_606, 0.0f), 1.0f) * 0.300000012f;
        _645 = _643;
        _646 = min(max(_635, 0.0f), 1.0f);
        _647 = min(max(_635 + _606, 0.0f), 1.0f);
    }
    else
    {
        _645 = 0.0f;
        _646 = 0.0f;
        _647 = 0.0f;
    }
    bool _652 = _150 != 0.0f;
    float _831;
    if (_652)
    {
        float _656 = P.UVPair.z * 450.0f;
        float _659 = P.UVPair.w * 350.0f;
        float _661 = floor(_656);
        float _662 = floor(_659);
        float _663 = frac(_656);
        float _664 = frac(_659);
        float _665 = _663 + (-0.5f);
        float _667 = min(_665 * _665, 0.100000001f);
        float _670 = (_663 < 0.5f) ? (-1.0f) : 1.0f;
        float _672 = (_664 < 0.5f) ? (-1.0f) : 1.0f;
        float _674 = frac(_661 * 123.449997f);
        float _676 = frac(_662 * 345.559998f);
        float _677 = _674 + 34.5600014f;
        float _678 = _676 + 34.5600014f;
        float _679 = dot(float2(_674, _676), float2(_677, _678));
        float _685 = frac((_679 + _674) * (_679 + _676));
        float _686 = _685 * _685;
        float _691 = frac(_685 * 123.0f) - (_685 * _667);
        float _692 = _663 - _685;
        float _693 = _664 - _691;
        float _694 = dot(float2(_692, _693), float2(_692, _693));
        float _697 = mad(_686, 0.200000003f, 0.160000011f);
        float _715 = ((((frac((_686 * 13.1300001f) + 0.730000019f) < 0.600000024f) ? 0.0f : 1.0f) * ((_694 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_694 - (_697 * _697)) : 10000.0f;
        float _719 = frac((_670 + _661) * 123.449997f);
        float _720 = _719 + 34.5600014f;
        float _721 = dot(float2(_719, _676), float2(_720, _678));
        float _727 = frac((_721 + _719) * (_721 + _676));
        float _728 = _727 * _727;
        float _732 = frac(_727 * 123.0f) - (_727 * _667);
        float _733 = _727 + _670;
        float _734 = _663 - _733;
        float _735 = _664 - _732;
        float _736 = dot(float2(_734, _735), float2(_734, _735));
        float _739 = mad(_728, 0.200000003f, 0.160000011f);
        float _751 = ((((frac((_728 * 13.1300001f) + 0.730000019f) < 0.600000024f) ? 0.0f : 1.0f) * ((_736 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_736 - (_739 * _739)) : 10000.0f;
        float _754 = frac((_672 + _662) * 345.559998f);
        float _755 = _754 + 34.5600014f;
        float _756 = dot(float2(_674, _754), float2(_677, _755));
        float _762 = frac((_756 + _674) * (_756 + _754));
        float _763 = _762 * _762;
        float _768 = (frac(_762 * 123.0f) - (_762 * _667)) + _672;
        float _769 = _663 - _762;
        float _770 = _664 - _768;
        float _771 = dot(float2(_769, _770), float2(_769, _770));
        float _774 = mad(_763, 0.200000003f, 0.160000011f);
        float _786 = ((((frac((_763 * 13.1300001f) + 0.730000019f) < 0.600000024f) ? 0.0f : 1.0f) * ((_771 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_771 - (_774 * _774)) : 10000.0f;
        float _787 = dot(float2(_719, _754), float2(_720, _755));
        float _793 = frac((_787 + _719) * (_787 + _754));
        float _794 = _793 * _793;
        float _795 = _793 + _670;
        float _800 = (frac(_793 * 123.0f) - (_793 * _667)) + _672;
        float _801 = _663 - _795;
        float _802 = _664 - _800;
        float _803 = dot(float2(_801, _802), float2(_801, _802));
        float _806 = mad(_794, 0.200000003f, 0.160000011f);
        float _818 = ((((frac((_794 * 13.1300001f) + 0.730000019f) < 0.600000024f) ? 0.0f : 1.0f) * ((_803 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_803 - (_806 * _806)) : 10000.0f;
        bool _819 = _751 < _715;
        float _820 = _819 ? _751 : _715;
        bool _821 = _786 < _820;
        float _822 = _821 ? _786 : _820;
        bool _823 = _818 < _822;
        bool _824 = _821 || _823;
        float _827 = _824 ? (_823 ? _794 : _763) : (_819 ? _728 : _686);
        float frontier_phi_9_8_ladder;
        if (!((_823 ? _818 : _822) >= 9999.0f))
        {
            float _862 = _663 - (_824 ? (_823 ? _795 : _762) : (_819 ? _733 : _685));
            float _863 = _664 - (_824 ? (_823 ? _800 : _768) : (_819 ? _732 : _691));
            float _865 = atan(_863 / _862);
            bool _866 = _862 < 0.0f;
            bool _867 = _862 == 0.0f;
            bool _868 = _863 >= 0.0f;
            bool _869 = _863 < 0.0f;
            float _894;
            if (_867 && _868)
            {
                _894 = 1.57079637f;
            }
            else
            {
                float frontier_phi_13_14_ladder;
                if (_867 && _869)
                {
                    frontier_phi_13_14_ladder = -1.57079637f;
                }
                else
                {
                    float frontier_phi_13_14_ladder_17_ladder;
                    if (_866 && _869)
                    {
                        frontier_phi_13_14_ladder_17_ladder = _865 + (-3.14159274f);
                    }
                    else
                    {
                        frontier_phi_13_14_ladder_17_ladder = (_866 && _868) ? (_865 + 3.14159274f) : _865;
                    }
                    frontier_phi_13_14_ladder = frontier_phi_13_14_ladder_17_ladder;
                }
                _894 = frontier_phi_13_14_ladder;
            }
            float _927 = min(max((((((sin(((_827 * 10.0f) + (P.Animation.z * 0.450000018f)) + (_894 * 5.0f)) * 0.0299999993f) + 1.0f) + (sin((_894 * 3.0f) + (P.Animation.z * 0.300000012f)) * 0.0500000007f)) * sqrt((_862 * _862) + (_863 * _863))) - mad(_827, 0.200000003f, 0.160000011f)) * (-3.12499976f), 0.0f), 1.0f);
            float _934 = min(max(((_927 * _927) * 5.0f) * (3.0f - (_927 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_9_8_ladder = min(max(((_934 * _934) * (3.0f - (_934 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _827) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_9_8_ladder = 0.0f;
        }
        _831 = frontier_phi_9_8_ladder;
    }
    else
    {
        _831 = 0.0f;
    }
    float4 _841 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _843 = _841.x;
    float _844 = _841.y;
    float _845 = _841.z;
    float4 _853 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _891;
    if (_257)
    {
        _891 = StreakMasks.SampleGrad(anisotropicWrap, float2(P.UVPair.z * 15.0f, P.UVPair.w * 12.0f), float2(_155 * 15.0f, _159 * 12.0f), float2(_163 * 15.0f, _167 * 12.0f)).z;
    }
    else
    {
        _891 = 0.0f;
    }
    float _1031;
    float _1032;
    float _1033;
    if (_652)
    {
        float4 _955 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _958 = _955.y;
        float _959 = _955.z;
        float _962 = _958 * _647;
        float _965 = (max(_891, 0.600000024f) * _891) * _955.w;
        float _970 = min(max((1.0f - _962) * _831, 0.0f), 1.0f) * _955.x;
        float _975 = min(max(((_962 + _959) + _965) + _970, 0.0f), 1.0f);
        float _976 = _958 * _645;
        float _981 = (min(max(_958 * _646, 0.0f), 1.0f) * (0.300000012f - _976)) + _976;
        float _986 = ((0.300000012f - _981) * min(max(_970, 0.0f), 1.0f)) + _981;
        float _991 = ((0.800000012f - _986) * min(max(_959, 0.0f), 1.0f)) + _986;
        float _1006 = (1.0f - min(dot(float3(_843, _844, _845), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _991) * min(max(_965, 0.0f), 1.0f)) + _991, 0.0f), 1.0f);
        float _1010 = ((_975 * 1.20000005f) * _1006) + 1.0f;
        float _1011 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_843, _844, _845));
        float _1018 = 1.0f - min(_1006, _975);
        _1031 = ((_1010 * (_843 - _1011)) + _1011) * _1018;
        _1032 = ((_1010 * (_844 - _1011)) + _1011) * _1018;
        _1033 = ((_1010 * (_845 - _1011)) + _1011) * _1018;
    }
    else
    {
        _1031 = _843;
        _1032 = _844;
        _1033 = _845;
    }
    float _1037 = dot(float3(_1031, _1032, _1033), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _1042 = (_1037 + 1.0f) + (((-0.819999993f) - _1037) * min(max(_853.x, 0.0f), 1.0f));
    float _1043 = _1042 * _1031;
    float _1044 = _1042 * _1032;
    float _1045 = _1042 * _1033;
    float _1051 = P.Visibility.z * P.Visibility.z;
    float _1052 = P.Visibility.x * P.Visibility.x;
    float _1064;
    float _1066;
    float _1067;
    float _1068;
    float _1070;
    float _1072;
    float _1074;
    float _1075;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _1062 = P.KeyDirection.w * 0.0f;
        float _1063 = _1062 + 1.0f;
        _1064 = P.KeyEnergy.x;
        _1066 = P.KeyEnergy.y;
        _1067 = P.KeyEnergy.z;
        _1068 = P.KeyDirection.x;
        _1070 = P.KeyDirection.y;
        _1072 = P.KeyDirection.z;
        _1074 = ((_1052 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _1075 = _1063;
    }
    else
    {
        _1064 = 3.5f;
        _1066 = 3.5f;
        _1067 = 3.5f;
        _1068 = -0.383022219f;
        _1070 = -0.178606197f;
        _1072 = 0.906307817f;
        _1074 = _1052;
        _1075 = 1.0f;
    }
    float _1076 = 1.0f - _1075;
    float _1080 = max(min(max(_1076, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1081 = min(_1074, _1051);
    float _1082 = _1081 * _1064;
    float _1083 = _1081 * _1066;
    float _1084 = _1081 * _1067;
    float _1087 = (_1082 - (_1082 * _1080)) * 0.318309993f;
    float _1091 = (_1083 - (_1083 * _1080)) * 0.318309993f;
    float _1094 = (_1084 - (_1084 * _1080)) * 0.318309993f;
    float _1095 = dot(float3(_1087, _1091, _1094), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1101 = P.ViewForward.x * (-0.707106769f);
    float _1103 = _1101 - _1068;
    float _1104 = _1080 * _1103;
    float _1105 = _1068 + _1104;
    float _1107 = P.ViewForward.y * (-0.707106769f);
    float _1108 = _1107 - _1070;
    float _1109 = _1080 * _1108;
    float _1110 = _1070 + _1109;
    float _1111 = 0.707106769f - _1072;
    float _1113 = _1111 * _1080;
    float _1114 = _1072 + _1113;
    float _1118 = rsqrt(dot(float3(_1105, _1110, _1114), float3(_1105, _1110, _1114)));
    float _1119 = _1118 * _1105;
    float _1120 = _1118 * _1110;
    float _1121 = _1114 * _1118;
    float _1125 = rsqrt(dot(float3(_1119, _1120, _1121), float3(_1119, _1120, _1121)));
    float _1126 = _1125 * _1119;
    float _1127 = _1125 * _1120;
    float _1128 = _1121 * _1125;
    float _1129 = dot(float3(_131, _130, _132), float3(_1126, _1127, _1128));
    float4 _1139 = DetailMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1141 = _1139.y;
    float _1142 = P.Weights.z + (-0.5f);
    float _1143 = _1142 * 2.0f;
    float _1144 = P.Weights.w + (-0.5f);
    float _1145 = _1144 * 2.0f;
    float _1151 = 1.0f - dot(1.0f.xx, float2(abs(_1143), abs(_1145)));
    float _1152 = (-0.0f) - _1151;
    float _1153 = max(_1152, 0.0f);
    float _1154 = (-0.0f) - _1153;
    float _1157 = _1143 + ((_1143 >= 0.0f) ? _1154 : _1153);
    float _1160 = _1145 + ((_1145 >= 0.0f) ? _1154 : _1153);
    float _1164 = rsqrt(dot(float3(_1157, _1160, _1151), float3(_1157, _1160, _1151)));
    float _1165 = _1157 * _1164;
    float _1166 = _1160 * _1164;
    float _1167 = _1151 * _1164;
    float _1168 = P.Tangent.x * _1165;
    float _1169 = _1166 * _61;
    float _1170 = _1169 + _1168;
    float _1171 = _1167 * P.Normal.x;
    float _1172 = _1171 + _1170;
    float _1173 = P.Tangent.y * _1165;
    float _1174 = _1166 * _65;
    float _1175 = _1174 + _1173;
    float _1176 = _1167 * P.Normal.y;
    float _1177 = _1176 + _1175;
    float _1178 = P.Tangent.z * _1165;
    float _1179 = _1166 * _69;
    float _1180 = _1179 + _1178;
    float _1181 = _1167 * P.Normal.z;
    float _1182 = _1181 + _1180;
    float _1187 = _1172 * P.ViewRight.x;
    float _1189 = _1177 * P.ViewRight.y;
    float _1190 = _1189 + _1187;
    float _1192 = _1182 * P.ViewRight.z;
    float _1193 = _1192 + _1190;
    float _1198 = _1172 * P.ViewUp.x;
    float _1200 = _1177 * P.ViewUp.y;
    float _1201 = _1200 + _1198;
    float _1203 = _1182 * P.ViewUp.z;
    float _1204 = _1203 + _1201;
    float _1205 = _1193 * P.ViewRight.x;
    float _1206 = _1204 * P.ViewUp.x;
    float _1207 = _1206 + _1205;
    float _1208 = _1193 * P.ViewRight.y;
    float _1209 = _1204 * P.ViewUp.y;
    float _1210 = _1209 + _1208;
    float _1211 = _1193 * P.ViewRight.z;
    float _1212 = _1204 * P.ViewUp.z;
    float _1213 = _1212 + _1211;
    float _1214 = dot(float3(_1126, _1127, _1128), float3(_1207, _1210, _1213));
    float _1218 = min(max(_1214, 0.0f), 1.0f);
    float _1221 = min(max(_1129, 0.0f), 1.0f) * 0.200000018f;
    float _1223 = _1221 + 0.400000006f;
    float _1224 = _1223 + (-0.5f);
    float _1226 = abs(_1129) * _1224;
    float _1227 = (-1.5f) - _1226;
    float _1229 = _1141 + _1227;
    float _1230 = _1229 + 0.075000003f;
    float _1232 = _1218 + _1230;
    float _1233 = _1214 * 0.5f;
    float _1234 = _1233 + 0.5f;
    float _1235 = _1234 - _1218;
    float _1236 = _149 * _1235;
    float _1237 = _1236 + _1232;
    float _1238 = _1237 / 0.150000006f;
    float _1241 = min(max(_1238, 0.0f), 1.0f);
    float _1244 = (_1080 * (1.0f - _1074)) + _1074;
    float _1245 = _1141 * 5.0f;
    float _1247 = min(max(_1245, 0.0f), 1.0f);
    float _1248 = _1241 * _1247;
    float _1249 = _1248 * _1248;
    float _1261 = min(((min(_1244, (_1080 * (1.0f - _1051)) + _1051) * (3.0f - (_1241 * 2.0f))) * (3.0f - (_1247 * 2.0f))) * _1249, _1244);
    float _1265 = _1261 * (((_1095 - _1087) * 0.5f) + _1087);
    float _1269 = _1261 * (((_1095 - _1091) * 0.5f) + _1091);
    float _1273 = _1261 * (((_1095 - _1094) * 0.5f) + _1094);
    float _1275 = max(_1265, max(_1269, _1273));
    float _1278 = 0.5f - (_1244 * 0.400000006f);
    float _1286;
    float _1287;
    float _1288;
    if (_1275 > 1.0f)
    {
        _1286 = _1269 / _1275;
        _1287 = _1265 / _1275;
        _1288 = _1273 / _1275;
    }
    else
    {
        _1286 = _1269;
        _1287 = _1265;
        _1288 = _1273;
    }
    float _1289 = _1043 * _1287;
    float _1290 = _1044 * _1286;
    float _1291 = _1289 - _1043;
    float _1292 = _1290 - _1044;
    float _1293 = _1278 * _1291;
    float _1294 = _1278 * _1292;
    float _1295 = _1043 + _1293;
    float _1296 = _1044 + _1294;
    float _1300 = (((_1288 * _1045) - _1045) * _1278) + _1045;
    bool _1301 = _1296 < _1300;
    float _1302 = _1301 ? _1300 : _1296;
    float _1303 = _1301 ? _1296 : _1300;
    bool _1304 = _1295 < _1302;
    float _1305 = _1304 ? _1302 : _1295;
    float _1306 = _1304 ? _1295 : _1302;
    float _1308 = _1305 - min(_1306, _1303);
    float _1311 = (_1308 / (_1305 + 1.00000001e-10f)) * 1.20000005f;
    float _1316 = _1305 * ((_1261 * 0.099999994f) + 0.349999994f);
    float _1329 = abs((_1304 ? (_1301 ? 0.666666687f : (-0.333333343f)) : (_1301 ? (-1.0f) : 0.0f)) + ((_1306 - _1303) / ((_1308 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_1316 * _1265) * (((min(max(abs(_1329 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1311) + 1.0f);
    Result.y = (_1316 * _1269) * (((min(max(2.0f - abs(_1329 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1311) + 1.0f);
    Result.z = (_1316 * _1273) * (((min(max(2.0f - abs(_1329 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1311) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
