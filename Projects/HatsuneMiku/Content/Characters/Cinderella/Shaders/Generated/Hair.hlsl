// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCasterBias.hlsli"
float PhaseSeconds = 0; // @group("Animation") @label("Playback offset (s)")
float CustomTipDissolve = 0; // @group("Hair") @label("Custom depth tip dissolve") @range(0, 1)
// Generated from DXIL. See the material program manifest for stage and resource bindings.
Texture2D GradientMasks; // @default(black)
Texture2D StreakGradient; // @default(black)
Texture2D StripeMasks; // @default(black)
Texture2D StripePattern; // @default(black)
#include "../../../../Shaders/Surfaces/Portrait/PortraitHairParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitSpotParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitHairInputs.hlsli"
float4 StrandProjection = float4(0.001, 0.0018, 0.002, 0.003); // @group("Hair")
#define PORTRAIT_STRAND_DEPTH_MASK 1
Texture2D StrandDepthMask; // @default(black)
#include "../../../../Shaders/Surfaces/Portrait/PortraitStrandDepth.hlsli"

float GetMaterialCoverage(VertexOutput Input)
{
    return GetHairCoverage(Input);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    SurfaceMask = PortraitSurfaceMask(0);
    return HairDepthNormals(Input, FrontFace);
}

void ShadowDepthPSMain(VertexOutput Input)
{
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    if (scenePass.surfaceLayerPass == SurfaceLayerBase)
    {
        return SurfaceOutput(ApplySurfaceFog(Input, EvaluateHairSpots(Input, FrontFace)), 1);
    }
    FPortraitInputs P = GetLitHairInputs(Input, FrontFace);
    P.Animation.z += PhaseSeconds;
    float4 Result = 0;
    float AccessoryVisibility = HairAccessoryVisibility(Input, P);
    float _59 = 1.0f / P.Screen.w;
    float _61 = P.Tangent.z * P.Normal.y;
    float _62 = P.Tangent.y * P.Normal.z;
    float _63 = _61 - _62;
    float _64 = P.Normal.w * _63;
    float _65 = P.Tangent.x * P.Normal.z;
    float _66 = P.Tangent.z * P.Normal.x;
    float _67 = _65 - _66;
    float _68 = P.Normal.w * _67;
    float _69 = P.Tangent.y * P.Normal.x;
    float _70 = P.Tangent.x * P.Normal.y;
    float _71 = _69 - _70;
    float _72 = P.Normal.w * _71;
    float _86 = P.Screen.x * 0.0f;
    float _88 = P.Screen.y * 0.0f;
    float _89 = _88 + _86;
    float _90 = P.Screen.z * 0.0f;
    float _91 = _90 + _89;
    float _96 = _91 + P.RelativePosition.x;
    float _98 = _91 + P.RelativePosition.y;
    float _100 = _91 + P.RelativePosition.z;
    float _101 = _91 + 1.0f;
    float _102 = _96 / _101;
    float _103 = _98 / _101;
    float _104 = _100 / _101;
    float _109 = _102 + P.Camera.x;
    float _111 = _103 + P.Camera.y;
    float _113 = _104 + P.Camera.z;
    float _121 = (-0.0f) - _102;
    float _123 = (-0.0f) - _103;
    float _124 = (-0.0f) - _104;
    float _130 = rsqrt(dot(float3(_121, _123, _124), float3(_121, _123, _124)));
    float _135 = P.Projection.w * 0.0f;
    bool _137 = _135 >= 1.0f;
    float _150;
    float _151;
    float _152;
    if (_137)
    {
        float _142 = (-0.0f) - P.ViewForward.x;
        float _144 = (-0.0f) - P.ViewForward.y;
        float _146 = (-0.0f) - P.ViewForward.z;
        _150 = _144;
        _151 = _142;
        _152 = _146;
    }
    else
    {
        float _147 = _130 * _121;
        float _148 = _130 * _123;
        float _149 = _130 * _124;
        _150 = _148;
        _151 = _147;
        _152 = _149;
    }
    float4 _162 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _167 = _162.x * 2.0f;
    float _169 = _167 + (-1.0f);
    float _171 = _162.y * 2.0f;
    float _172 = _171 + (-1.0f);
    float _176 = 1.0f - dot(float2(_169, _172), float2(_169, _172));
    float _179 = sqrt(min(max(_176, 0.0f), 1.0f));
    float _180 = _169 * 1.5f;
    float _182 = _172 * 1.5f;
    float _186 = rsqrt(dot(float3(_180, _182, _179), float3(_180, _182, _179)));
    float _187 = _180 * _186;
    float _188 = _182 * _186;
    float _189 = _179 * _186;
    float _190 = P.Tangent.x * _187;
    float _191 = _188 * _64;
    float _192 = _191 + _190;
    float _193 = _189 * P.Normal.x;
    float _194 = _193 + _192;
    float _195 = P.Tangent.y * _187;
    float _196 = _188 * _68;
    float _197 = _196 + _195;
    float _198 = _189 * P.Normal.y;
    float _199 = _198 + _197;
    float _200 = P.Tangent.z * _187;
    float _201 = _188 * _72;
    float _202 = _201 + _200;
    float _203 = _189 * P.Normal.z;
    float _204 = _203 + _202;
    float _208 = rsqrt(dot(float3(_194, _199, _204), float3(_194, _199, _204)));
    float _209 = _194 * _208;
    float _210 = _199 * _208;
    float _211 = _204 * _208;
    float4 _220 = CoverageMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _222 = _220.x;
    float _223 = _220.y;
    float _225 = _220.w;
    float _242;
    if (!(_222 <= 2.98023295e-08f))
    {
        _242 = exp2(((sin(P.Animation.z * 20.9439507f) * 0.100000024f) + 1.10000002f) * log2(_222));
    }
    else
    {
        _242 = 0.0f;
    }
    float _248 = P.Visibility.z * P.Visibility.z;
    float _249 = P.Visibility.x * P.Visibility.x;
    float _260;
    float _262;
    float _263;
    float _264;
    float _266;
    float _268;
    float _270;
    float _271;
    float _272;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _258 = P.KeyDirection.w * 0.0f;
        float _259 = _258 + 1.0f;
        _260 = P.KeyEnergy.x;
        _262 = P.KeyEnergy.y;
        _263 = P.KeyEnergy.z;
        _264 = P.KeyDirection.x;
        _266 = P.KeyDirection.y;
        _268 = P.KeyDirection.z;
        _270 = ((_249 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _271 = _259;
        _272 = 2.0f;
    }
    else
    {
        _260 = 3.5f;
        _262 = 3.5f;
        _263 = 3.5f;
        _264 = -0.383022219f;
        _266 = -0.178606197f;
        _268 = 0.906307817f;
        _270 = _249;
        _271 = 1.0f;
        _272 = 1.0f;
    }
    float _273 = 1.0f - _271;
    float _277 = max(min(max(_273, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _281 = P.ViewForward.x * (-0.707106769f);
    float _283 = _281 - _264;
    float _284 = _277 * _283;
    float _285 = _264 + _284;
    float _287 = P.ViewForward.y * (-0.707106769f);
    float _288 = _287 - _266;
    float _289 = _277 * _288;
    float _290 = _266 + _289;
    float _291 = 0.707106769f - _268;
    float _293 = _291 * _277;
    float _294 = _268 + _293;
    float _298 = rsqrt(dot(float3(_285, _290, _294), float3(_285, _290, _294)));
    float _299 = _298 * _285;
    float _300 = _298 * _290;
    float _301 = _294 * _298;
    float _326 = rsqrt(dot(float3(_299, _300, _301), float3(_299, _300, _301)));
    float _327 = _299 * _326;
    float _328 = _300 * _326;
    float _329 = _301 * _326;
    float _330 = dot(float3(_151, _150, _152), float3(_327, _328, _329));
    float4 _340 = ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _353 = ((((min(max(_330, 0.0f), 1.0f) * 0.200000018f) + (-0.099999994f)) * abs(_330)) - _340.y) + 1.39999998f;
    float _355 = _209 - P.Normal.x;
    float _356 = _210 - P.Normal.y;
    float _357 = _211 - P.Normal.z;
    float _367 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _369 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _370 = dot(float3((_355 * 0.5f) + P.Normal.x, (_356 * 0.5f) + P.Normal.y, (_357 * 0.5f) + P.Normal.z), float3(_327, _328, _329));
    float _379 = min(max((((_370 + 1.0f) * 0.5f) - _353) * 5.0f, 0.0f), 1.0f);
    float _384 = (_379 * _379) * (3.0f - (_379 * 2.0f));
    float _389 = 1.0f - min(max(min(max(_384, 0.0f), 1.0f), 0.0f), 1.0f);
    float _395;
    if (!(_389 <= 2.98023295e-08f))
    {
        _395 = exp2(log2(_389) * 10.0f);
    }
    else
    {
        _395 = 0.0f;
    }
    float _397 = min(max(_395, 0.0f), 1.0f);
    float _404 = ((dot(float3(-0.383022219f, -0.178606197f, 0.906307817f), float3(P.Normal.xyz)) + 1.0f) * 0.649999976f) + 0.200000003f;
    float _410;
    if (!(_404 <= 2.98023295e-08f))
    {
        _410 = exp2(log2(_404) * 1.5f);
    }
    else
    {
        _410 = 0.0f;
    }
    float _412 = min(max(_410, 0.0f), 1.0f);
    float _417 = P.Model1.y * 1.5f;
    float _422;
    if (!(_417 <= 2.98023295e-08f))
    {
        _422 = exp2(log2(_417) * 0.5f);
    }
    else
    {
        _422 = 0.0f;
    }
    float _424 = min(max(_422, 0.0f), 1.0f);
    float _425 = _424 * (-0.721421361f);
    float _431 = (_277 * (1.0f - _270)) + _270;
    float _432 = min(_270, _248);
    float _433 = _432 * _260;
    float _434 = _432 * _262;
    float _435 = _432 * _263;
    float _436 = _209 * _210;
    float _437 = _210 * _211;
    float _438 = _211 * _211;
    float _439 = _211 * _209;
    float _442 = (_209 * _209) - (_210 * _210);
    float _457 = _442 * 0.0175211839f;
    float _462 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_436, _437, _438, _439)) + _457) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_209, _210, _211, 1.0f))) * 1.10589826f;
    float _481 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_436, _437, _438, _439)) + (_442 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_209, _210, _211, 1.0f))) * 1.07552326f;
    float _498 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_436, _437, _438, _439)) + _457) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_209, _210, _211, 1.0f))) * 1.20000005f;
    float _504 = P.Model1.y * ((_223 * 0.456940055f) + 1.54154396f);
    float _512;
    if (!(_504 <= 2.98023295e-08f))
    {
        _512 = exp2(log2(_504) * (2.0f - (_223 * 0.558509946f)));
    }
    else
    {
        _512 = 0.0f;
    }
    float _514 = min(max(_512, 0.0f), 1.0f);
    float _518 = P.Model1.y * ((_223 * 0.230000019f) + 1.5f);
    float _527;
    if (!(_518 <= 2.98023295e-08f))
    {
        _527 = exp2(log2(_518) * ((_223 * 9.0f) + 6.0f));
    }
    else
    {
        _527 = 0.0f;
    }
    float _529 = min(max(_527, 0.0f), 1.0f);
    float _531 = (1.5f - _223) * _220.z;
    float _532 = _529 * _531;
    float _557 = GetHairHeightRamp(Input);
    float4 _565 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _577 = P.Model1.y * ((_223 * 0.200000048f) + 1.29999995f);
    float _585;
    if (!(_577 <= 2.98023295e-08f))
    {
        _585 = exp2(log2(_577) * ((_223 * 1.5f) + 2.5f));
    }
    else
    {
        _585 = 0.0f;
    }
    float _587 = min(max(_585, 0.0f), 1.0f);
    float _593 = ((((-0.5f) - (_587 * 0.099999994f)) * _587) + 1.0f) * _565.x;
    float _600 = ((((-0.706590414f) - (_587 * 0.0529469252f)) * _587) + 1.0f) * _565.y;
    float _607 = ((((-0.986860752f) - (_587 * 0.01313922f)) * _587) + 1.0f) * _565.z;
    float _608 = 1.0f - _593;
    float _609 = 1.0f - _600;
    float _610 = 1.0f - _607;
    float _622;
    if (_137)
    {
        _622 = 1.0f / (((P.Screen.z * 0.5f) * _59) + 9.99999994e-09f);
    }
    else
    {
        _622 = _59;
    }
    float _635 = (_277 * (1.0f - _272)) + _272;
    float _636 = _498 * _635;
    float _637 = _462 * _635;
    float _638 = _481 * _635;
    float _645 = 1.0f - dot(float3(_608 * _608, _609 * _609, _610 * _610), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _649 = ((_645 * _645) * 0.449999988f) + 0.550000012f;
    float _651 = _649 * _498;
    float _652 = _649 * _462;
    float _653 = _649 * _481;
    float _655 = max(_651, max(_652, _653));
    float _660;
    float _661;
    float _662;
    if (_655 > 0.0f)
    {
        _660 = _652 / _655;
        _661 = _651 / _655;
        _662 = _653 / _655;
    }
    else
    {
        _660 = _652;
        _661 = _651;
        _662 = _653;
    }
    float _663 = _661 * _661;
    float _664 = _660 * _660;
    float _665 = _662 * _662;
    float4 _673 = GradientMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _675 = _673.x;
    float _680 = (_673.w * 0.5f) + 0.5f;
    float _682 = min(_680, (min(max((_622 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f);
    float _686 = (((_682 * _682) + (-1.0f)) * 0.5f) + 1.0f;
    float _730;
    float _731;
    float _732;
    if (_686 < 1.0f)
    {
        _730 = max(_686, (((_663 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_663 * 4.79510021f)) + (_686 * ((_663 * 2.04040003f) + (-0.332399994f)))) * _686)) * _686);
        _731 = max(_686, (((_664 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_664 * 4.79510021f)) + (_686 * ((_664 * 2.04040003f) + (-0.332399994f)))) * _686)) * _686);
        _732 = max(_686, (((_665 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_665 * 4.79510021f)) + (_686 * ((_665 * 2.04040003f) + (-0.332399994f)))) * _686)) * _686);
    }
    else
    {
        _730 = _686;
        _731 = _686;
        _732 = _686;
    }
    float _733 = _730 * _651;
    float _734 = _731 * _652;
    float _735 = _732 * _653;
    float _738 = ((_733 - _433) * _277) + _433;
    float _741 = ((_734 - _434) * _277) + _434;
    float _744 = ((_735 - _435) * _277) + _435;
    float _745 = _738 * 0.318319261f;
    float _747 = _741 * 0.318319261f;
    float _748 = _744 * 0.318319261f;
    float _749 = dot(float3(_745, _747, _748), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _755 = rsqrt(dot(float3(P.Model2.xyz), float3(P.Model2.xyz)));
    float _756 = P.Model2.x * _755;
    float _757 = P.Model2.y * _755;
    float _758 = P.Model2.z * _755;
    float _765 = rsqrt(dot(float3(P.Model3.xyz), float3(P.Model3.xyz)));
    float _766 = P.Model3.x * _765;
    float _767 = P.Model3.y * _765;
    float _768 = P.Model3.z * _765;
    float _775 = rsqrt(dot(float3(P.Model4.xyz), float3(P.Model4.xyz)));
    float _776 = P.Model4.x * _775;
    float _777 = P.Model4.y * _775;
    float _778 = P.Model4.z * _775;
    float _801 = dot(float3(dot(float3(_756, _757, _758), float3(1.0f, 0.0f, 0.0f)), dot(float3(_766, _767, _768), float3(1.0f, 0.0f, 0.0f)), dot(float3(_776, _777, _778), float3(1.0f, 0.0f, 0.0f))), float3(10.0f, 0.0f, 0.0f));
    float _804 = (_109 - P.Model2.w) - _801;
    float _806 = dot(float3(dot(float3(_756, _757, _758), float3(0.0f, 1.0f, 0.0f)), dot(float3(_766, _767, _768), float3(0.0f, 1.0f, 0.0f)), dot(float3(_776, _777, _778), float3(0.0f, 1.0f, 0.0f))), float3(10.0f, 0.0f, 0.0f));
    float _809 = (_111 - P.Model3.w) - _806;
    float _811 = dot(float3(dot(float3(_756, _757, _758), float3(0.0f, 0.0f, 1.0f)), dot(float3(_766, _767, _768), float3(0.0f, 0.0f, 1.0f)), dot(float3(_776, _777, _778), float3(0.0f, 0.0f, 1.0f))), float3(10.0f, 0.0f, 0.0f));
    float _814 = (_113 - P.Model4.w) - _811;
    float _823 = rsqrt((((_809 * _809) + (_804 * _804)) + (_814 * _814)) * 2.27373675e-13f) * 4.76837158e-07f;
    float4 _832 = LayerMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _834 = _832.x;
    float _835 = _832.y;
    float _836 = _832.z;
    float _838 = _836 + _835;
    float _842 = (_838 * ((_823 * _804) - P.Normal.x)) + P.Normal.x;
    float _846 = (_838 * ((_823 * _809) - P.Normal.y)) + P.Normal.y;
    float _850 = (_838 * ((_823 * _814) - P.Normal.z)) + P.Normal.z;
    float _859 = min(max((((dot(float3(_327, _328, _329), float3(_842, _846, _850)) + 1.0f) * 0.5f) - _353) * 5.0f, 0.0f), 1.0f);
    float _866 = (_277 * (1.0f - _248)) + _248;
    float _873 = min((_859 * _859) * (3.0f - (_859 * 2.0f)), AccessoryVisibility) * min(_431, _866);
    float _874 = P.Weights.x * P.Weights.x;
    float _880 = 1.0f - dot(1.0f.xx, float2(abs(_367), abs(_369)));
    float _882 = max((-0.0f) - _880, 0.0f);
    float _883 = (-0.0f) - _882;
    float _886 = ((_367 >= 0.0f) ? _883 : _882) + _367;
    float _889 = ((_369 >= 0.0f) ? _883 : _882) + _369;
    float _893 = rsqrt(dot(float3(_886, _889, _880), float3(_886, _889, _880)));
    float _894 = _886 * _893;
    float _895 = _889 * _893;
    float _896 = _893 * _880;
    float _899 = mad(_896, P.Normal.x, mad(_895, _64, _894 * P.Tangent.x));
    float _902 = mad(_896, P.Normal.y, mad(_895, _68, _894 * P.Tangent.y));
    float _905 = mad(_896, P.Normal.z, mad(_895, _72, _894 * P.Tangent.z));
    float _908 = 1.0f - abs(mad(_905, -0.0f, _902));
    float _909 = _908 * _908;
    float _910 = _909 * _909;
    float _917 = (1.29999995f - ((_838 * 0.599999964f) * (1.0f - (_910 * _910)))) * 2.0f;
    float _921 = (-0.0f) - P.ViewForward.x;
    float _923 = (-0.0f) - P.ViewForward.y;
    float _925 = (-0.0f) - P.ViewForward.z;
    float _929 = rsqrt(dot(float3(_921, _923, _925), float3(_921, _923, _925)));
    float _930 = _929 * _921;
    float _931 = _929 * _923;
    float _932 = _929 * _925;
    float _940 = min(max((dot(float3(_930, _931, _932), float3(_327, _328, _329)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _944 = (_940 * _940) * (3.0f - (_940 * 2.0f));
    float _964 = ((1.29999995f - (((1.0f - (_874 * _874)) * 0.899999976f) * ((_838 * 0.800000012f) + 0.200000003f))) * 0.200000003f) * ((((((_944 * (1.0f - _917)) + _917) * 0.699999988f) + (-0.699999988f)) * _873) + 0.699999988f);
    float _993 = (((((P.Projection.z / _622) * mad(_905, P.ViewRight.z, mad(_902, P.ViewRight.y, P.ViewRight.x * _899))) * P.Viewport.x) * P.Viewport.z) * _964) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _1000 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _1014 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _1000.x;
    float _1015 = _1014 * 0.166649997f;
    float _1067 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_993 * 0.200000003f)) + ((_993 * 1.20000005f) * _1015), (((((((0.200000003f - (_1014 * 0.199980006f)) * _964) * mad(_905, P.ViewUp.z, mad(_902, P.ViewUp.y, P.ViewUp.x * _899))) * (P.Projection.w / _622)) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)) + (P.Viewport.w * P.Screen.y))).x * 0.5f) + 9.99999994e-09f)) - _622;
    float _1072 = max(max((_1067 < 1.5f) ? 0.0f : 1.0f, _944), 1.0f) * _873;
    bool _1073 = _600 < _607;
    float _1074 = _1073 ? _607 : _600;
    float _1075 = _1073 ? _600 : _607;
    bool _1076 = _593 < _1074;
    float _1077 = _1076 ? _1074 : _593;
    float _1078 = _1076 ? _593 : _1074;
    float _1080 = _1077 - min(_1078, _1075);
    float _1084 = (_1080 / (_1077 + 1.00000001e-10f)) * 0.699999988f;
    float _1102 = min(max((min(max(1.0f - dot(float3((_355 * 0.300000012f) + P.Normal.x, (_356 * 0.300000012f) + P.Normal.y, (_357 * 0.300000012f) + P.Normal.z), float3(_151, _150, _152)), 0.0f), 1.0f) + (-0.350000024f)) * 1.66666663f, 0.0f), 1.0f);
    float _1106 = P.Center.x - P.Camera.x;
    float _1108 = P.Center.y - P.Camera.y;
    float _1110 = P.Center.z - P.Camera.z;
    float _1153 = (((((_1072 * (0.600000024f - (_944 * 0.400000006f))) + 1.0f) * (((_1077 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_1102 * _1102) * 0.600000024f) * (3.0f - (_1102 * 2.0f)), (_1067 < 10.0f) ? 0.0f : 1.0f)) * (1.0f - ((_944 * 0.399999976f) * ((dot(float3(P.Model3.xyz), float3(_930, _931, _932)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_1108 * _1108) + (_1106 * _1106)) + (_1110 * _1110)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _1165 = abs(((_1078 - _1075) / ((_1080 * 6.0f) + 1.00000001e-10f)) + (_1076 ? (_1073 ? 0.666666687f : (-0.333333343f)) : (_1073 ? (-1.0f) : 0.0f))) * 6.0f;
    float _1172 = ((((_557 * _557) * 0.600000024f) * (3.0f - (_557 * 2.0f))) + 0.400000006f) * _340.x;
    float _1186 = dot(float3(((_733 - _260) * _277) + _260, ((_734 - _262) * _277) + _262, ((_735 - _263) * _277) + _263), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1190 = max(_636, max(_637, _638));
    float _1195;
    float _1196;
    float _1197;
    if (_1190 > 0.0f)
    {
        _1195 = _637 / _1190;
        _1196 = _636 / _1190;
        _1197 = _638 / _1190;
    }
    else
    {
        _1195 = _637;
        _1196 = _636;
        _1197 = _638;
    }
    float _1207 = min(max(((dot(float3(_636, _637, _638), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _1186)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _1186;
    float _1211 = ((_593 * 0.159154996f) * _1196) * _1207;
    float _1214 = ((_600 * 0.159154996f) * _1195) * _1207;
    float _1217 = ((_607 * 0.159154996f) * _1197) * _1207;
    float _1218 = _738 * 1.35000002f;
    float _1220 = _741 * 1.35000002f;
    float _1221 = _744 * 1.35000002f;
    float _1223 = (_384 * _866) * AccessoryVisibility;
    float _1229 = min(max((_370 * 1.56249976f) + (-0.437499881f), 0.0f), 1.0f);
    float _1236 = ((((_1229 * _1229) * 0.5f) * (3.0f - (_1229 * 2.0f))) + 0.5f) * _1223;
    float _1237 = min(_431, _1236);
    float _1247 = 1.0f - (min(1.0f - min(max(dot(float3(_327, _328, _329), float3(_151, _150, _152)), 0.0f), 1.0f), 1.0f) * 0.185000002f);
    float _1253 = (((_1223 * (1.0f - AccessoryVisibility)) + AccessoryVisibility) * 0.199999988f) + 0.800000012f;
    float _1262 = ((((((_1218 * (_593 * 0.318309993f)) * _1236) - _1211) * _1237) + _1211) * _1247) + ((_593 * _636) * _1253);
    float _1271 = ((((((_1220 * (_600 * 0.318309993f)) * _1236) - _1214) * _1237) + _1214) * _1247) + ((_600 * _637) * _1253);
    float _1280 = ((((((_1221 * (_607 * 0.318309993f)) * _1236) - _1217) * _1237) + _1217) * _1247) + ((_607 * _638) * _1253);
    float _1283 = min(max(_738, 0.0f), 1.0f) * 0.318309963f;
    float _1287 = min(max(_741, 0.0f), 1.0f) * 0.318309963f;
    float _1290 = min(max(_744, 0.0f), 1.0f) * 0.318309963f;
    float _1291 = dot(float3(_1283, _1287, _1290), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1297 = 1.0f - dot(float3(_593, _600, _607), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1298 = _1297 * _1297;
    float _1300 = (_1298 * _1298) * 0.0500000007f;
    float _1318 = ((_1300 * ((_1283 - _636) + ((_1291 - _1283) * 0.800000012f))) + _636) * 2.0f;
    float _1320 = ((_1300 * ((_1287 - _637) + ((_1291 - _1287) * 0.800000012f))) + _637) * 2.0f;
    float _1322 = ((_1300 * ((_1290 - _638) + ((_1291 - _1290) * 0.800000012f))) + _638) * 2.0f;
    float _1323 = dot(float3(_1318, _1320, _1322), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1328 = ((_1323 - _1318) * 0.5f) + _1318;
    float _1331 = ((_1323 - _1320) * 0.5f) + _1320;
    float _1334 = ((_1323 - _1322) * 0.5f) + _1322;
    float _1335 = dot(float3(_1218, _1220, _1221), float3(0.298999995f, 0.578000009f, 0.114f));
    float _1345 = (_431 * 0.200000018f) + 0.400000006f;
    float _1347 = (_1345 * (_1218 - _1335)) + _1335;
    float _1349 = (_1345 * (_1220 - _1335)) + _1335;
    float _1351 = (_1345 * (_1221 - _1335)) + _1335;
    float _1362 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_1328, _1331, _1334)) / max(dot(float3(_1347, _1349, _1351), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _1369 = rsqrt(dot(float3(P.Normal.xyz), float3(P.Normal.xyz)));
    float _1370 = P.Normal.x * _1369;
    float _1371 = P.Normal.y * _1369;
    float _1372 = P.Normal.z * _1369;
    float _1373 = P.Tangent.z * _1371;
    float _1374 = P.Tangent.y * _1372;
    float _1375 = _1373 - _1374;
    float _1376 = P.Tangent.x * _1372;
    float _1377 = P.Tangent.z * _1370;
    float _1378 = _1376 - _1377;
    float _1379 = P.Tangent.y * _1370;
    float _1380 = P.Tangent.x * _1371;
    float _1381 = _1379 - _1380;
    float _1382 = _835 * 0.0f;
    float _1383 = _1382 + (-0.699999988f);
    float _1384 = _355 * 0.0f;
    float _1385 = P.Normal.x + _1384;
    float _1386 = _1385 * _1383;
    float _1387 = _1386 + _1375;
    float _1388 = _356 * 0.0f;
    float _1389 = P.Normal.y + _1388;
    float _1390 = _1389 * _1383;
    float _1391 = _1390 + _1378;
    float _1392 = _357 * 0.0f;
    float _1393 = P.Normal.z + _1392;
    float _1394 = _1393 * _1383;
    float _1395 = _1394 + _1381;
    float _1399 = rsqrt(dot(float3(_1387, _1391, _1395), float3(_1387, _1391, _1395)));
    float _1400 = _836 * 0.199999988f;
    float _1401 = 0.5f - _1400;
    float _1402 = _327 * _1401;
    float _1403 = _151 + _1402;
    float _1404 = _836 * 0.200000018f;
    float _1405 = 0.300000012f - _1404;
    float _1406 = _328 * _1405;
    float _1407 = _150 + _1406;
    float _1408 = _329 * _1401;
    float _1409 = _152 + _1408;
    float _1410 = _151 + _327;
    float _1411 = _150 + _328;
    float _1412 = _152 + _329;
    float _1416 = rsqrt(dot(float3(_1410, _1411, _1412), float3(_1410, _1411, _1412)));
    float _1417 = _1410 * _1416;
    float _1418 = _1417 - _1403;
    float _1419 = _1382 * _1418;
    float _1420 = _1403 + _1419;
    float _1421 = _1411 * _1416;
    float _1422 = _1421 - _1407;
    float _1423 = _1382 * _1422;
    float _1424 = _1407 + _1423;
    float _1425 = _1412 * _1416;
    float _1426 = _1425 - _1409;
    float _1427 = _1382 * _1426;
    float _1428 = _1409 + _1427;
    float _1429 = dot(float3(P.Model2.xyz), float3(_1420, _1424, _1428));
    float _1433 = max(_1429, 0.0f) - _1429;
    float _1434 = P.Model2.x * _1433;
    float _1435 = _1434 + _1420;
    float _1436 = P.Model2.y * _1433;
    float _1437 = _1436 + _1424;
    float _1438 = P.Model2.z * _1433;
    float _1439 = _1438 + _1428;
    float _1443 = rsqrt(dot(float3(_1435, _1437, _1439), float3(_1435, _1437, _1439)));
    float _1444 = _1443 * _1435;
    float _1445 = _1443 * _1437;
    float _1446 = _1443 * _1439;
    float _1447 = _1399 * _1387;
    float _1448 = _1399 * _1391;
    float _1449 = _1399 * _1395;
    float _1450 = dot(float3(_1447, _1448, _1449), float3(_1444, _1445, _1446));
    float _1453 = _1450 * _1450;
    float _1454 = 1.0f - _1453;
    float _1455 = _1450 + 1.0f;
    float _1457 = min(max(_1455, 0.0f), 1.0f);
    float _1459 = _1457 * sqrt(_1454);
    float _1460 = _1459 * _1459;
    float _1468 = min(max(((_1460 * (3.0f - (_1457 * 2.0f))) + (-0.5f)) * 1.25000012f, 0.0f), 1.0f);
    float _1470 = _1236 * (1.0f - _277);
    float _1475 = min(max(dot(float3(_842, _846, _850), float3(_151, _150, _152)), 0.0f), 1.0f);
    float _1479 = min(max(_1475 + (-0.199999988f), 0.0f), 1.0f);
    float _1483 = (_1479 * _1479) * (3.0f - (_1479 * 2.0f));
    float _1491 = min(max((((_1468 * _1468) * _673.y) * (3.0f - (_1468 * 2.0f))) * _1483, 0.0f), 1.0f);
    float _1494 = ((_1262 * (-0.199999988f)) * _1491) + _1262;
    float _1498 = ((_1271 * (-0.327291012f)) * _1491) + _1271;
    float _1502 = ((_1280 * (-0.362498999f)) * _1491) + _1280;
    float _1506 = P.UVPair.x * 5.69999981f;
    float _1508 = _1506 + 0.0f;
    float _1510 = P.UVPair.y + 0.0f;
    float4 _1514 = StripeMasks.SampleBias(anisotropicWrap, float2(_1508, _1510), MaterialMipBias());
    float _1518 = _1514.z * 2.0f;
    float _1519 = _1518 + (-1.0f);
    float _1520 = _1514.w * 2.0f;
    float _1521 = _1520 + (-1.0f);
    float _1525 = P.UVPair.x * 5.30000019f;
    float _1527 = _1525 + 0.0f;
    float _1529 = P.UVPair.y + 0.0f;
    float4 _1533 = StripeMasks.SampleBias(anisotropicWrap, float2(_1527, _1529), MaterialMipBias());
    float _1537 = _1533.x * 2.0f;
    float _1538 = _1537 + (-1.0f);
    float _1539 = _1538 * 4.0f;
    float _1541 = _1533.y * 2.0f;
    float _1542 = _1541 + (-1.0f);
    float _1543 = _1542 * 4.0f;
    float _1544 = P.Normal.x * 2.0f;
    float _1545 = P.Normal.y * 2.0f;
    float _1546 = P.Normal.z * 2.0f;
    float _1547 = P.Tangent.x * _1539;
    float _1548 = _1543 * _64;
    float _1549 = _1548 + _1547;
    float _1550 = P.Tangent.x * _1519;
    float _1551 = _1521 * _64;
    float _1552 = _1551 + _1550;
    float _1553 = _1549 + _1552;
    float _1554 = _1544 + _1553;
    float _1555 = _1554 * 0.5f;
    float _1556 = P.Tangent.y * _1539;
    float _1557 = _1543 * _68;
    float _1558 = _1557 + _1556;
    float _1559 = P.Tangent.y * _1519;
    float _1560 = _1521 * _68;
    float _1561 = _1560 + _1559;
    float _1562 = _1558 + _1561;
    float _1563 = _1545 + _1562;
    float _1564 = _1563 * 0.5f;
    float _1565 = P.Tangent.z * _1539;
    float _1566 = _1543 * _72;
    float _1567 = _1566 + _1565;
    float _1568 = P.Tangent.z * _1519;
    float _1569 = _1521 * _72;
    float _1570 = _1569 + _1568;
    float _1571 = _1567 + _1570;
    float _1572 = _1546 + _1571;
    float _1573 = _1572 * 0.5f;
    float _1577 = rsqrt(dot(float3(_1555, _1564, _1573), float3(_1555, _1564, _1573)));
    float _1578 = _1555 * _1577;
    float _1579 = _1564 * _1577;
    float _1580 = _1577 * _1573;
    float _1581 = P.Tangent.z * _1579;
    float _1582 = P.Tangent.y * _1580;
    float _1583 = _1581 - _1582;
    float _1584 = P.Tangent.x * _1580;
    float _1585 = P.Tangent.z * _1578;
    float _1586 = _1584 - _1585;
    float _1587 = P.Tangent.y * _1578;
    float _1588 = P.Tangent.x * _1579;
    float _1589 = _1587 - _1588;
    float _1590 = _1519 + _1539;
    float _1591 = _1590 * 0.5f;
    float _1592 = _1521 + _1543;
    float _1593 = _1592 * 0.5f;
    float _1594 = _109 + 0.0f;
    float _1595 = _1594 - P.Model2.w;
    float _1596 = _1595 - _801;
    float _1597 = _111 + 0.0f;
    float _1598 = _1597 - P.Model3.w;
    float _1599 = _1598 - _806;
    float _1600 = _113 + 0.0f;
    float _1601 = _1600 - P.Model4.w;
    float _1602 = _1601 - _811;
    float _1606 = rsqrt(dot(float3(_1596, _1599, _1602), float3(_1596, _1599, _1602)));
    float _1607 = _1596 * _1606;
    float _1608 = _1599 * _1606;
    float _1609 = _1602 * _1606;
    float _1610 = P.Model2.z * _1608;
    float _1611 = P.Model2.y * _1609;
    float _1612 = _1610 - _1611;
    float _1613 = P.Model2.x * _1609;
    float _1614 = P.Model2.z * _1607;
    float _1615 = _1613 - _1614;
    float _1616 = P.Model2.y * _1607;
    float _1617 = P.Model2.x * _1608;
    float _1618 = _1616 - _1617;
    float _1619 = _1608 * _1618;
    float _1620 = _1609 * _1615;
    float _1621 = _1619 - _1620;
    float _1622 = _1609 * _1612;
    float _1623 = _1607 * _1618;
    float _1624 = _1622 - _1623;
    float _1625 = _1607 * _1615;
    float _1626 = _1608 * _1612;
    float _1627 = _1625 - _1626;
    float _1628 = _1591 * _1612;
    float _1629 = _1607 + _1628;
    float _1630 = _1593 * _1621;
    float _1631 = _1629 + _1630;
    float _1632 = _1591 * _1615;
    float _1633 = _1608 + _1632;
    float _1634 = _1593 * _1624;
    float _1635 = _1633 + _1634;
    float _1636 = _1591 * _1618;
    float _1637 = _1609 + _1636;
    float _1638 = _1593 * _1627;
    float _1639 = _1637 + _1638;
    float _1640 = _1631 * _1631;
    float _1641 = _1635 * _1635;
    float _1642 = _1640 + _1641;
    float _1643 = _1639 * _1639;
    float _1644 = _1643 + _1642;
    float _1645 = _1644 * 2.27373675e-13f;
    float _1647 = rsqrt(_1645) * 4.76837158e-07f;
    float _1648 = _1647 * _1631;
    float _1649 = _1647 * _1635;
    float _1650 = _1647 * _1639;
    float _1651 = _838 - _835;
    float _1652 = _1651 * 0.5f;
    float _1653 = _1607 - P.Normal.x;
    float _1654 = _1608 - P.Normal.y;
    float _1655 = _1609 - P.Normal.z;
    float _1656 = _1652 * _1653;
    float _1657 = P.Normal.x + _1656;
    float _1658 = _1652 * _1654;
    float _1659 = P.Normal.y + _1658;
    float _1660 = _1652 * _1655;
    float _1661 = P.Normal.z + _1660;
    float _1662 = _1382 + 0.0f;
    float _1663 = _1662 * _1657;
    float _1664 = _1583 + _1663;
    float _1665 = (-0.0f) - _1583;
    float _1666 = _1615 * _1650;
    float _1667 = _1665 - _1666;
    float _1668 = _1618 * _1649;
    float _1669 = _1668 + _1667;
    float _1670 = _1652 * _1669;
    float _1671 = _1664 + _1670;
    float _1672 = _1662 * _1659;
    float _1673 = _1586 + _1672;
    float _1674 = (-0.0f) - _1586;
    float _1675 = _1618 * _1648;
    float _1676 = _1674 - _1675;
    float _1677 = _1612 * _1650;
    float _1678 = _1677 + _1676;
    float _1679 = _1652 * _1678;
    float _1680 = _1673 + _1679;
    float _1681 = _1662 * _1661;
    float _1682 = _1589 + _1681;
    float _1683 = (-0.0f) - _1589;
    float _1684 = _1612 * _1649;
    float _1685 = _1683 - _1684;
    float _1686 = _1615 * _1648;
    float _1687 = _1686 + _1685;
    float _1688 = _1652 * _1687;
    float _1689 = _1682 + _1688;
    float _1693 = rsqrt(dot(float3(_1671, _1680, _1689), float3(_1671, _1680, _1689)));
    float _1694 = _1693 * _1671;
    float _1695 = _1693 * _1680;
    float _1696 = _1693 * _1689;
    float _1697 = dot(float3(_1694, _1695, _1696), float3(_1444, _1445, _1446));
    float _1700 = _1697 * _1697;
    float _1701 = 1.0f - _1700;
    float _1702 = _1697 + 1.0f;
    float _1704 = min(max(_1702, 0.0f), 1.0f);
    float _1716 = (_1704 * 0.884194076f) * exp2(log2(max(abs(min(max(_1701, 0.0f), 1.0f)), 1.1920929e-07f)) * 1.77777767f);
    float _1720 = min(max(_1475 * 1.02040815f, 0.0f), 1.0f);
    float _1728 = ((max(0.0f, (_1720 * _1720) * (3.0f - (_1720 * 2.0f))) + (-1.0f)) * _836) + 1.0f;
    float _1729 = 1.0f - _832.w;
    float _1733 = (0.600000024f - (_1729 * 0.540000021f)) * _1728;
    float _1734 = sqrt(_1701);
    float _1735 = _1704 * _1734;
    float _1736 = _1735 * _1735;
    float _1743 = ((_1734 * (3.0f - (_1704 * 2.0f))) * _1736) + (-1.0f);
    float _1749 = min(max((_1743 + ((_1728 * 0.200000003f) * _1733)) / (_1728 * 0.0599999987f), 0.0f), 1.0f);
    float _1755 = min(max((_1749 * _1749) * (3.0f - (_1749 * 2.0f)), 0.0f), 1.0f);
    float _1763 = min(max((_1743 + _1733) / ((1.39999998f - (_1729 * 1.25999999f)) * _1728), 0.0f), 1.0f);
    float _1767 = min(max((_1755 * 0.300000012f) + 0.699999988f, 0.0f), 1.0f);
    float _1775 = dot(float3(min(_738 * 0.429718465f, 1.0f), min(_741 * 0.429718465f, 1.0f), min(_744 * 0.429718465f, 1.0f)), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1778 = _1483 * _834;
    float _1790 = min(max((((_1763 * _1763) * _1778) * (3.0f - (_1763 * 2.0f))) * ((((1.0f - _1767) * _1470) * _1775) + _1767), 0.0f), 1.0f);
    float _1793 = (((_1347 * _1362) - _1328) * _1236) + _1328;
    float _1796 = (((_1349 * _1362) - _1331) * _1236) + _1331;
    float _1799 = (((_1351 * _1362) - _1334) * _1236) + _1334;
    float _1808 = (_1790 * (((_1716 * _1793) * ((_1755 * 0.287500024f) + 0.3125f)) - _1494)) + _1494;
    float _1817 = (_1790 * (((_1716 * _1796) * ((_1755 * 0.315286011f) + 0.206126004f)) - _1498)) + _1498;
    float _1826 = (_1790 * (((_1716 * _1799) * ((_1755 * 0.305858016f) + 0.166015998f)) - _1502)) + _1502;
    float _1830 = P.UVPair.x + 0.0f;
    float _1832 = P.UVPair.y + 0.0f;
    float4 _1836 = StripeMasks.SampleBias(anisotropicWrap, float2(_1830, _1832), MaterialMipBias());
    float _1840 = _1836.z * 2.0f;
    float _1841 = _1840 + (-1.0f);
    float _1842 = _1836.w * 2.0f;
    float _1843 = _1842 + (-1.0f);
    float _1847 = P.UVPair.x * 5.0f;
    float _1848 = _1847 + 0.0f;
    float _1850 = P.UVPair.y + 0.0f;
    float4 _1854 = StripeMasks.SampleBias(anisotropicWrap, float2(_1848, _1850), MaterialMipBias());
    float _1858 = _1854.x * 2.0f;
    float _1859 = _1858 + (-1.0f);
    float _1860 = _1854.y * 2.0f;
    float _1861 = _1860 + (-1.0f);
    float _1862 = P.Tangent.x * _1859;
    float _1863 = _1861 * _64;
    float _1864 = _1863 + _1862;
    float _1865 = P.Tangent.x * _1841;
    float _1866 = _1843 * _64;
    float _1867 = _1866 + _1865;
    float _1868 = _1864 + _1867;
    float _1869 = _1544 + _1868;
    float _1870 = _1869 * 0.5f;
    float _1871 = P.Tangent.y * _1859;
    float _1872 = _1861 * _68;
    float _1873 = _1872 + _1871;
    float _1874 = P.Tangent.y * _1841;
    float _1875 = _1843 * _68;
    float _1876 = _1875 + _1874;
    float _1877 = _1873 + _1876;
    float _1878 = _1545 + _1877;
    float _1879 = _1878 * 0.5f;
    float _1880 = P.Tangent.z * _1859;
    float _1881 = _1861 * _72;
    float _1882 = _1881 + _1880;
    float _1883 = P.Tangent.z * _1841;
    float _1884 = _1843 * _72;
    float _1885 = _1884 + _1883;
    float _1886 = _1882 + _1885;
    float _1887 = _1546 + _1886;
    float _1888 = _1887 * 0.5f;
    float _1892 = rsqrt(dot(float3(_1870, _1879, _1888), float3(_1870, _1879, _1888)));
    float _1893 = _1870 * _1892;
    float _1894 = _1879 * _1892;
    float _1895 = _1892 * _1888;
    float _1896 = P.Tangent.z * _1894;
    float _1897 = P.Tangent.y * _1895;
    float _1898 = _1896 - _1897;
    float _1899 = P.Tangent.x * _1895;
    float _1900 = P.Tangent.z * _1893;
    float _1901 = _1899 - _1900;
    float _1902 = P.Tangent.y * _1893;
    float _1903 = P.Tangent.x * _1894;
    float _1904 = _1902 - _1903;
    float _1905 = _1841 + _1859;
    float _1906 = _1905 * 0.5f;
    float _1907 = _1843 + _1861;
    float _1908 = _1907 * 0.5f;
    float _1909 = _1621 * _1908;
    float _1910 = _1607 + _1909;
    float _1911 = _1612 * _1906;
    float _1912 = _1911 + _1910;
    float _1913 = _1624 * _1908;
    float _1914 = _1608 + _1913;
    float _1915 = _1615 * _1906;
    float _1916 = _1915 + _1914;
    float _1917 = _1627 * _1908;
    float _1918 = _1609 + _1917;
    float _1919 = _1618 * _1906;
    float _1920 = _1919 + _1918;
    float _1921 = _1912 * _1912;
    float _1922 = _1916 * _1916;
    float _1923 = _1921 + _1922;
    float _1924 = _1920 * _1920;
    float _1925 = _1924 + _1923;
    float _1926 = _1925 * 2.27373675e-13f;
    float _1928 = rsqrt(_1926) * 4.76837158e-07f;
    float _1929 = _1912 * _1928;
    float _1930 = _1916 * _1928;
    float _1931 = _1920 * _1928;
    float _1932 = _1382 + (-0.600000024f);
    float _1934 = (-0.0f) - _1898;
    float _1935 = _1615 * _1931;
    float _1936 = _1934 - _1935;
    float _1937 = _1618 * _1930;
    float _1938 = _1937 + _1936;
    float _1939 = _1652 * _1938;
    float _1940 = _1898 + _1939;
    float _1941 = _1932 * _1657;
    float _1942 = _1941 + _1940;
    float _1943 = (-0.0f) - _1901;
    float _1944 = _1618 * _1929;
    float _1945 = _1943 - _1944;
    float _1946 = _1612 * _1931;
    float _1947 = _1946 + _1945;
    float _1948 = _1652 * _1947;
    float _1949 = _1901 + _1948;
    float _1950 = _1932 * _1659;
    float _1951 = _1950 + _1949;
    float _1952 = (-0.0f) - _1904;
    float _1953 = _1612 * _1930;
    float _1954 = _1952 - _1953;
    float _1955 = _1615 * _1929;
    float _1956 = _1955 + _1954;
    float _1957 = _1652 * _1956;
    float _1958 = _1904 + _1957;
    float _1959 = _1932 * _1661;
    float _1960 = _1959 + _1958;
    float _1964 = rsqrt(dot(float3(_1942, _1951, _1960), float3(_1942, _1951, _1960)));
    float _1965 = _1964 * _1942;
    float _1966 = _1964 * _1951;
    float _1967 = _1964 * _1960;
    float _1968 = dot(float3(_1965, _1966, _1967), float3(_1444, _1445, _1446));
    float _1971 = _1968 * _1968;
    float _1972 = 1.0f - _1971;
    float _1973 = _1968 + 1.0f;
    float _1975 = min(max(_1973, 0.0f), 1.0f);
    float _1986 = (_1975 * 1.05226398f) * exp2(log2(max(abs(min(max(_1972, 0.0f), 1.0f)), 1.1920929e-07f)) * 2.30578494f);
    float _1987 = sqrt(_1972);
    float _1988 = _1975 * _1987;
    float _1989 = _1988 * _1988;
    float _2005 = min(max((((-0.987349987f) - (_1729 * 0.0103500001f)) + ((_1987 * (3.0f - (_1975 * 2.0f))) * _1989)) / (0.0192499999f - (_1729 * 0.0157500003f)), 0.0f), 1.0f);
    float _2013 = min(max(((_2005 * _2005) * (_1483 * _673.z)) * (3.0f - (_2005 * 2.0f)), 0.0f), 1.0f);
    float _2018 = (_2013 * (((_1793 * 0.5f) * _1986) - _1808)) + _1808;
    float _2024 = (_2013 * (((_1796 * 0.214582995f) * _1986) - _1817)) + _1817;
    float _2030 = (_2013 * (((_1799 * 0.143228993f) * _1986) - _1826)) + _1826;
    float _2031 = _1382 + (-0.349999994f);
    float _2033 = _2031 * _1657;
    float _2034 = _1375 + _2033;
    float _2035 = _2031 * _1659;
    float _2036 = _1378 + _2035;
    float _2037 = _2031 * _1661;
    float _2038 = _1381 + _2037;
    float _2042 = rsqrt(dot(float3(_2034, _2036, _2038), float3(_2034, _2036, _2038)));
    float _2043 = _2034 * _2042;
    float _2044 = _2036 * _2042;
    float _2045 = _2038 * _2042;
    float _2046 = dot(float3(_2043, _2044, _2045), float3(_1444, _1445, _1446));
    float _2049 = _2046 * _2046;
    float _2050 = 1.0f - _2049;
    float _2051 = _2046 + 1.0f;
    float _2053 = min(max(_2051, 0.0f), 1.0f);
    float _2055 = _2053 * sqrt(_2050);
    float _2056 = _2055 * _2055;
    float _2071 = min(max((((-0.799999952f) - (_1729 * 0.180000022f)) + (_2056 * (3.0f - (_2053 * 2.0f)))) / (0.360000014f - (_1729 * 0.324000001f)), 0.0f), 1.0f);
    float _2096 = (min(max(((_2071 * _2071) * ((((_1470 * 0.5f) * _1775) + 0.5f) * _1778)) * (3.0f - (_2071 * 2.0f)), 0.0f), 1.0f) * _834) * StripePattern.SampleBias(anisotropicWrap, float2(P.UVPair.x * 60.0f, P.UVPair.y), MaterialMipBias()).x;
    float _2108 = ((_2053 * 0.64961201f) * _2096) * exp2(log2(max(abs(min(max(_2050, 0.0f), 1.0f)), 1.1920929e-07f)) * 1.04081631f);
    float _2114 = ((((_1793 * 0.369792014f) * _2108) - _2018) * _2096) + _2018;
    float _2120 = ((((_1796 * 0.139946997f) * _2108) - _2024) * _2096) + _2024;
    float _2126 = ((((_1799 * 0.0808919966f) * _2108) - _2030) * _2096) + _2030;
    float _2128 = (_1470 * 0.400000006f) + 1.10000002f;
    float _2129 = _209 - _842;
    float _2130 = _210 - _846;
    float _2131 = _211 - _850;
    float _2146 = min(max((min(max(dot(float3((_2129 * 0.899999976f) + _842, (_2130 * 0.899999976f) + _846, (_2131 * 0.899999976f) + _850), float3(_151, _150, _152)), 0.0f), 1.0f) + (-0.5f)) * 2.0f, 0.0f), 1.0f);
    float _2151 = ((_2146 * _2146) * _675) * (3.0f - (_2146 * 2.0f));
    float _2155 = (_2151 * ((_2114 * _2128) - _2114)) + _2114;
    float _2159 = (_2151 * ((_2120 * _2128) - _2120)) + _2120;
    float _2163 = (_2151 * ((_2126 * _2128) - _2126)) + _2126;
    float _2181 = min(max((min(max(dot(float3((_2129 * 0.100000001f) + _842, (_2130 * 0.100000001f) + _846, (_2131 * 0.100000001f) + _850), float3(_151, _150, _152)), 0.0f), 1.0f) + (-0.400000006f)) * (-4.16666651f), 0.0f), 1.0f);
    float _2185 = (_2181 * _2181) * (3.0f - (_2181 * 2.0f));
    float4 _2263 = StreakGradient.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    if ((((((_1015 + (-1.49900007f)) * _529) + 1.0f) * ((_529 > 0.99000001f) ? 0.0f : 1.0f)) + (-0.333299994f)) < 0.0f)
    {
        discard;
    }
    float _2289 = (_675 * 0.100000024f) + 0.899999976f;
    Result.x = min(max(((((_532 * (3.5f - (_424 * 2.0f))) + ((_397 * _242) * _412)) + (((((_1072 * ((_745 - _636) + ((_749 - _745) * 0.200000003f))) + _636) * _1172) * _1153) * (((min(max(abs(_1165 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1084) + 1.0f))) + ((_225 * 8.0f) * _2263.x)) + (((((_2155 * (-0.300000012f)) * _2185) + _2155) * _680) * _2289), 0.0f), 32256.0f);
    Result.y = min(max(((((_532 * ((_425 + 1.23076892f) + (((0.0281457901f - _425) - (_514 * 1.19419813f)) * 0.5f))) + (((_242 * 0.356400013f) * _397) * _412)) + ((((_1172 * 0.533334017f) * ((_1072 * ((_747 - _637) + ((_749 - _747) * 0.200000003f))) + _637)) * _1153) * (((min(max(2.0f - abs(_1165 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1084) + 1.0f))) + ((_225 * 1.53999996f) * _2263.y)) + (((((_2159 * (-0.300000012f)) * _2185) + _2159) * _680) * _2289), 0.0f), 32256.0f);
    Result.z = min(max(((((((_1172 * 0.199999988f) * ((_1072 * ((_748 - _638) + ((_749 - _748) * 0.200000003f))) + _638)) * _1153) * (((min(max(2.0f - abs(_1165 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1084) + 1.0f)) + (((_531 * 0.5f) * (0.799999952f - (_514 * 0.799999952f))) * _529)) + ((_225 * 0.400000095f) * _2263.z)) + (((((_2163 * (-0.300000012f)) * _2185) + _2163) * _680) * _2289), 0.0f), 32256.0f);
    Result.w = 0.0f;
    if (scenePass.surfaceLayerPass != SurfaceLayerColor) { Result.rgb += EvaluateHairSpots(Input, FrontFace); }
    return SurfaceOutput(ApplySurfaceFog(Input, Result.rgb), Result.a);
}

void CustomDepthPSMain(VertexOutput Input)
{
    clip(GetHairCoverage(Input, CustomTipDissolve));
}
