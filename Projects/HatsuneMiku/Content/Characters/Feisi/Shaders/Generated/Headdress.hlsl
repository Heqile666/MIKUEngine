// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCasterBias.hlsli"
// Generated from DXIL. See the material program manifest for stage and resource bindings.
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
float3 HeadOrigin = float3(0, 0, 0); // @group("Accessory") @label("Anchor (m)")
float3 HeadUp = float3(0, 1, 0); // @group("Accessory")
float4 AccessoryExpansion = float4(0.6, 0.2, 0.15, 0.005); // @group("Accessory")
float4 AccessoryProjection = float4(0.001, -0.0012, 0.001, 0.01); // @group("Accessory")
#include "../../../../Shaders/Surfaces/Portrait/PortraitAccessory.hlsli"

float GetMaterialCoverage(VertexOutput Input)
{
    return PortraitDitherCoverage(Input, BaseColorMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()).a);
}

FSurfaceChannels EvaluateChannels(FPortraitInputs P)
{
    FSurfaceChannels G = (FSurfaceChannels)0;
    float _49 = (P.FaceSign.x > 0.0f) ? 1.0f : (-1.0f);
    float4 _61 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _68 = (_61.x * 2.0f) + (-1.0f);
    float _70 = (_61.y * 2.0f) + (-1.0f);
    float _78 = sqrt(min(max(1.0f - dot(float2(_68, _70), float2(_68, _70)), 0.0f), 1.0f));
    float _83 = rsqrt(dot(float3(_68, _70, _78), float3(_68, _70, _78)));
    float _84 = _83 * _68;
    float _85 = _83 * _70;
    float _86 = _83 * _78;
    float _93 = mad(_86, P.Normal.x, mad(_85, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _84 * P.Tangent.x));
    float _100 = mad(_86, P.Normal.y, mad(_85, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _84 * P.Tangent.y));
    float _107 = mad(_86, P.Normal.z, mad(_85, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _84 * P.Tangent.z));
    float _111 = rsqrt(dot(float3(_93, _100, _107), float3(_93, _100, _107)));
    float _116 = P.Animation.z * 0.000138888892f;
    float _119 = frac(abs(_116));
    float _120 = (-0.0f) - _116;
    float _123 = (-0.0f) - _119;
    float _124 = (_116 >= _120) ? _119 : _123;
    float _125 = _124 * (-7200.0f);
    float _127 = _125 * 0.5f;
    float _129 = _49 + 1.0f;
    float _130 = _129 * 0.5f;
    float _131 = _130 * 0.0f;
    float _135 = ddx_coarse(P.UVPair.z);
    float _139 = ddx_coarse(P.UVPair.w);
    float _143 = ddy_coarse(P.UVPair.z);
    float _147 = ddy_coarse(P.UVPair.w);
    float _233;
    float _234;
    if (max(_131, _131) > 0.5f)
    {
        float _154 = ddx_coarse(P.RelativePosition.x);
        float _156 = ddx_coarse(P.RelativePosition.y);
        float _158 = ddx_coarse(P.RelativePosition.z);
        float _159 = ddy_coarse(P.RelativePosition.x);
        float _160 = ddy_coarse(P.RelativePosition.y);
        float _161 = ddy_coarse(P.RelativePosition.z);
        float _162 = dot(float2(_135, _139), float2(_135, _139));
        float _165 = dot(float2(_143, _147), float2(_143, _147));
        float _169 = max(max(_162, _165), 9.99999968e-21f);
        float _179 = _169 * max(max(dot(float3(_154, _156, _158), float3(_154, _156, _158)), dot(float3(_159, _160, _161), float3(_159, _160, _161))), 9.99999968e-21f);
        float _180 = _135 * _147;
        float _181 = _139 * _143;
        float _182 = _180 - _181;
        float _183 = _135 * _159;
        float _184 = _143 * _154;
        float _185 = _183 - _184;
        float _186 = _135 * _160;
        float _187 = _143 * _156;
        float _188 = _186 - _187;
        float _189 = _135 * _161;
        float _190 = _143 * _158;
        float _191 = _189 - _190;
        float _192 = dot(float3(_185, _188, _191), float3(_185, _188, _191));
        float _195 = _169 * _169;
        float _196 = _195 * 9.99999996e-13f;
        float _198 = _162 * _165;
        float _202 = rsqrt(max(_198, _196)) * abs(_182);
        float _203 = _202 + (-0.00499999989f);
        float _205 = _203 * 40.0000038f;
        float _208 = min(max(_205, 0.0f), 1.0f);
        float _209 = _179 * 1.00000001e-10f;
        float _211 = _192 - _209;
        float _212 = _179 * 9.89999993e-09f;
        float _214 = _211 / _212;
        float _216 = min(max(_214, 0.0f), 1.0f);
        float _217 = _208 * _216;
        float _218 = _217 * _217;
        float _221 = ((_182 >= 0.0f) ? (-1.0f) : 1.0f) * _191;
        float _222 = _179 * 9.99999996e-13f;
        float _225 = _221 * rsqrt(max(_192, _222));
        float _226 = _216 * 2.0f;
        float _227 = 3.0f - _226;
        float _229 = _208 * 2.0f;
        float _230 = 3.0f - _229;
        float _231 = _230 * _227;
        float _232 = _218 * _231;
        _233 = _225;
        _234 = _232;
    }
    else
    {
        _233 = 0.0f;
        _234 = 0.0f;
    }
    bool _235 = _131 > 0.5f;
    float _615;
    float _616;
    float _617;
    if (_235)
    {
        float _242 = ((_233 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_234, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _246 = P.UVPair.w * (-2.0f);
        float _248 = _246 * _242;
        float _249 = P.UVPair.w + _248;
        float _251 = P.UVPair.z * 2.0f;
        float _252 = _251 * 70.0f;
        float _254 = _127 * 0.25f;
        float _256 = _249 * 50.0f;
        float _258 = _254 + _256;
        float _259 = floor(_252);
        float _260 = floor(_258);
        float _261 = _258 - _260;
        float _262 = _259 * 123.449997f;
        float _264 = frac(_262);
        float _265 = _260 * 345.559998f;
        float _267 = frac(_265);
        float _268 = _264 + 34.5600014f;
        float _270 = _267 + 34.5600014f;
        float _271 = dot(float2(_264, _267), float2(_268, _270));
        float _274 = _264 + _271;
        float _275 = _267 + _271;
        float _276 = _274 * _275;
        float _277 = frac(_276);
        float _281 = dot(float2(_264, _267), float2(_264 + 39.5600014f, _267 + 39.5600014f));
        float _284 = _124 * (-360.0f);
        float _295 = min(max(min(max(cos(frac((_281 + _264) * (_281 + _267)) * _284), 0.0f), 1.0f), 0.0f), 1.0f);
        float _299 = (_295 * _295) * (3.0f - (_295 * 2.0f));
        float _300 = _277 * 6.28310013f;
        float _302 = _127 + _300;
        float _304 = sin(_302) * 0.5f;
        float _305 = _302 + _304;
        float _307 = _302 + sin(_305);
        float _308 = sin(_307);
        float _309 = _252 - _259;
        float _310 = _309 + (-0.5f);
        float _312 = _249 * 30.0f;
        float _315 = sin(_312) * 0.5f;
        float _316 = _277 + (-0.5f);
        float _318 = abs(_316) * 0.800000012f;
        float _320 = 0.400000006f - _318;
        float _322 = _315 * _320;
        float _323 = _310 - _322;
        float _324 = _323 * _323;
        float _325 = _308 * 0.430000007f;
        float _327 = _324 - _325;
        float _328 = _261 + (-0.5f);
        float _329 = _328 - _327;
        float _330 = _323 * 0.5f;
        float _340 = min(max((sqrt((_329 * _329) + (_330 * _330)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _341 = _327 + 0.5f;
        float _342 = _261 / _341;
        float _344 = min(max(_342, 0.0f), 1.0f);
        float _345 = _329 * (-20.0f);
        float _348 = min(max(_345, 0.0f), 1.0f);
        float _350 = abs(_330) + (-0.0500000007f);
        float _351 = _350 * (-25.0f);
        float _354 = min(max(_351, 0.0f), 1.0f);
        float _355 = _344 * _348;
        float _356 = _355 * _354;
        float _357 = _356 * _356;
        float _358 = _242 * 11.3400002f;
        float _360 = 5.67000008f - _358;
        float _362 = _249 + _360;
        float _363 = P.UVPair.z + 5.67000008f;
        float _364 = _363 * 2.0f;
        float _365 = _364 * 70.0f;
        float _366 = _362 * 50.0f;
        float _367 = _254 + _366;
        float _368 = floor(_365);
        float _369 = floor(_367);
        float _370 = _367 - _369;
        float _371 = _368 * 123.449997f;
        float _372 = frac(_371);
        float _373 = _369 * 345.559998f;
        float _374 = frac(_373);
        float _375 = _372 + 34.5600014f;
        float _376 = _374 + 34.5600014f;
        float _377 = dot(float2(_372, _374), float2(_375, _376));
        float _380 = _372 + _377;
        float _381 = _374 + _377;
        float _382 = _380 * _381;
        float _383 = frac(_382);
        float _386 = dot(float2(_372, _374), float2(_372 + 39.5600014f, _374 + 39.5600014f));
        float _398 = min(max(min(max(cos(frac((_386 + _372) * (_386 + _374)) * _284), 0.0f), 1.0f), 0.0f), 1.0f);
        float _402 = (_398 * _398) * (3.0f - (_398 * 2.0f));
        float _403 = _383 * 6.28310013f;
        float _404 = _127 + _403;
        float _406 = sin(_404) * 0.5f;
        float _407 = _404 + _406;
        float _409 = _404 + sin(_407);
        float _410 = sin(_409);
        float _411 = _365 - _368;
        float _412 = _411 + (-0.5f);
        float _413 = _362 * 30.0f;
        float _415 = sin(_413) * 0.5f;
        float _416 = _383 + (-0.5f);
        float _418 = abs(_416) * 0.800000012f;
        float _419 = 0.400000006f - _418;
        float _420 = _415 * _419;
        float _421 = _412 - _420;
        float _422 = _421 * _421;
        float _423 = _410 * 0.430000007f;
        float _424 = _422 - _423;
        float _425 = _370 + (-0.5f);
        float _426 = _425 - _424;
        float _427 = _421 * 0.5f;
        float _435 = min(max((sqrt((_426 * _426) + (_427 * _427)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _436 = _424 + 0.5f;
        float _437 = _370 / _436;
        float _439 = min(max(_437, 0.0f), 1.0f);
        float _440 = _426 * (-20.0f);
        float _442 = min(max(_440, 0.0f), 1.0f);
        float _444 = abs(_427) + (-0.0500000007f);
        float _445 = _444 * (-25.0f);
        float _447 = min(max(_445, 0.0f), 1.0f);
        float _448 = _439 * _442;
        float _449 = _448 * _447;
        float _450 = _449 * _449;
        float _451 = _242 * 24.6800003f;
        float _453 = 12.3400002f - _451;
        float _455 = _249 + _453;
        float _456 = P.UVPair.z + 12.3400002f;
        float _457 = _456 * 2.0f;
        float _458 = _457 * 70.0f;
        float _459 = _455 * 50.0f;
        float _460 = _254 + _459;
        float _461 = floor(_458);
        float _462 = floor(_460);
        float _463 = _460 - _462;
        float _464 = _461 * 123.449997f;
        float _465 = frac(_464);
        float _466 = _462 * 345.559998f;
        float _467 = frac(_466);
        float _468 = _465 + 34.5600014f;
        float _469 = _467 + 34.5600014f;
        float _470 = dot(float2(_465, _467), float2(_468, _469));
        float _473 = _465 + _470;
        float _474 = _467 + _470;
        float _475 = _473 * _474;
        float _476 = frac(_475);
        float _479 = dot(float2(_465, _467), float2(_465 + 39.5600014f, _467 + 39.5600014f));
        float _491 = min(max(min(max(cos(frac((_479 + _465) * (_479 + _467)) * _284), 0.0f), 1.0f), 0.0f), 1.0f);
        float _495 = (_491 * _491) * (3.0f - (_491 * 2.0f));
        float _496 = _476 * 6.28310013f;
        float _497 = _127 + _496;
        float _499 = sin(_497) * 0.5f;
        float _500 = _497 + _499;
        float _502 = _497 + sin(_500);
        float _503 = sin(_502);
        float _504 = _458 - _461;
        float _505 = _504 + (-0.5f);
        float _506 = _455 * 30.0f;
        float _508 = sin(_506) * 0.5f;
        float _509 = _476 + (-0.5f);
        float _511 = abs(_509) * 0.800000012f;
        float _512 = 0.400000006f - _511;
        float _513 = _508 * _512;
        float _514 = _505 - _513;
        float _515 = _514 * _514;
        float _516 = _503 * 0.430000007f;
        float _517 = _515 - _516;
        float _518 = _463 + (-0.5f);
        float _519 = _518 - _517;
        float _520 = _514 * 0.5f;
        float _528 = min(max((sqrt((_519 * _519) + (_520 * _520)) + (-0.0500000007f)) * (-49.9999962f), 0.0f), 1.0f);
        float _529 = _517 + 0.5f;
        float _530 = _463 / _529;
        float _532 = min(max(_530, 0.0f), 1.0f);
        float _533 = _519 * (-20.0f);
        float _535 = min(max(_533, 0.0f), 1.0f);
        float _537 = abs(_520) + (-0.0500000007f);
        float _538 = _537 * (-25.0f);
        float _540 = min(max(_538, 0.0f), 1.0f);
        float _541 = _532 * _535;
        float _542 = _541 * _540;
        float _543 = _542 * _542;
        float _576 = (((((((3.0f - (_439 * 2.0f)) * _402) * (3.0f - (_442 * 2.0f))) * (3.0f - (_447 * 2.0f))) * _450) + (((((3.0f - (_344 * 2.0f)) * _299) * (3.0f - (_348 * 2.0f))) * (3.0f - (_354 * 2.0f))) * _357)) + (((((3.0f - (_532 * 2.0f)) * _495) * (3.0f - (_535 * 2.0f))) * (3.0f - (_540 * 2.0f))) * _543)) * 0.5f;
        float _605 = (((((_340 * _340) * _299) * (3.0f - (_340 * 2.0f))) * min(max(_308 * (-2.0f), 0.0f), 1.0f)) + ((((_435 * _435) * _402) * (3.0f - (_435 * 2.0f))) * min(max(_410 * (-2.0f), 0.0f), 1.0f))) + ((((_528 * _528) * _495) * (3.0f - (_528 * 2.0f))) * min(max(_503 * (-2.0f), 0.0f), 1.0f));
        float _613 = min(max(_576, 0.0f), 1.0f) * 0.100000001f;
        _615 = _613;
        _616 = min(max(_605, 0.0f), 1.0f);
        _617 = min(max(_605 + _576, 0.0f), 1.0f);
    }
    else
    {
        _615 = 0.0f;
        _616 = 0.0f;
        _617 = 0.0f;
    }
    bool _621 = _131 != 0.0f;
    float _800;
    if (_621)
    {
        float _625 = P.UVPair.z * 450.0f;
        float _628 = P.UVPair.w * 300.0f;
        float _630 = floor(_625);
        float _631 = floor(_628);
        float _632 = frac(_625);
        float _633 = frac(_628);
        float _634 = _632 + (-0.5f);
        float _636 = min(_634 * _634, 0.100000001f);
        float _638 = (_632 < 0.5f) ? (-1.0f) : 1.0f;
        float _640 = (_633 < 0.5f) ? (-1.0f) : 1.0f;
        float _642 = frac(_630 * 123.449997f);
        float _644 = frac(_631 * 345.559998f);
        float _645 = _642 + 34.7600021f;
        float _647 = _644 + 34.7600021f;
        float _648 = dot(float2(_642, _644), float2(_645, _647));
        float _654 = frac((_648 + _642) * (_648 + _644));
        float _655 = _654 * _654;
        float _660 = frac(_654 * 123.0f) - (_654 * _636);
        float _661 = _632 - _654;
        float _662 = _633 - _660;
        float _663 = dot(float2(_661, _662), float2(_661, _662));
        float _666 = mad(_655, 0.200000003f, 0.160000011f);
        float _684 = ((((frac((_655 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_663 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_663 - (_666 * _666)) : 10000.0f;
        float _688 = frac((_638 + _630) * 123.449997f);
        float _689 = _688 + 34.7600021f;
        float _690 = dot(float2(_688, _644), float2(_689, _647));
        float _696 = frac((_690 + _688) * (_690 + _644));
        float _697 = _696 * _696;
        float _701 = frac(_696 * 123.0f) - (_696 * _636);
        float _702 = _696 + _638;
        float _703 = _632 - _702;
        float _704 = _633 - _701;
        float _705 = dot(float2(_703, _704), float2(_703, _704));
        float _708 = mad(_697, 0.200000003f, 0.160000011f);
        float _720 = ((((frac((_697 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_705 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_705 - (_708 * _708)) : 10000.0f;
        float _723 = frac((_640 + _631) * 345.559998f);
        float _724 = _723 + 34.7600021f;
        float _725 = dot(float2(_642, _723), float2(_645, _724));
        float _731 = frac((_725 + _642) * (_725 + _723));
        float _732 = _731 * _731;
        float _737 = (frac(_731 * 123.0f) - (_731 * _636)) + _640;
        float _738 = _632 - _731;
        float _739 = _633 - _737;
        float _740 = dot(float2(_738, _739), float2(_738, _739));
        float _743 = mad(_732, 0.200000003f, 0.160000011f);
        float _755 = ((((frac((_732 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_740 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_740 - (_743 * _743)) : 10000.0f;
        float _756 = dot(float2(_688, _723), float2(_689, _724));
        float _762 = frac((_756 + _688) * (_756 + _723));
        float _763 = _762 * _762;
        float _764 = _762 + _638;
        float _769 = (frac(_762 * 123.0f) - (_762 * _636)) + _640;
        float _770 = _632 - _764;
        float _771 = _633 - _769;
        float _772 = dot(float2(_770, _771), float2(_770, _771));
        float _775 = mad(_763, 0.200000003f, 0.160000011f);
        float _787 = ((((frac((_763 * 13.1300001f) + 0.730000019f) < 0.300000012f) ? 0.0f : 1.0f) * ((_772 > 0.219024003f) ? 0.0f : 1.0f)) > 0.5f) ? (_772 - (_775 * _775)) : 10000.0f;
        bool _788 = _720 < _684;
        float _789 = _788 ? _720 : _684;
        bool _790 = _755 < _789;
        float _791 = _790 ? _755 : _789;
        bool _792 = _787 < _791;
        bool _793 = _790 || _792;
        float _796 = _793 ? (_792 ? _763 : _732) : (_788 ? _697 : _655);
        float frontier_phi_6_5_ladder;
        if (!((_792 ? _787 : _791) >= 9999.0f))
        {
            float _834 = _632 - (_793 ? (_792 ? _764 : _731) : (_788 ? _702 : _654));
            float _835 = _633 - (_793 ? (_792 ? _769 : _737) : (_788 ? _701 : _660));
            float _845 = min(max((sqrt((_834 * _834) + (_835 * _835)) - mad(_796, 0.200000003f, 0.160000011f)) * (-3.12499976f), 0.0f), 1.0f);
            float _853 = min(max(((_845 * _845) * 10.0f) * (3.0f - (_845 * 2.0f)), 0.0f), 1.0f);
            frontier_phi_6_5_ladder = min(max(((_853 * _853) * (3.0f - (_853 * 2.0f))) * (sin(frac((P.Animation.z * 0.600000024f) * _796) * (-1.57000005f)) + 1.0f), 0.0f), 1.0f);
        }
        else
        {
            frontier_phi_6_5_ladder = 0.0f;
        }
        _800 = frontier_phi_6_5_ladder;
    }
    else
    {
        _800 = 0.0f;
    }
    float4 _809 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _811 = _809.x;
    float _812 = _809.y;
    float _813 = _809.z;
    float4 _821 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _826 = max(_821.y, 0.00700000022f);
    float _888;
    if (_235)
    {
        _888 = StreakMasks.SampleGrad(anisotropicWrap, float2(P.UVPair.z * 20.0f, P.UVPair.w * 15.0f), float2(_135 * 20.0f, _139 * 15.0f), float2(_143 * 20.0f, _147 * 15.0f)).z;
    }
    else
    {
        _888 = 0.0f;
    }
    float _892 = min(max(min(max(_821.x, 0.0f), 1.0f), 0.0f), 1.0f);
    float _1037;
    float _1038;
    float _1039;
    float _1040;
    if (_621)
    {
        float4 _900 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _903 = _900.y;
        float _904 = _900.z;
        float _906 = _903 * _617;
        float _909 = (max(_888, 0.600000024f) * _888) * _900.w;
        float _914 = min(max((1.0f - _906) * _800, 0.0f), 1.0f) * _900.x;
        float _919 = min(max(((_906 + _904) + _909) + _914, 0.0f), 1.0f);
        float _920 = _903 * _615;
        float _926 = (min(max(_903 * _616, 0.0f), 1.0f) * (0.100000001f - _920)) + _920;
        float _931 = ((0.100000001f - _926) * min(max(_914, 0.0f), 1.0f)) + _926;
        float _937 = ((0.644999981f - _931) * min(max(_904, 0.0f), 1.0f)) + _931;
        float _952 = (1.0f - min(dot(float3(_811, _812, _813), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.100000001f - _937) * min(max(_909, 0.0f), 1.0f)) + _937, 0.0f), 1.0f);
        float _956 = ((_919 * 1.20000005f) * _952) + 1.0f;
        float _957 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_811, _812, _813));
        float _964 = 1.0f - min(_952, _919);
        float _966 = min(max(_826, 0.0f), 1.0f);
        float _967 = _892 * 0.0250000004f;
        float _980 = min(_966, max(_967 + 0.0549999997f, ((0.680000007f - (_892 * 0.0599999987f)) + (_966 * 0.180000007f)) * _966));
        float _989 = max((0.180000007f - (_892 * 0.0399999991f)) + (_966 * 0.0799999982f), _967 + 0.075000003f);
        float _999 = min(max((((_892 * 0.100000001f) + (-0.720000029f)) + _966) * (3.5999999f - (_892 * 0.800000012f)), 0.0f), 1.0f);
        float _1017 = min(min(max((((_989 - _980) + (((_999 * _999) * ((_966 * (0.779999971f - (_892 * 0.159999996f))) - _989)) * (3.0f - (_999 * 2.0f)))) * _919) + _980, 0.0f), 1.0f), _966);
        _1037 = ((_956 * (_811 - _957)) + _957) * _964;
        _1038 = ((_956 * (_812 - _957)) + _957) * _964;
        _1039 = ((_956 * (_813 - _957)) + _957) * _964;
        _1040 = (((0.219999999f - _1017) - (max(_892, 0.0f) * 0.159999996f)) * _914) + _1017;
    }
    else
    {
        _1037 = _811;
        _1038 = _812;
        _1039 = _813;
        _1040 = _826;
    }
    float _1042 = min(max(_1037, 0.0f), 1.0f);
    float _1044 = min(max(_1038, 0.0f), 1.0f);
    float _1046 = min(max(_1039, 0.0f), 1.0f);
    float _1048 = min(max(_821.z, 0.0f), 1.0f);
    float _1059 = dot(float3(((_1042 + (-0.0399999991f)) * _892) + 0.0399999991f, ((_1044 + (-0.0399999991f)) * _892) + 0.0399999991f, ((_1046 + (-0.0399999991f)) * _892) + 0.0399999991f), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1062 = _49 * 0.5f;
    G.NormalBloom.x = ((_93 * _1062) * _111) + 0.5f;
    G.NormalBloom.y = ((_100 * _1062) * _111) + 0.5f;
    G.NormalBloom.z = ((_107 * _1062) * _111) + 0.5f;
    G.NormalBloom.w = 0.500351548f;
    G.Material.x = _892;
    G.Material.y = 0.0625f;
    G.Material.z = min(max(_1040, 0.0f), 1.0f);
    G.Material.w = 0.109803922f;
    G.Albedo.x = _1042;
    G.Albedo.y = _1044;
    G.Albedo.z = _1046;
    G.Albedo.w = max(_1048, (((_1059 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_1059 * 4.79510021f)) + (((_1059 * 2.04040003f) + (-0.332399994f)) * _1048)) * _1048)) * _1048);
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
    float _264 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_221, _222, _223, _224)) + _242) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_201, _203, _205, 1.0f))) * 1.20000005f;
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
    float _880;
    float _881;
    float _882;
    float _883;
    float _884;
    float _885;
    if (_406)
    {
        float _413 = ((_404 > (-0.0f)) ? 0.0f : 1.0f) * ((min(max(_405, 0.0f), 1.0f) < 0.5f) ? 0.0f : 1.0f);
        float _417 = P.UVPair.w * (-2.0f);
        float _419 = _417 * _413;
        float _420 = P.UVPair.w + _419;
        float _422 = P.UVPair.z * 2.0f;
        float _423 = _422 * 70.0f;
        float _425 = _299 * 0.25f;
        float _427 = _420 * 50.0f;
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
        float _564 = _563 * 70.0f;
        float _565 = _561 * 50.0f;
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
        float _685 = _684 * 70.0f;
        float _686 = _682 * 50.0f;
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
        float _879 = min(max(_803, 0.0f), 1.0f) * 0.100000001f;
        _880 = _870;
        _881 = _871;
        _882 = _869;
        _883 = _879;
        _884 = min(max(_805, 0.0f), 1.0f);
        _885 = min(max(_876, 0.0f), 1.0f);
    }
    else
    {
        _880 = 0.0f;
        _881 = 0.0f;
        _882 = 1.0f;
        _883 = 0.0f;
        _884 = 0.0f;
        _885 = 0.0f;
    }
    float _889 = P.Animation.z * 0.300000012f;
    bool _891 = _303 != 0.0f;
    float _1075;
    float _1077;
    float _1079;
    float _1081;
    if (_891)
    {
        float _895 = P.UVPair.z * 450.0f;
        float _897 = _895 + 0.0f;
        float _899 = P.UVPair.w * 300.0f;
        float _901 = _899 + 0.0f;
        float _902 = floor(_897);
        float _903 = floor(_901);
        float _904 = frac(_897);
        float _905 = frac(_901);
        float _906 = _904 + (-0.5f);
        float _907 = _906 * _906;
        float _908 = min(_907, 0.100000001f);
        float _910 = (_904 < 0.5f) ? (-1.0f) : 1.0f;
        float _912 = (_905 < 0.5f) ? (-1.0f) : 1.0f;
        float _913 = _902 * 123.449997f;
        float _914 = frac(_913);
        float _915 = _903 * 345.559998f;
        float _916 = frac(_915);
        float _917 = _914 + 34.7600021f;
        float _919 = _916 + 34.7600021f;
        float _920 = dot(float2(_914, _916), float2(_917, _919));
        float _923 = _914 + _920;
        float _924 = _916 + _920;
        float _925 = _923 * _924;
        float _926 = frac(_925);
        float _927 = _926 * _926;
        float _928 = _926 * 123.0f;
        float _931 = _908 * _926;
        float _932 = frac(_928) - _931;
        float _933 = _904 - _926;
        float _934 = _905 - _932;
        float _935 = dot(float2(_933, _934), float2(_933, _934));
        float _938 = _927 * 0.200000003f;
        float _940 = _938 + 0.160000011f;
        float _942 = _927 * 13.1300001f;
        float _944 = _942 + 0.730000019f;
        float _952 = ((_935 > 0.219024003f) ? 0.0f : 1.0f) * ((frac(_944) < 0.300000012f) ? 0.0f : 1.0f);
        float _954 = _940 * _940;
        float _955 = _935 - _954;
        float _956 = (_952 > 0.5f) ? _955 : 10000.0f;
        float _958 = _902 + _910;
        float _959 = _958 * 123.449997f;
        float _960 = frac(_959);
        float _961 = _960 + 34.7600021f;
        float _962 = dot(float2(_960, _916), float2(_961, _919));
        float _965 = _960 + _962;
        float _966 = _916 + _962;
        float _967 = _965 * _966;
        float _968 = frac(_967);
        float _969 = _968 * _968;
        float _970 = _968 * 123.0f;
        float _972 = _908 * _968;
        float _973 = frac(_970) - _972;
        float _974 = _910 + _968;
        float _975 = _904 - _974;
        float _976 = _905 - _973;
        float _977 = dot(float2(_975, _976), float2(_975, _976));
        float _980 = _969 * 0.200000003f;
        float _981 = _980 + 0.160000011f;
        float _982 = _969 * 13.1300001f;
        float _983 = _982 + 0.730000019f;
        float _989 = ((_977 > 0.219024003f) ? 0.0f : 1.0f) * ((frac(_983) < 0.300000012f) ? 0.0f : 1.0f);
        float _991 = _981 * _981;
        float _992 = _977 - _991;
        float _993 = (_989 > 0.5f) ? _992 : 10000.0f;
        float _994 = _903 + _912;
        float _995 = _994 * 345.559998f;
        float _996 = frac(_995);
        float _997 = _996 + 34.7600021f;
        float _998 = dot(float2(_914, _996), float2(_917, _997));
        float _1001 = _914 + _998;
        float _1002 = _996 + _998;
        float _1003 = _1001 * _1002;
        float _1004 = frac(_1003);
        float _1005 = _1004 * _1004;
        float _1006 = _1004 * 123.0f;
        float _1008 = _908 * _1004;
        float _1009 = frac(_1006) - _1008;
        float _1010 = _912 + _1009;
        float _1011 = _904 - _1004;
        float _1012 = _905 - _1010;
        float _1013 = dot(float2(_1011, _1012), float2(_1011, _1012));
        float _1016 = _1005 * 0.200000003f;
        float _1017 = _1016 + 0.160000011f;
        float _1018 = _1005 * 13.1300001f;
        float _1019 = _1018 + 0.730000019f;
        float _1025 = ((_1013 > 0.219024003f) ? 0.0f : 1.0f) * ((frac(_1019) < 0.300000012f) ? 0.0f : 1.0f);
        float _1027 = _1017 * _1017;
        float _1028 = _1013 - _1027;
        float _1029 = (_1025 > 0.5f) ? _1028 : 10000.0f;
        float _1030 = dot(float2(_960, _996), float2(_961, _997));
        float _1033 = _960 + _1030;
        float _1034 = _996 + _1030;
        float _1035 = _1033 * _1034;
        float _1036 = frac(_1035);
        float _1037 = _1036 * _1036;
        float _1038 = _910 + _1036;
        float _1039 = _1036 * 123.0f;
        float _1041 = _908 * _1036;
        float _1042 = frac(_1039) - _1041;
        float _1043 = _912 + _1042;
        float _1044 = _904 - _1038;
        float _1045 = _905 - _1043;
        float _1046 = dot(float2(_1044, _1045), float2(_1044, _1045));
        float _1049 = _1037 * 0.200000003f;
        float _1050 = _1049 + 0.160000011f;
        float _1051 = _1037 * 13.1300001f;
        float _1052 = _1051 + 0.730000019f;
        float _1058 = ((_1046 > 0.219024003f) ? 0.0f : 1.0f) * ((frac(_1052) < 0.300000012f) ? 0.0f : 1.0f);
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
            float _1116 = _904 - (_1068 ? (_1067 ? _1038 : _1004) : (_1063 ? _974 : _926));
            float _1117 = _905 - (_1068 ? (_1067 ? _1043 : _1010) : (_1063 ? _973 : _932));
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
                        float _1515 = _1119 + 3.14159274f;
                        frontier_phi_13_14_ladder_19_ladder = (_1120 && _1122) ? _1515 : _1119;
                    }
                    frontier_phi_13_14_ladder = frontier_phi_13_14_ladder_19_ladder;
                }
                _1225 = frontier_phi_13_14_ladder;
            }
            float _1230 = _1071 * 0.200000003f;
            float _1231 = _1230 + 0.160000011f;
            float _1232 = 1.0f - _1071;
            float _1233 = _889 * 2.0f;
            float _1234 = _1233 * _1071;
            float _1236 = frac(_1234) * (-1.57000005f);
            float _1239 = _1232 + sin(_1236);
            float _1240 = _1071 + _1239;
            float _1241 = _1071 * 10.0f;
            float _1242 = _889 * 1.5f;
            float _1244 = _1242 + _1241;
            float _1245 = _1225 * 5.0f;
            float _1247 = _1244 + _1245;
            float _1249 = sin(_1247) * 0.0299999993f;
            float _1251 = _1225 * 3.0f;
            float _1252 = _889 + _1251;
            float _1254 = sin(_1252) * 0.0500000007f;
            float _1256 = _1249 + _1254;
            float _1257 = _1256 * 0.0f;
            float _1258 = _1257 + 1.0f;
            float _1259 = _1116 * _1116;
            float _1260 = _1117 * _1117;
            float _1261 = _1259 + _1260;
            float _1263 = sqrt(_1261) * _1258;
            float _1264 = _1263 - _1231;
            float _1265 = _1264 / (-0.320000023f);
            float _1268 = min(max(_1265, 0.0f), 1.0f);
            float _1269 = _1268 * _1268;
            float _1270 = _1268 * 2.0f;
            float _1271 = 3.0f - _1270;
            float _1272 = _1269 * _1271;
            float _1273 = _1272 / 0.100000001f;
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
                float _1482 = 1.0f - dot(float2(_1295, _1296), float2(_1295, _1296));
                _1082 = sqrt(min(max(_1482, 0.0f), 1.0f));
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
        float _1128 = P.UVPair.z * 20.0f;
        float _1129 = _1128 + 0.0f;
        float _1131 = P.UVPair.w * 15.0f;
        float _1133 = _1131 + 0.0f;
        float _1134 = _307 * 20.0f;
        float _1135 = _311 * 15.0f;
        float _1136 = _315 * 20.0f;
        float _1137 = _319 * 15.0f;
        float _1139 = abs(_404) * 5.88235283f;
        float _1142 = min(max(_1139, 0.0f), 1.0f);
        float4 _1146 = StreakMasks.SampleGrad(anisotropicWrap, float2(_1129, _1133), float2(_1134, _1135), float2(_1136, _1137));
        float _1150 = _1146.x;
        float _1151 = _1146.y;
        float _1152 = _1146.z;
        float _1157 = P.Animation.z * (-2.08333349e-05f);
        float _1160 = frac(abs(_1157));
        float _1163 = _1133 * 2.0f;
        float _1164 = 1.0f - _1163;
        float _1165 = float(_404 < 0.0f) * _1164;
        float _1166 = _1133 + _1165;
        float _1167 = (-0.0f) - _1157;
        float _1169 = (-0.0f) - _1160;
        float _1171 = ((_1157 >= _1167) ? _1160 : _1169) * 7200.0f;
        float _1173 = _1166 + _1171;
        float4 _1174 = StreakMasks.SampleGrad(anisotropicWrap, float2(_1129, _1173), float2(_1134, _1135), float2(_1136, _1137));
        float _1182 = _1152 * min(max(_1146.w, 0.0f), 1.0f);
        float _1183 = _1142 * _1142;
        float _1186 = _1183 * min(max(_405, 0.0f), 1.0f);
        float _1187 = _1142 * 2.0f;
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
    float _1451;
    float _1452;
    float _1453;
    float _1454;
    float _1455;
    float _1456;
    float _1457;
    float _1458;
    if (_891)
    {
        float4 _1305 = RegionMasks.Sample(anisotropicWrap, float2(P.UVPair.xy));
        float _1308 = _1305.y;
        float _1309 = _1305.z;
        float _1310 = _1305.w;
        float _1311 = _884 * _1308;
        float _1312 = _885 * _1308;
        float _1316 = (max(_1217, 0.600000024f) * _1217) * _1310;
        float _1317 = _1217 * _1310;
        float _1318 = 1.0f - _1312;
        float _1319 = _1075 * _1318;
        float _1322 = _1305.x * min(max(_1319, 0.0f), 1.0f);
        float _1327 = min(max(((_1312 + _1309) + _1316) + _1322, 0.0f), 1.0f);
        float _1328 = _1308 * _883;
        float _1333 = (min(max(_1311, 0.0f), 1.0f) * (0.100000001f - _1328)) + _1328;
        float _1338 = ((0.100000001f - _1333) * min(max(_1322, 0.0f), 1.0f)) + _1333;
        float _1344 = ((0.644999981f - _1338) * min(max(_1309, 0.0f), 1.0f)) + _1338;
        float _1359 = (1.0f - min(dot(float3(_1092, _1093, _1094), float3(0.300000012f, 0.589999974f, 0.109999999f)), 0.300000012f)) * min(max(((0.100000001f - _1344) * min(max(_1316, 0.0f), 1.0f)) + _1344, 0.0f), 1.0f);
        float _1362 = ((_1327 * 1.20000005f) * _1359) + 1.0f;
        float _1363 = dot(float3(0.212500006f, 0.715399981f, 0.0720999986f), float3(_1092, _1093, _1094));
        float _1370 = 1.0f - min(_1359, _1327);
        float _1372 = min(max(_1108, 0.0f), 1.0f);
        float _1373 = _1224 * 0.0250000004f;
        float _1386 = min(_1372, max(_1373 + 0.0549999997f, ((0.680000007f - (_1224 * 0.0599999987f)) + (_1372 * 0.180000007f)) * _1372));
        float _1395 = max((0.180000007f - (_1224 * 0.0399999991f)) + (_1372 * 0.0799999982f), _1373 + 0.075000003f);
        float _1405 = min(max((((_1224 * 0.100000001f) + (-0.720000029f)) + _1372) * (3.5999999f - (_1224 * 0.800000012f)), 0.0f), 1.0f);
        float _1423 = min(min(max((((_1395 - _1386) + (((_1405 * _1405) * ((_1372 * (0.779999971f - (_1224 * 0.159999996f))) - _1395)) * (3.0f - (_1405 * 2.0f)))) * _1327) + _1386, 0.0f), 1.0f), _1372);
        float _1443 = _1311 + _1322;
        float _1446 = 1.0f - _1317;
        float _1447 = _1309 * _1446;
        float _1448 = _1317 + _1447;
        _1451 = ((_1362 * (_1092 - _1363)) + _1363) * _1370;
        _1452 = ((_1362 * (_1093 - _1363)) + _1363) * _1370;
        _1453 = ((_1362 * (_1094 - _1363)) + _1363) * _1370;
        _1454 = (((0.219999999f - _1423) - (max(_1224, 0.0f) * 0.159999996f)) * _1322) + _1423;
        _1455 = min(max(_1443, 0.0f), 1.0f);
        _1456 = min(max(_1448, 0.0f), 1.0f);
        _1457 = _1317;
        _1458 = _1310;
    }
    else
    {
        _1451 = _1092;
        _1452 = _1093;
        _1453 = _1094;
        _1454 = _1108;
        _1455 = 0.0f;
        _1456 = 0.0f;
        _1457 = 0.0f;
        _1458 = 0.0f;
    }
    float _1459 = 1.0f - _1224;
    float _1460 = _1451 * _1459;
    float _1461 = _1452 * _1459;
    float _1462 = _1453 * _1459;
    float _1463 = _1460 * 0.959999979f;
    float _1465 = _1461 * 0.959999979f;
    float _1466 = _1462 * 0.959999979f;
    float _1472 = P.Visibility.z * P.Visibility.z;
    float _1473 = P.Visibility.x * P.Visibility.x;
    bool _1477 = dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f;
    float _1493;
    float _1495;
    float _1496;
    float _1497;
    float _1499;
    float _1501;
    float _1503;
    float _1504;
    float _1505;
    if (_1477)
    {
        float _1488 = _1473 + (-1.0f);
        float _1489 = P.KeyDirection.w * _1488;
        float _1490 = _1489 + 1.0f;
        float _1491 = P.KeyDirection.w * 0.0f;
        float _1492 = _1491 + 1.0f;
        _1493 = P.KeyEnergy.x;
        _1495 = P.KeyEnergy.y;
        _1496 = P.KeyEnergy.z;
        _1497 = P.KeyDirection.x;
        _1499 = P.KeyDirection.y;
        _1501 = P.KeyDirection.z;
        _1503 = _1490;
        _1504 = _1492;
        _1505 = 1.79999995f;
    }
    else
    {
        _1493 = 3.5f;
        _1495 = 3.5f;
        _1496 = 3.5f;
        _1497 = -0.383022219f;
        _1499 = -0.178606197f;
        _1501 = 0.906307817f;
        _1503 = _1473;
        _1504 = 1.0f;
        _1505 = 1.0f;
    }
    float _1507 = 1.0f - _1504;
    float _1511 = max(min(max(_1507, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _1522;
    if (_130)
    {
        _1522 = 1.0f / (((P.Screen.z * 0.5f) * _64) + 9.99999994e-09f);
    }
    else
    {
        _1522 = _64;
    }
    float _1540 = (_1511 * (1.0f - _1505)) + _1505;
    float _1541 = _1540 * _264;
    float _1542 = (1.0f - (_1504 * 0.0749999881f)) * (max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_221, _222, _223, _224)) + _242) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_201, _203, _205, 1.0f))) * 1.10589826f);
    float _1543 = _1542 * _1540;
    float _1544 = (1.0f - (_1504 * 0.100000024f)) * (max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_221, _222, _223, _224)) + (_227 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_201, _203, _205, 1.0f))) * 1.07552326f);
    float _1545 = _1544 * _1540;
    float _1546 = min(_1503, _1472);
    float _1547 = _1546 * _1493;
    float _1548 = _1546 * _1495;
    float _1549 = _1546 * _1496;
    float _1553 = 1.0f - dot(float3(_1463, _1465, _1466), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1557 = ((_1553 * _1553) * 0.449999988f) + 0.550000012f;
    float _1559 = _1557 * _264;
    float _1560 = _1542 * _1557;
    float _1561 = _1544 * _1557;
    float _1563 = max(_1559, max(_1560, _1561));
    float _1568;
    float _1569;
    float _1570;
    if (_1563 > 0.0f)
    {
        _1568 = _1560 / _1563;
        _1569 = _1559 / _1563;
        _1570 = _1561 / _1563;
    }
    else
    {
        _1568 = _1560;
        _1569 = _1559;
        _1570 = _1561;
    }
    float _1571 = _1569 * _1569;
    float _1572 = _1568 * _1568;
    float _1573 = _1570 * _1570;
    float _1576 = min(min(_1103.z, (min(max((_1522 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f), 1.0f);
    float _1580 = (((_1576 * _1576) + (-1.0f)) * 0.5f) + 1.0f;
    float _1624;
    float _1625;
    float _1626;
    if (_1580 < 1.0f)
    {
        _1624 = max(_1580, (((_1571 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_1571 * 4.79510021f)) + (_1580 * ((_1571 * 2.04040003f) + (-0.332399994f)))) * _1580)) * _1580);
        _1625 = max(_1580, (((_1572 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_1572 * 4.79510021f)) + (_1580 * ((_1572 * 2.04040003f) + (-0.332399994f)))) * _1580)) * _1580);
        _1626 = max(_1580, (((_1573 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_1573 * 4.79510021f)) + (_1580 * ((_1573 * 2.04040003f) + (-0.332399994f)))) * _1580)) * _1580);
    }
    else
    {
        _1624 = _1580;
        _1625 = _1580;
        _1626 = _1580;
    }
    float _1627 = _1624 * _1559;
    float _1628 = _1625 * _1560;
    float _1629 = _1626 * _1561;
    float _1632 = ((_1627 - _1547) * _1511) + _1547;
    float _1635 = ((_1628 - _1548) * _1511) + _1548;
    float _1638 = ((_1629 - _1549) * _1511) + _1549;
    float _1639 = _1632 * 0.318319261f;
    float _1641 = _1635 * 0.318319261f;
    float _1642 = _1638 * 0.318319261f;
    float _1643 = dot(float3(_1639, _1641, _1642), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1649 = P.ViewForward.x * (-0.707106769f);
    float _1651 = _1649 - _1497;
    float _1652 = _1511 * _1651;
    float _1653 = _1497 + _1652;
    float _1655 = P.ViewForward.y * (-0.707106769f);
    float _1656 = _1655 - _1499;
    float _1657 = _1511 * _1656;
    float _1658 = _1499 + _1657;
    float _1659 = 0.707106769f - _1501;
    float _1661 = _1659 * _1511;
    float _1662 = _1501 + _1661;
    float _1666 = rsqrt(dot(float3(_1653, _1658, _1662), float3(_1653, _1658, _1662)));
    float _1667 = _1666 * _1653;
    float _1668 = _1666 * _1658;
    float _1669 = _1662 * _1666;
    float _1673 = rsqrt(dot(float3(_1667, _1668, _1669), float3(_1667, _1668, _1669)));
    float _1674 = _1673 * _1667;
    float _1675 = _1673 * _1668;
    float _1676 = _1669 * _1673;
    float _1677 = dot(float3(_144, _143, _145), float3(_1674, _1675, _1676));
    float4 _1687 = DetailMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _1690 = _1687.y;
    float _1693 = min(max(_1677, 0.0f), 1.0f) * 0.200000018f;
    float _1695 = _1693 + 0.400000006f;
    float _1696 = _1695 + (-0.5f);
    float _1698 = abs(_1677) * _1696;
    float _1699 = _1698 + 0.5f;
    float _1700 = 1.0f - _1690;
    float _1701 = _1700 + _1699;
    float _1703 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _1705 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _1706 = dot(float3(_1674, _1675, _1676), float3(_201, _203, _205));
    float _1710 = min(max(_1706, 0.0f), 1.0f);
    float _1711 = _1706 * 0.5f;
    float _1712 = _1711 + 0.5f;
    float _1713 = _1712 - _1710;
    float _1714 = _302 * _1713;
    float _1715 = _1710 + _1714;
    float _1716 = 0.075000003f - _1701;
    float _1717 = _1716 + _1715;
    float _1718 = _1717 / 0.150000006f;
    float _1721 = min(max(_1718, 0.0f), 1.0f);
    float _1722 = _1721 * _1721;
    float _1723 = _1721 * 2.0f;
    float _1724 = 3.0f - _1723;
    float _1725 = _1722 * _1724;
    float _1728 = (_1511 * (1.0f - _1472)) + _1472;
    float _1731 = min(max(_1690 * 5.0f, 0.0f), 1.0f);
    float _1735 = (_1731 * _1731) * (3.0f - (_1731 * 2.0f));
    float _1737 = (_1725 * _1728) * _1735;
    float _1738 = 1.0f - _1737;
    float _1739 = _1738 * _1738;
    float _1740 = 1.0f - _1503;
    float _1741 = _1740 * _1511;
    float _1742 = _1503 + _1741;
    float _1743 = min(_1742, _1728);
    float _1746 = (1.0f - (_1739 * _1739)) * _1743;
    float _1750 = (-0.0f) - P.ViewForward.x;
    float _1752 = (-0.0f) - P.ViewForward.y;
    float _1754 = (-0.0f) - P.ViewForward.z;
    float _1758 = rsqrt(dot(float3(_1750, _1752, _1754), float3(_1750, _1752, _1754)));
    float _1759 = _1758 * _1750;
    float _1760 = _1758 * _1752;
    float _1761 = _1758 * _1754;
    float _1769 = min(max((dot(float3(_1759, _1760, _1761), float3(_1674, _1675, _1676)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _1773 = (_1769 * _1769) * (3.0f - (_1769 * 2.0f));
    float _1780 = (((((2.0f - _1773) * 0.699999988f) + (-0.699999988f)) * _1746) + 0.699999988f) * 0.200000003f;
    float _1786 = 1.0f - dot(1.0f.xx, float2(abs(_1703), abs(_1705)));
    float _1788 = max((-0.0f) - _1786, 0.0f);
    float _1789 = (-0.0f) - _1788;
    float _1792 = ((_1703 >= 0.0f) ? _1789 : _1788) + _1703;
    float _1795 = ((_1705 >= 0.0f) ? _1789 : _1788) + _1705;
    float _1799 = rsqrt(dot(float3(_1792, _1795, _1786), float3(_1792, _1795, _1786)));
    float _1800 = _1792 * _1799;
    float _1801 = _1795 * _1799;
    float _1802 = _1799 * _1786;
    float _1805 = mad(_1802, P.Normal.x, mad(_1801, _69, _1800 * P.Tangent.x));
    float _1808 = mad(_1802, P.Normal.y, mad(_1801, _73, _1800 * P.Tangent.y));
    float _1811 = mad(_1802, P.Normal.z, mad(_1801, _77, _1800 * P.Tangent.z));
    float _1840 = (((((P.Projection.z / _1522) * _1780) * mad(_1811, P.ViewRight.z, mad(_1808, P.ViewRight.y, P.ViewRight.x * _1805))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _1848 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _1863 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _1848.x;
    float _1864 = _1863 * 0.166649997f;
    float _1917 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_1840 * 0.300000012f)) + ((_1840 * 1.29999995f) * _1864), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _1522) * _1780) * (0.300000012f - (_1863 * 0.216644987f))) * mad(_1811, P.ViewUp.z, mad(_1808, P.ViewUp.y, P.ViewUp.x * _1805))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _1522;
    float _1920 = max((_1917 < 1.5f) ? 0.0f : 1.0f, _1773);
    float _1930 = min(max((min(max(_210 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _1938 = ((((_1930 * _1930) * (1.0f - _1920)) * (3.0f - (_1930 * 2.0f))) + _1920) * _1746;
    bool _1939 = _1452 < _1453;
    float _1940 = _1939 ? _1453 : _1452;
    float _1941 = _1939 ? _1452 : _1453;
    bool _1942 = _1451 < _1940;
    float _1943 = _1942 ? _1940 : _1451;
    float _1944 = _1942 ? _1451 : _1940;
    float _1946 = _1943 - min(_1944, _1941);
    float _1949 = (_1946 / (_1943 + 1.00000001e-10f)) * 0.699999988f;
    float _1950 = dot(float3(_201, _203, _205), float3(_144, _143, _145));
    float _1960 = min(max((min(max(1.0f - _1950, 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _1965 = P.Center.x - P.Camera.x;
    float _1967 = P.Center.y - P.Camera.y;
    float _1969 = P.Center.z - P.Camera.z;
    float _2011 = (((((_1938 * (0.400000006f - (_1773 * 0.400000006f))) + 0.5f) * (((_1943 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_1960 * _1960) * 0.800000012f) * (3.0f - (_1960 * 2.0f)), (_1917 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_1773 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_1759, _1760, _1761)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_1967 * _1967) + (_1965 * _1965)) + (_1969 * _1969)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _2024 = abs(((_1944 - _1941) / ((_1946 * 6.0f) + 1.00000001e-10f)) + (_1942 ? (_1939 ? 0.666666687f : (-0.333333343f)) : (_1939 ? (-1.0f) : 0.0f))) * 6.0f;
    float _2026 = min(max(_146, 0.0f), 1.0f);
    float _2033 = _1687.x * ((((_220 * _220) * 0.5f) * (3.0f - (_220 * 2.0f))) + 0.5f);
    float _2043 = dot(float3(((_1627 - _1493) * _1511) + _1493, ((_1628 - _1495) * _1511) + _1495, ((_1629 - _1496) * _1511) + _1496), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2047 = max(_1541, max(_1543, _1545));
    float _2052;
    float _2053;
    float _2054;
    if (_2047 > 0.0f)
    {
        _2052 = _1543 / _2047;
        _2053 = _1541 / _2047;
        _2054 = _1545 / _2047;
    }
    else
    {
        _2052 = _1543;
        _2053 = _1541;
        _2054 = _1545;
    }
    float _2064 = min(max(((dot(float3(_1541, _1543, _1545), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _2043)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _2043;
    float _2067 = (_1576 * 0.125f) + 0.125f;
    float _2069 = (_2053 * _2067) * _2064;
    float _2071 = (_2052 * _2067) * _2064;
    float _2073 = (_2054 * _2067) * _2064;
    float _2074 = 1.07500005f - _1701;
    float _2080 = min(_1742, min(max(_1717 / _2074, 0.0f), 1.0f) * _1737);
    float _2097 = (((min(max(((_1701 + (-0.425000012f)) * 2.0f) + 0.5f, 0.0f), 1.0f) * 0.25f) + (-0.25f)) * min(1.0f - min(max(dot(float3(_1674, _1675, _1676), float3(_144, _143, _145)), 0.0f), 1.0f), 1.0f)) + 1.0f;
    float _2098 = _1077 - _880;
    float _2099 = _1075 * _2098;
    float _2100 = _880 + _2099;
    float _2101 = _1079 - _881;
    float _2102 = _1075 * _2101;
    float _2103 = _881 + _2102;
    float _2104 = _1081 - _882;
    float _2105 = _1075 * _2104;
    float _2106 = _882 + _2105;
    float _2110 = rsqrt(dot(float3(_2100, _2103, _2106), float3(_2100, _2103, _2106)));
    float _2111 = _1218 * _1457;
    float _2112 = _2111 * _1458;
    float _2113 = _164 + _2112;
    float _2114 = _2100 * _2110;
    float _2115 = _2114 - _164;
    float _2116 = _1455 * _2115;
    float _2117 = _2113 + _2116;
    float _2118 = _1219 * _1457;
    float _2119 = _2118 * _1458;
    float _2120 = _166 + _2119;
    float _2121 = _2103 * _2110;
    float _2122 = _2121 - _166;
    float _2123 = _1455 * _2122;
    float _2124 = _2120 + _2123;
    float _2125 = _1220 * _1458;
    float _2126 = _2125 + 1.0f;
    float _2127 = _1457 * _2126;
    float _2128 = _173 + _2127;
    float _2129 = _2106 * _2110;
    float _2130 = _2129 - _173;
    float _2131 = _1455 * _2130;
    float _2132 = _2128 + _2131;
    float _2136 = rsqrt(dot(float3(_2117, _2124, _2132), float3(_2117, _2124, _2132)));
    float _2137 = _2136 * _2117;
    float _2138 = _2136 * _2124;
    float _2139 = _2136 * _2132;
    float _2140 = P.Tangent.x * _2137;
    float _2141 = _2138 * _69;
    float _2142 = _2141 + _2140;
    float _2143 = _2139 * P.Normal.x;
    float _2144 = _2143 + _2142;
    float _2145 = _146 * _2144;
    float _2146 = P.Tangent.y * _2137;
    float _2147 = _2138 * _73;
    float _2148 = _2147 + _2146;
    float _2149 = _2139 * P.Normal.y;
    float _2150 = _2149 + _2148;
    float _2151 = _146 * _2150;
    float _2152 = P.Tangent.z * _2137;
    float _2153 = _2138 * _77;
    float _2154 = _2153 + _2152;
    float _2155 = _2139 * P.Normal.z;
    float _2156 = _2155 + _2154;
    float _2157 = _146 * _2156;
    float _2161 = rsqrt(dot(float3(_2145, _2151, _2157), float3(_2145, _2151, _2157)));
    float _2162 = _2145 * _2161;
    float _2163 = _2151 * _2161;
    float _2164 = _2157 * _2161;
    float4 _2172 = LayerMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _2174 = _2172.x;
    float _2175 = _2172.y;
    float _2176 = _144 + _1674;
    float _2177 = _143 + _1675;
    float _2178 = _145 + _1676;
    float _2182 = rsqrt(dot(float3(_2176, _2177, _2178), float3(_2176, _2177, _2178)));
    float _2183 = _2176 * _2182;
    float _2184 = _2177 * _2182;
    float _2185 = _2178 * _2182;
    float _2190 = min(max(dot(float3(_144, _143, _145), float3(_2183, _2184, _2185)), -1.0f), 1.0f);
    float _2191 = _144 * _2190;
    float _2192 = _2183 - _2191;
    float _2193 = _143 * _2190;
    float _2194 = _2184 - _2193;
    float _2195 = _145 * _2190;
    float _2196 = _2185 - _2195;
    float _2202 = rsqrt(max(dot(float3(_2192, _2194, _2196), float3(_2192, _2194, _2196)), 9.99999997e-07f));
    float _2203 = _1742 * _1725;
    float _2205 = _2203 * acos(_2190);
    float _2206 = sin(_2205);
    float _2207 = cos(_2205);
    float _2208 = _144 * _2207;
    float _2209 = _2192 * _2202;
    float _2210 = _2209 * _2206;
    float _2211 = _2210 + _2208;
    float _2212 = _143 * _2207;
    float _2213 = _2194 * _2202;
    float _2214 = _2213 * _2206;
    float _2215 = _2214 + _2212;
    float _2216 = _145 * _2207;
    float _2217 = _2196 * _2202;
    float _2218 = _2217 * _2206;
    float _2219 = _2218 + _2216;
    float _2223 = rsqrt(dot(float3(_2211, _2215, _2219), float3(_2211, _2215, _2219)));
    float _2224 = _2211 * _2223;
    float _2225 = _2215 * _2223;
    float _2226 = _2219 * _2223;
    float _2230 = rsqrt(dot(float3(_2224, _2225, _2226), float3(_2224, _2225, _2226)));
    float _2231 = _2230 * _2224;
    float _2232 = _2230 * _2225;
    float _2233 = _2230 * _2226;
    float _2235 = (_1454 * _1454) * 2.14159203f;
    float _2237 = _1541 * _2235;
    float _2238 = _1543 * _2235;
    float _2239 = _1545 * _2235;
    float _2240 = dot(float3(_1451, _1452, _1453), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2245 = (_2237 + _1541) - (_2240 * _2237);
    float _2248 = (_2238 + _1543) - (_2240 * _2238);
    float _2251 = (_2239 + _1545) - (_2240 * _2239);
    float _2254 = min(max(_1632, 0.0f), 1.0f) * 0.318309963f;
    float _2258 = min(max(_1635, 0.0f), 1.0f) * 0.318309963f;
    float _2261 = min(max(_1638, 0.0f), 1.0f) * 0.318309963f;
    float _2262 = dot(float3(_2254, _2258, _2261), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2265 = 1.0f - _2240;
    float _2267 = (_1454 * 0.150000006f) * _2265;
    float _2286 = ((((_2254 - _2245) + ((_2262 - _2254) * 0.800000012f)) * _2267) + _2245) * 3.0f;
    float _2287 = ((((_2258 - _2248) + ((_2262 - _2258) * 0.800000012f)) * _2267) + _2248) * 3.0f;
    float _2288 = ((((_2261 - _2251) + ((_2262 - _2261) * 0.800000012f)) * _2267) + _2251) * 3.0f;
    float _2292 = ((_1454 * 1.07079601f) * _1511) + 1.0f;
    float _2293 = _1632 * _2292;
    float _2294 = _1635 * _2292;
    float _2295 = _1638 * _2292;
    float _2307 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_1541, _1543, _1545)) / max(dot(float3(_2293, _2294, _2295), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _2308 = _2307 * _2293;
    float _2309 = _2307 * _2294;
    float _2310 = _2307 * _2295;
    float _2312 = (_1725 * _1743) * _1735;
    float _2313 = _1452 + (-0.0399999991f);
    float _2316 = (_2313 * _1224) + 0.0399999991f;
    float _2321 = min(max(dot(float3(_2162, _2163, _2164), float3(_2231, _2232, _2233)), 0.0f), 1.0f);
    float _2322 = max(_1454, 0.0199999996f);
    float _2331 = min(max(abs(dot(float3(_2162, _2163, _2164), float3(_144, _143, _145))) + 9.99999975e-06f, 0.0f), 1.0f);
    float _2332 = _2231 + _144;
    float _2333 = _2232 + _143;
    float _2334 = _2233 + _145;
    float _2338 = rsqrt(dot(float3(_2332, _2333, _2334), float3(_2332, _2333, _2334)));
    float _2339 = _2338 * _2332;
    float _2340 = _2338 * _2333;
    float _2341 = _2338 * _2334;
    float _2346 = min(max(dot(float3(_2162, _2163, _2164), float3(_2339, _2340, _2341)), 0.0f), 1.0f);
    float _2347 = _2322 * _2322;
    float _2348 = _2347 * _2347;
    float _2352 = (((_2346 * _2348) - _2346) * _2346) + 1.0f;
    float _2354 = sqrt(max(9.99999975e-06f, _2348));
    float _2355 = 1.0f - _2354;
    float _2361 = 1.0f - min(max(dot(float3(_144, _143, _145), float3(_2339, _2340, _2341)), 0.0f), 1.0f);
    float _2362 = _2361 * _2361;
    float _2364 = (_2362 * _2362) * _2361;
    float _2368 = _2364 * min(max(_2316 * 50.0f, 0.0f), 1.0f);
    float _2369 = 1.0f - _2364;
    float _2381 = (_2348 / ((_2352 * _2352) * 3.14159274f)) * (0.5f / ((((_2355 * _2331) + _2354) * _2321) + (((_2355 * _2321) + _2354) * _2331)));
    float _2390 = _1451 + (-0.0399999991f);
    float _2395 = ((((((_1541 - _2286) + ((_2308 - _1541) * _2312)) * _2312) + _2286) * _2321) * _2381) * ((_2369 * ((_2390 * _1224) + 0.0399999991f)) + _2368);
    float _2406 = ((((((_1543 - _2287) + ((_2309 - _1543) * _2312)) * _2312) + _2287) * _2321) * _2381) * ((_2369 * _2316) + _2368);
    float _2415 = _1453 + (-0.0399999991f);
    float _2420 = ((((((_1545 - _2288) + ((_2310 - _1545) * _2312)) * _2312) + _2288) * _2321) * _2381) * ((_2369 * ((_2415 * _1224) + 0.0399999991f)) + _2368);
    float _2436;
    float _2437;
    if (_891)
    {
        float _2422 = min(max(_1456, 0.0f), 1.0f);
        float _2423 = _2422 * 0.192584038f;
        float _2425 = 0.659399986f - _2423;
        float _2430 = _2422 * 0.0749999881f;
        float _2431 = 0.464999974f - _2430;
        _2436 = min(0.699999988f, min(max(_2425, 0.0f), 1.0f));
        _2437 = min(0.5f, min(max(_2431, 0.0f), 1.0f));
    }
    else
    {
        _2436 = 0.699999988f;
        _2437 = 0.5f;
    }
    bool _2440 = ((_2174 < 0.00100000005f) ? 0.0f : 1.0f) != 0.0f;
    float _2564;
    float _2565;
    float _2566;
    float _2567;
    float _2568;
    float _2569;
    float _2570;
    float _2571;
    float _2572;
    float _2573;
    float _2574;
    float _2575;
    float _2576;
    float _2577;
    float _2578;
    if (_2440)
    {
        float _2441 = (-0.0f) - _2137;
        float _2442 = (-0.0f) - _2138;
        float _2446 = rsqrt(dot(float3(1.0f, 0.0f, _2441), float3(1.0f, 0.0f, _2441)));
        float _2447 = _2446 * _2441;
        float _2451 = rsqrt(dot(float3(0.0f, 1.0f, _2442), float3(0.0f, 1.0f, _2442)));
        float _2452 = _2451 * _2442;
        float _2453 = P.Tangent.x * _2446;
        float _2454 = _2447 * P.Normal.x;
        float _2455 = _2454 + _2453;
        float _2456 = P.Tangent.y * _2446;
        float _2457 = _2447 * P.Normal.y;
        float _2458 = _2457 + _2456;
        float _2459 = P.Tangent.z * _2446;
        float _2460 = _2447 * P.Normal.z;
        float _2461 = _2460 + _2459;
        float _2462 = _2451 * _69;
        float _2463 = _2462 + 0.0f;
        float _2464 = _2452 * P.Normal.x;
        float _2465 = _2464 + _2463;
        float _2466 = _2451 * _73;
        float _2467 = _2466 + 0.0f;
        float _2468 = _2452 * P.Normal.y;
        float _2469 = _2468 + _2467;
        float _2470 = _2451 * _77;
        float _2471 = _2470 + 0.0f;
        float _2472 = _2452 * P.Normal.z;
        float _2473 = _2472 + _2471;
        float _2474 = _144 + _2224;
        float _2475 = _143 + _2225;
        float _2476 = _145 + _2226;
        float _2480 = rsqrt(dot(float3(_2474, _2475, _2476), float3(_2474, _2475, _2476)));
        float _2481 = _2474 * _2480;
        float _2482 = _2475 * _2480;
        float _2483 = _2476 * _2480;
        float _2488 = min(max(dot(float3(_2481, _2482, _2483), float3(_2162, _2163, _2164)), 0.0f), 1.0f);
        float _2493 = min(max(dot(float3(_144, _143, _145), float3(_2481, _2482, _2483)), 0.0f), 1.0f);
        float _2494 = _2175 * 2.0f;
        float _2495 = _2494 * 0.0f;
        float _2499 = ((_1451 + (-0.144924998f)) * 0.600000024f) + 0.144924998f;
        float _2504 = ((_1452 + (-0.218739003f)) * 0.600000024f) + 0.218739003f;
        float _2509 = ((_1453 + (-0.366815001f)) * 0.600000024f) + 0.366815001f;
        float _2511 = _2436 * _2436;
        float _2512 = max(_2511, 0.00499999989f);
        float _2514 = _2495 + 1.0f;
        float _2515 = _2514 * _2512;
        float _2516 = max(_2515, 0.00100000005f);
        float _2517 = 1.0f - _2495;
        float _2518 = _2517 * _2512;
        float _2519 = max(_2518, 0.00100000005f);
        float _2520 = dot(float3(_2455, _2458, _2461), float3(_2481, _2482, _2483));
        float _2523 = dot(float3(_2465, _2469, _2473), float3(_2481, _2482, _2483));
        float _2526 = _2520 * _2520;
        float _2527 = _2516 * _2516;
        float _2528 = _2526 / _2527;
        float _2529 = _2488 * _2488;
        float _2530 = _2529 + _2528;
        float _2531 = _2523 * _2523;
        float _2532 = _2519 * _2519;
        float _2533 = _2531 / _2532;
        float _2534 = _2530 + _2533;
        float _2535 = _2493 * _2534;
        float _2536 = _2535 * _2535;
        float _2541 = 0.0253299996f / (((_2516 * (_2436 + 0.5f)) * _2519) * _2536);
        float _2544 = max(max(_2499, _2504), _2509);
        float _2546 = 1.0f / max(_2544, 0.00100000005f);
        float _2548 = (_2544 < 0.00100000005f) ? 0.0f : 1.0f;
        _2564 = ((((_2546 * _2499) + (-1.0f)) * _2548) + 1.0f) * _2541;
        _2565 = ((((_2546 * _2504) + (-1.0f)) * _2548) + 1.0f) * _2541;
        _2566 = ((((_2546 * _2509) + (-1.0f)) * _2548) + 1.0f) * _2541;
        _2567 = _2481;
        _2568 = _2482;
        _2569 = _2483;
        _2570 = _2488;
        _2571 = _2493;
        _2572 = _2495;
        _2573 = _2455;
        _2574 = _2458;
        _2575 = _2461;
        _2576 = _2465;
        _2577 = _2469;
        _2578 = _2473;
    }
    else
    {
        _2564 = 0.0f;
        _2565 = 0.0f;
        _2566 = 0.0f;
        _2567 = 0.0f;
        _2568 = 0.0f;
        _2569 = 0.0f;
        _2570 = 0.0f;
        _2571 = 0.0f;
        _2572 = 0.0f;
        _2573 = 0.0f;
        _2574 = 0.0f;
        _2575 = 0.0f;
        _2576 = 0.0f;
        _2577 = 0.0f;
        _2578 = 0.0f;
    }
    float _2669;
    float _2670;
    float _2671;
    if (_2440)
    {
        float _2579 = _2162 * 0.300000012f;
        float _2580 = _2163 * 0.300000012f;
        float _2581 = _2164 * 0.300000012f;
        float _2582 = _2579 + _2573;
        float _2583 = _2580 + _2574;
        float _2584 = _2581 + _2575;
        float _2588 = rsqrt(dot(float3(_2582, _2583, _2584), float3(_2582, _2583, _2584)));
        float _2589 = _2579 + _2576;
        float _2590 = _2580 + _2577;
        float _2591 = _2581 + _2578;
        float _2595 = rsqrt(dot(float3(_2589, _2590, _2591), float3(_2589, _2590, _2591)));
        float _2596 = _2175 * 2.0f;
        float _2597 = _2596 * 0.5f;
        float _2598 = 0.5f - _2597;
        float _2601 = ((_1451 + (-1.0f)) * 0.600000024f) + 1.0f;
        float _2604 = ((_1452 + (-1.0f)) * 0.600000024f) + 1.0f;
        float _2607 = ((_1453 + (-1.0f)) * 0.600000024f) + 1.0f;
        float _2608 = _2437 * _2437;
        float _2609 = max(_2608, 0.00499999989f);
        float _2610 = _2598 + 1.0f;
        float _2611 = _2610 * _2609;
        float _2612 = max(_2611, 0.00100000005f);
        float _2613 = 1.0f - _2598;
        float _2614 = _2613 * _2609;
        float _2615 = max(_2614, 0.00100000005f);
        float _2616 = _2582 * _2588;
        float _2617 = _2583 * _2588;
        float _2618 = _2584 * _2588;
        float _2619 = dot(float3(_2616, _2617, _2618), float3(_2567, _2568, _2569));
        float _2622 = _2589 * _2595;
        float _2623 = _2590 * _2595;
        float _2624 = _2591 * _2595;
        float _2625 = dot(float3(_2622, _2623, _2624), float3(_2567, _2568, _2569));
        float _2628 = _2619 * _2619;
        float _2629 = _2612 * _2612;
        float _2630 = _2628 / _2629;
        float _2631 = _2570 * _2570;
        float _2632 = _2631 + _2630;
        float _2633 = _2625 * _2625;
        float _2634 = _2615 * _2615;
        float _2635 = _2633 / _2634;
        float _2636 = _2632 + _2635;
        float _2637 = _2571 * _2636;
        float _2638 = _2637 * _2637;
        float _2643 = 0.0253302958f / (((_2612 * (_2437 + 0.5f)) * _2615) * _2638);
        float _2646 = max(max(_2601, _2604), _2607);
        float _2648 = 1.0f / max(_2646, 0.00100000005f);
        float _2650 = (_2646 < 0.00100000005f) ? 0.0f : 1.0f;
        float _2666 = (_2643 * ((((_2648 * _2601) + (-1.0f)) * _2650) + 1.0f)) * 0.300000012f;
        float _2667 = (_2643 * ((((_2648 * _2604) + (-1.0f)) * _2650) + 1.0f)) * 0.300000012f;
        float _2668 = (_2643 * ((((_2648 * _2607) + (-1.0f)) * _2650) + 1.0f)) * 0.300000012f;
        _2669 = _2666;
        _2670 = _2667;
        _2671 = _2668;
    }
    else
    {
        _2669 = 0.0f;
        _2670 = 0.0f;
        _2671 = 0.0f;
    }
    float _2672 = _2669 + _2564;
    float _2673 = _2670 + _2565;
    float _2674 = _2671 + _2566;
    float _2678 = (abs(_2572) * 2.0f) - (_2572 * _2572);
    float _2680 = 3.14159203f - (_2678 * 2.14159203f);
    float _2682 = _2680 * _1541;
    float _2683 = _2680 * _1543;
    float _2684 = _2680 * _1545;
    float _2685 = _2436 * _2436;
    float _2691 = (((((_1541 * 2.14159203f) * _2685) + _1541) - _2682) * 0.400000006f) + _2682;
    float _2697 = (((((_1543 * 2.14159203f) * _2685) + _1543) - _2683) * 0.400000006f) + _2683;
    float _2703 = (((((_1545 * 2.14159203f) * _2685) + _1545) - _2684) * 0.400000006f) + _2684;
    float _2706 = ((_1541 - _2691) * _2240) + _2691;
    float _2709 = ((_1543 - _2697) * _2240) + _2697;
    float _2712 = ((_1545 - _2703) * _2240) + _2703;
    float _2715 = min(max(_2308, 0.0f), 1.0f) * 0.318309963f;
    float _2718 = min(max(_2309, 0.0f), 1.0f) * 0.318309963f;
    float _2721 = min(max(_2310, 0.0f), 1.0f) * 0.318309963f;
    float _2722 = dot(float3(_2715, _2718, _2721), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2725 = 1.0f - _2678;
    float _2730 = (_2265 * 0.150000006f) * (((_2685 - _2725) * 0.400000006f) + _2725);
    float _2750 = (_2672 * 3.0f) * ((((((_2722 - _2715) * 0.800000012f) + _2715) - _2706) * _2730) + _2706);
    float _2752 = (_2673 * 3.0f) * ((((((_2722 - _2718) * 0.800000012f) + _2718) - _2709) * _2730) + _2709);
    float _2754 = (_2674 * 3.0f) * ((((((_2722 - _2721) * 0.800000012f) + _2721) - _2712) * _2730) + _2712);
    float _2756 = (_2312 * 0.25f) + 0.25f;
    float _2831;
    float _2833;
    float _2835;
    if (_891)
    {
        float _2760 = rsqrt(dot(float3(_144, _143, _145), float3(_144, _143, _145)));
        float _2761 = _2760 * _144;
        float _2762 = _2760 * _143;
        float _2763 = _2760 * _145;
        float _2764 = (-0.0f) - _2761;
        float _2765 = (-0.0f) - _2762;
        float _2766 = (-0.0f) - _2763;
        float _2775 = rsqrt(dot(float3(P.ViewUp.xyz), float3(P.ViewUp.xyz)));
        float _2776 = P.ViewUp.x * _2775;
        float _2777 = P.ViewUp.y * _2775;
        float _2778 = P.ViewUp.z * _2775;
        float _2781 = (_2777 * _2766) - (_2778 * _2765);
        float _2784 = (_2778 * _2764) - (_2776 * _2766);
        float _2787 = (_2776 * _2765) - (_2777 * _2764);
        float _2791 = rsqrt(dot(float3(_2781, _2784, _2787), float3(_2781, _2784, _2787)));
        float _2792 = _2781 * _2791;
        float _2793 = _2784 * _2791;
        float _2794 = _2787 * _2791;
        float _2797 = (_2794 * _2765) - (_2793 * _2766);
        float _2800 = (_2792 * _2766) - (_2794 * _2764);
        float _2803 = (_2793 * _2764) - (_2792 * _2765);
        float _2807 = rsqrt(dot(float3(_2797, _2800, _2803), float3(_2797, _2800, _2803)));
        float _2808 = _2797 * _2807;
        float _2809 = _2800 * _2807;
        float _2810 = _2803 * _2807;
        float _2814 = rsqrt(dot(float3(P.Normal.xyz), float3(P.Normal.xyz)));
        float _2815 = _2814 * P.Normal.x;
        float _2816 = _2814 * P.Normal.y;
        float _2817 = _2814 * P.Normal.z;
        float _2818 = dot(float3(_2792, _2793, _2794), float3(_2815, _2816, _2817));
        float _2822 = _2792 - (_2815 * _2818);
        float _2824 = _2793 - (_2816 * _2818);
        float _2826 = _2794 - (_2817 * _2818);
        float _2868;
        float _2869;
        float _2870;
        if (dot(float3(_2822, _2824, _2826), float3(_2822, _2824, _2826)) < 9.99999975e-06f)
        {
            float _2859 = dot(float3(_2808, _2809, _2810), float3(_2815, _2816, _2817));
            _2868 = _2808 - (_2859 * _2815);
            _2869 = _2809 - (_2859 * _2816);
            _2870 = _2810 - (_2859 * _2817);
        }
        else
        {
            _2868 = _2822;
            _2869 = _2824;
            _2870 = _2826;
        }
        float _2874 = rsqrt(dot(float3(_2868, _2869, _2870), float3(_2868, _2869, _2870)));
        float _2875 = _2874 * _2868;
        float _2876 = _2874 * _2869;
        float _2877 = _2874 * _2870;
        float _2880 = (_2877 * _2816) - (_2876 * _2817);
        float _2883 = (_2875 * _2817) - (_2877 * _2815);
        float _2886 = (_2876 * _2815) - (_2875 * _2816);
        float _2890 = rsqrt(dot(float3(_2880, _2883, _2886), float3(_2880, _2883, _2886)));
        float _2891 = _2880 * _2890;
        float _2892 = _2883 * _2890;
        float _2893 = _2886 * _2890;
        bool _2897 = dot(float3(_2891, _2892, _2893), float3(_2808, _2809, _2810)) < 0.0f;
        float _2901 = rsqrt(dot(float3(_2162, _2163, _2164), float3(_2162, _2163, _2164)));
        float _2902 = _2901 * _2162;
        float _2903 = _2901 * _2163;
        float _2904 = _2901 * _2164;
        float4 _2927 = HighlightMatCap.Sample(anisotropicWrap, float2(min(max((dot(float3(_2902, _2903, _2904), float3(_2875, _2876, _2877)) * 0.5f) + 0.5f, 0.0f), 1.0f), min(max(0.5f - (dot(float3(_2902, _2903, _2904), float3(_2897 ? ((-0.0f) - _2891) : _2891, _2897 ? ((-0.0f) - _2892) : _2892, _2897 ? ((-0.0f) - _2893) : _2893)) * 0.5f), 0.0f), 1.0f)));
        float _2936 = min(max(dot(float3(_2815, _2816, _2817), float3(_2761, _2762, _2763)), 0.0f), 1.0f);
        float _2937 = _2936 * _2936;
        float _2941 = min(max((_1454 + (-0.300000012f)) * 4.0f, 0.0f), 1.0f);
        float _2946 = min(max((_1455 + (-0.800000012f)) * 5.00000048f, 0.0f), 1.0f);
        float _2957 = (((_2941 * _2941) * (3.0f - (_2941 * 2.0f))) * (((_2946 * _2946) * (3.0f - (_2946 * 2.0f))) - _1455)) + _1455;
        _2831 = (_2937 * _2927.x) * _2957;
        _2833 = (_2937 * _2927.y) * _2957;
        _2835 = (_2937 * _2927.z) * _2957;
    }
    else
    {
        _2831 = 0.0f;
        _2833 = 0.0f;
        _2835 = 0.0f;
    }
    float _2837 = _1632 * 0.318309963f;
    float _2838 = _1635 * 0.318309963f;
    float _2839 = _1638 * 0.318309963f;
    float _2840 = dot(float3(_2837, _2838, _2839), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _2843 = _1477 ? P.KeyEnergy.x : 3.5f;
    float _2844 = _1477 ? P.KeyEnergy.y : 3.5f;
    float _2845 = _1477 ? P.KeyEnergy.z : 3.5f;
    float _2846 = _2312 * _1511;
    float _2849 = ((_2240 + (-1.0f)) * 0.150000006f) + 0.5f;
    float _2850 = _1511 * 0.0f;
    float _2851 = max(0.0f, _2850);
    float _2852 = _1477 ? P.KeyDirection.x : (-0.383022219f);
    float _2853 = _1477 ? P.KeyDirection.y : (-0.178606197f);
    float _2854 = _1477 ? P.KeyDirection.z : 0.906307817f;
    float _2858 = P.Visibility.x * P.Visibility.x;
    float _2964;
    if (_1477)
    {
        _2964 = ((_2858 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _2964 = _2858;
    }
    float _2966 = P.Visibility.z * P.Visibility.z;
    float _3264;
    float _3265;
    float _3266;
    float _3267;
    float _3268;
    float _3269;
    if (_2851 > 0.00100000005f)
    {
        float _2968 = dot(float3(_201, _203, _205), float3(_2852, _2853, _2854));
        float _2972 = min(max(_2968, 0.0f), 1.0f);
        float _2978 = (_2972 + _1716) + ((((_2968 * 0.5f) + 0.5f) - _2972) * _302);
        float _2982 = min(max(_2978 * 6.66666651f, 0.0f), 1.0f);
        float _2986 = (_2982 * _2982) * (3.0f - (_2982 * 2.0f));
        float _2988 = _2986 * min(_2964, _2966);
        float _2994 = (_2986 * _2966) * min(max(_2978 / max(_2074, 9.99999975e-05f), 0.0f), 1.0f);
        float _2997 = (_2851 * 0.318309993f) * _2964;
        float _3001 = dot(float3(_144, _143, _145), float3(_2852, _2853, _2854)) + 1.0f;
        float _3004 = min(max(_3001, 0.0f), 1.0f) * 5.0f;
        float _3006 = min(max(_3004, 0.0f), 1.0f);
        float _3007 = _3006 * _3006;
        float _3008 = _3006 * 2.0f;
        float _3009 = 3.0f - _3008;
        float _3010 = _3007 * _3009;
        float _3011 = _3010 * 0.25f;
        float _3021 = _2988 * _2843;
        float _3024 = _2852 + _144;
        float _3025 = _2853 + _143;
        float _3026 = _2854 + _145;
        float _3027 = dot(float3(_3024, _3025, _3026), float3(_3024, _3025, _3026));
        float _3031 = min(max(_2174, 0.0f), 1.0f);
        float _3033 = rsqrt(max(_3027, 9.99999975e-05f));
        float _3037 = min(max(abs(_1950) + 9.99999975e-05f, 0.0f), 1.0f);
        float _3039 = (_1950 + _2968) * _3033;
        float _3042 = min(max(_3001 * _3033, 0.0f), 1.0f);
        float _3044 = (_2313 * _1222) + 0.0399999991f;
        float _3046 = min(max(_3039, 0.0f), 1.0f);
        float _3050 = (((_2348 * _3046) - _3046) * _3046) + 1.0f;
        float _3052 = sqrt(max(_2348, 9.99999975e-06f));
        float _3053 = 1.0f - _3052;
        float _3065 = (_2348 / ((_3050 * _3050) * 3.14159274f)) * (0.5f / ((((_3053 * _3037) + _3052) * _2972) + (((_3053 * _2972) + _3052) * _3037)));
        float _3066 = 1.0f - _3042;
        float _3067 = _3066 * _3066;
        float _3069 = (_3067 * _3067) * _3066;
        float _3073 = min(max(_3044 * 50.0f, 0.0f), 1.0f) * _3069;
        float _3074 = 1.0f - _3069;
        float _3075 = _2972 * _2988;
        float _3076 = _2174 * 10.0f;
        float _3078 = min(max(_3076, 0.0f), 1.0f);
        float _3079 = _3078 * _3078;
        float _3080 = _2175 * 2.0f;
        float _3081 = _3080 + (-1.0f);
        float _3082 = _3081 * 0.0f;
        float _3083 = _3082 * _3079;
        float _3084 = _3078 * 2.0f;
        float _3085 = 3.0f - _3084;
        float _3086 = _3083 * _3085;
        float _3087 = dot(float3(P.Tangent.xyz), float3(_201, _203, _205));
        float _3090 = _3087 * _3087;
        float _3091 = _3090 + 1.0f;
        float _3092 = rsqrt(_3091);
        float _3093 = P.Normal.x * _3087;
        float _3094 = P.Tangent.x - _3093;
        float _3095 = _3092 * _3094;
        float _3096 = P.Normal.y * _3087;
        float _3097 = P.Tangent.y - _3096;
        float _3098 = _3092 * _3097;
        float _3099 = P.Normal.z * _3087;
        float _3100 = P.Tangent.z - _3099;
        float _3101 = _3092 * _3100;
        float _3102 = _203 * _3101;
        float _3103 = _205 * _3098;
        float _3104 = _3102 - _3103;
        float _3105 = _205 * _3095;
        float _3106 = _201 * _3101;
        float _3107 = _3105 - _3106;
        float _3108 = _201 * _3098;
        float _3109 = _203 * _3095;
        float _3110 = _3108 - _3109;
        float _3115 = rsqrt(max(dot(float3(_3104, _3107, _3110), float3(_3104, _3107, _3110)), 9.99999975e-05f));
        float _3116 = _3115 * _3104;
        float _3117 = _3115 * _3107;
        float _3118 = _3115 * _3110;
        float _3119 = dot(float3(_3095, _3098, _3101), float3(_144, _143, _145));
        float _3122 = dot(float3(_3095, _3098, _3101), float3(_2852, _2853, _2854));
        float _3125 = dot(float3(_3116, _3117, _3118), float3(_144, _143, _145));
        float _3128 = dot(float3(_3116, _3117, _3118), float3(_2852, _2853, _2854));
        float _3132 = min(max(_2436, 0.0f), 1.0f);
        float _3133 = _3132 * _3132;
        float _3136 = max(_3133 * (_3086 + 1.0f), 0.00100000005f);
        float _3137 = 1.0f - _3086;
        float _3138 = _3137 * _3133;
        float _3139 = max(_3138, 0.00100000005f);
        float _3140 = 1.0f / _3136;
        float _3143 = ((_3122 + _3119) * _3033) * _3140;
        float _3144 = 1.0f / _3139;
        float _3147 = ((_3128 + _3125) * _3033) * _3144;
        float _3154 = 1.0f / max(((_3143 * _3143) + (_3039 * _3039)) + (_3147 * _3147), 9.99999975e-05f);
        float _3155 = _3136 * _3119;
        float _3156 = _3125 * _3139;
        float _3157 = _3156 * _3156;
        float _3158 = _3136 * _3122;
        float _3159 = _3128 * _3139;
        float _3160 = _3159 * _3159;
        float _3163 = ((_1451 + (-0.144924998f)) * 0.600000024f) + 0.144924998f;
        float _3166 = ((_1452 + (-0.218739003f)) * 0.600000024f) + 0.218739003f;
        float _3169 = ((_1453 + (-0.366815001f)) * 0.600000024f) + 0.366815001f;
        float _3173 = 1.0f / max(max(max(_3163, _3166), _3169), 0.00100000005f);
        float _3176 = min((_3033 * _3033) * _3027, 1.0f);
        float _3216 = (((_3176 * _3176) * ((_3011 * ((_2988 * 0.25f) + 0.25f)) * _3133)) * rsqrt(((1.0f / (_3042 + 0.00100000005f)) * ((_3133 * 0.75f) + 0.25f)) + (_3133 * _3133))) * min(((_3154 * _3154) * ((_3140 * 0.318309873f) * _3144)) * (0.5f / max((sqrt(((_3155 * _3155) + (_3037 * _3037)) + _3157) * _2972) + (sqrt(((_3158 * _3158) + (_2972 * _2972)) + _3160) * _3037), 9.99999975e-05f)), 4096.0f);
        float _3217 = 1.0f - _3031;
        float _3232 = _2988 * _2988;
        _3264 = ((_2845 * _1466) * _2997) * _2994;
        _3265 = ((_2844 * _1465) * _2997) * _2994;
        _3266 = ((_2843 * _1463) * _2997) * _2994;
        _3267 = (_3021 * _2851) * ((((_3031 * _3163) * _3173) * _3216) + (((_3217 * _3075) * _3065) * (_3073 + (_3074 * ((_2390 * _1222) + 0.0399999991f)))));
        _3268 = (((((((_3232 * (_2844 - _2843)) + _3021) * _3166) * _3031) * _3173) * _3216) + (((((_2988 * _2844) * _3075) * _3217) * _3065) * (_3073 + (_3074 * _3044)))) * _2851;
        _3269 = (((((((_3232 * (_2845 - _2843)) + _3021) * _3169) * _3031) * _3173) * _3216) + (((((_2988 * _2845) * _3075) * _3217) * _3065) * (_3073 + (_3074 * ((_2415 * _1222) + 0.0399999991f))))) * _2851;
    }
    else
    {
        _3264 = 0.0f;
        _3265 = 0.0f;
        _3266 = 0.0f;
        _3267 = 0.0f;
        _3268 = 0.0f;
        _3269 = 0.0f;
    }
    float _3417 = _1864 + _1095;
    if (((_3417 + (-0.833299994f)) + ((1.5f - _3417) * ((_1095 < 0.99000001f) ? 0.0f : 1.0f))) < 0.0f)
    {
        discard;
    }
    float _3430 = max((((((((((_1460 * 0.305577576f) * ((_2080 * (_1632 - _2069)) + _2069)) * _2097) + ((_1541 * _1463) * _1576)) + _2395) + (((((((_2672 * _2308) - _2750) * _2312) + _2750) * _2756) - _2395) * _2174)) + ((_2831 * _2849) * ((((_2837 - _1541) + ((_2840 - _2837) * 0.5f)) * _2846) + _1541))) + _3266) + _3267) + ((((((_1938 * ((_1639 - _1541) + ((_1643 - _1639) * 0.200000003f))) + _1541) * _2033) * _2011) * _2026) * (((min(max(abs(_2024 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1949) + 1.0f)), 0.0f);
    float _3433 = max((((((((((_1461 * 0.305577576f) * ((_2080 * (_1635 - _2071)) + _2071)) * _2097) + ((_1543 * _1465) * _1576)) + _2406) + (((((((_2673 * _2309) - _2752) * _2312) + _2752) * _2756) - _2406) * _2174)) + ((_2833 * _2849) * ((((_2838 - _1543) + ((_2840 - _2838) * 0.5f)) * _2846) + _1543))) + _3265) + _3268) + ((((((_1938 * ((_1641 - _1543) + ((_1643 - _1641) * 0.200000003f))) + _1543) * _2033) * _2011) * _2026) * (((min(max(2.0f - abs(_2024 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1949) + 1.0f)), 0.0f);
    float _3435 = max((((((((((_1462 * 0.305577576f) * ((_2080 * (_1638 - _2073)) + _2073)) * _2097) + ((_1545 * _1466) * _1576)) + _2420) + (((((((_2674 * _2310) - _2754) * _2312) + _2754) * _2756) - _2420) * _2174)) + ((_2835 * _2849) * ((((_2839 - _1545) + ((_2840 - _2839) * 0.5f)) * _2846) + _1545))) + _3264) + _3269) + ((((((_1938 * ((_1642 - _1545) + ((_1643 - _1642) * 0.200000003f))) + _1545) * _2033) * _2011) * _2026) * (((min(max(2.0f - abs(_2024 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1949) + 1.0f)), 0.0f);
    Result.x = min(_3430, 32256.0f);
    Result.y = min(_3433, 32256.0f);
    Result.z = min(_3435, 32256.0f);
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

void CustomDepthPSMain(VertexOutput Input)
{
    clip(PortraitDitherCoverage(Input, BaseColorMap.Sample(anisotropicWrap, Input.uv).a));
}
