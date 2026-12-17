// @domain Surface
// @vertexModifier ModifySurfaceVertex
// Generated from DXIL. See the material program manifest for stage and resource bindings.
float3 OutlineSettings = float3(10, 0.04, 0.5); // @group("Outline")
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap; // @default(baseColor)
Texture2D SurfaceMasks; // @default(black)
Texture2D DetailMask; // @default(black)
Texture2D StreakMasks; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D DetailNormal; // @default(black)
Texture2D DitherNoise; // @default(black)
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
    clip(PortraitDitherCoverage(Input, BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, -1).a));
    SurfaceMask = float4(1, 1, 1, 1);
    return 0;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, false, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, true);
    P.Animation.z += PhaseSeconds;
    float4 Result = 0;
    float _62 = ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w;
    float _66 = ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w;
    float _70 = ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _100 = Expanded.x;
    float _101 = Expanded.y;
    float _102 = Expanded.z;
    float _103 = (-0.0f) - _100;
    float _105 = (-0.0f) - _101;
    float _106 = (-0.0f) - _102;
    float _112 = rsqrt(dot(float3(_103, _105, _106), float3(_103, _105, _106)));
    float _113 = _112 * _103;
    float _114 = _112 * _105;
    float _115 = _112 * _106;
    float _116 = (P.FaceSign.x > 0.0f) ? 1.0f : (-1.0f);
    float4 _127 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _134 = (_127.x * 2.0f) + (-1.0f);
    float _136 = (_127.y * 2.0f) + (-1.0f);
    float _143 = sqrt(min(max(1.0f - dot(float2(_134, _136), float2(_134, _136)), 0.0f), 1.0f));
    float _147 = rsqrt(dot(float3(_134, _136, _143), float3(_134, _136, _143)));
    float _148 = _147 * _134;
    float _149 = _147 * _136;
    float _150 = _147 * _143;
    float _153 = mad(_150, P.Normal.x, mad(_149, _62, _148 * P.Tangent.x));
    float _156 = mad(_150, P.Normal.y, mad(_149, _66, _148 * P.Tangent.y));
    float _159 = mad(_150, P.Normal.z, mad(_149, _70, _148 * P.Tangent.z));
    float _163 = rsqrt(dot(float3(_153, _156, _159), float3(_153, _156, _159)));
    float _174 = P.Animation.z * 0.000138888892f;
    float _177 = frac(abs(_174));
    float _178 = (-0.0f) - _174;
    float _180 = (-0.0f) - _177;
    float _181 = (_174 >= _178) ? _177 : _180;
    float _182 = _181 * (-7200.0f);
    float _184 = _182 * 0.5f;
    float _186 = _116 + 1.0f;
    float _187 = _186 * 0.5f;
    float _188 = _187 * 0.0f;
    float _192 = ddx_coarse(P.UVPair.z);
    float _196 = ddx_coarse(P.UVPair.w);
    float _200 = ddy_coarse(P.UVPair.z);
    float _204 = ddy_coarse(P.UVPair.w);
    float _289;
    float _290;
    if (max(_188, _188) > 0.5f)
    {
        float _210 = ddx_coarse(P.RelativePosition.x);
        float _212 = ddx_coarse(P.RelativePosition.y);
        float _214 = ddx_coarse(P.RelativePosition.z);
        float _215 = ddy_coarse(P.RelativePosition.x);
        float _216 = ddy_coarse(P.RelativePosition.y);
        float _217 = ddy_coarse(P.RelativePosition.z);
        float _218 = dot(float2(_192, _196), float2(_192, _196));
        float _221 = dot(float2(_200, _204), float2(_200, _204));
        float _225 = max(max(_218, _221), 9.99999968e-21f);
        float _235 = _225 * max(max(dot(float3(_210, _212, _214), float3(_210, _212, _214)), dot(float3(_215, _216, _217), float3(_215, _216, _217))), 9.99999968e-21f);
        float _236 = _192 * _204;
        float _237 = _196 * _200;
        float _238 = _236 - _237;
        float _239 = _192 * _215;
        float _240 = _200 * _210;
        float _241 = _239 - _240;
        float _242 = _192 * _216;
        float _243 = _200 * _212;
        float _244 = _242 - _243;
        float _245 = _192 * _217;
        float _246 = _200 * _214;
        float _247 = _245 - _246;
        float _248 = dot(float3(_241, _244, _247), float3(_241, _244, _247));
        float _251 = _225 * _225;
        float _252 = _251 * 9.99999996e-13f;
        float _254 = _218 * _221;
        float _258 = rsqrt(max(_254, _252)) * abs(_238);
        float _259 = _258 + (-0.00499999989f);
        float _261 = _259 * 40.0000038f;
        float _264 = min(max(_261, 0.0f), 1.0f);
        float _265 = _235 * 1.00000001e-10f;
        float _267 = _248 - _265;
        float _268 = _235 * 9.89999993e-09f;
        float _270 = _267 / _268;
        float _272 = min(max(_270, 0.0f), 1.0f);
        float _273 = _264 * _272;
        float _274 = _273 * _273;
        float _277 = ((_238 >= 0.0f) ? (-1.0f) : 1.0f) * _247;
        float _278 = _235 * 9.99999996e-13f;
        float _281 = _277 * rsqrt(max(_248, _278));
        float _282 = _272 * 2.0f;
        float _283 = 3.0f - _282;
        float _285 = _264 * 2.0f;
        float _286 = 3.0f - _285;
        float _287 = _286 * _283;
        float _288 = _274 * _287;
        _289 = _281;
        _290 = _288;
    }
    else
    {
        _289 = 0.0f;
        _290 = 0.0f;
    }
    bool _291 = _188 > 0.5f;
    float _671;
    float _672;
    float _673;
    if (_291)
    {
        float _298 = ((_289 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_290, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _302 = P.UVPair.w * (-2.0f);
        float _304 = _302 * _298;
        float _305 = P.UVPair.w + _304;
        float _307 = P.UVPair.z * 2.0f;
        float _308 = _307 * 75.0f;
        float _310 = _184 * 0.25f;
        float _312 = _305 * 50.0f;
        float _314 = _310 + _312;
        float _315 = floor(_308);
        float _316 = floor(_314);
        float _317 = _314 - _316;
        float _318 = _315 * 123.449997f;
        float _320 = frac(_318);
        float _321 = _316 * 345.559998f;
        float _323 = frac(_321);
        float _324 = _320 + 34.5600014f;
        float _326 = _323 + 34.5600014f;
        float _327 = dot(float2(_320, _323), float2(_324, _326));
        float _330 = _320 + _327;
        float _331 = _323 + _327;
        float _332 = _330 * _331;
        float _333 = frac(_332);
        float _337 = dot(float2(_320, _323), float2(_320 + 39.5600014f, _323 + 39.5600014f));
        float _340 = _181 * (-360.0f);
        float _351 = min(max(min(max(cos(frac((_337 + _320) * (_337 + _323)) * _340), 0.0f), 1.0f), 0.0f), 1.0f);
        float _355 = (_351 * _351) * (3.0f - (_351 * 2.0f));
        float _356 = _333 * 6.28310013f;
        float _358 = _184 + _356;
        float _360 = sin(_358) * 0.5f;
        float _361 = _358 + _360;
        float _363 = _358 + sin(_361);
        float _364 = sin(_363);
        float _365 = _308 - _315;
        float _366 = _365 + (-0.5f);
        float _368 = _305 * 30.0f;
        float _371 = sin(_368) * 0.5f;
        float _372 = _333 + (-0.5f);
        float _374 = abs(_372) * 0.800000012f;
        float _376 = 0.400000006f - _374;
        float _378 = _371 * _376;
        float _379 = _366 - _378;
        float _380 = _379 * _379;
        float _381 = _364 * 0.430000007f;
        float _383 = _380 - _381;
        float _384 = _317 + (-0.5f);
        float _385 = _384 - _383;
        float _386 = _379 * 0.5f;
        float _396 = min(max((sqrt((_385 * _385) + (_386 * _386)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _397 = _383 + 0.5f;
        float _398 = _317 / _397;
        float _400 = min(max(_398, 0.0f), 1.0f);
        float _401 = _385 * (-20.0f);
        float _404 = min(max(_401, 0.0f), 1.0f);
        float _406 = abs(_386) + (-0.0500000007f);
        float _407 = _406 * (-25.0f);
        float _410 = min(max(_407, 0.0f), 1.0f);
        float _411 = _400 * _404;
        float _412 = _411 * _410;
        float _413 = _412 * _412;
        float _414 = _298 * 11.3400002f;
        float _416 = 5.67000008f - _414;
        float _418 = _305 + _416;
        float _419 = P.UVPair.z + 5.67000008f;
        float _420 = _419 * 2.0f;
        float _421 = _420 * 75.0f;
        float _422 = _418 * 50.0f;
        float _423 = _310 + _422;
        float _424 = floor(_421);
        float _425 = floor(_423);
        float _426 = _423 - _425;
        float _427 = _424 * 123.449997f;
        float _428 = frac(_427);
        float _429 = _425 * 345.559998f;
        float _430 = frac(_429);
        float _431 = _428 + 34.5600014f;
        float _432 = _430 + 34.5600014f;
        float _433 = dot(float2(_428, _430), float2(_431, _432));
        float _436 = _428 + _433;
        float _437 = _430 + _433;
        float _438 = _436 * _437;
        float _439 = frac(_438);
        float _442 = dot(float2(_428, _430), float2(_428 + 39.5600014f, _430 + 39.5600014f));
        float _454 = min(max(min(max(cos(frac((_442 + _428) * (_442 + _430)) * _340), 0.0f), 1.0f), 0.0f), 1.0f);
        float _458 = (_454 * _454) * (3.0f - (_454 * 2.0f));
        float _459 = _439 * 6.28310013f;
        float _460 = _184 + _459;
        float _462 = sin(_460) * 0.5f;
        float _463 = _460 + _462;
        float _465 = _460 + sin(_463);
        float _466 = sin(_465);
        float _467 = _421 - _424;
        float _468 = _467 + (-0.5f);
        float _469 = _418 * 30.0f;
        float _471 = sin(_469) * 0.5f;
        float _472 = _439 + (-0.5f);
        float _474 = abs(_472) * 0.800000012f;
        float _475 = 0.400000006f - _474;
        float _476 = _471 * _475;
        float _477 = _468 - _476;
        float _478 = _477 * _477;
        float _479 = _466 * 0.430000007f;
        float _480 = _478 - _479;
        float _481 = _426 + (-0.5f);
        float _482 = _481 - _480;
        float _483 = _477 * 0.5f;
        float _491 = min(max((sqrt((_482 * _482) + (_483 * _483)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _492 = _480 + 0.5f;
        float _493 = _426 / _492;
        float _495 = min(max(_493, 0.0f), 1.0f);
        float _496 = _482 * (-20.0f);
        float _498 = min(max(_496, 0.0f), 1.0f);
        float _500 = abs(_483) + (-0.0500000007f);
        float _501 = _500 * (-25.0f);
        float _503 = min(max(_501, 0.0f), 1.0f);
        float _504 = _495 * _498;
        float _505 = _504 * _503;
        float _506 = _505 * _505;
        float _507 = _298 * 24.6800003f;
        float _509 = 12.3400002f - _507;
        float _511 = _305 + _509;
        float _512 = P.UVPair.z + 12.3400002f;
        float _513 = _512 * 2.0f;
        float _514 = _513 * 75.0f;
        float _515 = _511 * 50.0f;
        float _516 = _310 + _515;
        float _517 = floor(_514);
        float _518 = floor(_516);
        float _519 = _516 - _518;
        float _520 = _517 * 123.449997f;
        float _521 = frac(_520);
        float _522 = _518 * 345.559998f;
        float _523 = frac(_522);
        float _524 = _521 + 34.5600014f;
        float _525 = _523 + 34.5600014f;
        float _526 = dot(float2(_521, _523), float2(_524, _525));
        float _529 = _521 + _526;
        float _530 = _523 + _526;
        float _531 = _529 * _530;
        float _532 = frac(_531);
        float _535 = dot(float2(_521, _523), float2(_521 + 39.5600014f, _523 + 39.5600014f));
        float _547 = min(max(min(max(cos(frac((_535 + _521) * (_535 + _523)) * _340), 0.0f), 1.0f), 0.0f), 1.0f);
        float _551 = (_547 * _547) * (3.0f - (_547 * 2.0f));
        float _552 = _532 * 6.28310013f;
        float _553 = _184 + _552;
        float _555 = sin(_553) * 0.5f;
        float _556 = _553 + _555;
        float _558 = _553 + sin(_556);
        float _559 = sin(_558);
        float _560 = _514 - _517;
        float _561 = _560 + (-0.5f);
        float _562 = _511 * 30.0f;
        float _564 = sin(_562) * 0.5f;
        float _565 = _532 + (-0.5f);
        float _567 = abs(_565) * 0.800000012f;
        float _568 = 0.400000006f - _567;
        float _569 = _564 * _568;
        float _570 = _561 - _569;
        float _571 = _570 * _570;
        float _572 = _559 * 0.430000007f;
        float _573 = _571 - _572;
        float _574 = _519 + (-0.5f);
        float _575 = _574 - _573;
        float _576 = _570 * 0.5f;
        float _584 = min(max((sqrt((_575 * _575) + (_576 * _576)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _585 = _573 + 0.5f;
        float _586 = _519 / _585;
        float _588 = min(max(_586, 0.0f), 1.0f);
        float _589 = _575 * (-20.0f);
        float _591 = min(max(_589, 0.0f), 1.0f);
        float _593 = abs(_576) + (-0.0500000007f);
        float _594 = _593 * (-25.0f);
        float _596 = min(max(_594, 0.0f), 1.0f);
        float _597 = _588 * _591;
        float _598 = _597 * _596;
        float _599 = _598 * _598;
        float _632 = (((((((3.0f - (_495 * 2.0f)) * _458) * (3.0f - (_498 * 2.0f))) * (3.0f - (_503 * 2.0f))) * _506) + (((((3.0f - (_400 * 2.0f)) * _355) * (3.0f - (_404 * 2.0f))) * (3.0f - (_410 * 2.0f))) * _413)) + (((((3.0f - (_588 * 2.0f)) * _551) * (3.0f - (_591 * 2.0f))) * (3.0f - (_596 * 2.0f))) * _599)) * 0.5f;
        float _661 = (((((_396 * _396) * _355) * (3.0f - (_396 * 2.0f))) * min(max(_364 * (-2.0f), 0.0f), 1.0f)) + ((((_491 * _491) * _458) * (3.0f - (_491 * 2.0f))) * min(max(_466 * (-2.0f), 0.0f), 1.0f))) + ((((_584 * _584) * _551) * (3.0f - (_584 * 2.0f))) * min(max(_559 * (-2.0f), 0.0f), 1.0f));
        float _669 = min(max(_632, 0.0f), 1.0f) * 0.100000001f;
        _671 = _669;
        _672 = min(max(_661, 0.0f), 1.0f);
        _673 = min(max(_661 + _632, 0.0f), 1.0f);
    }
    else
    {
        _671 = 0.0f;
        _672 = 0.0f;
        _673 = 0.0f;
    }
    bool _677 = _188 != 0.0f;
    float _854;
    if (_677)
    {
        float _681 = P.UVPair.z * 450.0f;
        float _684 = P.UVPair.w * 350.0f;
        float _686 = floor(_681);
        float _687 = floor(_684);
        float _688 = frac(_681);
        float _689 = frac(_684);
        float _690 = _688 + (-0.5f);
        float _692 = min(_690 * _690, 0.100000001f);
        float _694 = (_688 < 0.5f) ? (-1.0f) : 1.0f;
        float _696 = (_689 < 0.5f) ? (-1.0f) : 1.0f;
        float _698 = frac(_686 * 123.449997f);
        float _700 = frac(_687 * 345.559998f);
        float _701 = _698 + 34.7600021f;
        float _703 = _700 + 34.7600021f;
        float _704 = dot(float2(_698, _700), float2(_701, _703));
        float _710 = frac((_704 + _698) * (_704 + _700));
        float _711 = _710 * _710;
        float _716 = frac(_710 * 123.0f) - (_710 * _692);
        float _717 = _688 - _710;
        float _718 = _689 - _716;
        float _719 = dot(float2(_717, _718), float2(_717, _718));
        float _722 = mad(_711, 0.180000007f, 0.180000007f);
        float _738 = ((((frac((_711 * 13.1300001f) + 0.730000019f) < 0.800000012f) ? 0.0f : 1.0f) * ((_719 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_719 - (_722 * _722)) : 10000.0f;
        float _742 = frac((_694 + _686) * 123.449997f);
        float _743 = _742 + 34.7600021f;
        float _744 = dot(float2(_742, _700), float2(_743, _703));
        float _750 = frac((_744 + _742) * (_744 + _700));
        float _751 = _750 * _750;
        float _755 = frac(_750 * 123.0f) - (_750 * _692);
        float _756 = _750 + _694;
        float _757 = _688 - _756;
        float _758 = _689 - _755;
        float _759 = dot(float2(_757, _758), float2(_757, _758));
        float _762 = mad(_751, 0.180000007f, 0.180000007f);
        float _774 = ((((frac((_751 * 13.1300001f) + 0.730000019f) < 0.800000012f) ? 0.0f : 1.0f) * ((_759 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_759 - (_762 * _762)) : 10000.0f;
        float _777 = frac((_696 + _687) * 345.559998f);
        float _778 = _777 + 34.7600021f;
        float _779 = dot(float2(_698, _777), float2(_701, _778));
        float _785 = frac((_779 + _698) * (_779 + _777));
        float _786 = _785 * _785;
        float _791 = (frac(_785 * 123.0f) - (_785 * _692)) + _696;
        float _792 = _688 - _785;
        float _793 = _689 - _791;
        float _794 = dot(float2(_792, _793), float2(_792, _793));
        float _797 = mad(_786, 0.180000007f, 0.180000007f);
        float _809 = ((((frac((_786 * 13.1300001f) + 0.730000019f) < 0.800000012f) ? 0.0f : 1.0f) * ((_794 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_794 - (_797 * _797)) : 10000.0f;
        float _810 = dot(float2(_742, _777), float2(_743, _778));
        float _816 = frac((_810 + _742) * (_810 + _777));
        float _817 = _816 * _816;
        float _818 = _816 + _694;
        float _823 = (frac(_816 * 123.0f) - (_816 * _692)) + _696;
        float _824 = _688 - _818;
        float _825 = _689 - _823;
        float _826 = dot(float2(_824, _825), float2(_824, _825));
        float _829 = mad(_817, 0.180000007f, 0.180000007f);
        float _841 = ((((frac((_817 * 13.1300001f) + 0.730000019f) < 0.800000012f) ? 0.0f : 1.0f) * ((_826 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_826 - (_829 * _829)) : 10000.0f;
        bool _842 = _774 < _738;
        float _843 = _842 ? _774 : _738;
        bool _844 = _809 < _843;
        float _845 = _844 ? _809 : _843;
        bool _846 = _841 < _845;
        bool _847 = _844 || _846;
        float _850 = _847 ? (_846 ? _817 : _786) : (_842 ? _751 : _711);
        float frontier_phi_6_5_ladder;
        if (!((_846 ? _841 : _845) >= 9999.0f))
        {
            float _913 = _688 - (_847 ? (_846 ? _818 : _785) : (_842 ? _756 : _710));
            float _914 = _689 - (_847 ? (_846 ? _823 : _791) : (_842 ? _755 : _716));
            float _924 = min(max((sqrt((_913 * _913) + (_914 * _914)) - mad(_850, 0.180000007f, 0.180000007f)) * (-3.12499976f), 0.0f), 1.0f);
            float _932 = min(max(((_924 * _924) * 10.0f) * (3.0f - (_924 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_6_5_ladder = min(max(((_932 * _932) * (3.0f - (_932 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _850) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_6_5_ladder = 0.0f;
        }
        _854 = frontier_phi_6_5_ladder;
    }
    else
    {
        _854 = 0.0f;
    }
    float4 _863 = BaseColorMap.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _881 = min(max(dot(float3(_113, _114, _115), float3(((((_153 * _116) * _163) - P.Normal.x) * 0.800000012f) + P.Normal.x, ((((_156 * _116) * _163) - P.Normal.y) * 0.800000012f) + P.Normal.y, ((((_159 * _116) * _163) - P.Normal.z) * 0.800000012f) + P.Normal.z)), 0.0f), 1.0f);
    float _882 = _881 * _881;
    float _884 = min(max(_882, 0.0f), 1.0f);
    float _888 = (_884 * _884) * (3.0f - (_884 * 2.0f));
    float _894 = min(max((_882 + 0.200000048f) * 0.833333313f, 0.0f), 1.0f);
    float _900 = P.Visibility.z * P.Visibility.z;
    float _901 = P.Visibility.x * P.Visibility.x;
    float _954;
    float _956;
    float _957;
    float _958;
    float _960;
    float _962;
    float _964;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _950 = P.KeyEnergy.x * 0.318309993f;
        float _952 = P.KeyEnergy.y * 0.318309993f;
        float _953 = P.KeyEnergy.z * 0.318309993f;
        _954 = _950;
        _956 = _952;
        _957 = _953;
        _958 = P.KeyDirection.x;
        _960 = P.KeyDirection.y;
        _962 = P.KeyDirection.z;
        _964 = ((_901 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _954 = 1.11408496f;
        _956 = 1.11408496f;
        _957 = 1.11408496f;
        _958 = -0.383022219f;
        _960 = -0.178606197f;
        _962 = 0.906307817f;
        _964 = _901;
    }
    float _965 = min(_964, _900);
    float _974 = rsqrt(dot(float3(_958, _960, _962), float3(_958, _960, _962)));
    float _975 = _974 * _958;
    float _976 = _974 * _960;
    float _977 = _974 * _962;
    float _981 = rsqrt(dot(float3(_975, _976, _977), float3(_975, _976, _977)));
    float _982 = _981 * _975;
    float _983 = _981 * _976;
    float _984 = _981 * _977;
    float _985 = dot(float3(_113, _114, _115), float3(_982, _983, _984));
    float _989 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _991 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _997 = 1.0f - dot(1.0f.xx, float2(abs(_989), abs(_991)));
    float _999 = max((-0.0f) - _997, 0.0f);
    float _1000 = (-0.0f) - _999;
    float _1003 = ((_989 >= 0.0f) ? _1000 : _999) + _989;
    float _1006 = ((_991 >= 0.0f) ? _1000 : _999) + _991;
    float _1010 = rsqrt(dot(float3(_1003, _1006, _997), float3(_1003, _1006, _997)));
    float _1011 = _1003 * _1010;
    float _1012 = _1006 * _1010;
    float _1013 = _1010 * _997;
    float _1016 = mad(_1013, P.Normal.x, mad(_1012, _62, _1011 * P.Tangent.x));
    float _1019 = mad(_1013, P.Normal.y, mad(_1012, _66, _1011 * P.Tangent.y));
    float _1022 = mad(_1013, P.Normal.z, mad(_1012, _70, _1011 * P.Tangent.z));
    float _1031 = mad(_1022, P.ViewRight.z, mad(_1019, P.ViewRight.y, P.ViewRight.x * _1016));
    float _1040 = mad(_1022, P.ViewUp.z, mad(_1019, P.ViewUp.y, P.ViewUp.x * _1016));
    float _1047 = dot(float3(mad(_1040, P.ViewUp.x, P.ViewRight.x * _1031), mad(_1040, P.ViewUp.y, P.ViewRight.y * _1031), mad(_1040, P.ViewUp.z, P.ViewRight.z * _1031)), float3(_982, _983, _984));
    float _1051 = min(max(_1047, 0.0f), 1.0f);
    float _1078 = min(max(((((_1051 + (-0.850000024f)) + ((((_1047 * 0.5f) + 0.5f) - _1051) * _187)) - (((min(max(_985, 0.0f), 1.0f) * 0.200000018f) + (-0.099999994f)) * abs(_985))) + DetailMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias()).y) * 0.769230783f, 0.0f), 1.0f);
    float _1084 = ((_1078 * _1078) * (_964 * _900)) * (3.0f - (_1078 * 2.0f));
    float _1091 = (_1084 * (((_894 * _894) * (3.0f - (_894 * 2.0f))) - _888)) + _888;
    float _1095 = (_1091 * (_863.x + (-0.0199999996f))) + 0.0199999996f;
    float _1099 = (_1091 * (_863.y + (-0.0199999996f))) + 0.0199999996f;
    float _1102 = (_1091 * (_863.z + (-0.0199999996f))) + 0.0199999996f;
    float _1123;
    if (_291)
    {
        _1123 = StreakMasks.SampleGrad(anisotropicWrap, float2(P.UVPair.z * 10.0f, (P.UVPair.w * 5.0f) + 0.100000001f), float2(_192 * 10.0f, _196 * 5.0f), float2(_200 * 10.0f, _204 * 5.0f)).z;
    }
    else
    {
        _1123 = 0.0f;
    }
    float _1208;
    float _1209;
    float _1210;
    if (_677)
    {
        float4 _1131 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _1134 = _1131.y;
        float _1135 = _1131.z;
        float _1137 = _1134 * _673;
        float _1140 = (max(_1123, 0.600000024f) * _1123) * _1131.w;
        float _1145 = min(max((1.0f - _1137) * _854, 0.0f), 1.0f) * _1131.x;
        float _1150 = min(max(((_1137 + _1135) + _1140) + _1145, 0.0f), 1.0f);
        float _1151 = _1134 * _671;
        float _1157 = (min(max(_1134 * _672, 0.0f), 1.0f) * (0.100000001f - _1151)) + _1151;
        float _1162 = ((0.100000001f - _1157) * min(max(_1145, 0.0f), 1.0f)) + _1157;
        float _1167 = ((0.800000012f - _1162) * min(max(_1135, 0.0f), 1.0f)) + _1162;
        float _1183 = (1.0f - min(dot(float3(_1095, _1099, _1102), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _1167) * min(max(_1140, 0.0f), 1.0f)) + _1167, 0.0f), 1.0f);
        float _1187 = ((_1150 * 1.20000005f) * _1183) + 1.0f;
        float _1188 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_1095, _1099, _1102));
        float _1195 = 1.0f - min(_1183, _1150);
        _1208 = ((_1187 * (_1095 - _1188)) + _1188) * _1195;
        _1209 = ((_1187 * (_1099 - _1188)) + _1188) * _1195;
        _1210 = ((_1187 * (_1102 - _1188)) + _1188) * _1195;
    }
    else
    {
        _1208 = _1095;
        _1209 = _1099;
        _1210 = _1102;
    }
    float _1214 = dot(float3(_1208, _1209, _1210), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _1222 = (_1214 + 1.0f) + (min(max(SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f).x, 0.0f), 1.0f) * ((-0.819999993f) - _1214));
    float _1223 = _1222 * _1208;
    float _1224 = _1222 * _1209;
    float _1225 = _1222 * _1210;
    float _1226 = _954 * _965;
    float _1227 = _956 * _965;
    float _1228 = _957 * _965;
    float _1229 = dot(float3(_1226, _1227, _1228), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1232 = min(_1084, _964);
    float _1236 = (((_1229 - _1226) * 0.5f) + _1226) * _1232;
    float _1240 = (((_1229 - _1227) * 0.5f) + _1227) * _1232;
    float _1244 = (((_1229 - _1228) * 0.5f) + _1228) * _1232;
    float _1246 = max(_1236, max(_1240, _1244));
    float _1249 = 0.5f - (_964 * 0.400000006f);
    float _1253;
    float _1254;
    float _1255;
    if (_1246 > 1.0f)
    {
        _1253 = _1240 / _1246;
        _1254 = _1236 / _1246;
        _1255 = _1244 / _1246;
    }
    else
    {
        _1253 = _1240;
        _1254 = _1236;
        _1255 = _1244;
    }
    float _1256 = _1223 * _1254;
    float _1257 = _1224 * _1253;
    float _1258 = _1256 - _1223;
    float _1259 = _1257 - _1224;
    float _1260 = _1249 * _1258;
    float _1261 = _1249 * _1259;
    float _1262 = _1223 + _1260;
    float _1263 = _1224 + _1261;
    float _1267 = (((_1255 * _1225) - _1225) * _1249) + _1225;
    bool _1268 = _1263 < _1267;
    float _1269 = _1268 ? _1267 : _1263;
    float _1270 = _1268 ? _1263 : _1267;
    bool _1271 = _1262 < _1269;
    float _1272 = _1271 ? _1269 : _1262;
    float _1273 = _1271 ? _1262 : _1269;
    float _1275 = _1272 - min(_1273, _1270);
    float _1278 = (_1275 / (_1272 + 1.00000001e-10f)) * 1.20000005f;
    float _1283 = _1272 * ((_1232 * 0.099999994f) + 0.349999994f);
    float _1296 = abs((_1271 ? (_1268 ? 0.666666687f : (-0.333333343f)) : (_1268 ? (-1.0f) : 0.0f)) + ((_1273 - _1270) / ((_1275 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_1283 * _1236) * (((min(max(abs(_1296 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1278) + 1.0f);
    Result.y = (_1283 * _1240) * (((min(max(2.0f - abs(_1296 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1278) + 1.0f);
    Result.z = (_1283 * _1244) * (((min(max(2.0f - abs(_1296 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1278) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
