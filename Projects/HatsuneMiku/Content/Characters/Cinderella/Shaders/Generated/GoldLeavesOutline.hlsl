// @domain Surface
// @vertexModifier ModifySurfaceVertex
// Generated from DXIL. See the material program manifest for stage and resource bindings.
float3 OutlineSettings = float3(10, 0.04, 0.5); // @group("Outline")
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
    float _806;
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
        float _690 = ((((frac((_662 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_670 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_670 - (_673 * _673)) : 10000.0f;
        float _694 = frac((_646 + _637) * 123.449997f);
        float _695 = _694 + 34.5600014f;
        float _696 = dot(float2(_694, _652), float2(_695, _654));
        float _702 = frac((_696 + _694) * (_696 + _652));
        float _703 = _702 * _702;
        float _707 = frac(_702 * 123.0f) - (_702 * _643);
        float _708 = _702 + _646;
        float _709 = _639 - _708;
        float _710 = _640 - _707;
        float _711 = dot(float2(_709, _710), float2(_709, _710));
        float _714 = mad(_703, 0.107999995f, 0.108000003f);
        float _726 = ((((frac((_703 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_711 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_711 - (_714 * _714)) : 10000.0f;
        float _729 = frac((_648 + _638) * 345.559998f);
        float _730 = _729 + 34.5600014f;
        float _731 = dot(float2(_650, _729), float2(_653, _730));
        float _737 = frac((_731 + _650) * (_731 + _729));
        float _738 = _737 * _737;
        float _743 = (frac(_737 * 123.0f) - (_737 * _643)) + _648;
        float _744 = _639 - _737;
        float _745 = _640 - _743;
        float _746 = dot(float2(_744, _745), float2(_744, _745));
        float _749 = mad(_738, 0.107999995f, 0.108000003f);
        float _761 = ((((frac((_738 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_746 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_746 - (_749 * _749)) : 10000.0f;
        float _762 = dot(float2(_694, _729), float2(_695, _730));
        float _768 = frac((_762 + _694) * (_762 + _729));
        float _769 = _768 * _768;
        float _770 = _768 + _646;
        float _775 = (frac(_768 * 123.0f) - (_768 * _643)) + _648;
        float _776 = _639 - _770;
        float _777 = _640 - _775;
        float _778 = dot(float2(_776, _777), float2(_776, _777));
        float _781 = mad(_769, 0.107999995f, 0.108000003f);
        float _793 = ((((frac((_769 * 13.1300001f) + 0.730000019f) < 0.0f) ? 0.0f : 1.0f) * ((_778 > 0.0788486376f) ? 0.0f : 1.0f)) > 0.5f) ? (_778 - (_781 * _781)) : 10000.0f;
        bool _794 = _726 < _690;
        float _795 = _794 ? _726 : _690;
        bool _796 = _761 < _795;
        float _797 = _796 ? _761 : _795;
        bool _798 = _793 < _797;
        bool _799 = _796 || _798;
        float _802 = _799 ? (_798 ? _769 : _738) : (_794 ? _703 : _662);
        float frontier_phi_6_5_ladder;
        if (!((_798 ? _793 : _797) >= 9999.0f))
        {
            float _837 = _639 - (_799 ? (_798 ? _770 : _737) : (_794 ? _708 : _661));
            float _838 = _640 - (_799 ? (_798 ? _775 : _743) : (_794 ? _707 : _667));
            float _848 = min(max((sqrt((_837 * _837) + (_838 * _838)) - mad(_802, 0.107999995f, 0.108000003f)) * (-5.20833349f), 0.0f), 1.0f);
            float _856 = min(max(((_848 * _848) * 20.0f) * (3.0f - (_848 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_6_5_ladder = min(max(((_856 * _856) * (3.0f - (_856 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _802) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_6_5_ladder = 0.0f;
        }
        _806 = frontier_phi_6_5_ladder;
    }
    else
    {
        _806 = 0.0f;
    }
    float4 _816 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _818 = _816.x;
    float _819 = _816.y;
    float _820 = _816.z;
    float4 _828 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _890;
    if (_242)
    {
        _890 = DetailNoise.SampleGrad(anisotropicWrap, float2(P.UVPair.z * 15.0f, P.UVPair.w * 12.0f), float2(_140 * 15.0f, _144 * 12.0f), float2(_148 * 15.0f, _152 * 12.0f)).z;
    }
    else
    {
        _890 = 0.0f;
    }
    float _977;
    float _978;
    float _979;
    if (_628)
    {
        float4 _899 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _902 = _899.y;
        float _903 = _899.z;
        float _905 = _902 * _624;
        float _908 = (max(_890, 0.600000024f) * _890) * _899.w;
        float _913 = min(max((1.0f - _905) * _806, 0.0f), 1.0f) * _899.x;
        float _918 = min(max(((_905 + _903) + _908) + _913, 0.0f), 1.0f);
        float _919 = _902 * _622;
        float _925 = (min(max(_902 * _623, 0.0f), 1.0f) * (0.100000001f - _919)) + _919;
        float _930 = ((0.100000001f - _925) * min(max(_913, 0.0f), 1.0f)) + _925;
        float _936 = ((0.644999981f - _930) * min(max(_903, 0.0f), 1.0f)) + _930;
        float _952 = (1.0f - min(dot(float3(_818, _819, _820), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _936) * min(max(_908, 0.0f), 1.0f)) + _936, 0.0f), 1.0f);
        float _956 = ((_918 * 1.20000005f) * _952) + 1.0f;
        float _957 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_818, _819, _820));
        float _964 = 1.0f - min(_952, _918);
        _977 = ((_956 * (_818 - _957)) + _957) * _964;
        _978 = ((_956 * (_819 - _957)) + _957) * _964;
        _979 = ((_956 * (_820 - _957)) + _957) * _964;
    }
    else
    {
        _977 = _818;
        _978 = _819;
        _979 = _820;
    }
    float4 _993 = ColorRamp.SampleLevel(anisotropicClamp, float2(0.5f, min(max(1.85000002f - (((_101 + 115.599625f) + mad(_100, -0.0f, 0.0f)) * 0.0122836614f), 0.0f), 1.0f)), -1.0f);
    float _998 = _993.x * _977;
    float _999 = _993.y * _978;
    float _1000 = _993.z * _979;
    float _1004 = dot(float3(_998, _999, _1000), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _1010 = (_1004 + 1.0f) + (((-0.819999993f) - _1004) * min(max(_828.x, 0.0f), 1.0f));
    float _1011 = _1010 * _998;
    float _1012 = _1010 * _999;
    float _1013 = _1010 * _1000;
    float _1019 = P.Visibility.z * P.Visibility.z;
    float _1020 = P.Visibility.x * P.Visibility.x;
    float _1031;
    float _1033;
    float _1034;
    float _1035;
    float _1037;
    float _1039;
    float _1041;
    float _1042;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _1029 = P.KeyDirection.w * 0.0f;
        float _1030 = _1029 + 1.0f;
        _1031 = P.KeyEnergy.x;
        _1033 = P.KeyEnergy.y;
        _1034 = P.KeyEnergy.z;
        _1035 = P.KeyDirection.x;
        _1037 = P.KeyDirection.y;
        _1039 = P.KeyDirection.z;
        _1041 = ((_1020 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _1042 = _1030;
    }
    else
    {
        _1031 = 3.5f;
        _1033 = 3.5f;
        _1034 = 3.5f;
        _1035 = -0.383022219f;
        _1037 = -0.178606197f;
        _1039 = 0.906307817f;
        _1041 = _1020;
        _1042 = 1.0f;
    }
    float _1043 = 1.0f - _1042;
    float _1047 = max(min(max(_1043, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1048 = min(_1041, _1019);
    float _1049 = _1048 * _1031;
    float _1050 = _1048 * _1033;
    float _1051 = _1048 * _1034;
    float _1054 = (_1049 - (_1049 * _1047)) * 0.318309993f;
    float _1058 = (_1050 - (_1050 * _1047)) * 0.318309993f;
    float _1061 = (_1051 - (_1051 * _1047)) * 0.318309993f;
    float _1062 = dot(float3(_1054, _1058, _1061), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1069 = P.ViewForward.x * (-0.707106769f);
    float _1071 = _1069 - _1035;
    float _1072 = _1047 * _1071;
    float _1073 = _1035 + _1072;
    float _1075 = P.ViewForward.y * (-0.707106769f);
    float _1076 = _1075 - _1037;
    float _1077 = _1047 * _1076;
    float _1078 = _1037 + _1077;
    float _1079 = 0.707106769f - _1039;
    float _1081 = _1079 * _1047;
    float _1082 = _1039 + _1081;
    float _1086 = rsqrt(dot(float3(_1073, _1078, _1082), float3(_1073, _1078, _1082)));
    float _1087 = _1086 * _1073;
    float _1088 = _1086 * _1078;
    float _1089 = _1082 * _1086;
    float _1093 = rsqrt(dot(float3(_1087, _1088, _1089), float3(_1087, _1088, _1089)));
    float _1094 = _1093 * _1087;
    float _1095 = _1093 * _1088;
    float _1096 = _1089 * _1093;
    float _1104;
    float _1105;
    float _1106;
    if (!(_116 >= 1.0f))
    {
        float _1097 = _111 * _102;
        float _1098 = _111 * _104;
        float _1099 = _111 * _105;
        _1104 = _1098;
        _1105 = _1097;
        _1106 = _1099;
    }
    else
    {
        float _1100 = (-0.0f) - P.ViewForward.x;
        float _1101 = (-0.0f) - P.ViewForward.y;
        float _1103 = (-0.0f) - P.ViewForward.z;
        _1104 = _1101;
        _1105 = _1100;
        _1106 = _1103;
    }
    float _1107 = dot(float3(_1105, _1104, _1106), float3(_1094, _1095, _1096));
    float _1110 = P.Weights.z + (-0.5f);
    float _1111 = _1110 * 2.0f;
    float _1112 = P.Weights.w + (-0.5f);
    float _1113 = _1112 * 2.0f;
    float _1119 = 1.0f - dot(1.0f.xx, float2(abs(_1111), abs(_1113)));
    float _1120 = (-0.0f) - _1119;
    float _1121 = max(_1120, 0.0f);
    float _1122 = (-0.0f) - _1121;
    float _1125 = _1111 + ((_1111 >= 0.0f) ? _1122 : _1121);
    float _1128 = _1113 + ((_1113 >= 0.0f) ? _1122 : _1121);
    float _1132 = rsqrt(dot(float3(_1125, _1128, _1119), float3(_1125, _1128, _1119)));
    float _1133 = _1125 * _1132;
    float _1134 = _1128 * _1132;
    float _1135 = _1119 * _1132;
    float _1136 = P.Tangent.x * _1133;
    float _1137 = _1134 * _61;
    float _1138 = _1137 + _1136;
    float _1139 = _1135 * P.Normal.x;
    float _1140 = _1139 + _1138;
    float _1141 = P.Tangent.y * _1133;
    float _1142 = _1134 * _65;
    float _1143 = _1142 + _1141;
    float _1144 = _1135 * P.Normal.y;
    float _1145 = _1144 + _1143;
    float _1146 = P.Tangent.z * _1133;
    float _1147 = _1134 * _69;
    float _1148 = _1147 + _1146;
    float _1149 = _1135 * P.Normal.z;
    float _1150 = _1149 + _1148;
    float _1155 = _1140 * P.ViewRight.x;
    float _1157 = _1145 * P.ViewRight.y;
    float _1158 = _1157 + _1155;
    float _1160 = _1150 * P.ViewRight.z;
    float _1161 = _1160 + _1158;
    float _1166 = _1140 * P.ViewUp.x;
    float _1168 = _1145 * P.ViewUp.y;
    float _1169 = _1168 + _1166;
    float _1171 = _1150 * P.ViewUp.z;
    float _1172 = _1171 + _1169;
    float _1173 = _1161 * P.ViewRight.x;
    float _1174 = _1172 * P.ViewUp.x;
    float _1175 = _1174 + _1173;
    float _1176 = _1161 * P.ViewRight.y;
    float _1177 = _1172 * P.ViewUp.y;
    float _1178 = _1177 + _1176;
    float _1179 = _1161 * P.ViewRight.z;
    float _1180 = _1172 * P.ViewUp.z;
    float _1181 = _1180 + _1179;
    float _1182 = dot(float3(_1094, _1095, _1096), float3(_1175, _1178, _1181));
    float _1186 = min(max(_1182, 0.0f), 1.0f);
    float _1189 = min(max(_1107, 0.0f), 1.0f) * 0.200000018f;
    float _1191 = _1189 + 0.400000006f;
    float _1192 = _1191 + (-0.5f);
    float _1194 = abs(_1107) * _1192;
    float _1195 = (-1.5f) - _1194;
    float _1197 = _1195 + 1.0f;
    float _1198 = _1197 + 0.100000001f;
    float _1199 = _1186 + _1198;
    float _1200 = _1182 * 0.5f;
    float _1201 = _1200 + 0.5f;
    float _1202 = _1201 - _1186;
    float _1203 = _134 * _1202;
    float _1204 = _1203 + _1199;
    float _1205 = _1204 / 0.200000003f;
    float _1208 = min(max(_1205, 0.0f), 1.0f);
    float _1211 = (_1047 * (1.0f - _1041)) + _1041;
    float _1212 = _1208 * _1208;
    float _1221 = min((_1212 * min(_1211, (_1047 * (1.0f - _1019)) + _1019)) * (3.0f - (_1208 * 2.0f)), _1211);
    float _1225 = _1221 * (((_1062 - _1054) * 0.5f) + _1054);
    float _1229 = _1221 * (((_1062 - _1058) * 0.5f) + _1058);
    float _1233 = _1221 * (((_1062 - _1061) * 0.5f) + _1061);
    float _1235 = max(_1225, max(_1229, _1233));
    float _1238 = 0.5f - (_1211 * 0.400000006f);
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
    float _1245 = _1011 * _1243;
    float _1246 = _1012 * _1242;
    float _1247 = _1245 - _1011;
    float _1248 = _1246 - _1012;
    float _1249 = _1238 * _1247;
    float _1250 = _1238 * _1248;
    float _1251 = _1011 + _1249;
    float _1252 = _1012 + _1250;
    float _1256 = (((_1244 * _1013) - _1013) * _1238) + _1013;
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
