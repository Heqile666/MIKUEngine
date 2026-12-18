// @domain Surface
// @pass CartoonOutline
// @vertexModifier ModifySurfaceVertex
// Generated from the outline pixel program. See Docs/CharacterMaterialPrograms.md.
float3 OutlineSettings = float3(10, 0.001, 0.5); // @group("Outline")
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 1, 1);
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap;
Texture2D FacetMasks; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D CausticPattern; // @default(black)
Texture2D FacetPattern; // @default(black)
Texture2D FacetColor; // @default(black)
Texture2D SurfaceMasks; // @default(black)
Texture2D DetailNoise; // @default(black)
Texture2D DressRegionMasks; // @default(black)
// @vertexAttribute("OUTLINE_POSITION")
float4 OutlinePosition = float4(0, 0, 0, 0);
// @vertexAttribute("OUTLINE_NORMAL")
float4 OutlineNormal = float4(0, 0, 0, 0);
float PhaseSeconds = 0; // @group("Animation") @label("Playback offset (s)")
Texture2D DitherNoise; // @default(black)
#include "../../../../Shaders/Surfaces/Portrait/PortraitViewInputs.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitOutline.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitDither.hlsli"

// Only the outline depth draw clips alpha. The color draw tests equal depth.
float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    float Alpha = BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, -1).a;
    clip(PortraitDitherCoverage(Input, Alpha));
    SurfaceMask = float4(1, 1, 1, 1);
    return 0;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FPortraitInputs P = GetPortraitViewInputs(Input, false);
    P.Model1 = Input.OutlinePosition;
    P.Model2 = Input.OutlineNormal;
    P.Animation.z += PhaseSeconds;
    float4 Result = 0;
    float _61 = ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w;
    float _65 = ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w;
    float _69 = ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _99 = Expanded.x;
    float _100 = Expanded.y;
    float _101 = Expanded.z;
    float _102 = (-0.0f) - _99;
    float _104 = (-0.0f) - _100;
    float _105 = (-0.0f) - _101;
    float _111 = rsqrt(dot(float3(_102, _104, _105), float3(_102, _104, _105)));
    float _112 = _111 * _102;
    float _113 = _111 * _104;
    float _114 = _111 * _105;
    float _115 = (P.FaceSign.x > 0.0f) ? 1.0f : (-1.0f);
    float4 _126 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _129 = _126.x;
    float _130 = _126.y;
    float _133 = (_129 * 2.0f) + (-1.0f);
    float _135 = (_130 * 2.0f) + (-1.0f);
    float _142 = sqrt(min(max(1.0f - dot(float2(_133, _135), float2(_133, _135)), 0.0f), 1.0f));
    float _145 = (_129 * 4.0f) + (-2.0f);
    float _148 = (_130 * 4.0f) + (-2.0f);
    float _152 = rsqrt(dot(float3(_145, _148, _142), float3(_145, _148, _142)));
    float _153 = _152 * _145;
    float _154 = _152 * _148;
    float _155 = _152 * _142;
    float _159 = rsqrt(dot(float3(_153, _154, _155), float3(_153, _154, _155)));
    float _160 = _159 * _153;
    float _161 = _159 * _154;
    float _162 = _159 * _155;
    float _165 = mad(_162, P.Normal.x, mad(_161, _61, _160 * P.Tangent.x));
    float _168 = mad(_162, P.Normal.y, mad(_161, _65, _160 * P.Tangent.y));
    float _171 = mad(_162, P.Normal.z, mad(_161, _69, _160 * P.Tangent.z));
    float _175 = rsqrt(dot(float3(_165, _168, _171), float3(_165, _168, _171)));
    float _177 = (_165 * _115) * _175;
    float _179 = (_168 * _115) * _175;
    float _181 = (_171 * _115) * _175;
    float _186 = P.Animation.z * 0.000138888892f;
    float _189 = frac(abs(_186));
    float _190 = (-0.0f) - _186;
    float _192 = (-0.0f) - _189;
    float _193 = (_186 >= _190) ? _189 : _192;
    float _194 = _193 * (-7200.0f);
    float _196 = _194 * 0.5f;
    float _198 = _115 + 1.0f;
    float _199 = _198 * 0.5f;
    float _200 = _199 * 0.0f;
    float _204 = ddx_coarse(P.UVPair.z);
    float _208 = ddx_coarse(P.UVPair.w);
    float _212 = ddy_coarse(P.UVPair.z);
    float _216 = ddy_coarse(P.UVPair.w);
    float _301;
    float _302;
    if (max(_200, _200) > 0.5f)
    {
        float _222 = ddx_coarse(P.RelativePosition.x);
        float _224 = ddx_coarse(P.RelativePosition.y);
        float _226 = ddx_coarse(P.RelativePosition.z);
        float _227 = ddy_coarse(P.RelativePosition.x);
        float _228 = ddy_coarse(P.RelativePosition.y);
        float _229 = ddy_coarse(P.RelativePosition.z);
        float _230 = dot(float2(_204, _208), float2(_204, _208));
        float _233 = dot(float2(_212, _216), float2(_212, _216));
        float _237 = max(max(_230, _233), 9.99999968e-21f);
        float _247 = _237 * max(max(dot(float3(_222, _224, _226), float3(_222, _224, _226)), dot(float3(_227, _228, _229), float3(_227, _228, _229))), 9.99999968e-21f);
        float _248 = _204 * _216;
        float _249 = _208 * _212;
        float _250 = _248 - _249;
        float _251 = _204 * _227;
        float _252 = _212 * _222;
        float _253 = _251 - _252;
        float _254 = _204 * _228;
        float _255 = _212 * _224;
        float _256 = _254 - _255;
        float _257 = _204 * _229;
        float _258 = _212 * _226;
        float _259 = _257 - _258;
        float _260 = dot(float3(_253, _256, _259), float3(_253, _256, _259));
        float _263 = _237 * _237;
        float _264 = _263 * 9.99999996e-13f;
        float _266 = _230 * _233;
        float _270 = rsqrt(max(_266, _264)) * abs(_250);
        float _271 = _270 + (-0.00499999989f);
        float _273 = _271 * 40.0000038f;
        float _276 = min(max(_273, 0.0f), 1.0f);
        float _277 = _247 * 1.00000001e-10f;
        float _279 = _260 - _277;
        float _280 = _247 * 9.89999993e-09f;
        float _282 = _279 / _280;
        float _284 = min(max(_282, 0.0f), 1.0f);
        float _285 = _276 * _284;
        float _286 = _285 * _285;
        float _289 = ((_250 >= 0.0f) ? (-1.0f) : 1.0f) * _259;
        float _290 = _247 * 9.99999996e-13f;
        float _293 = _289 * rsqrt(max(_260, _290));
        float _294 = _284 * 2.0f;
        float _295 = 3.0f - _294;
        float _297 = _276 * 2.0f;
        float _298 = 3.0f - _297;
        float _299 = _298 * _295;
        float _300 = _286 * _299;
        _301 = _293;
        _302 = _300;
    }
    else
    {
        _301 = 0.0f;
        _302 = 0.0f;
    }
    bool _303 = _200 > 0.5f;
    float _682;
    float _683;
    float _684;
    if (_303)
    {
        float _310 = ((_301 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_302, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _314 = P.UVPair.w * (-2.0f);
        float _315 = _314 * _310;
        float _316 = P.UVPair.w + _315;
        float _318 = P.UVPair.z * 2.0f;
        float _319 = _318 * 40.0f;
        float _321 = _196 * 0.25f;
        float _323 = _316 * 20.0f;
        float _325 = _321 + _323;
        float _326 = floor(_319);
        float _327 = floor(_325);
        float _328 = _325 - _327;
        float _329 = _326 * 123.449997f;
        float _331 = frac(_329);
        float _332 = _327 * 345.559998f;
        float _334 = frac(_332);
        float _335 = _331 + 34.5600014f;
        float _337 = _334 + 34.5600014f;
        float _338 = dot(float2(_331, _334), float2(_335, _337));
        float _341 = _331 + _338;
        float _342 = _334 + _338;
        float _343 = _341 * _342;
        float _344 = frac(_343);
        float _348 = dot(float2(_331, _334), float2(_331 + 39.5600014f, _334 + 39.5600014f));
        float _351 = _193 * (-360.0f);
        float _362 = min(max(min(max(cos(frac((_348 + _331) * (_348 + _334)) * _351), 0.0f), 1.0f), 0.0f), 1.0f);
        float _366 = (_362 * _362) * (3.0f - (_362 * 2.0f));
        float _367 = _344 * 6.28310013f;
        float _369 = _196 + _367;
        float _371 = sin(_369) * 0.5f;
        float _372 = _369 + _371;
        float _374 = _369 + sin(_372);
        float _375 = sin(_374);
        float _376 = _319 - _326;
        float _377 = _376 + (-0.5f);
        float _379 = _316 * 30.0f;
        float _382 = sin(_379) * 0.5f;
        float _383 = _344 + (-0.5f);
        float _385 = abs(_383) * 0.800000012f;
        float _387 = 0.400000006f - _385;
        float _389 = _382 * _387;
        float _390 = _377 - _389;
        float _391 = _390 * _390;
        float _392 = _375 * 0.430000007f;
        float _394 = _391 - _392;
        float _395 = _328 + (-0.5f);
        float _396 = _395 - _394;
        float _397 = _390 * 0.5f;
        float _407 = min(max((sqrt((_396 * _396) + (_397 * _397)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _408 = _394 + 0.5f;
        float _409 = _328 / _408;
        float _411 = min(max(_409, 0.0f), 1.0f);
        float _412 = _396 * (-20.0f);
        float _415 = min(max(_412, 0.0f), 1.0f);
        float _417 = abs(_397) + (-0.0500000007f);
        float _418 = _417 * (-25.0f);
        float _421 = min(max(_418, 0.0f), 1.0f);
        float _422 = _411 * _415;
        float _423 = _422 * _421;
        float _424 = _423 * _423;
        float _425 = _310 * 11.3400002f;
        float _427 = 5.67000008f - _425;
        float _429 = _316 + _427;
        float _430 = P.UVPair.z + 5.67000008f;
        float _431 = _430 * 2.0f;
        float _432 = _431 * 40.0f;
        float _433 = _429 * 20.0f;
        float _434 = _321 + _433;
        float _435 = floor(_432);
        float _436 = floor(_434);
        float _437 = _434 - _436;
        float _438 = _435 * 123.449997f;
        float _439 = frac(_438);
        float _440 = _436 * 345.559998f;
        float _441 = frac(_440);
        float _442 = _439 + 34.5600014f;
        float _443 = _441 + 34.5600014f;
        float _444 = dot(float2(_439, _441), float2(_442, _443));
        float _447 = _439 + _444;
        float _448 = _441 + _444;
        float _449 = _447 * _448;
        float _450 = frac(_449);
        float _453 = dot(float2(_439, _441), float2(_439 + 39.5600014f, _441 + 39.5600014f));
        float _465 = min(max(min(max(cos(frac((_453 + _439) * (_453 + _441)) * _351), 0.0f), 1.0f), 0.0f), 1.0f);
        float _469 = (_465 * _465) * (3.0f - (_465 * 2.0f));
        float _470 = _450 * 6.28310013f;
        float _471 = _196 + _470;
        float _473 = sin(_471) * 0.5f;
        float _474 = _471 + _473;
        float _476 = _471 + sin(_474);
        float _477 = sin(_476);
        float _478 = _432 - _435;
        float _479 = _478 + (-0.5f);
        float _480 = _429 * 30.0f;
        float _482 = sin(_480) * 0.5f;
        float _483 = _450 + (-0.5f);
        float _485 = abs(_483) * 0.800000012f;
        float _486 = 0.400000006f - _485;
        float _487 = _482 * _486;
        float _488 = _479 - _487;
        float _489 = _488 * _488;
        float _490 = _477 * 0.430000007f;
        float _491 = _489 - _490;
        float _492 = _437 + (-0.5f);
        float _493 = _492 - _491;
        float _494 = _488 * 0.5f;
        float _502 = min(max((sqrt((_493 * _493) + (_494 * _494)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _503 = _491 + 0.5f;
        float _504 = _437 / _503;
        float _506 = min(max(_504, 0.0f), 1.0f);
        float _507 = _493 * (-20.0f);
        float _509 = min(max(_507, 0.0f), 1.0f);
        float _511 = abs(_494) + (-0.0500000007f);
        float _512 = _511 * (-25.0f);
        float _514 = min(max(_512, 0.0f), 1.0f);
        float _515 = _506 * _509;
        float _516 = _515 * _514;
        float _517 = _516 * _516;
        float _518 = _310 * 24.6800003f;
        float _520 = 12.3400002f - _518;
        float _522 = _316 + _520;
        float _523 = P.UVPair.z + 12.3400002f;
        float _524 = _523 * 2.0f;
        float _525 = _524 * 40.0f;
        float _526 = _522 * 20.0f;
        float _527 = _321 + _526;
        float _528 = floor(_525);
        float _529 = floor(_527);
        float _530 = _527 - _529;
        float _531 = _528 * 123.449997f;
        float _532 = frac(_531);
        float _533 = _529 * 345.559998f;
        float _534 = frac(_533);
        float _535 = _532 + 34.5600014f;
        float _536 = _534 + 34.5600014f;
        float _537 = dot(float2(_532, _534), float2(_535, _536));
        float _540 = _532 + _537;
        float _541 = _534 + _537;
        float _542 = _540 * _541;
        float _543 = frac(_542);
        float _546 = dot(float2(_532, _534), float2(_532 + 39.5600014f, _534 + 39.5600014f));
        float _558 = min(max(min(max(cos(frac((_546 + _532) * (_546 + _534)) * _351), 0.0f), 1.0f), 0.0f), 1.0f);
        float _562 = (_558 * _558) * (3.0f - (_558 * 2.0f));
        float _563 = _543 * 6.28310013f;
        float _564 = _196 + _563;
        float _566 = sin(_564) * 0.5f;
        float _567 = _564 + _566;
        float _569 = _564 + sin(_567);
        float _570 = sin(_569);
        float _571 = _525 - _528;
        float _572 = _571 + (-0.5f);
        float _573 = _522 * 30.0f;
        float _575 = sin(_573) * 0.5f;
        float _576 = _543 + (-0.5f);
        float _578 = abs(_576) * 0.800000012f;
        float _579 = 0.400000006f - _578;
        float _580 = _575 * _579;
        float _581 = _572 - _580;
        float _582 = _581 * _581;
        float _583 = _570 * 0.430000007f;
        float _584 = _582 - _583;
        float _585 = _530 + (-0.5f);
        float _586 = _585 - _584;
        float _587 = _581 * 0.5f;
        float _595 = min(max((sqrt((_586 * _586) + (_587 * _587)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _596 = _584 + 0.5f;
        float _597 = _530 / _596;
        float _599 = min(max(_597, 0.0f), 1.0f);
        float _600 = _586 * (-20.0f);
        float _602 = min(max(_600, 0.0f), 1.0f);
        float _604 = abs(_587) + (-0.0500000007f);
        float _605 = _604 * (-25.0f);
        float _607 = min(max(_605, 0.0f), 1.0f);
        float _608 = _599 * _602;
        float _609 = _608 * _607;
        float _610 = _609 * _609;
        float _643 = (((((((3.0f - (_506 * 2.0f)) * _469) * (3.0f - (_509 * 2.0f))) * (3.0f - (_514 * 2.0f))) * _517) + (((((3.0f - (_411 * 2.0f)) * _366) * (3.0f - (_415 * 2.0f))) * (3.0f - (_421 * 2.0f))) * _424)) + (((((3.0f - (_599 * 2.0f)) * _562) * (3.0f - (_602 * 2.0f))) * (3.0f - (_607 * 2.0f))) * _610)) * 0.5f;
        float _672 = (((((_407 * _407) * _366) * (3.0f - (_407 * 2.0f))) * min(max(_375 * (-2.0f), 0.0f), 1.0f)) + ((((_502 * _502) * _469) * (3.0f - (_502 * 2.0f))) * min(max(_477 * (-2.0f), 0.0f), 1.0f))) + ((((_595 * _595) * _562) * (3.0f - (_595 * 2.0f))) * min(max(_570 * (-2.0f), 0.0f), 1.0f));
        float _680 = min(max(_643, 0.0f), 1.0f) * 0.600000024f;
        _682 = _680;
        _683 = min(max(_672, 0.0f), 1.0f);
        _684 = min(max(_672 + _643, 0.0f), 1.0f);
    }
    else
    {
        _682 = 0.0f;
        _683 = 0.0f;
        _684 = 0.0f;
    }
    bool _688 = _200 != 0.0f;
    float _865;
    if (_688)
    {
        float _692 = P.UVPair.z * 350.0f;
        float _695 = P.UVPair.w * 350.0f;
        float _696 = floor(_692);
        float _697 = floor(_695);
        float _698 = frac(_692);
        float _699 = frac(_695);
        float _700 = _698 + (-0.5f);
        float _702 = min(_700 * _700, 0.100000001f);
        float _705 = (_698 < 0.5f) ? (-1.0f) : 1.0f;
        float _707 = (_699 < 0.5f) ? (-1.0f) : 1.0f;
        float _709 = frac(_696 * 123.449997f);
        float _711 = frac(_697 * 345.559998f);
        float _712 = _709 + 34.5600014f;
        float _713 = _711 + 34.5600014f;
        float _714 = dot(float2(_709, _711), float2(_712, _713));
        float _720 = frac((_714 + _709) * (_714 + _711));
        float _721 = _720 * _720;
        float _726 = frac(_720 * 123.0f) - (_720 * _702);
        float _727 = _698 - _720;
        float _728 = _699 - _726;
        float _729 = dot(float2(_727, _728), float2(_727, _728));
        float _732 = mad(_721, 0.270000011f, 0.270000011f);
        float _749 = ((((frac((_721 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_729 > 0.492803991f) ? 0.0f : 1.0f)) > 0.5f) ? (_729 - (_732 * _732)) : 10000.0f;
        float _753 = frac((_705 + _696) * 123.449997f);
        float _754 = _753 + 34.5600014f;
        float _755 = dot(float2(_753, _711), float2(_754, _713));
        float _761 = frac((_755 + _753) * (_755 + _711));
        float _762 = _761 * _761;
        float _766 = frac(_761 * 123.0f) - (_761 * _702);
        float _767 = _761 + _705;
        float _768 = _698 - _767;
        float _769 = _699 - _766;
        float _770 = dot(float2(_768, _769), float2(_768, _769));
        float _773 = mad(_762, 0.270000011f, 0.270000011f);
        float _785 = ((((frac((_762 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_770 > 0.492803991f) ? 0.0f : 1.0f)) > 0.5f) ? (_770 - (_773 * _773)) : 10000.0f;
        float _788 = frac((_707 + _697) * 345.559998f);
        float _789 = _788 + 34.5600014f;
        float _790 = dot(float2(_709, _788), float2(_712, _789));
        float _796 = frac((_790 + _709) * (_790 + _788));
        float _797 = _796 * _796;
        float _802 = (frac(_796 * 123.0f) - (_796 * _702)) + _707;
        float _803 = _698 - _796;
        float _804 = _699 - _802;
        float _805 = dot(float2(_803, _804), float2(_803, _804));
        float _808 = mad(_797, 0.270000011f, 0.270000011f);
        float _820 = ((((frac((_797 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_805 > 0.492803991f) ? 0.0f : 1.0f)) > 0.5f) ? (_805 - (_808 * _808)) : 10000.0f;
        float _821 = dot(float2(_753, _788), float2(_754, _789));
        float _827 = frac((_821 + _753) * (_821 + _788));
        float _828 = _827 * _827;
        float _829 = _827 + _705;
        float _834 = (frac(_827 * 123.0f) - (_827 * _702)) + _707;
        float _835 = _698 - _829;
        float _836 = _699 - _834;
        float _837 = dot(float2(_835, _836), float2(_835, _836));
        float _840 = mad(_828, 0.270000011f, 0.270000011f);
        float _852 = ((((frac((_828 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_837 > 0.492803991f) ? 0.0f : 1.0f)) > 0.5f) ? (_837 - (_840 * _840)) : 10000.0f;
        bool _853 = _785 < _749;
        float _854 = _853 ? _785 : _749;
        bool _855 = _820 < _854;
        float _856 = _855 ? _820 : _854;
        bool _857 = _852 < _856;
        bool _858 = _855 || _857;
        float _861 = _858 ? (_857 ? _828 : _797) : (_853 ? _762 : _721);
        float frontier_phi_6_5_ladder;
        if (!((_857 ? _852 : _856) >= 9999.0f))
        {
            float _1173 = _698 - (_858 ? (_857 ? _829 : _796) : (_853 ? _767 : _720));
            float _1174 = _699 - (_858 ? (_857 ? _834 : _802) : (_853 ? _766 : _726));
            float _1184 = min(max((sqrt((_1173 * _1173) + (_1174 * _1174)) - mad(_861, 0.270000011f, 0.270000011f)) * (-2.08333325f), 0.0f), 1.0f);
            float _1191 = min(max(((_1184 * _1184) * 20.0f) * (3.0f - (_1184 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_6_5_ladder = min(max(((_1191 * _1191) * (3.0f - (_1191 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _861) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_6_5_ladder = 0.0f;
        }
        _865 = frontier_phi_6_5_ladder;
    }
    else
    {
        _865 = 0.0f;
    }
    float4 _874 = BaseColorMap.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _876 = _874.x;
    float _877 = _874.y;
    float _878 = _874.z;
    float _881 = mad(P.Tangent.z, _114, mad(P.Tangent.y, _113, _112 * P.Tangent.x));
    float _884 = mad(_69, _114, mad(_65, _113, _112 * _61));
    float _887 = (P.UVPair.x * 3.24359703f) + 0.143999994f;
    float _891 = (P.UVPair.y * 2.62416196f) + 0.519999981f;
    float4 _897 = FacetMasks.SampleBias(anisotropicWrap, float2(_887, _891), MaterialMipBias());
    float _899 = _897.x;
    float _902 = (_881 * 0.100000001f) * _899;
    float _904 = (_884 * 0.100000001f) * _899;
    float _920 = min(max(dot(float3(((_177 - P.Normal.x) * 0.5f) + P.Normal.x, ((_179 - P.Normal.y) * 0.5f) + P.Normal.y, ((_181 - P.Normal.z) * 0.5f) + P.Normal.z), float3(_112, _113, _114)) * 0.833333313f, 0.0f), 1.0f);
    float _924 = (_920 * _920) * (3.0f - (_920 * 2.0f));
    float4 _932 = RegionMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _935 = _932.y;
    float _936 = _932.z;
    float _943 = ((_897.y + (-0.5f)) + ((1.0f - (_932.x * _924)) * 1.29999995f)) * 1.29999995f;
    float _944 = _943 * _881;
    float _945 = _943 * _884;
    float4 _960 = CausticPattern.SampleBias(anisotropicWrap, float2(((P.UVPair.x * 20.0f) - _902) + _944, ((P.UVPair.y * 15.0f) - _904) + _945), MaterialMipBias());
    float _962 = _960.x;
    float _963 = _962 * _962;
    float _970 = ((_962 * 0.333333015f) + 0.155506f) + (_963 * 0.412203014f);
    float _977 = ((_962 * 0.112360999f) + 0.0280450005f) + (_963 * 0.101502001f);
    float _980 = (_962 * 0.0324040018f) + 0.003241f;
    float4 _989 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _991 = _989.x;
    float _992 = _989.y;
    float _994 = (_991 * 2.0f) + (-1.0f);
    float _996 = (_992 * 2.0f) + (-1.0f);
    float _1003 = sqrt(min(max(1.0f - dot(float2(_994, _996), float2(_994, _996)), 0.0f), 1.0f));
    float _1005 = (_991 * 4.0f) + (-2.0f);
    float _1007 = (_992 * 4.0f) + (-2.0f);
    float _1011 = rsqrt(dot(float3(_1005, _1007, _1003), float3(_1005, _1007, _1003)));
    float _1012 = _1011 * _1005;
    float _1013 = _1011 * _1007;
    float _1018 = abs(P.Model1.w);
    float _1023 = abs(P.Model2.x);
    float _1025 = abs(P.Model2.y);
    bool _1026 = _1018 >= _1023;
    bool _1027 = _1018 >= _1025;
    float _1029 = float(_1026 && _1027);
    float _1034 = (!(_1023 >= _1025)) ? 0.0f : float(!(_1026 && _1027));
    float _1035 = 1.0f - _1029;
    float4 _1067 = FacetPattern.SampleBias(anisotropicWrap, float2((((_1035 * P.Model1.x) + (_1029 * P.Model1.y)) * 0.099999994f) + (-0.0367229991f), (((((-0.0f) - (_1029 * P.Model1.z)) - (P.Model1.z * _1034)) + ((P.Model1.y * (_1035 - _1034)) * (((((P.Model1.y + 37.3171082f) * 0.035937611f) + (-1.0f)) >= 0.0f) ? 1.0f : (-1.0f)))) * 0.099999994f) + (-0.128000006f)), MaterialMipBias());
    float _1069 = _1067.x;
    float _1070 = _1067.y;
    float _1072 = (_1069 * 2.0f) + (-1.0f);
    float _1074 = (_1070 * 2.0f) + (-1.0f);
    float _1081 = sqrt(min(max(1.0f - dot(float2(_1072, _1074), float2(_1072, _1074)), 0.0f), 1.0f));
    float _1083 = (_1069 * 3.0f) + (-1.5f);
    float _1086 = (_1070 * 3.0f) + (-1.5f);
    float _1090 = rsqrt(dot(float3(_1083, _1086, _1081), float3(_1083, _1086, _1081)));
    float _1092 = (_1090 * _1083) + _1012;
    float _1094 = (_1090 * _1086) + _1013;
    float _1097 = (_1090 * _1081) + (_1011 * _1003);
    float _1101 = rsqrt(dot(float3(_1092, _1094, _1097), float3(_1092, _1094, _1097)));
    float4 _1121 = FacetColor.SampleBias(anisotropicWrap, float2(((_887 - _902) + _944) + (((((_1092 * _1101) - _1012) * _936) + _1012) * 0.400000006f), ((_891 - _904) + _945) + (((((_1094 * _1101) - _1013) * _936) + _1013) * 0.400000006f)), MaterialMipBias());
    float _1123 = _1121.x;
    float _1124 = _1121.y;
    float _1125 = _1121.z;
    float _1126 = 1.0f - _924;
    float _1136 = (((_970 - _876) + (((_1123 - _970) + ((0.145833001f - _1123) * _1126)) * _936)) * _935) + _876;
    float _1146 = (((_977 - _877) + (((_1124 - _977) + ((0.0415120013f - _1124) * _1126)) * _936)) * _935) + _877;
    float _1156 = (((_980 - _878) + (((_1125 - _980) + ((0.0159510002f - _1125) * _1126)) * _936)) * _935) + _878;
    float _1221;
    if (_303)
    {
        _1221 = DetailNoise.SampleGrad(anisotropicWrap, float2(P.UVPair.z * 8.0f, P.UVPair.w * 8.0f), float2(_204 * 8.0f, _208 * 8.0f), float2(_212 * 8.0f, _216 * 8.0f)).z;
    }
    else
    {
        _1221 = 0.0f;
    }
    float _1301;
    float _1302;
    float _1303;
    if (_688)
    {
        float4 _1224 = DressRegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _1227 = _1224.y;
        float _1228 = _1224.z;
        float _1230 = _1227 * _684;
        float _1233 = (max(_1221, 0.600000024f) * _1221) * _1224.w;
        float _1238 = min(max((1.0f - _1230) * _865, 0.0f), 1.0f) * _1224.x;
        float _1243 = min(max(((_1230 + _1228) + _1233) + _1238, 0.0f), 1.0f);
        float _1244 = _1227 * _682;
        float _1250 = (min(max(_1227 * _683, 0.0f), 1.0f) * (0.100000001f - _1244)) + _1244;
        float _1255 = ((0.100000001f - _1250) * min(max(_1238, 0.0f), 1.0f)) + _1250;
        float _1261 = ((0.644999981f - _1255) * min(max(_1228, 0.0f), 1.0f)) + _1255;
        float _1276 = (1.0f - min(dot(float3(_1136, _1146, _1156), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.300000012f - _1261) * min(max(_1233, 0.0f), 1.0f)) + _1261, 0.0f), 1.0f);
        float _1280 = ((_1243 * 1.20000005f) * _1276) + 1.0f;
        float _1281 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_1136, _1146, _1156));
        float _1288 = 1.0f - min(_1276, _1243);
        _1301 = ((_1280 * (_1136 - _1281)) + _1281) * _1288;
        _1302 = ((_1280 * (_1146 - _1281)) + _1281) * _1288;
        _1303 = ((_1280 * (_1156 - _1281)) + _1281) * _1288;
    }
    else
    {
        _1301 = _1136;
        _1302 = _1146;
        _1303 = _1156;
    }
    float _1307 = dot(float3(_1301, _1302, _1303), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _1315 = (_1307 + 1.0f) + (min(max(SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f).x, 0.0f), 1.0f) * ((-0.819999993f) - _1307));
    float _1316 = _1315 * _1301;
    float _1317 = _1315 * _1302;
    float _1318 = _1315 * _1303;
    float _1325 = P.Visibility.x * P.Visibility.x;
    float _1338;
    float _1340;
    float _1341;
    float _1342;
    float _1344;
    float _1346;
    float _1348;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _1334 = P.KeyEnergy.x * 0.318309993f;
        float _1336 = P.KeyEnergy.y * 0.318309993f;
        float _1337 = P.KeyEnergy.z * 0.318309993f;
        _1338 = _1334;
        _1340 = _1336;
        _1341 = _1337;
        _1342 = P.KeyDirection.x;
        _1344 = P.KeyDirection.y;
        _1346 = P.KeyDirection.z;
        _1348 = ((_1325 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _1338 = 1.11408496f;
        _1340 = 1.11408496f;
        _1341 = 1.11408496f;
        _1342 = -0.383022219f;
        _1344 = -0.178606197f;
        _1346 = 0.906307817f;
        _1348 = _1325;
    }
    float _1349 = min(_1348, P.Visibility.z * P.Visibility.z);
    float _1350 = _1338 * _1349;
    float _1351 = _1340 * _1349;
    float _1352 = _1341 * _1349;
    float _1353 = dot(float3(_1350, _1351, _1352), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1359 = rsqrt(dot(float3(_1342, _1344, _1346), float3(_1342, _1344, _1346)));
    float _1360 = _1359 * _1342;
    float _1361 = _1359 * _1344;
    float _1362 = _1359 * _1346;
    float _1366 = rsqrt(dot(float3(_1360, _1361, _1362), float3(_1360, _1361, _1362)));
    float _1367 = _1366 * _1360;
    float _1368 = _1366 * _1361;
    float _1369 = _1366 * _1362;
    float _1370 = dot(float3(_112, _113, _114), float3(_1367, _1368, _1369));
    float _1373 = dot(float3(_1367, _1368, _1369), float3(_177, _179, _181));
    float _1377 = min(max(_1373, 0.0f), 1.0f);
    float _1397 = min(max((((_1377 + (-0.269999981f)) + ((((_1373 * 0.5f) + 0.5f) - _1377) * _199)) - (((min(max(_1370, 0.0f), 1.0f) * 0.200000018f) + (-0.099999994f)) * abs(_1370))) * 2.173913f, 0.0f), 1.0f);
    float _1403 = min(((_1397 * _1397) * _1349) * (3.0f - (_1397 * 2.0f)), _1348);
    float _1407 = _1403 * (((_1353 - _1350) * 0.5f) + _1350);
    float _1411 = _1403 * (((_1353 - _1351) * 0.5f) + _1351);
    float _1415 = _1403 * (((_1353 - _1352) * 0.5f) + _1352);
    float _1417 = max(_1407, max(_1411, _1415));
    float _1420 = 0.5f - (_1348 * 0.400000006f);
    float _1424;
    float _1425;
    float _1426;
    if (_1417 > 1.0f)
    {
        _1424 = _1411 / _1417;
        _1425 = _1407 / _1417;
        _1426 = _1415 / _1417;
    }
    else
    {
        _1424 = _1411;
        _1425 = _1407;
        _1426 = _1415;
    }
    float _1427 = _1316 * _1425;
    float _1428 = _1317 * _1424;
    float _1429 = _1427 - _1316;
    float _1430 = _1428 - _1317;
    float _1431 = _1420 * _1429;
    float _1432 = _1420 * _1430;
    float _1433 = _1316 + _1431;
    float _1434 = _1317 + _1432;
    float _1438 = (((_1426 * _1318) - _1318) * _1420) + _1318;
    bool _1439 = _1434 < _1438;
    float _1440 = _1439 ? _1438 : _1434;
    float _1441 = _1439 ? _1434 : _1438;
    bool _1442 = _1433 < _1440;
    float _1443 = _1442 ? _1440 : _1433;
    float _1444 = _1442 ? _1433 : _1440;
    float _1446 = _1443 - min(_1444, _1441);
    float _1449 = (_1446 / (_1443 + 1.00000001e-10f)) * 1.20000005f;
    float _1453 = _1443 * ((_1403 * 0.099999994f) + 0.349999994f);
    float _1466 = abs((_1442 ? (_1439 ? 0.666666687f : (-0.333333343f)) : (_1439 ? (-1.0f) : 0.0f)) + ((_1444 - _1441) / ((_1446 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_1453 * _1407) * (((min(max(abs(_1466 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1449) + 1.0f);
    Result.y = (_1453 * _1411) * (((min(max(2.0f - abs(_1466 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1449) + 1.0f);
    Result.z = (_1453 * _1415) * (((min(max(2.0f - abs(_1466 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1449) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
