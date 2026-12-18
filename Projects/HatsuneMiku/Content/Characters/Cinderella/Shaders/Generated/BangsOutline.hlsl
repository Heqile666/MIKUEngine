// @domain Surface
// @pass CartoonOutline
// @vertexModifier ModifySurfaceVertex
float3 OutlineSettings = float3(10, 0.001, 0.5); // @group("Outline")
// Generated from DXIL. See the material program manifest for stage and resource bindings.
#include "../../../../Shaders/Surfaces/Portrait/PortraitHairParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitSpotParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitHairInputs.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitHairOutlineInputs.hlsli"
#define PORTRAIT_NORMALIZE_BITANGENT 1
#define PORTRAIT_UNMASKED_OUTLINE 1
#include "../../../../Shaders/Surfaces/Portrait/PortraitOutline.hlsli"

// Only the depth draw tests coverage. Color uses the resulting equal depth.
float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    clip(GetHairCoverage(Input));
    SurfaceMask = float4(1, 1, 1, 1);
    return 0;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FPortraitInputs P = GetHairOutlineInputs(Input);
    float4 Result = 0;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _91 = Expanded.x;
    float _92 = Expanded.y;
    float _93 = Expanded.z;
    float _98 = _91 + P.Camera.x;
    float _100 = _92 + P.Camera.y;
    float _102 = _93 + P.Camera.z;
    float _103 = (-0.0f) - _91;
    float _105 = (-0.0f) - _92;
    float _106 = (-0.0f) - _93;
    float _112 = rsqrt(dot(float3(_103, _105, _106), float3(_103, _105, _106)));
    float _117 = P.Projection.w * 0.0f;
    float _132;
    float _133;
    float _134;
    if (!(_117 >= 1.0f))
    {
        float _120 = _112 * _103;
        float _121 = _112 * _105;
        float _122 = _112 * _106;
        _132 = _121;
        _133 = _120;
        _134 = _122;
    }
    else
    {
        float _127 = (-0.0f) - P.ViewForward.x;
        float _129 = (-0.0f) - P.ViewForward.y;
        float _131 = (-0.0f) - P.ViewForward.z;
        _132 = _129;
        _133 = _127;
        _134 = _131;
    }
    float4 _144 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float4 _158 = CoverageMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _160 = _158.y;
    float _169 = ((_160 * 0.200000048f) + 1.29999995f) * P.Model1.y;
    float _179;
    if (!(_169 <= 2.98023295e-08f))
    {
        _179 = exp2(log2(_169) * ((_160 * 1.5f) + 2.5f));
    }
    else
    {
        _179 = 0.0f;
    }
    float _181 = min(max(_179, 0.0f), 1.0f);
    float _188 = ((((-0.5f) - (_181 * 0.099999994f)) * _181) + 1.0f) * _144.x;
    float _195 = ((((-0.706590414f) - (_181 * 0.0529469252f)) * _181) + 1.0f) * _144.y;
    float _202 = ((((-0.986860752f) - (_181 * 0.01313922f)) * _181) + 1.0f) * _144.z;
    float _227 = rsqrt(dot(float3(P.Model2.xyz), float3(P.Model2.xyz)));
    float _228 = P.Model2.x * _227;
    float _229 = P.Model2.y * _227;
    float _230 = P.Model2.z * _227;
    float _234 = rsqrt(dot(float3(P.Model3.xyz), float3(P.Model3.xyz)));
    float _235 = P.Model3.x * _234;
    float _236 = P.Model3.y * _234;
    float _237 = P.Model3.z * _234;
    float _241 = rsqrt(dot(float3(P.Model4.xyz), float3(P.Model4.xyz)));
    float _242 = P.Model4.x * _241;
    float _243 = P.Model4.y * _241;
    float _244 = P.Model4.z * _241;
    float _258 = P.Model2.w + dot(float3(dot(float3(_228, _229, _230), float3(1.0f, 0.0f, 0.0f)), dot(float3(_235, _236, _237), float3(1.0f, 0.0f, 0.0f)), dot(float3(_242, _243, _244), float3(1.0f, 0.0f, 0.0f))), float3(3.0f, 0.0f, 0.0f));
    float _271 = P.Model3.w + dot(float3(dot(float3(_228, _229, _230), float3(0.0f, 1.0f, 0.0f)), dot(float3(_235, _236, _237), float3(0.0f, 1.0f, 0.0f)), dot(float3(_242, _243, _244), float3(0.0f, 1.0f, 0.0f))), float3(3.0f, 0.0f, 0.0f));
    float _284 = P.Model4.w + dot(float3(dot(float3(_228, _229, _230), float3(0.0f, 0.0f, 1.0f)), dot(float3(_235, _236, _237), float3(0.0f, 0.0f, 1.0f)), dot(float3(_242, _243, _244), float3(0.0f, 0.0f, 1.0f))), float3(3.0f, 0.0f, 0.0f));
    float _285 = _98 + 0.0f;
    float _286 = _285 - _258;
    float _287 = _100 + 0.0f;
    float _288 = _287 - _271;
    float _289 = _102 + 0.0f;
    float _290 = _289 - _284;
    float _294 = rsqrt(dot(float3(_286, _288, _290), float3(_286, _288, _290)));
    float _295 = _286 * _294;
    float _296 = _288 * _294;
    float _297 = _290 * _294;
    float _303 = min(max(dot(float3(_295, _296, _297), float3(P.Model3.xyz)), 0.0f), 1.0f) + (-0.200000003f);
    float _305 = _303 / 0.800000012f;
    float _308 = min(max(_305, 0.0f), 1.0f);
    float _313 = min(max(dot(float3(_295, _296, _297), float3(P.Model2.xyz)), 0.0f), 1.0f);
    float _314 = _313 + 2.0f;
    float _316 = _314 / 3.0f;
    float _318 = min(max(_316, 0.0f), 1.0f);
    float _319 = 1.0f - _313;
    float _320 = _319 + 2.0f;
    float _321 = _320 / 3.0f;
    float _323 = min(max(_321, 0.0f), 1.0f);
    float _327 = _258 - P.Camera.x;
    float _328 = (-0.0f) - _327;
    float _330 = _271 - P.Camera.y;
    float _331 = (-0.0f) - _330;
    float _333 = _284 - P.Camera.z;
    float _334 = (-0.0f) - _333;
    float _335 = dot(float3(_328, _331, _334), float3(_133, _132, _134));
    float _341 = _335 * _335;
    float _342 = dot(float3(_328, _331, _334), float3(_328, _331, _334)) - _341;
    float _343 = max(_342, 0.0f);
    float _347 = min(max(_343 * 0.00826446246f, 0.0f), 1.0f);
    float _348 = 4.0f - _343;
    float _352 = _335 + sqrt(max(_348, 0.0f));
    float _353 = _92 * _92;
    float _354 = _91 * _91;
    float _355 = _354 + _353;
    float _356 = _93 * _93;
    float _357 = _355 + _356;
    float _361 = 9.5f - max(sqrt(_357), 9.99999975e-05f);
    float _363 = _352 + _361;
    float _364 = _363 * 0.0500000007f;
    float _367 = min(max(_364, 0.0f), 1.0f);
    float _370 = ((_352 < 0.0f) ? 0.0f : 1.0f) * _367;
    float _371 = _370 * _370;
    float _372 = _98 - P.Model2.w;
    float _373 = _100 - P.Model3.w;
    float _374 = _102 - P.Model4.w;
    float _388 = min(max((sqrt((((_373 * _373) + (_372 * _372)) + (_374 * _374)) * 2.27373675e-13f) * 190650.203f) + (-0.909090996f), 0.0f), 1.0f);
    float _389 = _308 * _318;
    float _390 = _389 * _323;
    float _391 = _390 * _390;
    float _421 = min(max((((((3.0f - (_318 * 2.0f)) * (3.0f - (_308 * 2.0f))) * (3.0f - (_323 * 2.0f))) * _391) * min(max(((3.0f - (_367 * 2.0f)) * (1.0f - ((_347 * _347) * (3.0f - (_347 * 2.0f))))) * _371, 0.0f), 1.0f)) * (1.0f - ((_388 * _388) * (3.0f - (_388 * 2.0f)))), 0.0f), 1.0f) * 0.5f;
    float _426 = (_421 * (0.737909973f - _188)) + _188;
    float _430 = (_421 * (0.502885997f - _195)) + _195;
    float _434 = (_421 * (0.439657003f - _202)) + _202;
    float _442 = 1.0f - (dot(float3(_426, _430, _434), float3(0.300000012f, 0.589999974f, 0.109999999f)) * 0.300000012f);
    float _443 = _426 * _442;
    float _444 = _430 * _442;
    float _445 = _434 * _442;
    float _451 = P.Visibility.z * P.Visibility.z;
    float _452 = P.Visibility.x * P.Visibility.x;
    float _465;
    float _467;
    float _468;
    float _469;
    float _471;
    float _473;
    float _475;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _461 = P.KeyEnergy.x * 0.318309993f;
        float _463 = P.KeyEnergy.y * 0.318309993f;
        float _464 = P.KeyEnergy.z * 0.318309993f;
        _465 = _461;
        _467 = _463;
        _468 = _464;
        _469 = P.KeyDirection.x;
        _471 = P.KeyDirection.y;
        _473 = P.KeyDirection.z;
        _475 = ((_452 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _465 = 1.11408496f;
        _467 = 1.11408496f;
        _468 = 1.11408496f;
        _469 = -0.383022219f;
        _471 = -0.178606197f;
        _473 = 0.906307817f;
        _475 = _452;
    }
    float _476 = min(_475, _451);
    float _477 = _465 * _476;
    float _478 = _467 * _476;
    float _479 = _468 * _476;
    float _480 = dot(float3(_477, _478, _479), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _486 = rsqrt(dot(float3(_469, _471, _473), float3(_469, _471, _473)));
    float _487 = _486 * _469;
    float _488 = _486 * _471;
    float _489 = _486 * _473;
    float _493 = rsqrt(dot(float3(_487, _488, _489), float3(_487, _488, _489)));
    float _494 = _493 * _487;
    float _495 = _493 * _488;
    float _496 = _493 * _489;
    float _497 = dot(float3(_133, _132, _134), float3(_494, _495, _496));
    float _501 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _503 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _509 = 1.0f - dot(1.0f.xx, float2(abs(_501), abs(_503)));
    float _511 = max((-0.0f) - _509, 0.0f);
    float _512 = (-0.0f) - _511;
    float _515 = ((_501 >= 0.0f) ? _512 : _511) + _501;
    float _518 = ((_503 >= 0.0f) ? _512 : _511) + _503;
    float _522 = rsqrt(dot(float3(_515, _518, _509), float3(_515, _518, _509)));
    float _523 = _515 * _522;
    float _524 = _518 * _522;
    float _525 = _522 * _509;
    float _528 = mad(_525, P.Normal.x, mad(_524, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _523 * P.Tangent.x));
    float _531 = mad(_525, P.Normal.y, mad(_524, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _523 * P.Tangent.y));
    float _534 = mad(_525, P.Normal.z, mad(_524, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _523 * P.Tangent.z));
    float _589 = min(max(((((-1.39999998f) - (((min(max(_497, 0.0f), 1.0f) * 0.200000018f) + (-0.099999994f)) * abs(_497))) + ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias()).y) + ((dot(float2(mad(_534, P.ViewRight.z, mad(_531, P.ViewRight.y, P.ViewRight.x * _528)), mad(_534, P.ViewUp.z, mad(_531, P.ViewUp.y, P.ViewUp.x * _528))), float2(mad(_496, P.ViewRight.z, mad(_495, P.ViewRight.y, P.ViewRight.x * _494)), mad(_496, P.ViewUp.z, mad(_495, P.ViewUp.y, P.ViewUp.x * _494)))) + 1.0f) * 0.5f)) * 5.0f, 0.0f), 1.0f);
    float _596 = min(((_589 * _589) * HairOutlineAccessoryVisibility(Input)) * (3.0f - (_589 * 2.0f)) * _451, _475);
    float _600 = _596 * (((_480 - _477) * 0.5f) + _477);
    float _604 = _596 * (((_480 - _478) * 0.5f) + _478);
    float _608 = _596 * (((_480 - _479) * 0.5f) + _479);
    float _610 = max(_600, max(_604, _608));
    float _614 = 0.5f - (_475 * 0.400000006f);
    float _618;
    float _619;
    float _620;
    if (_610 > 1.0f)
    {
        _618 = _604 / _610;
        _619 = _600 / _610;
        _620 = _608 / _610;
    }
    else
    {
        _618 = _604;
        _619 = _600;
        _620 = _608;
    }
    float _621 = _443 * _619;
    float _622 = _444 * _618;
    float _623 = _621 - _443;
    float _624 = _622 - _444;
    float _625 = _614 * _623;
    float _626 = _614 * _624;
    float _627 = _443 + _625;
    float _628 = _444 + _626;
    float _632 = (((_620 * _445) - _445) * _614) + _445;
    bool _633 = _628 < _632;
    float _634 = _633 ? _632 : _628;
    float _635 = _633 ? _628 : _632;
    bool _636 = _627 < _634;
    float _637 = _636 ? _634 : _627;
    float _638 = _636 ? _627 : _634;
    float _640 = _637 - min(_638, _635);
    float _644 = (_640 / (_637 + 1.00000001e-10f)) * 1.20000005f;
    float _649 = _637 * ((_596 * 0.099999994f) + 0.349999994f);
    float _662 = abs((_636 ? (_633 ? 0.666666687f : (-0.333333343f)) : (_633 ? (-1.0f) : 0.0f)) + ((_638 - _635) / ((_640 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_649 * _600) * (((min(max(abs(_662 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _644) + 1.0f);
    Result.y = (_649 * _604) * (((min(max(2.0f - abs(_662 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _644) + 1.0f);
    Result.z = (_649 * _608) * (((min(max(2.0f - abs(_662 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _644) + 1.0f);
    Result.w = 0.0f;
    return GetViewUniforms().linearOutput ? Result : SurfaceOutput(Result.rgb, 1);
}
