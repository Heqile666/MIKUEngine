// @domain Surface
// @vertexModifier ModifySurfaceVertex
// Generated from DXIL. See the material program manifest for stage and resource bindings.
float3 OutlineSettings = float3(10, 0.04, 0.5); // @group("Outline")
Texture2D BaseColorMap; // @default(baseColor)
Texture2D SurfaceMasks; // @default(black)
Texture2D DetailNoise; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D ShadingMasks; // @default(black)
Texture2D NormalMap; // @default(normal)
Texture2D DitherNoise; // @default(black)
Texture2D LayerMasks; // @default(black)
Texture2D DetailMask; // @default(black)
Texture2D ColorNoise; // @default(black)
Texture2D FineDetailMask; // @default(black)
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
    float _122 = P.Animation.z * 0.000138888892f;
    float _125 = frac(abs(_122));
    float _126 = (-0.0f) - _122;
    float _128 = (-0.0f) - _125;
    float _129 = (_122 >= _126) ? _125 : _128;
    float _130 = _129 * (-7200.0f);
    float _132 = _130 * 0.5f;
    float _134 = float(P.FaceSign.x > 0.0f);
    float _135 = _134 * 0.0f;
    float _140 = ddx_coarse(P.UVPair.z);
    float _144 = ddx_coarse(P.UVPair.w);
    float _148 = ddy_coarse(P.UVPair.z);
    float _152 = ddy_coarse(P.UVPair.w);
    float _240;
    float _241;
    if (max(_135, _135) > 0.5f)
    {
        float _158 = ddx_coarse(P.RelativePosition.x);
        float _160 = ddx_coarse(P.RelativePosition.y);
        float _162 = ddx_coarse(P.RelativePosition.z);
        float _163 = ddy_coarse(P.RelativePosition.x);
        float _164 = ddy_coarse(P.RelativePosition.y);
        float _165 = ddy_coarse(P.RelativePosition.z);
        float _166 = dot(float2(_140, _144), float2(_140, _144));
        float _170 = dot(float2(_148, _152), float2(_148, _152));
        float _174 = max(max(_166, _170), 9.99999968e-21f);
        float _184 = _174 * max(max(dot(float3(_158, _160, _162), float3(_158, _160, _162)), dot(float3(_163, _164, _165), float3(_163, _164, _165))), 9.99999968e-21f);
        float _185 = _140 * _152;
        float _186 = _144 * _148;
        float _187 = _185 - _186;
        float _188 = _140 * _163;
        float _189 = _148 * _158;
        float _190 = _188 - _189;
        float _191 = _140 * _164;
        float _192 = _148 * _160;
        float _193 = _191 - _192;
        float _194 = _140 * _165;
        float _195 = _148 * _162;
        float _196 = _194 - _195;
        float _197 = dot(float3(_190, _193, _196), float3(_190, _193, _196));
        float _200 = _174 * _174;
        float _201 = _200 * 9.99999996e-13f;
        float _203 = _166 * _170;
        float _207 = rsqrt(max(_203, _201)) * abs(_187);
        float _208 = _207 + (-0.00499999989f);
        float _210 = _208 * 40.0000038f;
        float _213 = min(max(_210, 0.0f), 1.0f);
        float _214 = _184 * 1.00000001e-10f;
        float _216 = _197 - _214;
        float _217 = _184 * 9.89999993e-09f;
        float _219 = _216 / _217;
        float _221 = min(max(_219, 0.0f), 1.0f);
        float _222 = _213 * _221;
        float _223 = _222 * _222;
        float _227 = ((_187 >= 0.0f) ? (-1.0f) : 1.0f) * _196;
        float _228 = _184 * 9.99999996e-13f;
        float _231 = _227 * rsqrt(max(_197, _228));
        float _232 = _221 * 2.0f;
        float _234 = 3.0f - _232;
        float _236 = _213 * 2.0f;
        float _237 = 3.0f - _236;
        float _238 = _237 * _234;
        float _239 = _223 * _238;
        _240 = _231;
        _241 = _239;
    }
    else
    {
        _240 = 0.0f;
        _241 = 0.0f;
    }
    bool _242 = _135 > 0.5f;
    float _622;
    float _623;
    float _624;
    if (_242)
    {
        float _249 = ((_240 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_241, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _253 = P.UVPair.w * (-2.0f);
        float _255 = _253 * _249;
        float _256 = P.UVPair.w + _255;
        float _258 = P.UVPair.z * 2.0f;
        float _259 = _258 * 60.0f;
        float _261 = _132 * 0.25f;
        float _263 = _256 * 40.0f;
        float _265 = _261 + _263;
        float _266 = floor(_259);
        float _267 = floor(_265);
        float _268 = _265 - _267;
        float _269 = _266 * 123.449997f;
        float _271 = frac(_269);
        float _272 = _267 * 345.559998f;
        float _274 = frac(_272);
        float _275 = _271 + 34.5600014f;
        float _277 = _274 + 34.5600014f;
        float _278 = dot(float2(_271, _274), float2(_275, _277));
        float _281 = _271 + _278;
        float _282 = _274 + _278;
        float _283 = _281 * _282;
        float _284 = frac(_283);
        float _288 = dot(float2(_271, _274), float2(_271 + 39.5600014f, _274 + 39.5600014f));
        float _291 = _129 * (-360.0f);
        float _302 = min(max(min(max(cos(frac((_288 + _271) * (_288 + _274)) * _291), 0.0f), 1.0f), 0.0f), 1.0f);
        float _306 = (_302 * _302) * (3.0f - (_302 * 2.0f));
        float _307 = _284 * 6.28310013f;
        float _309 = _132 + _307;
        float _311 = sin(_309) * 0.5f;
        float _312 = _309 + _311;
        float _314 = _309 + sin(_312);
        float _315 = sin(_314);
        float _316 = _259 - _266;
        float _317 = _316 + (-0.5f);
        float _319 = _256 * 30.0f;
        float _322 = sin(_319) * 0.5f;
        float _323 = _284 + (-0.5f);
        float _325 = abs(_323) * 0.800000012f;
        float _327 = 0.400000006f - _325;
        float _329 = _322 * _327;
        float _330 = _317 - _329;
        float _331 = _330 * _330;
        float _332 = _315 * 0.430000007f;
        float _334 = _331 - _332;
        float _335 = _268 + (-0.5f);
        float _336 = _335 - _334;
        float _337 = _330 * 0.5f;
        float _347 = min(max((sqrt((_336 * _336) + (_337 * _337)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _348 = _334 + 0.5f;
        float _349 = _268 / _348;
        float _351 = min(max(_349, 0.0f), 1.0f);
        float _352 = _336 * (-20.0f);
        float _355 = min(max(_352, 0.0f), 1.0f);
        float _357 = abs(_337) + (-0.0500000007f);
        float _358 = _357 * (-25.0f);
        float _361 = min(max(_358, 0.0f), 1.0f);
        float _362 = _351 * _355;
        float _363 = _362 * _361;
        float _364 = _363 * _363;
        float _365 = _249 * 11.3400002f;
        float _367 = 5.67000008f - _365;
        float _369 = _256 + _367;
        float _370 = P.UVPair.z + 5.67000008f;
        float _371 = _370 * 2.0f;
        float _372 = _371 * 60.0f;
        float _373 = _369 * 40.0f;
        float _374 = _261 + _373;
        float _375 = floor(_372);
        float _376 = floor(_374);
        float _377 = _374 - _376;
        float _378 = _375 * 123.449997f;
        float _379 = frac(_378);
        float _380 = _376 * 345.559998f;
        float _381 = frac(_380);
        float _382 = _379 + 34.5600014f;
        float _383 = _381 + 34.5600014f;
        float _384 = dot(float2(_379, _381), float2(_382, _383));
        float _387 = _379 + _384;
        float _388 = _381 + _384;
        float _389 = _387 * _388;
        float _390 = frac(_389);
        float _393 = dot(float2(_379, _381), float2(_379 + 39.5600014f, _381 + 39.5600014f));
        float _405 = min(max(min(max(cos(frac((_393 + _379) * (_393 + _381)) * _291), 0.0f), 1.0f), 0.0f), 1.0f);
        float _409 = (_405 * _405) * (3.0f - (_405 * 2.0f));
        float _410 = _390 * 6.28310013f;
        float _411 = _132 + _410;
        float _413 = sin(_411) * 0.5f;
        float _414 = _411 + _413;
        float _416 = _411 + sin(_414);
        float _417 = sin(_416);
        float _418 = _372 - _375;
        float _419 = _418 + (-0.5f);
        float _420 = _369 * 30.0f;
        float _422 = sin(_420) * 0.5f;
        float _423 = _390 + (-0.5f);
        float _425 = abs(_423) * 0.800000012f;
        float _426 = 0.400000006f - _425;
        float _427 = _422 * _426;
        float _428 = _419 - _427;
        float _429 = _428 * _428;
        float _430 = _417 * 0.430000007f;
        float _431 = _429 - _430;
        float _432 = _377 + (-0.5f);
        float _433 = _432 - _431;
        float _434 = _428 * 0.5f;
        float _442 = min(max((sqrt((_433 * _433) + (_434 * _434)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _443 = _431 + 0.5f;
        float _444 = _377 / _443;
        float _446 = min(max(_444, 0.0f), 1.0f);
        float _447 = _433 * (-20.0f);
        float _449 = min(max(_447, 0.0f), 1.0f);
        float _451 = abs(_434) + (-0.0500000007f);
        float _452 = _451 * (-25.0f);
        float _454 = min(max(_452, 0.0f), 1.0f);
        float _455 = _446 * _449;
        float _456 = _455 * _454;
        float _457 = _456 * _456;
        float _458 = _249 * 24.6800003f;
        float _460 = 12.3400002f - _458;
        float _462 = _256 + _460;
        float _463 = P.UVPair.z + 12.3400002f;
        float _464 = _463 * 2.0f;
        float _465 = _464 * 60.0f;
        float _466 = _462 * 40.0f;
        float _467 = _261 + _466;
        float _468 = floor(_465);
        float _469 = floor(_467);
        float _470 = _467 - _469;
        float _471 = _468 * 123.449997f;
        float _472 = frac(_471);
        float _473 = _469 * 345.559998f;
        float _474 = frac(_473);
        float _475 = _472 + 34.5600014f;
        float _476 = _474 + 34.5600014f;
        float _477 = dot(float2(_472, _474), float2(_475, _476));
        float _480 = _472 + _477;
        float _481 = _474 + _477;
        float _482 = _480 * _481;
        float _483 = frac(_482);
        float _486 = dot(float2(_472, _474), float2(_472 + 39.5600014f, _474 + 39.5600014f));
        float _498 = min(max(min(max(cos(frac((_486 + _472) * (_486 + _474)) * _291), 0.0f), 1.0f), 0.0f), 1.0f);
        float _502 = (_498 * _498) * (3.0f - (_498 * 2.0f));
        float _503 = _483 * 6.28310013f;
        float _504 = _132 + _503;
        float _506 = sin(_504) * 0.5f;
        float _507 = _504 + _506;
        float _509 = _504 + sin(_507);
        float _510 = sin(_509);
        float _511 = _465 - _468;
        float _512 = _511 + (-0.5f);
        float _513 = _462 * 30.0f;
        float _515 = sin(_513) * 0.5f;
        float _516 = _483 + (-0.5f);
        float _518 = abs(_516) * 0.800000012f;
        float _519 = 0.400000006f - _518;
        float _520 = _515 * _519;
        float _521 = _512 - _520;
        float _522 = _521 * _521;
        float _523 = _510 * 0.430000007f;
        float _524 = _522 - _523;
        float _525 = _470 + (-0.5f);
        float _526 = _525 - _524;
        float _527 = _521 * 0.5f;
        float _535 = min(max((sqrt((_526 * _526) + (_527 * _527)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _536 = _524 + 0.5f;
        float _537 = _470 / _536;
        float _539 = min(max(_537, 0.0f), 1.0f);
        float _540 = _526 * (-20.0f);
        float _542 = min(max(_540, 0.0f), 1.0f);
        float _544 = abs(_527) + (-0.0500000007f);
        float _545 = _544 * (-25.0f);
        float _547 = min(max(_545, 0.0f), 1.0f);
        float _548 = _539 * _542;
        float _549 = _548 * _547;
        float _550 = _549 * _549;
        float _583 = (((((((3.0f - (_446 * 2.0f)) * _409) * (3.0f - (_449 * 2.0f))) * (3.0f - (_454 * 2.0f))) * _457) + (((((3.0f - (_351 * 2.0f)) * _306) * (3.0f - (_355 * 2.0f))) * (3.0f - (_361 * 2.0f))) * _364)) + (((((3.0f - (_539 * 2.0f)) * _502) * (3.0f - (_542 * 2.0f))) * (3.0f - (_547 * 2.0f))) * _550)) * 0.5f;
        float _612 = (((((_347 * _347) * _306) * (3.0f - (_347 * 2.0f))) * min(max(_315 * (-2.0f), 0.0f), 1.0f)) + ((((_442 * _442) * _409) * (3.0f - (_442 * 2.0f))) * min(max(_417 * (-2.0f), 0.0f), 1.0f))) + ((((_535 * _535) * _502) * (3.0f - (_535 * 2.0f))) * min(max(_510 * (-2.0f), 0.0f), 1.0f));
        float _620 = min(max(_583, 0.0f), 1.0f) * 0.600000024f;
        _622 = _620;
        _623 = min(max(_612, 0.0f), 1.0f);
        _624 = min(max(_612 + _583, 0.0f), 1.0f);
    }
    else
    {
        _622 = 0.0f;
        _623 = 0.0f;
        _624 = 0.0f;
    }
    bool _628 = _135 != 0.0f;
    float _807;
    if (_628)
    {
        float _632 = P.UVPair.z * 300.0f;
        float _635 = P.UVPair.w * 250.0f;
        float _637 = floor(_632);
        float _638 = floor(_635);
        float _639 = frac(_632);
        float _640 = frac(_635);
        float _641 = _639 + (-0.5f);
        float _643 = min(_641 * _641, 0.100000001f);
        float _646 = (_639 < 0.5f) ? (-1.0f) : 1.0f;
        float _648 = (_640 < 0.5f) ? (-1.0f) : 1.0f;
        float _650 = frac(_637 * 123.449997f);
        float _652 = frac(_638 * 345.559998f);
        float _653 = _650 + 34.5600014f;
        float _654 = _652 + 34.5600014f;
        float _655 = dot(float2(_650, _652), float2(_653, _654));
        float _661 = frac((_655 + _650) * (_655 + _652));
        float _662 = _661 * _661;
        float _667 = frac(_661 * 123.0f) - (_661 * _643);
        float _668 = _639 - _661;
        float _669 = _640 - _667;
        float _670 = dot(float2(_668, _669), float2(_668, _669));
        float _673 = mad(_662, 0.107999995f, 0.108000003f);
        float _691 = ((((frac((_662 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_670 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_670 - (_673 * _673)) : 10000.0f;
        float _695 = frac((_646 + _637) * 123.449997f);
        float _696 = _695 + 34.5600014f;
        float _697 = dot(float2(_695, _652), float2(_696, _654));
        float _703 = frac((_697 + _695) * (_697 + _652));
        float _704 = _703 * _703;
        float _708 = frac(_703 * 123.0f) - (_703 * _643);
        float _709 = _703 + _646;
        float _710 = _639 - _709;
        float _711 = _640 - _708;
        float _712 = dot(float2(_710, _711), float2(_710, _711));
        float _715 = mad(_704, 0.107999995f, 0.108000003f);
        float _727 = ((((frac((_704 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_712 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_712 - (_715 * _715)) : 10000.0f;
        float _730 = frac((_648 + _638) * 345.559998f);
        float _731 = _730 + 34.5600014f;
        float _732 = dot(float2(_650, _730), float2(_653, _731));
        float _738 = frac((_732 + _650) * (_732 + _730));
        float _739 = _738 * _738;
        float _744 = (frac(_738 * 123.0f) - (_738 * _643)) + _648;
        float _745 = _639 - _738;
        float _746 = _640 - _744;
        float _747 = dot(float2(_745, _746), float2(_745, _746));
        float _750 = mad(_739, 0.107999995f, 0.108000003f);
        float _762 = ((((frac((_739 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_747 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_747 - (_750 * _750)) : 10000.0f;
        float _763 = dot(float2(_695, _730), float2(_696, _731));
        float _769 = frac((_763 + _695) * (_763 + _730));
        float _770 = _769 * _769;
        float _771 = _769 + _646;
        float _776 = (frac(_769 * 123.0f) - (_769 * _643)) + _648;
        float _777 = _639 - _771;
        float _778 = _640 - _776;
        float _779 = dot(float2(_777, _778), float2(_777, _778));
        float _782 = mad(_770, 0.107999995f, 0.108000003f);
        float _794 = ((((frac((_770 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_779 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_779 - (_782 * _782)) : 10000.0f;
        bool _795 = _727 < _691;
        float _796 = _795 ? _727 : _691;
        bool _797 = _762 < _796;
        float _798 = _797 ? _762 : _796;
        bool _799 = _794 < _798;
        bool _800 = _797 || _799;
        float _803 = _800 ? (_799 ? _770 : _739) : (_795 ? _704 : _662);
        float frontier_phi_6_5_ladder;
        if (!((_799 ? _794 : _798) >= 9999.0f))
        {
            float _838 = _639 - (_800 ? (_799 ? _771 : _738) : (_795 ? _709 : _661));
            float _839 = _640 - (_800 ? (_799 ? _776 : _744) : (_795 ? _708 : _667));
            float _849 = min(max((sqrt((_838 * _838) + (_839 * _839)) - mad(_803, 0.107999995f, 0.108000003f)) * (-5.20833349f), 0.0f), 1.0f);
            float _857 = min(max(((_849 * _849) * 10.0f) * (3.0f - (_849 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_6_5_ladder = min(max(((_857 * _857) * (3.0f - (_857 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _803) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_6_5_ladder = 0.0f;
        }
        _807 = frontier_phi_6_5_ladder;
    }
    else
    {
        _807 = 0.0f;
    }
    float4 _817 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _819 = _817.x;
    float _820 = _817.y;
    float _821 = _817.z;
    float4 _829 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _890;
    if (_242)
    {
        _890 = DetailNoise.SampleGrad(anisotropicWrap, float2(P.UVPair.z * 12.0f, P.UVPair.w * 12.0f), float2(_140 * 12.0f, _144 * 12.0f), float2(_148 * 12.0f, _152 * 12.0f)).z;
    }
    else
    {
        _890 = 0.0f;
    }
    float _976;
    float _977;
    float _978;
    if (_628)
    {
        float4 _900 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _903 = _900.y;
        float _904 = _900.z;
        float _906 = _903 * _624;
        float _909 = (max(_890, 0.600000024f) * _890) * _900.w;
        float _914 = min(max((1.0f - _906) * _807, 0.0f), 1.0f) * _900.x;
        float _919 = min(max(((_906 + _904) + _909) + _914, 0.0f), 1.0f);
        float _920 = _903 * _622;
        float _926 = (min(max(_903 * _623, 0.0f), 1.0f) * (0.100000001f - _920)) + _920;
        float _931 = ((0.100000001f - _926) * min(max(_914, 0.0f), 1.0f)) + _926;
        float _936 = ((0.300000012f - _931) * min(max(_904, 0.0f), 1.0f)) + _931;
        float _951 = (1.0f - min(dot(float3(_819, _820, _821), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _936) * min(max(_909, 0.0f), 1.0f)) + _936, 0.0f), 1.0f);
        float _955 = ((_919 * 1.20000005f) * _951) + 1.0f;
        float _956 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_819, _820, _821));
        float _963 = 1.0f - min(_951, _919);
        _976 = ((_955 * (_819 - _956)) + _956) * _963;
        _977 = ((_955 * (_820 - _956)) + _956) * _963;
        _978 = ((_955 * (_821 - _956)) + _956) * _963;
    }
    else
    {
        _976 = _819;
        _977 = _820;
        _978 = _821;
    }
    float _982 = dot(float3(_976, _977, _978), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _988 = (_982 + 1.0f) + (((-0.819999993f) - _982) * min(max(_829.x, 0.0f), 1.0f));
    float _989 = _988 * _976;
    float _990 = _988 * _977;
    float _991 = _988 * _978;
    float _997 = P.Visibility.z * P.Visibility.z;
    float _998 = P.Visibility.x * P.Visibility.x;
    float _1009;
    float _1011;
    float _1012;
    float _1013;
    float _1015;
    float _1017;
    float _1019;
    float _1020;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _1007 = P.KeyDirection.w * 0.0f;
        float _1008 = _1007 + 1.0f;
        _1009 = P.KeyEnergy.x;
        _1011 = P.KeyEnergy.y;
        _1012 = P.KeyEnergy.z;
        _1013 = P.KeyDirection.x;
        _1015 = P.KeyDirection.y;
        _1017 = P.KeyDirection.z;
        _1019 = ((_998 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _1020 = _1008;
    }
    else
    {
        _1009 = 3.5f;
        _1011 = 3.5f;
        _1012 = 3.5f;
        _1013 = -0.383022219f;
        _1015 = -0.178606197f;
        _1017 = 0.906307817f;
        _1019 = _998;
        _1020 = 1.0f;
    }
    float _1021 = 1.0f - _1020;
    float _1025 = max(min(max(_1021, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1026 = min(_1019, _997);
    float _1027 = _1026 * _1009;
    float _1028 = _1026 * _1011;
    float _1029 = _1026 * _1012;
    float _1032 = (_1027 - (_1027 * _1025)) * 0.318309993f;
    float _1036 = (_1028 - (_1028 * _1025)) * 0.318309993f;
    float _1039 = (_1029 - (_1029 * _1025)) * 0.318309993f;
    float _1040 = dot(float3(_1032, _1036, _1039), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1047 = P.ViewForward.x * (-0.707106769f);
    float _1049 = _1047 - _1013;
    float _1050 = _1025 * _1049;
    float _1051 = _1013 + _1050;
    float _1053 = P.ViewForward.y * (-0.707106769f);
    float _1054 = _1053 - _1015;
    float _1055 = _1025 * _1054;
    float _1056 = _1015 + _1055;
    float _1057 = 0.707106769f - _1017;
    float _1059 = _1057 * _1025;
    float _1060 = _1017 + _1059;
    float _1064 = rsqrt(dot(float3(_1051, _1056, _1060), float3(_1051, _1056, _1060)));
    float _1065 = _1064 * _1051;
    float _1066 = _1064 * _1056;
    float _1067 = _1060 * _1064;
    float _1071 = rsqrt(dot(float3(_1065, _1066, _1067), float3(_1065, _1066, _1067)));
    float _1072 = _1071 * _1065;
    float _1073 = _1071 * _1066;
    float _1074 = _1067 * _1071;
    float _1082;
    float _1083;
    float _1084;
    if (!(_116 >= 1.0f))
    {
        float _1075 = _111 * _102;
        float _1076 = _111 * _104;
        float _1077 = _111 * _105;
        _1082 = _1076;
        _1083 = _1075;
        _1084 = _1077;
    }
    else
    {
        float _1078 = (-0.0f) - P.ViewForward.x;
        float _1079 = (-0.0f) - P.ViewForward.y;
        float _1081 = (-0.0f) - P.ViewForward.z;
        _1082 = _1079;
        _1083 = _1078;
        _1084 = _1081;
    }
    float _1085 = dot(float3(_1083, _1082, _1084), float3(_1072, _1073, _1074));
    float4 _1095 = ShadingMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1097 = _1095.y;
    float _1098 = P.Weights.z + (-0.5f);
    float _1099 = _1098 * 2.0f;
    float _1100 = P.Weights.w + (-0.5f);
    float _1101 = _1100 * 2.0f;
    float _1107 = 1.0f - dot(1.0f.xx, float2(abs(_1099), abs(_1101)));
    float _1108 = (-0.0f) - _1107;
    float _1109 = max(_1108, 0.0f);
    float _1110 = (-0.0f) - _1109;
    float _1113 = _1099 + ((_1099 >= 0.0f) ? _1110 : _1109);
    float _1116 = _1101 + ((_1101 >= 0.0f) ? _1110 : _1109);
    float _1120 = rsqrt(dot(float3(_1113, _1116, _1107), float3(_1113, _1116, _1107)));
    float _1121 = _1113 * _1120;
    float _1122 = _1116 * _1120;
    float _1123 = _1107 * _1120;
    float _1124 = P.Tangent.x * _1121;
    float _1125 = _1122 * _61;
    float _1126 = _1125 + _1124;
    float _1127 = _1123 * P.Normal.x;
    float _1128 = _1127 + _1126;
    float _1129 = P.Tangent.y * _1121;
    float _1130 = _1122 * _65;
    float _1131 = _1130 + _1129;
    float _1132 = _1123 * P.Normal.y;
    float _1133 = _1132 + _1131;
    float _1134 = P.Tangent.z * _1121;
    float _1135 = _1122 * _69;
    float _1136 = _1135 + _1134;
    float _1137 = _1123 * P.Normal.z;
    float _1138 = _1137 + _1136;
    float _1143 = _1128 * P.ViewRight.x;
    float _1145 = _1133 * P.ViewRight.y;
    float _1146 = _1145 + _1143;
    float _1148 = _1138 * P.ViewRight.z;
    float _1149 = _1148 + _1146;
    float _1154 = _1128 * P.ViewUp.x;
    float _1156 = _1133 * P.ViewUp.y;
    float _1157 = _1156 + _1154;
    float _1159 = _1138 * P.ViewUp.z;
    float _1160 = _1159 + _1157;
    float _1161 = _1149 * P.ViewRight.x;
    float _1162 = _1160 * P.ViewUp.x;
    float _1163 = _1162 + _1161;
    float _1164 = _1149 * P.ViewRight.y;
    float _1165 = _1160 * P.ViewUp.y;
    float _1166 = _1165 + _1164;
    float _1167 = _1149 * P.ViewRight.z;
    float _1168 = _1160 * P.ViewUp.z;
    float _1169 = _1168 + _1167;
    float _1170 = dot(float3(_1072, _1073, _1074), float3(_1163, _1166, _1169));
    float _1174 = min(max(_1170, 0.0f), 1.0f);
    float _1177 = min(max(_1085, 0.0f), 1.0f) * 0.200000018f;
    float _1179 = _1177 + 0.400000006f;
    float _1180 = _1179 + (-0.5f);
    float _1182 = abs(_1085) * _1180;
    float _1183 = (-1.5f) - _1182;
    float _1185 = _1097 + _1183;
    float _1186 = _1185 + 0.100000001f;
    float _1187 = _1174 + _1186;
    float _1188 = _1170 * 0.5f;
    float _1189 = _1188 + 0.5f;
    float _1190 = _1189 - _1174;
    float _1191 = _134 * _1190;
    float _1192 = _1191 + _1187;
    float _1193 = _1192 / 0.200000003f;
    float _1196 = min(max(_1193, 0.0f), 1.0f);
    float _1199 = (_1025 * (1.0f - _1019)) + _1019;
    float _1200 = _1097 * 5.0f;
    float _1203 = min(max(_1200, 0.0f), 1.0f);
    float _1204 = _1196 * _1203;
    float _1205 = _1204 * _1204;
    float _1217 = min(((min(_1199, (_1025 * (1.0f - _997)) + _997) * (3.0f - (_1196 * 2.0f))) * (3.0f - (_1203 * 2.0f))) * _1205, _1199);
    float _1221 = _1217 * (((_1040 - _1032) * 0.5f) + _1032);
    float _1225 = _1217 * (((_1040 - _1036) * 0.5f) + _1036);
    float _1229 = _1217 * (((_1040 - _1039) * 0.5f) + _1039);
    float _1231 = max(_1221, max(_1225, _1229));
    float _1234 = 0.5f - (_1199 * 0.400000006f);
    float _1238;
    float _1239;
    float _1240;
    if (_1231 > 1.0f)
    {
        _1238 = _1225 / _1231;
        _1239 = _1221 / _1231;
        _1240 = _1229 / _1231;
    }
    else
    {
        _1238 = _1225;
        _1239 = _1221;
        _1240 = _1229;
    }
    float _1241 = _989 * _1239;
    float _1242 = _990 * _1238;
    float _1243 = _1241 - _989;
    float _1244 = _1242 - _990;
    float _1245 = _1234 * _1243;
    float _1246 = _1234 * _1244;
    float _1247 = _989 + _1245;
    float _1248 = _990 + _1246;
    float _1252 = (((_1240 * _991) - _991) * _1234) + _991;
    bool _1253 = _1248 < _1252;
    float _1254 = _1253 ? _1252 : _1248;
    float _1255 = _1253 ? _1248 : _1252;
    bool _1256 = _1247 < _1254;
    float _1257 = _1256 ? _1254 : _1247;
    float _1258 = _1256 ? _1247 : _1254;
    float _1260 = _1257 - min(_1258, _1255);
    float _1263 = (_1260 / (_1257 + 1.00000001e-10f)) * 1.20000005f;
    float _1268 = _1257 * ((_1217 * 0.099999994f) + 0.349999994f);
    float _1281 = abs((_1256 ? (_1253 ? 0.666666687f : (-0.333333343f)) : (_1253 ? (-1.0f) : 0.0f)) + ((_1258 - _1255) / ((_1260 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_1268 * _1221) * (((min(max(abs(_1281 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1263) + 1.0f);
    Result.y = (_1268 * _1225) * (((min(max(2.0f - abs(_1281 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1263) + 1.0f);
    Result.z = (_1268 * _1229) * (((min(max(2.0f - abs(_1281 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1263) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
