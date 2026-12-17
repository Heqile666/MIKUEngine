// @domain Surface
// @vertexModifier ModifySurfaceVertex
// Generated from DXIL. See the material program manifest for stage and resource bindings.
float3 OutlineSettings = float3(10, 0.04, 0.5); // @group("Outline")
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
        float _653 = _650 + 34.8600006f;
        float _655 = _652 + 34.8600006f;
        float _656 = dot(float2(_650, _652), float2(_653, _655));
        float _662 = frac((_656 + _650) * (_656 + _652));
        float _663 = _662 * _662;
        float _668 = frac(_662 * 123.0f) - (_662 * _643);
        float _669 = _639 - _662;
        float _670 = _640 - _668;
        float _671 = dot(float2(_669, _670), float2(_669, _670));
        float _674 = mad(_663, 0.107999995f, 0.108000003f);
        float _691 = ((((frac((_663 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_671 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_671 - (_674 * _674)) : 10000.0f;
        float _695 = frac((_646 + _637) * 123.449997f);
        float _696 = _695 + 34.8600006f;
        float _697 = dot(float2(_695, _652), float2(_696, _655));
        float _703 = frac((_697 + _695) * (_697 + _652));
        float _704 = _703 * _703;
        float _708 = frac(_703 * 123.0f) - (_703 * _643);
        float _709 = _703 + _646;
        float _710 = _639 - _709;
        float _711 = _640 - _708;
        float _712 = dot(float2(_710, _711), float2(_710, _711));
        float _715 = mad(_704, 0.107999995f, 0.108000003f);
        float _727 = ((((frac((_704 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_712 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_712 - (_715 * _715)) : 10000.0f;
        float _730 = frac((_648 + _638) * 345.559998f);
        float _731 = _730 + 34.8600006f;
        float _732 = dot(float2(_650, _730), float2(_653, _731));
        float _738 = frac((_732 + _650) * (_732 + _730));
        float _739 = _738 * _738;
        float _744 = (frac(_738 * 123.0f) - (_738 * _643)) + _648;
        float _745 = _639 - _738;
        float _746 = _640 - _744;
        float _747 = dot(float2(_745, _746), float2(_745, _746));
        float _750 = mad(_739, 0.107999995f, 0.108000003f);
        float _762 = ((((frac((_739 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_747 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_747 - (_750 * _750)) : 10000.0f;
        float _763 = dot(float2(_695, _730), float2(_696, _731));
        float _769 = frac((_763 + _695) * (_763 + _730));
        float _770 = _769 * _769;
        float _771 = _769 + _646;
        float _776 = (frac(_769 * 123.0f) - (_769 * _643)) + _648;
        float _777 = _639 - _771;
        float _778 = _640 - _776;
        float _779 = dot(float2(_777, _778), float2(_777, _778));
        float _782 = mad(_770, 0.107999995f, 0.108000003f);
        float _794 = ((((frac((_770 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_779 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_779 - (_782 * _782)) : 10000.0f;
        bool _795 = _727 < _691;
        float _796 = _795 ? _727 : _691;
        bool _797 = _762 < _796;
        float _798 = _797 ? _762 : _796;
        bool _799 = _794 < _798;
        bool _800 = _797 || _799;
        float _803 = _800 ? (_799 ? _770 : _739) : (_795 ? _704 : _663);
        float frontier_phi_6_5_ladder;
        if (!((_799 ? _794 : _798) >= 9999.0f))
        {
            float _838 = _639 - (_800 ? (_799 ? _771 : _738) : (_795 ? _709 : _662));
            float _839 = _640 - (_800 ? (_799 ? _776 : _744) : (_795 ? _708 : _668));
            float _849 = min(max((sqrt((_838 * _838) + (_839 * _839)) - mad(_803, 0.107999995f, 0.108000003f)) * (-5.20833349f), 0.0f), 1.0f);
            float _857 = min(max(((_849 * _849) * 20.0f) * (3.0f - (_849 * 2.0f)), 0.0f), 1.0f);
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
    float _978;
    float _979;
    float _980;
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
        float _937 = ((0.644999981f - _931) * min(max(_904, 0.0f), 1.0f)) + _931;
        float _953 = (1.0f - min(dot(float3(_819, _820, _821), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _937) * min(max(_909, 0.0f), 1.0f)) + _937, 0.0f), 1.0f);
        float _957 = ((_919 * 1.20000005f) * _953) + 1.0f;
        float _958 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_819, _820, _821));
        float _965 = 1.0f - min(_953, _919);
        _978 = ((_957 * (_819 - _958)) + _958) * _965;
        _979 = ((_957 * (_820 - _958)) + _958) * _965;
        _980 = ((_957 * (_821 - _958)) + _958) * _965;
    }
    else
    {
        _978 = _819;
        _979 = _820;
        _980 = _821;
    }
    float _984 = dot(float3(_978, _979, _980), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _990 = (_984 + 1.0f) + (((-0.819999993f) - _984) * min(max(_829.x, 0.0f), 1.0f));
    float _991 = _990 * _978;
    float _992 = _990 * _979;
    float _993 = _990 * _980;
    float _999 = P.Visibility.z * P.Visibility.z;
    float _1000 = P.Visibility.x * P.Visibility.x;
    float _1011;
    float _1013;
    float _1014;
    float _1015;
    float _1017;
    float _1019;
    float _1021;
    float _1022;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _1009 = P.KeyDirection.w * 0.0f;
        float _1010 = _1009 + 1.0f;
        _1011 = P.KeyEnergy.x;
        _1013 = P.KeyEnergy.y;
        _1014 = P.KeyEnergy.z;
        _1015 = P.KeyDirection.x;
        _1017 = P.KeyDirection.y;
        _1019 = P.KeyDirection.z;
        _1021 = ((_1000 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _1022 = _1010;
    }
    else
    {
        _1011 = 3.5f;
        _1013 = 3.5f;
        _1014 = 3.5f;
        _1015 = -0.383022219f;
        _1017 = -0.178606197f;
        _1019 = 0.906307817f;
        _1021 = _1000;
        _1022 = 1.0f;
    }
    float _1023 = 1.0f - _1022;
    float _1027 = max(min(max(_1023, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1028 = min(_1021, _999);
    float _1029 = _1028 * _1011;
    float _1030 = _1028 * _1013;
    float _1031 = _1028 * _1014;
    float _1034 = (_1029 - (_1029 * _1027)) * 0.318309993f;
    float _1038 = (_1030 - (_1030 * _1027)) * 0.318309993f;
    float _1041 = (_1031 - (_1031 * _1027)) * 0.318309993f;
    float _1042 = dot(float3(_1034, _1038, _1041), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1049 = P.ViewForward.x * (-0.707106769f);
    float _1051 = _1049 - _1015;
    float _1052 = _1027 * _1051;
    float _1053 = _1015 + _1052;
    float _1055 = P.ViewForward.y * (-0.707106769f);
    float _1056 = _1055 - _1017;
    float _1057 = _1027 * _1056;
    float _1058 = _1017 + _1057;
    float _1059 = 0.707106769f - _1019;
    float _1061 = _1059 * _1027;
    float _1062 = _1019 + _1061;
    float _1066 = rsqrt(dot(float3(_1053, _1058, _1062), float3(_1053, _1058, _1062)));
    float _1067 = _1066 * _1053;
    float _1068 = _1066 * _1058;
    float _1069 = _1062 * _1066;
    float _1073 = rsqrt(dot(float3(_1067, _1068, _1069), float3(_1067, _1068, _1069)));
    float _1074 = _1073 * _1067;
    float _1075 = _1073 * _1068;
    float _1076 = _1069 * _1073;
    float _1084;
    float _1085;
    float _1086;
    if (!(_116 >= 1.0f))
    {
        float _1077 = _111 * _102;
        float _1078 = _111 * _104;
        float _1079 = _111 * _105;
        _1084 = _1078;
        _1085 = _1077;
        _1086 = _1079;
    }
    else
    {
        float _1080 = (-0.0f) - P.ViewForward.x;
        float _1081 = (-0.0f) - P.ViewForward.y;
        float _1083 = (-0.0f) - P.ViewForward.z;
        _1084 = _1081;
        _1085 = _1080;
        _1086 = _1083;
    }
    float _1087 = dot(float3(_1085, _1084, _1086), float3(_1074, _1075, _1076));
    float4 _1097 = ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1099 = _1097.y;
    float _1100 = P.Weights.z + (-0.5f);
    float _1101 = _1100 * 2.0f;
    float _1102 = P.Weights.w + (-0.5f);
    float _1103 = _1102 * 2.0f;
    float _1109 = 1.0f - dot(1.0f.xx, float2(abs(_1101), abs(_1103)));
    float _1110 = (-0.0f) - _1109;
    float _1111 = max(_1110, 0.0f);
    float _1112 = (-0.0f) - _1111;
    float _1115 = _1101 + ((_1101 >= 0.0f) ? _1112 : _1111);
    float _1118 = _1103 + ((_1103 >= 0.0f) ? _1112 : _1111);
    float _1122 = rsqrt(dot(float3(_1115, _1118, _1109), float3(_1115, _1118, _1109)));
    float _1123 = _1115 * _1122;
    float _1124 = _1118 * _1122;
    float _1125 = _1109 * _1122;
    float _1126 = P.Tangent.x * _1123;
    float _1127 = _1124 * _61;
    float _1128 = _1127 + _1126;
    float _1129 = _1125 * P.Normal.x;
    float _1130 = _1129 + _1128;
    float _1131 = P.Tangent.y * _1123;
    float _1132 = _1124 * _65;
    float _1133 = _1132 + _1131;
    float _1134 = _1125 * P.Normal.y;
    float _1135 = _1134 + _1133;
    float _1136 = P.Tangent.z * _1123;
    float _1137 = _1124 * _69;
    float _1138 = _1137 + _1136;
    float _1139 = _1125 * P.Normal.z;
    float _1140 = _1139 + _1138;
    float _1145 = _1130 * P.ViewRight.x;
    float _1147 = _1135 * P.ViewRight.y;
    float _1148 = _1147 + _1145;
    float _1150 = _1140 * P.ViewRight.z;
    float _1151 = _1150 + _1148;
    float _1156 = _1130 * P.ViewUp.x;
    float _1158 = _1135 * P.ViewUp.y;
    float _1159 = _1158 + _1156;
    float _1161 = _1140 * P.ViewUp.z;
    float _1162 = _1161 + _1159;
    float _1163 = _1151 * P.ViewRight.x;
    float _1164 = _1162 * P.ViewUp.x;
    float _1165 = _1164 + _1163;
    float _1166 = _1151 * P.ViewRight.y;
    float _1167 = _1162 * P.ViewUp.y;
    float _1168 = _1167 + _1166;
    float _1169 = _1151 * P.ViewRight.z;
    float _1170 = _1162 * P.ViewUp.z;
    float _1171 = _1170 + _1169;
    float _1172 = dot(float3(_1074, _1075, _1076), float3(_1165, _1168, _1171));
    float _1176 = min(max(_1172, 0.0f), 1.0f);
    float _1179 = min(max(_1087, 0.0f), 1.0f) * 0.200000018f;
    float _1181 = _1179 + 0.400000006f;
    float _1182 = _1181 + (-0.5f);
    float _1184 = abs(_1087) * _1182;
    float _1185 = (-1.5f) - _1184;
    float _1187 = _1099 + _1185;
    float _1188 = _1187 + 0.100000001f;
    float _1189 = _1176 + _1188;
    float _1190 = _1172 * 0.5f;
    float _1191 = _1190 + 0.5f;
    float _1192 = _1191 - _1176;
    float _1193 = _134 * _1192;
    float _1194 = _1193 + _1189;
    float _1195 = _1194 / 0.200000003f;
    float _1198 = min(max(_1195, 0.0f), 1.0f);
    float _1201 = (_1027 * (1.0f - _1021)) + _1021;
    float _1202 = _1099 * 5.0f;
    float _1205 = min(max(_1202, 0.0f), 1.0f);
    float _1206 = _1198 * _1205;
    float _1207 = _1206 * _1206;
    float _1219 = min(((min(_1201, (_1027 * (1.0f - _999)) + _999) * (3.0f - (_1198 * 2.0f))) * (3.0f - (_1205 * 2.0f))) * _1207, _1201);
    float _1223 = _1219 * (((_1042 - _1034) * 0.5f) + _1034);
    float _1227 = _1219 * (((_1042 - _1038) * 0.5f) + _1038);
    float _1231 = _1219 * (((_1042 - _1041) * 0.5f) + _1041);
    float _1233 = max(_1223, max(_1227, _1231));
    float _1236 = 0.5f - (_1201 * 0.400000006f);
    float _1240;
    float _1241;
    float _1242;
    if (_1233 > 1.0f)
    {
        _1240 = _1227 / _1233;
        _1241 = _1223 / _1233;
        _1242 = _1231 / _1233;
    }
    else
    {
        _1240 = _1227;
        _1241 = _1223;
        _1242 = _1231;
    }
    float _1243 = _991 * _1241;
    float _1244 = _992 * _1240;
    float _1245 = _1243 - _991;
    float _1246 = _1244 - _992;
    float _1247 = _1236 * _1245;
    float _1248 = _1236 * _1246;
    float _1249 = _991 + _1247;
    float _1250 = _992 + _1248;
    float _1254 = (((_1242 * _993) - _993) * _1236) + _993;
    bool _1255 = _1250 < _1254;
    float _1256 = _1255 ? _1254 : _1250;
    float _1257 = _1255 ? _1250 : _1254;
    bool _1258 = _1249 < _1256;
    float _1259 = _1258 ? _1256 : _1249;
    float _1260 = _1258 ? _1249 : _1256;
    float _1262 = _1259 - min(_1260, _1257);
    float _1265 = (_1262 / (_1259 + 1.00000001e-10f)) * 1.20000005f;
    float _1270 = _1259 * ((_1219 * 0.099999994f) + 0.349999994f);
    float _1283 = abs((_1258 ? (_1255 ? 0.666666687f : (-0.333333343f)) : (_1255 ? (-1.0f) : 0.0f)) + ((_1260 - _1257) / ((_1262 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_1270 * _1223) * (((min(max(abs(_1283 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1265) + 1.0f);
    Result.y = (_1270 * _1227) * (((min(max(2.0f - abs(_1283 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1265) + 1.0f);
    Result.z = (_1270 * _1231) * (((min(max(2.0f - abs(_1283 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1265) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
