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
Texture2D DitherNoise; // @default(black)
Texture2D LayerMasks; // @default(black)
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
        float _259 = _258 * 70.0f;
        float _261 = _132 * 0.25f;
        float _263 = _256 * 50.0f;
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
        float _372 = _371 * 70.0f;
        float _373 = _369 * 50.0f;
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
        float _465 = _464 * 70.0f;
        float _466 = _462 * 50.0f;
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
        float _620 = min(max(_583, 0.0f), 1.0f) * 0.100000001f;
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
        float _632 = P.UVPair.z * 450.0f;
        float _635 = P.UVPair.w * 300.0f;
        float _637 = floor(_632);
        float _638 = floor(_635);
        float _639 = frac(_632);
        float _640 = frac(_635);
        float _641 = _639 + (-0.5f);
        float _643 = min(_641 * _641, 0.100000001f);
        float _645 = (_639 < 0.5f) ? (-1.0f) : 1.0f;
        float _647 = (_640 < 0.5f) ? (-1.0f) : 1.0f;
        float _649 = frac(_637 * 123.449997f);
        float _651 = frac(_638 * 345.559998f);
        float _652 = _649 + 34.7600021f;
        float _654 = _651 + 34.7600021f;
        float _655 = dot(float2(_649, _651), float2(_652, _654));
        float _661 = frac((_655 + _649) * (_655 + _651));
        float _662 = _661 * _661;
        float _667 = frac(_661 * 123.0f) - (_661 * _643);
        float _668 = _639 - _661;
        float _669 = _640 - _667;
        float _670 = dot(float2(_668, _669), float2(_668, _669));
        float _673 = mad(_662, 0.200000003f, 0.160000011f);
        float _691 = ((((frac((_662 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_670 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_670 - (_673 * _673)) : 10000.0f;
        float _695 = frac((_645 + _637) * 123.449997f);
        float _696 = _695 + 34.7600021f;
        float _697 = dot(float2(_695, _651), float2(_696, _654));
        float _703 = frac((_697 + _695) * (_697 + _651));
        float _704 = _703 * _703;
        float _708 = frac(_703 * 123.0f) - (_703 * _643);
        float _709 = _703 + _645;
        float _710 = _639 - _709;
        float _711 = _640 - _708;
        float _712 = dot(float2(_710, _711), float2(_710, _711));
        float _715 = mad(_704, 0.200000003f, 0.160000011f);
        float _727 = ((((frac((_704 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_712 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_712 - (_715 * _715)) : 10000.0f;
        float _730 = frac((_647 + _638) * 345.559998f);
        float _731 = _730 + 34.7600021f;
        float _732 = dot(float2(_649, _730), float2(_652, _731));
        float _738 = frac((_732 + _649) * (_732 + _730));
        float _739 = _738 * _738;
        float _744 = (frac(_738 * 123.0f) - (_738 * _643)) + _647;
        float _745 = _639 - _738;
        float _746 = _640 - _744;
        float _747 = dot(float2(_745, _746), float2(_745, _746));
        float _750 = mad(_739, 0.200000003f, 0.160000011f);
        float _762 = ((((frac((_739 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_747 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_747 - (_750 * _750)) : 10000.0f;
        float _763 = dot(float2(_695, _730), float2(_696, _731));
        float _769 = frac((_763 + _695) * (_763 + _730));
        float _770 = _769 * _769;
        float _771 = _769 + _645;
        float _776 = (frac(_769 * 123.0f) - (_769 * _643)) + _647;
        float _777 = _639 - _771;
        float _778 = _640 - _776;
        float _779 = dot(float2(_777, _778), float2(_777, _778));
        float _782 = mad(_770, 0.200000003f, 0.160000011f);
        float _794 = ((((frac((_770 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_779 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_779 - (_782 * _782)) : 10000.0f;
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
            float _849 = min(max((sqrt((_838 * _838) + (_839 * _839)) - mad(_803, 0.200000003f, 0.160000011f)) * (-3.12499976f), 0.0f), 1.0f);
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
    float _892;
    if (_242)
    {
        _892 = StreakMasks.SampleGrad(anisotropicWrap, float2(P.UVPair.z * 20.0f, P.UVPair.w * 15.0f), float2(_140 * 20.0f, _144 * 15.0f), float2(_148 * 20.0f, _152 * 15.0f)).z;
    }
    else
    {
        _892 = 0.0f;
    }
    float _979;
    float _980;
    float _981;
    if (_628)
    {
        float4 _902 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _905 = _902.y;
        float _906 = _902.z;
        float _908 = _905 * _624;
        float _911 = (max(_892, 0.600000024f) * _892) * _902.w;
        float _916 = min(max((1.0f - _908) * _807, 0.0f), 1.0f) * _902.x;
        float _921 = min(max(((_908 + _906) + _911) + _916, 0.0f), 1.0f);
        float _922 = _905 * _622;
        float _928 = (min(max(_905 * _623, 0.0f), 1.0f) * (0.100000001f - _922)) + _922;
        float _933 = ((0.100000001f - _928) * min(max(_916, 0.0f), 1.0f)) + _928;
        float _939 = ((0.644999981f - _933) * min(max(_906, 0.0f), 1.0f)) + _933;
        float _954 = (1.0f - min(dot(float3(_819, _820, _821), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.100000001f - _939) * min(max(_911, 0.0f), 1.0f)) + _939, 0.0f), 1.0f);
        float _958 = ((_921 * 1.20000005f) * _954) + 1.0f;
        float _959 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_819, _820, _821));
        float _966 = 1.0f - min(_954, _921);
        _979 = ((_958 * (_819 - _959)) + _959) * _966;
        _980 = ((_958 * (_820 - _959)) + _959) * _966;
        _981 = ((_958 * (_821 - _959)) + _959) * _966;
    }
    else
    {
        _979 = _819;
        _980 = _820;
        _981 = _821;
    }
    float _985 = dot(float3(_979, _980, _981), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _991 = (_985 + 1.0f) + (((-0.819999993f) - _985) * min(max(_829.x, 0.0f), 1.0f));
    float _992 = _991 * _979;
    float _993 = _991 * _980;
    float _994 = _991 * _981;
    float _1000 = P.Visibility.z * P.Visibility.z;
    float _1001 = P.Visibility.x * P.Visibility.x;
    float _1012;
    float _1014;
    float _1015;
    float _1016;
    float _1018;
    float _1020;
    float _1022;
    float _1023;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _1010 = P.KeyDirection.w * 0.0f;
        float _1011 = _1010 + 1.0f;
        _1012 = P.KeyEnergy.x;
        _1014 = P.KeyEnergy.y;
        _1015 = P.KeyEnergy.z;
        _1016 = P.KeyDirection.x;
        _1018 = P.KeyDirection.y;
        _1020 = P.KeyDirection.z;
        _1022 = ((_1001 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _1023 = _1011;
    }
    else
    {
        _1012 = 3.5f;
        _1014 = 3.5f;
        _1015 = 3.5f;
        _1016 = -0.383022219f;
        _1018 = -0.178606197f;
        _1020 = 0.906307817f;
        _1022 = _1001;
        _1023 = 1.0f;
    }
    float _1024 = 1.0f - _1023;
    float _1028 = max(min(max(_1024, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1029 = min(_1022, _1000);
    float _1030 = _1029 * _1012;
    float _1031 = _1029 * _1014;
    float _1032 = _1029 * _1015;
    float _1035 = (_1030 - (_1030 * _1028)) * 0.318309993f;
    float _1039 = (_1031 - (_1031 * _1028)) * 0.318309993f;
    float _1042 = (_1032 - (_1032 * _1028)) * 0.318309993f;
    float _1043 = dot(float3(_1035, _1039, _1042), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1050 = P.ViewForward.x * (-0.707106769f);
    float _1052 = _1050 - _1016;
    float _1053 = _1028 * _1052;
    float _1054 = _1016 + _1053;
    float _1056 = P.ViewForward.y * (-0.707106769f);
    float _1057 = _1056 - _1018;
    float _1058 = _1028 * _1057;
    float _1059 = _1018 + _1058;
    float _1060 = 0.707106769f - _1020;
    float _1062 = _1060 * _1028;
    float _1063 = _1020 + _1062;
    float _1067 = rsqrt(dot(float3(_1054, _1059, _1063), float3(_1054, _1059, _1063)));
    float _1068 = _1067 * _1054;
    float _1069 = _1067 * _1059;
    float _1070 = _1063 * _1067;
    float _1074 = rsqrt(dot(float3(_1068, _1069, _1070), float3(_1068, _1069, _1070)));
    float _1075 = _1074 * _1068;
    float _1076 = _1074 * _1069;
    float _1077 = _1070 * _1074;
    float _1085;
    float _1086;
    float _1087;
    if (!(_116 >= 1.0f))
    {
        float _1078 = _111 * _102;
        float _1079 = _111 * _104;
        float _1080 = _111 * _105;
        _1085 = _1079;
        _1086 = _1078;
        _1087 = _1080;
    }
    else
    {
        float _1081 = (-0.0f) - P.ViewForward.x;
        float _1082 = (-0.0f) - P.ViewForward.y;
        float _1084 = (-0.0f) - P.ViewForward.z;
        _1085 = _1082;
        _1086 = _1081;
        _1087 = _1084;
    }
    float _1088 = dot(float3(_1086, _1085, _1087), float3(_1075, _1076, _1077));
    float4 _1098 = DetailMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1100 = _1098.y;
    float _1101 = P.Weights.z + (-0.5f);
    float _1102 = _1101 * 2.0f;
    float _1103 = P.Weights.w + (-0.5f);
    float _1104 = _1103 * 2.0f;
    float _1110 = 1.0f - dot(1.0f.xx, float2(abs(_1102), abs(_1104)));
    float _1111 = (-0.0f) - _1110;
    float _1112 = max(_1111, 0.0f);
    float _1113 = (-0.0f) - _1112;
    float _1116 = _1102 + ((_1102 >= 0.0f) ? _1113 : _1112);
    float _1119 = _1104 + ((_1104 >= 0.0f) ? _1113 : _1112);
    float _1123 = rsqrt(dot(float3(_1116, _1119, _1110), float3(_1116, _1119, _1110)));
    float _1124 = _1116 * _1123;
    float _1125 = _1119 * _1123;
    float _1126 = _1110 * _1123;
    float _1127 = P.Tangent.x * _1124;
    float _1128 = _1125 * _61;
    float _1129 = _1128 + _1127;
    float _1130 = _1126 * P.Normal.x;
    float _1131 = _1130 + _1129;
    float _1132 = P.Tangent.y * _1124;
    float _1133 = _1125 * _65;
    float _1134 = _1133 + _1132;
    float _1135 = _1126 * P.Normal.y;
    float _1136 = _1135 + _1134;
    float _1137 = P.Tangent.z * _1124;
    float _1138 = _1125 * _69;
    float _1139 = _1138 + _1137;
    float _1140 = _1126 * P.Normal.z;
    float _1141 = _1140 + _1139;
    float _1146 = _1131 * P.ViewRight.x;
    float _1148 = _1136 * P.ViewRight.y;
    float _1149 = _1148 + _1146;
    float _1151 = _1141 * P.ViewRight.z;
    float _1152 = _1151 + _1149;
    float _1157 = _1131 * P.ViewUp.x;
    float _1159 = _1136 * P.ViewUp.y;
    float _1160 = _1159 + _1157;
    float _1162 = _1141 * P.ViewUp.z;
    float _1163 = _1162 + _1160;
    float _1164 = _1152 * P.ViewRight.x;
    float _1165 = _1163 * P.ViewUp.x;
    float _1166 = _1165 + _1164;
    float _1167 = _1152 * P.ViewRight.y;
    float _1168 = _1163 * P.ViewUp.y;
    float _1169 = _1168 + _1167;
    float _1170 = _1152 * P.ViewRight.z;
    float _1171 = _1163 * P.ViewUp.z;
    float _1172 = _1171 + _1170;
    float _1173 = dot(float3(_1075, _1076, _1077), float3(_1166, _1169, _1172));
    float _1177 = min(max(_1173, 0.0f), 1.0f);
    float _1180 = min(max(_1088, 0.0f), 1.0f) * 0.200000018f;
    float _1182 = _1180 + 0.400000006f;
    float _1183 = _1182 + (-0.5f);
    float _1185 = abs(_1088) * _1183;
    float _1186 = (-1.5f) - _1185;
    float _1188 = _1100 + _1186;
    float _1189 = _1188 + 0.075000003f;
    float _1191 = _1177 + _1189;
    float _1192 = _1173 * 0.5f;
    float _1193 = _1192 + 0.5f;
    float _1194 = _1193 - _1177;
    float _1195 = _134 * _1194;
    float _1196 = _1195 + _1191;
    float _1197 = _1196 / 0.150000006f;
    float _1200 = min(max(_1197, 0.0f), 1.0f);
    float _1203 = (_1028 * (1.0f - _1022)) + _1022;
    float _1204 = _1100 * 5.0f;
    float _1207 = min(max(_1204, 0.0f), 1.0f);
    float _1208 = _1200 * _1207;
    float _1209 = _1208 * _1208;
    float _1221 = min(((min(_1203, (_1028 * (1.0f - _1000)) + _1000) * (3.0f - (_1200 * 2.0f))) * (3.0f - (_1207 * 2.0f))) * _1209, _1203);
    float _1225 = _1221 * (((_1043 - _1035) * 0.5f) + _1035);
    float _1229 = _1221 * (((_1043 - _1039) * 0.5f) + _1039);
    float _1233 = _1221 * (((_1043 - _1042) * 0.5f) + _1042);
    float _1235 = max(_1225, max(_1229, _1233));
    float _1238 = 0.5f - (_1203 * 0.400000006f);
    float _1242;
    float _1243;
    float _1244;
    if (_1235 > 1.0f)
    {
        _1242 = _1229 / _1235;
        _1243 = _1225 / _1235;
        _1244 = _1233 / _1235;
    }
    else
    {
        _1242 = _1229;
        _1243 = _1225;
        _1244 = _1233;
    }
    float _1245 = _992 * _1243;
    float _1246 = _993 * _1242;
    float _1247 = _1245 - _992;
    float _1248 = _1246 - _993;
    float _1249 = _1238 * _1247;
    float _1250 = _1238 * _1248;
    float _1251 = _992 + _1249;
    float _1252 = _993 + _1250;
    float _1256 = (((_1244 * _994) - _994) * _1238) + _994;
    bool _1257 = _1252 < _1256;
    float _1258 = _1257 ? _1256 : _1252;
    float _1259 = _1257 ? _1252 : _1256;
    bool _1260 = _1251 < _1258;
    float _1261 = _1260 ? _1258 : _1251;
    float _1262 = _1260 ? _1251 : _1258;
    float _1264 = _1261 - min(_1262, _1259);
    float _1267 = (_1264 / (_1261 + 1.00000001e-10f)) * 1.20000005f;
    float _1272 = _1261 * ((_1221 * 0.099999994f) + 0.349999994f);
    float _1285 = abs((_1260 ? (_1257 ? 0.666666687f : (-0.333333343f)) : (_1257 ? (-1.0f) : 0.0f)) + ((_1262 - _1259) / ((_1264 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_1272 * _1225) * (((min(max(abs(_1285 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1267) + 1.0f);
    Result.y = (_1272 * _1229) * (((min(max(2.0f - abs(_1285 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1267) + 1.0f);
    Result.z = (_1272 * _1233) * (((min(max(2.0f - abs(_1285 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1267) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
