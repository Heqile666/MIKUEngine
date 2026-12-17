// @domain Surface
// @vertexModifier ModifySurfaceVertex
// Generated from the outline pixel program. See Docs/CharacterMaterialPrograms.md.
float3 OutlineSettings = float3(10, 0.001, 0.5); // @group("Outline")
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 1, 1);
Texture2D NormalMap; // @default(normal)
Texture2D RegionMasks; // @default(black)
Texture2D BaseColorMap; // @default(baseColor)
Texture2D SurfaceMasks; // @default(black)
Texture2D StreakMasks; // @default(black)
Texture2D DetailMasks; // @default(black)
float PhaseSeconds = 0; // @group("Animation") @label("Playback offset (s)")
Texture2D DitherNoise; // @default(black)
#define PORTRAIT_CLAMPED_OUTLINE 1
#include "../../../../Shaders/Surfaces/Portrait/PortraitViewInputs.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitOutline.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitDither.hlsli"

// Only the outline depth draw clips alpha. The color draw tests equal depth.
float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    float Alpha = BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, MaterialMipBias() - 1).a;
    clip(PortraitDitherCoverage(Input, Alpha));
    SurfaceMask = float4(1, 1, 1, 1);
    return 0;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FPortraitInputs P = GetPortraitViewInputs(Input, false, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, true);
    P.Animation.z += PhaseSeconds;
    float4 Result = 0;
    float _59 = P.Tangent.z * P.Normal.y;
    float _60 = P.Tangent.y * P.Normal.z;
    float _61 = _59 - _60;
    float _62 = P.Normal.w * _61;
    float _63 = P.Tangent.x * P.Normal.z;
    float _64 = P.Tangent.z * P.Normal.x;
    float _65 = _63 - _64;
    float _66 = P.Normal.w * _65;
    float _67 = P.Tangent.y * P.Normal.x;
    float _68 = P.Tangent.x * P.Normal.y;
    float _69 = _67 - _68;
    float _70 = P.Normal.w * _69;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _100 = Expanded.x;
    float _101 = Expanded.y;
    float _102 = Expanded.z;
    float _103 = (-0.0f) - _100;
    float _105 = (-0.0f) - _101;
    float _106 = (-0.0f) - _102;
    float _112 = rsqrt(dot(float3(_103, _105, _106), float3(_103, _105, _106)));
    float _117 = P.Projection.w * 0.0f;
    float _119 = (P.FaceSign.x > 0.0f) ? 1.0f : (-1.0f);
    float4 _130 = NormalMap.SampleBias(anisotropicClamp, float2(P.UVPair.xy), MaterialMipBias());
    float _135 = _130.x * 2.0f;
    float _137 = _135 + (-1.0f);
    float _138 = _130.y * 2.0f;
    float _139 = _138 + (-1.0f);
    float _143 = 1.0f - dot(float2(_137, _139), float2(_137, _139));
    float _146 = sqrt(min(max(_143, 0.0f), 1.0f));
    float _147 = _137 * 0.0f;
    float _148 = _137 - _147;
    float _149 = _139 * 0.0f;
    float _150 = _139 - _149;
    float _151 = 1.0f - _146;
    float _152 = _151 * 0.0f;
    float _153 = _146 + _152;
    float _157 = rsqrt(dot(float3(_148, _150, _153), float3(_148, _150, _153)));
    float _158 = _148 * _157;
    float _159 = _150 * _157;
    float _160 = _157 * _153;
    float _161 = P.Tangent.x * _158;
    float _162 = _159 * _62;
    float _163 = _162 + _161;
    float _164 = _160 * P.Normal.x;
    float _165 = _164 + _163;
    float _166 = P.Tangent.y * _158;
    float _167 = _159 * _66;
    float _168 = _167 + _166;
    float _169 = _160 * P.Normal.y;
    float _170 = _169 + _168;
    float _171 = P.Tangent.z * _158;
    float _172 = _159 * _70;
    float _173 = _172 + _171;
    float _174 = _160 * P.Normal.z;
    float _175 = _174 + _173;
    float _179 = rsqrt(dot(float3(_165, _170, _175), float3(_165, _170, _175)));
    float _180 = _119 * _165;
    float _181 = _180 * _179;
    float _182 = _119 * _170;
    float _183 = _182 * _179;
    float _184 = _119 * _175;
    float _185 = _184 * _179;
    float _190 = P.Animation.z * 0.000138888892f;
    float _193 = frac(abs(_190));
    float _194 = (-0.0f) - _190;
    float _196 = (-0.0f) - _193;
    float _197 = (_190 >= _194) ? _193 : _196;
    float _198 = _197 * (-7200.0f);
    float _200 = _198 * 0.5f;
    float _202 = _119 + 1.0f;
    float _203 = _202 * 0.5f;
    float _204 = _203 * 0.0f;
    float _208 = ddx_coarse(P.UVPair.z);
    float _212 = ddx_coarse(P.UVPair.w);
    float _216 = ddy_coarse(P.UVPair.z);
    float _220 = ddy_coarse(P.UVPair.w);
    float _305;
    float _306;
    if (max(_204, _204) > 0.5f)
    {
        float _226 = ddx_coarse(P.RelativePosition.x);
        float _228 = ddx_coarse(P.RelativePosition.y);
        float _230 = ddx_coarse(P.RelativePosition.z);
        float _231 = ddy_coarse(P.RelativePosition.x);
        float _232 = ddy_coarse(P.RelativePosition.y);
        float _233 = ddy_coarse(P.RelativePosition.z);
        float _234 = dot(float2(_208, _212), float2(_208, _212));
        float _237 = dot(float2(_216, _220), float2(_216, _220));
        float _241 = max(max(_234, _237), 9.99999968e-21f);
        float _251 = _241 * max(max(dot(float3(_226, _228, _230), float3(_226, _228, _230)), dot(float3(_231, _232, _233), float3(_231, _232, _233))), 9.99999968e-21f);
        float _252 = _208 * _220;
        float _253 = _212 * _216;
        float _254 = _252 - _253;
        float _255 = _208 * _231;
        float _256 = _216 * _226;
        float _257 = _255 - _256;
        float _258 = _208 * _232;
        float _259 = _216 * _228;
        float _260 = _258 - _259;
        float _261 = _208 * _233;
        float _262 = _216 * _230;
        float _263 = _261 - _262;
        float _264 = dot(float3(_257, _260, _263), float3(_257, _260, _263));
        float _267 = _241 * _241;
        float _268 = _267 * 9.99999996e-13f;
        float _270 = _234 * _237;
        float _274 = rsqrt(max(_270, _268)) * abs(_254);
        float _275 = _274 + (-0.00499999989f);
        float _277 = _275 * 40.0000038f;
        float _280 = min(max(_277, 0.0f), 1.0f);
        float _281 = _251 * 1.00000001e-10f;
        float _283 = _264 - _281;
        float _284 = _251 * 9.89999993e-09f;
        float _286 = _283 / _284;
        float _288 = min(max(_286, 0.0f), 1.0f);
        float _289 = _280 * _288;
        float _290 = _289 * _289;
        float _293 = ((_254 >= 0.0f) ? (-1.0f) : 1.0f) * _263;
        float _294 = _251 * 9.99999996e-13f;
        float _297 = _293 * rsqrt(max(_264, _294));
        float _298 = _288 * 2.0f;
        float _299 = 3.0f - _298;
        float _301 = _280 * 2.0f;
        float _302 = 3.0f - _301;
        float _303 = _302 * _299;
        float _304 = _290 * _303;
        _305 = _297;
        _306 = _304;
    }
    else
    {
        _305 = 0.0f;
        _306 = 0.0f;
    }
    bool _307 = _204 > 0.5f;
    float _687;
    float _688;
    float _689;
    if (_307)
    {
        float _314 = ((_305 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_306, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _318 = P.UVPair.w * (-2.0f);
        float _320 = _318 * _314;
        float _321 = P.UVPair.w + _320;
        float _323 = P.UVPair.z * 2.0f;
        float _324 = _323 * 60.0f;
        float _326 = _200 * 0.25f;
        float _328 = _321 * 40.0f;
        float _330 = _326 + _328;
        float _331 = floor(_324);
        float _332 = floor(_330);
        float _333 = _330 - _332;
        float _334 = _331 * 123.449997f;
        float _336 = frac(_334);
        float _337 = _332 * 345.559998f;
        float _339 = frac(_337);
        float _340 = _336 + 34.5600014f;
        float _342 = _339 + 34.5600014f;
        float _343 = dot(float2(_336, _339), float2(_340, _342));
        float _346 = _336 + _343;
        float _347 = _339 + _343;
        float _348 = _346 * _347;
        float _349 = frac(_348);
        float _353 = dot(float2(_336, _339), float2(_336 + 39.5600014f, _339 + 39.5600014f));
        float _356 = _197 * (-360.0f);
        float _367 = min(max(min(max(cos(frac((_353 + _336) * (_353 + _339)) * _356), 0.0f), 1.0f), 0.0f), 1.0f);
        float _371 = (_367 * _367) * (3.0f - (_367 * 2.0f));
        float _372 = _349 * 6.28310013f;
        float _374 = _200 + _372;
        float _376 = sin(_374) * 0.5f;
        float _377 = _374 + _376;
        float _379 = _374 + sin(_377);
        float _380 = sin(_379);
        float _381 = _324 - _331;
        float _382 = _381 + (-0.5f);
        float _384 = _321 * 30.0f;
        float _387 = sin(_384) * 0.5f;
        float _388 = _349 + (-0.5f);
        float _390 = abs(_388) * 0.800000012f;
        float _392 = 0.400000006f - _390;
        float _394 = _387 * _392;
        float _395 = _382 - _394;
        float _396 = _395 * _395;
        float _397 = _380 * 0.430000007f;
        float _399 = _396 - _397;
        float _400 = _333 + (-0.5f);
        float _401 = _400 - _399;
        float _402 = _395 * 0.5f;
        float _412 = min(max((sqrt((_401 * _401) + (_402 * _402)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _413 = _399 + 0.5f;
        float _414 = _333 / _413;
        float _416 = min(max(_414, 0.0f), 1.0f);
        float _417 = _401 * (-20.0f);
        float _420 = min(max(_417, 0.0f), 1.0f);
        float _422 = abs(_402) + (-0.0500000007f);
        float _423 = _422 * (-25.0f);
        float _426 = min(max(_423, 0.0f), 1.0f);
        float _427 = _416 * _420;
        float _428 = _427 * _426;
        float _429 = _428 * _428;
        float _430 = _314 * 11.3400002f;
        float _432 = 5.67000008f - _430;
        float _434 = _321 + _432;
        float _435 = P.UVPair.z + 5.67000008f;
        float _436 = _435 * 2.0f;
        float _437 = _436 * 60.0f;
        float _438 = _434 * 40.0f;
        float _439 = _326 + _438;
        float _440 = floor(_437);
        float _441 = floor(_439);
        float _442 = _439 - _441;
        float _443 = _440 * 123.449997f;
        float _444 = frac(_443);
        float _445 = _441 * 345.559998f;
        float _446 = frac(_445);
        float _447 = _444 + 34.5600014f;
        float _448 = _446 + 34.5600014f;
        float _449 = dot(float2(_444, _446), float2(_447, _448));
        float _452 = _444 + _449;
        float _453 = _446 + _449;
        float _454 = _452 * _453;
        float _455 = frac(_454);
        float _458 = dot(float2(_444, _446), float2(_444 + 39.5600014f, _446 + 39.5600014f));
        float _470 = min(max(min(max(cos(frac((_458 + _444) * (_458 + _446)) * _356), 0.0f), 1.0f), 0.0f), 1.0f);
        float _474 = (_470 * _470) * (3.0f - (_470 * 2.0f));
        float _475 = _455 * 6.28310013f;
        float _476 = _200 + _475;
        float _478 = sin(_476) * 0.5f;
        float _479 = _476 + _478;
        float _481 = _476 + sin(_479);
        float _482 = sin(_481);
        float _483 = _437 - _440;
        float _484 = _483 + (-0.5f);
        float _485 = _434 * 30.0f;
        float _487 = sin(_485) * 0.5f;
        float _488 = _455 + (-0.5f);
        float _490 = abs(_488) * 0.800000012f;
        float _491 = 0.400000006f - _490;
        float _492 = _487 * _491;
        float _493 = _484 - _492;
        float _494 = _493 * _493;
        float _495 = _482 * 0.430000007f;
        float _496 = _494 - _495;
        float _497 = _442 + (-0.5f);
        float _498 = _497 - _496;
        float _499 = _493 * 0.5f;
        float _507 = min(max((sqrt((_498 * _498) + (_499 * _499)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _508 = _496 + 0.5f;
        float _509 = _442 / _508;
        float _511 = min(max(_509, 0.0f), 1.0f);
        float _512 = _498 * (-20.0f);
        float _514 = min(max(_512, 0.0f), 1.0f);
        float _516 = abs(_499) + (-0.0500000007f);
        float _517 = _516 * (-25.0f);
        float _519 = min(max(_517, 0.0f), 1.0f);
        float _520 = _511 * _514;
        float _521 = _520 * _519;
        float _522 = _521 * _521;
        float _523 = _314 * 24.6800003f;
        float _525 = 12.3400002f - _523;
        float _527 = _321 + _525;
        float _528 = P.UVPair.z + 12.3400002f;
        float _529 = _528 * 2.0f;
        float _530 = _529 * 60.0f;
        float _531 = _527 * 40.0f;
        float _532 = _326 + _531;
        float _533 = floor(_530);
        float _534 = floor(_532);
        float _535 = _532 - _534;
        float _536 = _533 * 123.449997f;
        float _537 = frac(_536);
        float _538 = _534 * 345.559998f;
        float _539 = frac(_538);
        float _540 = _537 + 34.5600014f;
        float _541 = _539 + 34.5600014f;
        float _542 = dot(float2(_537, _539), float2(_540, _541));
        float _545 = _537 + _542;
        float _546 = _539 + _542;
        float _547 = _545 * _546;
        float _548 = frac(_547);
        float _551 = dot(float2(_537, _539), float2(_537 + 39.5600014f, _539 + 39.5600014f));
        float _563 = min(max(min(max(cos(frac((_551 + _537) * (_551 + _539)) * _356), 0.0f), 1.0f), 0.0f), 1.0f);
        float _567 = (_563 * _563) * (3.0f - (_563 * 2.0f));
        float _568 = _548 * 6.28310013f;
        float _569 = _200 + _568;
        float _571 = sin(_569) * 0.5f;
        float _572 = _569 + _571;
        float _574 = _569 + sin(_572);
        float _575 = sin(_574);
        float _576 = _530 - _533;
        float _577 = _576 + (-0.5f);
        float _578 = _527 * 30.0f;
        float _580 = sin(_578) * 0.5f;
        float _581 = _548 + (-0.5f);
        float _583 = abs(_581) * 0.800000012f;
        float _584 = 0.400000006f - _583;
        float _585 = _580 * _584;
        float _586 = _577 - _585;
        float _587 = _586 * _586;
        float _588 = _575 * 0.430000007f;
        float _589 = _587 - _588;
        float _590 = _535 + (-0.5f);
        float _591 = _590 - _589;
        float _592 = _586 * 0.5f;
        float _600 = min(max((sqrt((_591 * _591) + (_592 * _592)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _601 = _589 + 0.5f;
        float _602 = _535 / _601;
        float _604 = min(max(_602, 0.0f), 1.0f);
        float _605 = _591 * (-20.0f);
        float _607 = min(max(_605, 0.0f), 1.0f);
        float _609 = abs(_592) + (-0.0500000007f);
        float _610 = _609 * (-25.0f);
        float _612 = min(max(_610, 0.0f), 1.0f);
        float _613 = _604 * _607;
        float _614 = _613 * _612;
        float _615 = _614 * _614;
        float _648 = (((((((3.0f - (_511 * 2.0f)) * _474) * (3.0f - (_514 * 2.0f))) * (3.0f - (_519 * 2.0f))) * _522) + (((((3.0f - (_416 * 2.0f)) * _371) * (3.0f - (_420 * 2.0f))) * (3.0f - (_426 * 2.0f))) * _429)) + (((((3.0f - (_604 * 2.0f)) * _567) * (3.0f - (_607 * 2.0f))) * (3.0f - (_612 * 2.0f))) * _615)) * 0.5f;
        float _677 = (((((_412 * _412) * _371) * (3.0f - (_412 * 2.0f))) * min(max(_380 * (-2.0f), 0.0f), 1.0f)) + ((((_507 * _507) * _474) * (3.0f - (_507 * 2.0f))) * min(max(_482 * (-2.0f), 0.0f), 1.0f))) + ((((_600 * _600) * _567) * (3.0f - (_600 * 2.0f))) * min(max(_575 * (-2.0f), 0.0f), 1.0f));
        float _685 = min(max(_648, 0.0f), 1.0f) * 0.100000001f;
        _687 = _685;
        _688 = min(max(_677, 0.0f), 1.0f);
        _689 = min(max(_677 + _648, 0.0f), 1.0f);
    }
    else
    {
        _687 = 0.0f;
        _688 = 0.0f;
        _689 = 0.0f;
    }
    bool _693 = _204 != 0.0f;
    float _871;
    if (_693)
    {
        float _697 = P.UVPair.z * 300.0f;
        float _700 = P.UVPair.w * 250.0f;
        float _702 = floor(_697);
        float _703 = floor(_700);
        float _704 = frac(_697);
        float _705 = frac(_700);
        float _706 = _704 + (-0.5f);
        float _708 = min(_706 * _706, 0.100000001f);
        float _710 = (_704 < 0.5f) ? (-1.0f) : 1.0f;
        float _712 = (_705 < 0.5f) ? (-1.0f) : 1.0f;
        float _714 = frac(_702 * 123.449997f);
        float _716 = frac(_703 * 345.559998f);
        float _717 = _714 + 34.8600006f;
        float _719 = _716 + 34.8600006f;
        float _720 = dot(float2(_714, _716), float2(_717, _719));
        float _726 = frac((_720 + _714) * (_720 + _716));
        float _727 = _726 * _726;
        float _732 = frac(_726 * 123.0f) - (_726 * _708);
        float _733 = _704 - _726;
        float _734 = _705 - _732;
        float _735 = dot(float2(_733, _734), float2(_733, _734));
        float _738 = mad(_727, 0.150000006f, 0.120000005f);
        float _755 = ((((frac((_727 * 13.1300001f) + 0.730000019f) < 0.5f) ? 0.0f : 1.0f) * ((_735 > 0.123200998f) ? 0.0f : 1.0f)) > 0.5f) ? (_735 - (_738 * _738)) : 10000.0f;
        float _759 = frac((_710 + _702) * 123.449997f);
        float _760 = _759 + 34.8600006f;
        float _761 = dot(float2(_759, _716), float2(_760, _719));
        float _767 = frac((_761 + _759) * (_761 + _716));
        float _768 = _767 * _767;
        float _772 = frac(_767 * 123.0f) - (_767 * _708);
        float _773 = _767 + _710;
        float _774 = _704 - _773;
        float _775 = _705 - _772;
        float _776 = dot(float2(_774, _775), float2(_774, _775));
        float _779 = mad(_768, 0.150000006f, 0.120000005f);
        float _791 = ((((frac((_768 * 13.1300001f) + 0.730000019f) < 0.5f) ? 0.0f : 1.0f) * ((_776 > 0.123200998f) ? 0.0f : 1.0f)) > 0.5f) ? (_776 - (_779 * _779)) : 10000.0f;
        float _794 = frac((_712 + _703) * 345.559998f);
        float _795 = _794 + 34.8600006f;
        float _796 = dot(float2(_714, _794), float2(_717, _795));
        float _802 = frac((_796 + _714) * (_796 + _794));
        float _803 = _802 * _802;
        float _808 = (frac(_802 * 123.0f) - (_802 * _708)) + _712;
        float _809 = _704 - _802;
        float _810 = _705 - _808;
        float _811 = dot(float2(_809, _810), float2(_809, _810));
        float _814 = mad(_803, 0.150000006f, 0.120000005f);
        float _826 = ((((frac((_803 * 13.1300001f) + 0.730000019f) < 0.5f) ? 0.0f : 1.0f) * ((_811 > 0.123200998f) ? 0.0f : 1.0f)) > 0.5f) ? (_811 - (_814 * _814)) : 10000.0f;
        float _827 = dot(float2(_759, _794), float2(_760, _795));
        float _833 = frac((_827 + _759) * (_827 + _794));
        float _834 = _833 * _833;
        float _835 = _833 + _710;
        float _840 = (frac(_833 * 123.0f) - (_833 * _708)) + _712;
        float _841 = _704 - _835;
        float _842 = _705 - _840;
        float _843 = dot(float2(_841, _842), float2(_841, _842));
        float _846 = mad(_834, 0.150000006f, 0.120000005f);
        float _858 = ((((frac((_834 * 13.1300001f) + 0.730000019f) < 0.5f) ? 0.0f : 1.0f) * ((_843 > 0.123200998f) ? 0.0f : 1.0f)) > 0.5f) ? (_843 - (_846 * _846)) : 10000.0f;
        bool _859 = _791 < _755;
        float _860 = _859 ? _791 : _755;
        bool _861 = _826 < _860;
        float _862 = _861 ? _826 : _860;
        bool _863 = _858 < _862;
        bool _864 = _861 || _863;
        float _867 = _864 ? (_863 ? _834 : _803) : (_859 ? _768 : _727);
        float frontier_phi_6_5_ladder;
        if (!((_863 ? _858 : _862) >= 9999.0f))
        {
            float _892 = _704 - (_864 ? (_863 ? _835 : _802) : (_859 ? _773 : _726));
            float _893 = _705 - (_864 ? (_863 ? _840 : _808) : (_859 ? _772 : _732));
            float _903 = min(max((sqrt((_892 * _892) + (_893 * _893)) - mad(_867, 0.150000006f, 0.120000005f)) * (-4.16666651f), 0.0f), 1.0f);
            float _911 = min(max(((_903 * _903) * 10.0f) * (3.0f - (_903 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_6_5_ladder = min(max(((_911 * _911) * (3.0f - (_911 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _867) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_6_5_ladder = 0.0f;
        }
        _871 = frontier_phi_6_5_ladder;
    }
    else
    {
        _871 = 0.0f;
    }
    float4 _881 = BaseColorMap.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias() - 1);
    float _883 = _881.x;
    float _884 = _881.y;
    float _885 = _881.z;
    float _943;
    if (_307)
    {
        _943 = StreakMasks.SampleGrad(anisotropicWrap, float2((P.UVPair.z * 10.0f) + 0.100000001f, P.UVPair.w * 8.0f), float2(_208 * 10.0f, _212 * 8.0f), float2(_216 * 10.0f, _220 * 8.0f)).z;
    }
    else
    {
        _943 = 0.0f;
    }
    float _1024;
    float _1025;
    float _1026;
    if (_693)
    {
        float4 _946 = DetailMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _949 = _946.y;
        float _950 = _946.z;
        float _952 = _949 * _689;
        float _955 = (max(_943, 0.600000024f) * _943) * _946.w;
        float _960 = min(max((1.0f - _952) * _871, 0.0f), 1.0f) * _946.x;
        float _965 = min(max(((_952 + _950) + _955) + _960, 0.0f), 1.0f);
        float _966 = _949 * _687;
        float _972 = (min(max(_949 * _688, 0.0f), 1.0f) * (0.100000001f - _966)) + _966;
        float _977 = ((0.100000001f - _972) * min(max(_960, 0.0f), 1.0f)) + _972;
        float _983 = ((0.644999981f - _977) * min(max(_950, 0.0f), 1.0f)) + _977;
        float _999 = (1.0f - min(dot(float3(_883, _884, _885), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.100000001f - _983) * min(max(_955, 0.0f), 1.0f)) + _983, 0.0f), 1.0f);
        float _1003 = ((_965 * 1.20000005f) * _999) + 1.0f;
        float _1004 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_883, _884, _885));
        float _1011 = 1.0f - min(_999, _965);
        _1024 = ((_1003 * (_883 - _1004)) + _1004) * _1011;
        _1025 = ((_1003 * (_884 - _1004)) + _1004) * _1011;
        _1026 = ((_1003 * (_885 - _1004)) + _1004) * _1011;
    }
    else
    {
        _1024 = _883;
        _1025 = _884;
        _1026 = _885;
    }
    float _1030 = dot(float3(_1024, _1025, _1026), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _1044 = (_1030 + 1.0f) + (min(max(SurfaceMasks.SampleLevel(anisotropicClamp, float2(P.UVPair.xy), -1.0f).x, 0.0f), 1.0f) * ((-0.819999993f) - _1030));
    float _1045 = _1044 * _1024;
    float _1046 = _1044 * _1025;
    float _1047 = _1044 * _1026;
    float4 _1051 = RegionMasks.SampleBias(anisotropicClamp, float2(P.UVPair.xy), MaterialMipBias());
    float _1053 = _1051.y;
    float _1059 = P.Visibility.z * P.Visibility.z;
    float _1060 = P.Visibility.x * P.Visibility.x;
    float _1071;
    float _1073;
    float _1074;
    float _1075;
    float _1077;
    float _1079;
    float _1081;
    float _1082;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _1069 = P.KeyDirection.w * 0.0f;
        float _1070 = _1069 + 1.0f;
        _1071 = P.KeyEnergy.x;
        _1073 = P.KeyEnergy.y;
        _1074 = P.KeyEnergy.z;
        _1075 = P.KeyDirection.x;
        _1077 = P.KeyDirection.y;
        _1079 = P.KeyDirection.z;
        _1081 = ((_1060 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _1082 = _1070;
    }
    else
    {
        _1071 = 3.5f;
        _1073 = 3.5f;
        _1074 = 3.5f;
        _1075 = -0.383022219f;
        _1077 = -0.178606197f;
        _1079 = 0.906307817f;
        _1081 = _1060;
        _1082 = 1.0f;
    }
    float _1083 = 1.0f - _1082;
    float _1087 = max(min(max(_1083, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1088 = min(_1081, _1059);
    float _1089 = _1088 * _1071;
    float _1090 = _1088 * _1073;
    float _1091 = _1088 * _1074;
    float _1094 = (_1089 - (_1089 * _1087)) * 0.318309993f;
    float _1098 = (_1090 - (_1090 * _1087)) * 0.318309993f;
    float _1101 = (_1091 - (_1091 * _1087)) * 0.318309993f;
    float _1102 = dot(float3(_1094, _1098, _1101), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1107 = (_1087 * (1.0f - _1081)) + _1081;
    float _1108 = _1053 * 5.0f;
    float _1111 = min(max(_1108, 0.0f), 1.0f);
    float _1116 = P.ViewForward.x * (-0.707106769f);
    float _1118 = _1116 - _1075;
    float _1119 = _1087 * _1118;
    float _1120 = _1075 + _1119;
    float _1122 = P.ViewForward.y * (-0.707106769f);
    float _1123 = _1122 - _1077;
    float _1124 = _1087 * _1123;
    float _1125 = _1077 + _1124;
    float _1126 = 0.707106769f - _1079;
    float _1128 = _1126 * _1087;
    float _1129 = _1079 + _1128;
    float _1133 = rsqrt(dot(float3(_1120, _1125, _1129), float3(_1120, _1125, _1129)));
    float _1134 = _1133 * _1120;
    float _1135 = _1133 * _1125;
    float _1136 = _1129 * _1133;
    float _1140 = rsqrt(dot(float3(_1134, _1135, _1136), float3(_1134, _1135, _1136)));
    float _1141 = _1140 * _1134;
    float _1142 = _1140 * _1135;
    float _1143 = _1136 * _1140;
    float _1151;
    float _1152;
    float _1153;
    if (!(_117 >= 1.0f))
    {
        float _1144 = _112 * _103;
        float _1145 = _112 * _105;
        float _1146 = _112 * _106;
        _1151 = _1145;
        _1152 = _1144;
        _1153 = _1146;
    }
    else
    {
        float _1147 = (-0.0f) - P.ViewForward.x;
        float _1148 = (-0.0f) - P.ViewForward.y;
        float _1150 = (-0.0f) - P.ViewForward.z;
        _1151 = _1148;
        _1152 = _1147;
        _1153 = _1150;
    }
    float _1154 = dot(float3(_1152, _1151, _1153), float3(_1141, _1142, _1143));
    float _1157 = P.Weights.z + (-0.5f);
    float _1158 = _1157 * 2.0f;
    float _1159 = P.Weights.w + (-0.5f);
    float _1160 = _1159 * 2.0f;
    float _1166 = 1.0f - dot(1.0f.xx, float2(abs(_1158), abs(_1160)));
    float _1167 = (-0.0f) - _1166;
    float _1168 = max(_1167, 0.0f);
    float _1169 = (-0.0f) - _1168;
    float _1172 = _1158 + ((_1158 >= 0.0f) ? _1169 : _1168);
    float _1175 = _1160 + ((_1160 >= 0.0f) ? _1169 : _1168);
    float _1179 = rsqrt(dot(float3(_1172, _1175, _1166), float3(_1172, _1175, _1166)));
    float _1180 = _1172 * _1179;
    float _1181 = _1175 * _1179;
    float _1182 = _1166 * _1179;
    float _1183 = P.Tangent.x * _1180;
    float _1184 = _1181 * _62;
    float _1185 = _1184 + _1183;
    float _1186 = _1182 * P.Normal.x;
    float _1187 = _1186 + _1185;
    float _1188 = P.Tangent.y * _1180;
    float _1189 = _1181 * _66;
    float _1190 = _1189 + _1188;
    float _1191 = _1182 * P.Normal.y;
    float _1192 = _1191 + _1190;
    float _1193 = P.Tangent.z * _1180;
    float _1194 = _1181 * _70;
    float _1195 = _1194 + _1193;
    float _1196 = _1182 * P.Normal.z;
    float _1197 = _1196 + _1195;
    float _1202 = _1187 * P.ViewRight.x;
    float _1204 = _1192 * P.ViewRight.y;
    float _1205 = _1204 + _1202;
    float _1207 = _1197 * P.ViewRight.z;
    float _1208 = _1207 + _1205;
    float _1213 = _1187 * P.ViewUp.x;
    float _1215 = _1192 * P.ViewUp.y;
    float _1216 = _1215 + _1213;
    float _1218 = _1197 * P.ViewUp.z;
    float _1219 = _1218 + _1216;
    float _1220 = _1208 * P.ViewRight.x;
    float _1221 = _1219 * P.ViewUp.x;
    float _1222 = _1221 + _1220;
    float _1223 = _1208 * P.ViewRight.y;
    float _1224 = _1219 * P.ViewUp.y;
    float _1225 = _1224 + _1223;
    float _1226 = _1208 * P.ViewRight.z;
    float _1227 = _1219 * P.ViewUp.z;
    float _1228 = _1227 + _1226;
    float _1233 = min(max(dot(float3(_1141, _1142, _1143), float3(_1222, _1225, _1228)), 0.0f), 1.0f);
    float _1234 = _1053 + (-1.0f);
    float _1235 = _1234 + (-0.5f);
    float _1236 = _1235 + 0.264999986f;
    float _1240 = min(max(_1154, 0.0f), 1.0f) * 0.24999997f;
    float _1242 = _1240 + 0.400000006f;
    float _1243 = _1242 + (-0.5f);
    float _1245 = abs(_1154) * _1243;
    float _1246 = _1236 - _1245;
    float _1247 = _1233 + _1246;
    float _1251 = dot(float3(_181, _183, _185), float3(_1141, _1142, _1143)) + 1.0f;
    float _1252 = _1251 * 0.5f;
    float _1253 = _1252 - _1233;
    float _1254 = _203 * _1253;
    float _1255 = _1247 + _1254;
    float _1256 = _1255 / 0.529999971f;
    float _1259 = min(max(_1256, 0.0f), 1.0f);
    float _1260 = _1111 * _1259;
    float _1261 = _1260 * _1260;
    float _1273 = min((((((_1087 * (1.0f - _1059)) + _1059) * _1107) * (3.0f - (_1111 * 2.0f))) * (3.0f - (_1259 * 2.0f))) * _1261, _1107);
    float _1277 = _1273 * (((_1102 - _1094) * 0.5f) + _1094);
    float _1281 = _1273 * (((_1102 - _1098) * 0.5f) + _1098);
    float _1285 = _1273 * (((_1102 - _1101) * 0.5f) + _1101);
    float _1287 = max(_1277, max(_1281, _1285));
    float _1290 = 0.5f - (_1107 * 0.400000006f);
    float _1294;
    float _1295;
    float _1296;
    if (_1287 > 1.0f)
    {
        _1294 = _1281 / _1287;
        _1295 = _1277 / _1287;
        _1296 = _1285 / _1287;
    }
    else
    {
        _1294 = _1281;
        _1295 = _1277;
        _1296 = _1285;
    }
    float _1297 = _1045 * _1295;
    float _1298 = _1046 * _1294;
    float _1299 = _1297 - _1045;
    float _1300 = _1298 - _1046;
    float _1301 = _1290 * _1299;
    float _1302 = _1290 * _1300;
    float _1303 = _1045 + _1301;
    float _1304 = _1046 + _1302;
    float _1308 = (((_1296 * _1047) - _1047) * _1290) + _1047;
    bool _1309 = _1304 < _1308;
    float _1310 = _1309 ? _1308 : _1304;
    float _1311 = _1309 ? _1304 : _1308;
    bool _1312 = _1303 < _1310;
    float _1313 = _1312 ? _1310 : _1303;
    float _1314 = _1312 ? _1303 : _1310;
    float _1316 = _1313 - min(_1314, _1311);
    float _1319 = (_1316 / (_1313 + 1.00000001e-10f)) * 1.20000005f;
    float _1324 = _1313 * ((_1273 * 0.099999994f) + 0.349999994f);
    float _1337 = abs((_1312 ? (_1309 ? 0.666666687f : (-0.333333343f)) : (_1309 ? (-1.0f) : 0.0f)) + ((_1314 - _1311) / ((_1316 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_1324 * _1277) * (((min(max(abs(_1337 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1319) + 1.0f);
    Result.y = (_1324 * _1281) * (((min(max(2.0f - abs(_1337 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1319) + 1.0f);
    Result.z = (_1324 * _1285) * (((min(max(2.0f - abs(_1337 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1319) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
