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
    // This depth pass clips the tips independently of the light's shadow map.
    clip(GetHairCoverage(Input, CustomTipDissolve));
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
    bool _253 = dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f;
    float _260;
    float _262;
    float _263;
    float _264;
    float _266;
    float _268;
    float _270;
    float _271;
    float _272;
    if (_253)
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
    float _360 = (_355 * 0.5f) + P.Normal.x;
    float _362 = (_356 * 0.5f) + P.Normal.y;
    float _364 = (_357 * 0.5f) + P.Normal.z;
    float _368 = rsqrt(dot(float3(P.Model2.xyz), float3(P.Model2.xyz)));
    float _369 = P.Model2.x * _368;
    float _370 = P.Model2.y * _368;
    float _371 = P.Model2.z * _368;
    float _372 = dot(float3(_369, _370, _371), float3(1.0f, 0.0f, 0.0f));
    float _378 = rsqrt(dot(float3(P.Model3.xyz), float3(P.Model3.xyz)));
    float _379 = P.Model3.x * _378;
    float _380 = P.Model3.y * _378;
    float _381 = P.Model3.z * _378;
    float _382 = dot(float3(_379, _380, _381), float3(1.0f, 0.0f, 0.0f));
    float _388 = rsqrt(dot(float3(P.Model4.xyz), float3(P.Model4.xyz)));
    float _389 = P.Model4.x * _388;
    float _390 = P.Model4.y * _388;
    float _391 = P.Model4.z * _388;
    float _392 = dot(float3(_389, _390, _391), float3(1.0f, 0.0f, 0.0f));
    float _395 = dot(float3(_369, _370, _371), float3(0.0f, 1.0f, 0.0f));
    float _398 = dot(float3(_379, _380, _381), float3(0.0f, 1.0f, 0.0f));
    float _401 = dot(float3(_389, _390, _391), float3(0.0f, 1.0f, 0.0f));
    float _404 = dot(float3(_369, _370, _371), float3(0.0f, 0.0f, 1.0f));
    float _407 = dot(float3(_379, _380, _381), float3(0.0f, 0.0f, 1.0f));
    float _410 = dot(float3(_389, _390, _391), float3(0.0f, 0.0f, 1.0f));
    float _417 = P.Model2.w + dot(float3(_372, _382, _392), float3(3.0f, 0.0f, 0.0f));
    float _421 = P.Model3.w + dot(float3(_395, _398, _401), float3(3.0f, 0.0f, 0.0f));
    float _425 = P.Model4.w + dot(float3(_404, _407, _410), float3(3.0f, 0.0f, 0.0f));
    float _426 = _109 + 0.0f;
    float _427 = _111 + 0.0f;
    float _428 = _113 + 0.0f;
    float _429 = _426 - _417;
    float _430 = _427 - _421;
    float _431 = _428 - _425;
    float _435 = rsqrt(dot(float3(_429, _430, _431), float3(_429, _430, _431)));
    float _436 = _429 * _435;
    float _437 = _430 * _435;
    float _438 = _431 * _435;
    float _444 = min(max(dot(float3(_436, _437, _438), float3(P.Model3.xyz)), 0.0f), 1.0f) + (-0.200000003f);
    float _446 = _444 / 0.800000012f;
    float _449 = min(max(_446, 0.0f), 1.0f);
    float _454 = min(max(dot(float3(_436, _437, _438), float3(P.Model2.xyz)), 0.0f), 1.0f);
    float _455 = _454 + 2.0f;
    float _456 = _455 / 3.0f;
    float _458 = min(max(_456, 0.0f), 1.0f);
    float _459 = 1.0f - _454;
    float _460 = _459 + 2.0f;
    float _461 = _460 / 3.0f;
    float _463 = min(max(_461, 0.0f), 1.0f);
    float _467 = _417 - P.Camera.x;
    float _468 = (-0.0f) - _467;
    float _470 = _421 - P.Camera.y;
    float _471 = (-0.0f) - _470;
    float _473 = _425 - P.Camera.z;
    float _474 = (-0.0f) - _473;
    float _475 = dot(float3(_468, _471, _474), float3(_151, _150, _152));
    float _481 = _475 * _475;
    float _482 = dot(float3(_468, _471, _474), float3(_468, _471, _474)) - _481;
    float _483 = max(_482, 0.0f);
    float _487 = min(max(_483 * 0.00826446246f, 0.0f), 1.0f);
    float _488 = 4.0f - _483;
    float _492 = _475 + sqrt(max(_488, 0.0f));
    float _493 = _103 * _103;
    float _494 = _102 * _102;
    float _495 = _494 + _493;
    float _496 = _104 * _104;
    float _497 = _495 + _496;
    float _500 = 9.5f - max(sqrt(_497), 9.99999975e-05f);
    float _502 = _492 + _500;
    float _503 = _502 * 0.0500000007f;
    float _506 = min(max(_503, 0.0f), 1.0f);
    float _509 = ((_492 < 0.0f) ? 0.0f : 1.0f) * _506;
    float _510 = _509 * _509;
    float _511 = _109 - P.Model2.w;
    float _512 = _111 - P.Model3.w;
    float _513 = _113 - P.Model4.w;
    float _527 = min(max((sqrt((((_512 * _512) + (_511 * _511)) + (_513 * _513)) * 2.27373675e-13f) * 190650.203f) + (-0.909090996f), 0.0f), 1.0f);
    float _528 = _449 * _458;
    float _529 = _528 * _463;
    float _530 = _529 * _529;
    float _559 = min(max((((((3.0f - (_458 * 2.0f)) * (3.0f - (_449 * 2.0f))) * (3.0f - (_463 * 2.0f))) * _530) * min(max(((3.0f - (_506 * 2.0f)) * (1.0f - ((_487 * _487) * (3.0f - (_487 * 2.0f))))) * _510, 0.0f), 1.0f)) * (1.0f - ((_527 * _527) * (3.0f - (_527 * 2.0f)))), 0.0f), 1.0f);
    float _563 = min(max(_559 * 1.66666663f, 0.0f), 1.0f);
    float _567 = (_563 * _563) * (3.0f - (_563 * 2.0f));
    float _568 = _567 * 0.400000006f;
    float _581 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _583 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _584 = dot(float3((_568 * (_436 - _360)) + _360, (_568 * (_437 - _362)) + _362, (_568 * (_438 - _364)) + _364), float3(_327, _328, _329));
    float _593 = min(max((((_584 + 1.0f) * 0.5f) - _353) * 5.0f, 0.0f), 1.0f);
    float _597 = (_593 * _593) * (3.0f - (_593 * 2.0f));
    float _602 = 1.0f - min(max(min(max(_597, 0.0f), 1.0f), 0.0f), 1.0f);
    float _608;
    if (!(_602 <= 2.98023295e-08f))
    {
        _608 = exp2(log2(_602) * 10.0f);
    }
    else
    {
        _608 = 0.0f;
    }
    float _610 = min(max(_608, 0.0f), 1.0f);
    float _617 = ((dot(float3(-0.383022219f, -0.178606197f, 0.906307817f), float3(P.Normal.xyz)) + 1.0f) * 0.649999976f) + 0.200000003f;
    float _623;
    if (!(_617 <= 2.98023295e-08f))
    {
        _623 = exp2(log2(_617) * 1.5f);
    }
    else
    {
        _623 = 0.0f;
    }
    float _625 = min(max(_623, 0.0f), 1.0f);
    float _630 = P.Model1.y * 1.5f;
    float _635;
    if (!(_630 <= 2.98023295e-08f))
    {
        _635 = exp2(log2(_630) * 0.5f);
    }
    else
    {
        _635 = 0.0f;
    }
    float _637 = min(max(_635, 0.0f), 1.0f);
    float _638 = _637 * (-0.721421361f);
    float _644 = (_277 * (1.0f - _270)) + _270;
    float _645 = min(_270, _248);
    float _646 = _645 * _260;
    float _647 = _645 * _262;
    float _648 = _645 * _263;
    float _649 = _209 * _210;
    float _650 = _210 * _211;
    float _651 = _211 * _211;
    float _652 = _211 * _209;
    float _655 = (_209 * _209) - (_210 * _210);
    float _675 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_649, _650, _651, _652)) + (_655 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_209, _210, _211, 1.0f))) * 1.07552326f;
    float _689 = _655 * 0.0175211839f;
    float _694 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_649, _650, _651, _652)) + _689) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_209, _210, _211, 1.0f))) * 1.10589826f;
    float _711 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_649, _650, _651, _652)) + _689) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_209, _210, _211, 1.0f))) * 1.20000005f;
    float _717 = P.Model1.y * ((_223 * 0.456940055f) + 1.54154396f);
    float _725;
    if (!(_717 <= 2.98023295e-08f))
    {
        _725 = exp2(log2(_717) * (2.0f - (_223 * 0.558509946f)));
    }
    else
    {
        _725 = 0.0f;
    }
    float _727 = min(max(_725, 0.0f), 1.0f);
    float _731 = P.Model1.y * ((_223 * 0.230000019f) + 1.5f);
    float _740;
    if (!(_731 <= 2.98023295e-08f))
    {
        _740 = exp2(log2(_731) * ((_223 * 9.0f) + 6.0f));
    }
    else
    {
        _740 = 0.0f;
    }
    float _742 = min(max(_740, 0.0f), 1.0f);
    float _744 = (1.5f - _223) * _220.z;
    float _745 = _742 * _744;
    float _770 = GetHairHeightRamp(Input);
    float4 _778 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _790 = P.Model1.y * ((_223 * 0.200000048f) + 1.29999995f);
    float _798;
    if (!(_790 <= 2.98023295e-08f))
    {
        _798 = exp2(log2(_790) * ((_223 * 1.5f) + 2.5f));
    }
    else
    {
        _798 = 0.0f;
    }
    float _800 = min(max(_798, 0.0f), 1.0f);
    float _806 = ((((-0.5f) - (_800 * 0.099999994f)) * _800) + 1.0f) * _778.x;
    float _813 = ((((-0.706590414f) - (_800 * 0.0529469252f)) * _800) + 1.0f) * _778.y;
    float _820 = ((((-0.986860752f) - (_800 * 0.01313922f)) * _800) + 1.0f) * _778.z;
    float _821 = 1.0f - _806;
    float _822 = 1.0f - _813;
    float _823 = 1.0f - _820;
    float _835;
    if (_137)
    {
        _835 = 1.0f / (((P.Screen.z * 0.5f) * _59) + 9.99999994e-09f);
    }
    else
    {
        _835 = _59;
    }
    float _848 = (_277 * (1.0f - _272)) + _272;
    float _849 = _711 * _848;
    float _850 = _694 * _848;
    float _851 = _675 * _848;
    float _858 = 1.0f - dot(float3(_821 * _821, _822 * _822, _823 * _823), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _862 = ((_858 * _858) * 0.449999988f) + 0.550000012f;
    float _864 = _862 * _711;
    float _865 = _862 * _694;
    float _866 = _862 * _675;
    float _868 = max(_864, max(_865, _866));
    float _873;
    float _874;
    float _875;
    if (_868 > 0.0f)
    {
        _873 = _865 / _868;
        _874 = _864 / _868;
        _875 = _866 / _868;
    }
    else
    {
        _873 = _865;
        _874 = _864;
        _875 = _866;
    }
    float _876 = _874 * _874;
    float _877 = _873 * _873;
    float _878 = _875 * _875;
    float4 _886 = GradientMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _888 = _886.x;
    float _893 = (_886.w * 0.5f) + 0.5f;
    float _895 = min(_893, (min(max((_835 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f);
    float _899 = (((_895 * _895) + (-1.0f)) * 0.5f) + 1.0f;
    float _943;
    float _944;
    float _945;
    if (_899 < 1.0f)
    {
        _943 = max(_899, (((_876 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_876 * 4.79510021f)) + (_899 * ((_876 * 2.04040003f) + (-0.332399994f)))) * _899)) * _899);
        _944 = max(_899, (((_877 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_877 * 4.79510021f)) + (_899 * ((_877 * 2.04040003f) + (-0.332399994f)))) * _899)) * _899);
        _945 = max(_899, (((_878 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_878 * 4.79510021f)) + (_899 * ((_878 * 2.04040003f) + (-0.332399994f)))) * _899)) * _899);
    }
    else
    {
        _943 = _899;
        _944 = _899;
        _945 = _899;
    }
    float _946 = _943 * _864;
    float _947 = _944 * _865;
    float _948 = _945 * _866;
    float _951 = ((_946 - _646) * _277) + _646;
    float _954 = ((_947 - _647) * _277) + _647;
    float _957 = ((_948 - _648) * _277) + _648;
    float _958 = _951 * 0.318319261f;
    float _960 = _954 * 0.318319261f;
    float _961 = _957 * 0.318319261f;
    float _962 = dot(float3(_958, _960, _961), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _965 = dot(float3(_372, _382, _392), float3(10.0f, 0.0f, 0.0f));
    float _968 = _511 - _965;
    float _969 = dot(float3(_395, _398, _401), float3(10.0f, 0.0f, 0.0f));
    float _972 = _512 - _969;
    float _973 = dot(float3(_404, _407, _410), float3(10.0f, 0.0f, 0.0f));
    float _976 = _513 - _973;
    float _984 = rsqrt((((_972 * _972) + (_968 * _968)) + (_976 * _976)) * 2.27373675e-13f) * 4.76837158e-07f;
    float4 _993 = LayerMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _995 = _993.x;
    float _996 = _993.y;
    float _997 = _993.z;
    float _999 = _997 + _996;
    float _1003 = (_999 * ((_984 * _968) - P.Normal.x)) + P.Normal.x;
    float _1007 = (_999 * ((_984 * _972) - P.Normal.y)) + P.Normal.y;
    float _1011 = (_999 * ((_984 * _976) - P.Normal.z)) + P.Normal.z;
    float _1020 = min(max((((dot(float3(_327, _328, _329), float3(_1003, _1007, _1011)) + 1.0f) * 0.5f) - _353) * 5.0f, 0.0f), 1.0f);
    float _1027 = (_277 * (1.0f - _248)) + _248;
    float _1034 = min((_1020 * _1020) * (3.0f - (_1020 * 2.0f)), AccessoryVisibility) * min(_644, _1027);
    float _1035 = P.Weights.x * P.Weights.x;
    float _1041 = 1.0f - dot(1.0f.xx, float2(abs(_581), abs(_583)));
    float _1043 = max((-0.0f) - _1041, 0.0f);
    float _1044 = (-0.0f) - _1043;
    float _1047 = ((_581 >= 0.0f) ? _1044 : _1043) + _581;
    float _1050 = ((_583 >= 0.0f) ? _1044 : _1043) + _583;
    float _1054 = rsqrt(dot(float3(_1047, _1050, _1041), float3(_1047, _1050, _1041)));
    float _1055 = _1047 * _1054;
    float _1056 = _1050 * _1054;
    float _1057 = _1054 * _1041;
    float _1060 = mad(_1057, P.Normal.x, mad(_1056, _64, _1055 * P.Tangent.x));
    float _1063 = mad(_1057, P.Normal.y, mad(_1056, _68, _1055 * P.Tangent.y));
    float _1066 = mad(_1057, P.Normal.z, mad(_1056, _72, _1055 * P.Tangent.z));
    float _1069 = 1.0f - abs(mad(_1066, -0.0f, _1063));
    float _1070 = _1069 * _1069;
    float _1071 = _1070 * _1070;
    float _1078 = (1.29999995f - ((_999 * 0.599999964f) * (1.0f - (_1071 * _1071)))) * 2.0f;
    float _1082 = (-0.0f) - P.ViewForward.x;
    float _1084 = (-0.0f) - P.ViewForward.y;
    float _1086 = (-0.0f) - P.ViewForward.z;
    float _1090 = rsqrt(dot(float3(_1082, _1084, _1086), float3(_1082, _1084, _1086)));
    float _1091 = _1090 * _1082;
    float _1092 = _1090 * _1084;
    float _1093 = _1090 * _1086;
    float _1101 = min(max((dot(float3(_1091, _1092, _1093), float3(_327, _328, _329)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _1105 = (_1101 * _1101) * (3.0f - (_1101 * 2.0f));
    float _1124 = ((1.29999995f - (((1.0f - (_1035 * _1035)) * 0.899999976f) * ((_999 * 0.800000012f) + 0.200000003f))) * 0.200000003f) * ((((((_1105 * (1.0f - _1078)) + _1078) * 0.699999988f) + (-0.699999988f)) * _1034) + 0.699999988f);
    float _1153 = (((((P.Projection.z / _835) * mad(_1066, P.ViewRight.z, mad(_1063, P.ViewRight.y, P.ViewRight.x * _1060))) * P.Viewport.x) * P.Viewport.z) * _1124) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _1160 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _1174 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _1160.x;
    float _1175 = _1174 * 0.166649997f;
    float _1227 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_1153 * 0.200000003f)) + ((_1153 * 1.20000005f) * _1175), (((((((0.200000003f - (_1174 * 0.199980006f)) * _1124) * mad(_1066, P.ViewUp.z, mad(_1063, P.ViewUp.y, P.ViewUp.x * _1060))) * (P.Projection.w / _835)) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)) + (P.Viewport.w * P.Screen.y))).x * 0.5f) + 9.99999994e-09f)) - _835;
    float _1232 = max(max((_1227 < 1.5f) ? 0.0f : 1.0f, _1105), 1.0f) * _1034;
    float _1233 = _559 * 0.5f;
    float _1237 = ((0.737909973f - _806) * _1233) + _806;
    float _1241 = ((0.502885997f - _813) * _1233) + _813;
    float _1245 = ((0.439657003f - _820) * _1233) + _820;
    bool _1246 = _1241 < _1245;
    float _1247 = _1246 ? _1245 : _1241;
    float _1248 = _1246 ? _1241 : _1245;
    bool _1249 = _1237 < _1247;
    float _1250 = _1249 ? _1247 : _1237;
    float _1251 = _1249 ? _1237 : _1247;
    float _1253 = _1250 - min(_1251, _1248);
    float _1257 = (_1253 / (_1250 + 1.00000001e-10f)) * 0.699999988f;
    float _1274 = min(max((min(max(1.0f - dot(float3((_355 * 0.300000012f) + P.Normal.x, (_356 * 0.300000012f) + P.Normal.y, (_357 * 0.300000012f) + P.Normal.z), float3(_151, _150, _152)), 0.0f), 1.0f) + (-0.350000024f)) * 1.66666663f, 0.0f), 1.0f);
    float _1278 = P.Center.x - P.Camera.x;
    float _1280 = P.Center.y - P.Camera.y;
    float _1282 = P.Center.z - P.Camera.z;
    float _1324 = (((((_1232 * (0.600000024f - (_1105 * 0.400000006f))) + 1.0f) * (((_1250 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_1274 * _1274) * 0.600000024f) * (3.0f - (_1274 * 2.0f)), (_1227 < 10.0f) ? 0.0f : 1.0f)) * (1.0f - ((_1105 * 0.399999976f) * ((dot(float3(P.Model3.xyz), float3(_1091, _1092, _1093)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_1280 * _1280) + (_1278 * _1278)) + (_1282 * _1282)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _1336 = abs(((_1251 - _1248) / ((_1253 * 6.0f) + 1.00000001e-10f)) + (_1249 ? (_1246 ? 0.666666687f : (-0.333333343f)) : (_1246 ? (-1.0f) : 0.0f))) * 6.0f;
    float _1343 = ((((_770 * _770) * 0.600000024f) * (3.0f - (_770 * 2.0f))) + 0.400000006f) * _340.x;
    float _1357 = dot(float3(((_946 - _260) * _277) + _260, ((_947 - _262) * _277) + _262, ((_948 - _263) * _277) + _263), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1361 = max(_849, max(_850, _851));
    float _1366;
    float _1367;
    float _1368;
    if (_1361 > 0.0f)
    {
        _1366 = _850 / _1361;
        _1367 = _849 / _1361;
        _1368 = _851 / _1361;
    }
    else
    {
        _1366 = _850;
        _1367 = _849;
        _1368 = _851;
    }
    float _1378 = min(max(((dot(float3(_849, _850, _851), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _1357)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _1357;
    float _1382 = ((_1237 * 0.159154996f) * _1367) * _1378;
    float _1385 = ((_1241 * 0.159154996f) * _1366) * _1378;
    float _1388 = ((_1245 * 0.159154996f) * _1368) * _1378;
    float _1389 = _951 * 1.35000002f;
    float _1391 = _954 * 1.35000002f;
    float _1392 = _957 * 1.35000002f;
    float _1394 = (_597 * _1027) * AccessoryVisibility;
    float _1395 = _567 * 0.200000003f;
    float _1402 = min(max((_584 * 1.56249976f) + (-0.437499881f), 0.0f), 1.0f);
    float _1410 = ((_1395 + 0.5f) + (((_1402 * _1402) * (0.5f - _1395)) * (3.0f - (_1402 * 2.0f)))) * _1394;
    float _1411 = min(_644, _1410);
    float _1421 = 1.0f - (min(1.0f - min(max(dot(float3(_327, _328, _329), float3(_151, _150, _152)), 0.0f), 1.0f), 1.0f) * 0.185000002f);
    float _1427 = (((_1394 * (1.0f - AccessoryVisibility)) + AccessoryVisibility) * 0.199999988f) + 0.800000012f;
    float _1436 = ((((((_1389 * (_1237 * 0.318309993f)) * _1410) - _1382) * _1411) + _1382) * _1421) + ((_1237 * _849) * _1427);
    float _1445 = ((((((_1391 * (_1241 * 0.318309993f)) * _1410) - _1385) * _1411) + _1385) * _1421) + ((_1241 * _850) * _1427);
    float _1454 = ((((((_1392 * (_1245 * 0.318309993f)) * _1410) - _1388) * _1411) + _1388) * _1421) + ((_1245 * _851) * _1427);
    float _1457 = min(max(_951, 0.0f), 1.0f) * 0.318309963f;
    float _1461 = min(max(_954, 0.0f), 1.0f) * 0.318309963f;
    float _1464 = min(max(_957, 0.0f), 1.0f) * 0.318309963f;
    float _1465 = dot(float3(_1457, _1461, _1464), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1471 = 1.0f - dot(float3(_1237, _1241, _1245), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1472 = _1471 * _1471;
    float _1474 = (_1472 * _1472) * 0.0500000007f;
    float _1491 = ((_1474 * ((_1457 - _849) + ((_1465 - _1457) * 0.800000012f))) + _849) * 2.0f;
    float _1493 = ((_1474 * ((_1461 - _850) + ((_1465 - _1461) * 0.800000012f))) + _850) * 2.0f;
    float _1495 = ((_1474 * ((_1464 - _851) + ((_1465 - _1464) * 0.800000012f))) + _851) * 2.0f;
    float _1496 = dot(float3(_1491, _1493, _1495), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1501 = ((_1496 - _1491) * 0.5f) + _1491;
    float _1504 = ((_1496 - _1493) * 0.5f) + _1493;
    float _1507 = ((_1496 - _1495) * 0.5f) + _1495;
    float _1508 = dot(float3(_1389, _1391, _1392), float3(0.298999995f, 0.578000009f, 0.114f));
    float _1518 = (_644 * 0.200000018f) + 0.400000006f;
    float _1520 = (_1518 * (_1389 - _1508)) + _1508;
    float _1522 = (_1518 * (_1391 - _1508)) + _1508;
    float _1524 = (_1518 * (_1392 - _1508)) + _1508;
    float _1535 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_1501, _1504, _1507)) / max(dot(float3(_1520, _1522, _1524), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _1542 = rsqrt(dot(float3(P.Normal.xyz), float3(P.Normal.xyz)));
    float _1543 = P.Normal.x * _1542;
    float _1544 = P.Normal.y * _1542;
    float _1545 = P.Normal.z * _1542;
    float _1546 = P.Tangent.z * _1544;
    float _1547 = P.Tangent.y * _1545;
    float _1548 = _1546 - _1547;
    float _1549 = P.Tangent.x * _1545;
    float _1550 = P.Tangent.z * _1543;
    float _1551 = _1549 - _1550;
    float _1552 = P.Tangent.y * _1543;
    float _1553 = P.Tangent.x * _1544;
    float _1554 = _1552 - _1553;
    float _1555 = _996 * 0.0f;
    float _1556 = _1555 + (-0.699999988f);
    float _1557 = _355 * 0.0f;
    float _1558 = P.Normal.x + _1557;
    float _1559 = _1558 * _1556;
    float _1560 = _1559 + _1548;
    float _1561 = _356 * 0.0f;
    float _1562 = P.Normal.y + _1561;
    float _1563 = _1562 * _1556;
    float _1564 = _1563 + _1551;
    float _1565 = _357 * 0.0f;
    float _1566 = P.Normal.z + _1565;
    float _1567 = _1566 * _1556;
    float _1568 = _1567 + _1554;
    float _1572 = rsqrt(dot(float3(_1560, _1564, _1568), float3(_1560, _1564, _1568)));
    float _1573 = _997 * 0.199999988f;
    float _1574 = 0.5f - _1573;
    float _1575 = _327 * _1574;
    float _1576 = _151 + _1575;
    float _1577 = _997 * 0.200000018f;
    float _1578 = 0.300000012f - _1577;
    float _1579 = _328 * _1578;
    float _1580 = _150 + _1579;
    float _1581 = _329 * _1574;
    float _1582 = _152 + _1581;
    float _1583 = _151 + _327;
    float _1584 = _150 + _328;
    float _1585 = _152 + _329;
    float _1589 = rsqrt(dot(float3(_1583, _1584, _1585), float3(_1583, _1584, _1585)));
    float _1590 = _1583 * _1589;
    float _1591 = _1590 - _1576;
    float _1592 = _1555 * _1591;
    float _1593 = _1576 + _1592;
    float _1594 = _1584 * _1589;
    float _1595 = _1594 - _1580;
    float _1596 = _1555 * _1595;
    float _1597 = _1580 + _1596;
    float _1598 = _1585 * _1589;
    float _1599 = _1598 - _1582;
    float _1600 = _1555 * _1599;
    float _1601 = _1582 + _1600;
    float _1602 = dot(float3(P.Model2.xyz), float3(_1593, _1597, _1601));
    float _1606 = max(_1602, 0.0f) - _1602;
    float _1607 = P.Model2.x * _1606;
    float _1608 = _1607 + _1593;
    float _1609 = P.Model2.y * _1606;
    float _1610 = _1609 + _1597;
    float _1611 = P.Model2.z * _1606;
    float _1612 = _1611 + _1601;
    float _1616 = rsqrt(dot(float3(_1608, _1610, _1612), float3(_1608, _1610, _1612)));
    float _1617 = _1616 * _1608;
    float _1618 = _1616 * _1610;
    float _1619 = _1616 * _1612;
    float _1620 = _1572 * _1560;
    float _1621 = _1572 * _1564;
    float _1622 = _1572 * _1568;
    float _1623 = dot(float3(_1620, _1621, _1622), float3(_1617, _1618, _1619));
    float _1626 = _1623 * _1623;
    float _1627 = 1.0f - _1626;
    float _1628 = _1623 + 1.0f;
    float _1630 = min(max(_1628, 0.0f), 1.0f);
    float _1632 = _1630 * sqrt(_1627);
    float _1633 = _1632 * _1632;
    float _1641 = min(max(((_1633 * (3.0f - (_1630 * 2.0f))) + (-0.5f)) * 1.25000012f, 0.0f), 1.0f);
    float _1643 = _1410 * (1.0f - _277);
    float _1648 = min(max(dot(float3(_1003, _1007, _1011), float3(_151, _150, _152)), 0.0f), 1.0f);
    float _1652 = min(max(_1648 + (-0.199999988f), 0.0f), 1.0f);
    float _1656 = (_1652 * _1652) * (3.0f - (_1652 * 2.0f));
    float _1664 = min(max((((_1641 * _1641) * _886.y) * (3.0f - (_1641 * 2.0f))) * _1656, 0.0f), 1.0f);
    float _1667 = ((_1436 * (-0.199999988f)) * _1664) + _1436;
    float _1671 = ((_1445 * (-0.327291012f)) * _1664) + _1445;
    float _1675 = ((_1454 * (-0.362498999f)) * _1664) + _1454;
    float _1679 = P.UVPair.x * 5.69999981f;
    float _1681 = _1679 + 0.0f;
    float _1683 = P.UVPair.y + 0.0f;
    float4 _1687 = StripeMasks.SampleBias(anisotropicWrap, float2(_1681, _1683), MaterialMipBias());
    float _1691 = _1687.z * 2.0f;
    float _1692 = _1691 + (-1.0f);
    float _1693 = _1687.w * 2.0f;
    float _1694 = _1693 + (-1.0f);
    float _1698 = P.UVPair.x * 5.30000019f;
    float _1700 = _1698 + 0.0f;
    float _1702 = P.UVPair.y + 0.0f;
    float4 _1706 = StripeMasks.SampleBias(anisotropicWrap, float2(_1700, _1702), MaterialMipBias());
    float _1710 = _1706.x * 2.0f;
    float _1711 = _1710 + (-1.0f);
    float _1712 = _1711 * 4.0f;
    float _1713 = _1706.y * 2.0f;
    float _1714 = _1713 + (-1.0f);
    float _1715 = _1714 * 4.0f;
    float _1716 = P.Normal.x * 2.0f;
    float _1717 = P.Normal.y * 2.0f;
    float _1718 = P.Normal.z * 2.0f;
    float _1719 = P.Tangent.x * _1712;
    float _1720 = _1715 * _64;
    float _1721 = _1720 + _1719;
    float _1722 = P.Tangent.x * _1692;
    float _1723 = _1694 * _64;
    float _1724 = _1723 + _1722;
    float _1725 = _1721 + _1724;
    float _1726 = _1716 + _1725;
    float _1727 = _1726 * 0.5f;
    float _1728 = P.Tangent.y * _1712;
    float _1729 = _1715 * _68;
    float _1730 = _1729 + _1728;
    float _1731 = P.Tangent.y * _1692;
    float _1732 = _1694 * _68;
    float _1733 = _1732 + _1731;
    float _1734 = _1730 + _1733;
    float _1735 = _1717 + _1734;
    float _1736 = _1735 * 0.5f;
    float _1737 = P.Tangent.z * _1712;
    float _1738 = _1715 * _72;
    float _1739 = _1738 + _1737;
    float _1740 = P.Tangent.z * _1692;
    float _1741 = _1694 * _72;
    float _1742 = _1741 + _1740;
    float _1743 = _1739 + _1742;
    float _1744 = _1718 + _1743;
    float _1745 = _1744 * 0.5f;
    float _1749 = rsqrt(dot(float3(_1727, _1736, _1745), float3(_1727, _1736, _1745)));
    float _1750 = _1727 * _1749;
    float _1751 = _1736 * _1749;
    float _1752 = _1749 * _1745;
    float _1753 = P.Tangent.z * _1751;
    float _1754 = P.Tangent.y * _1752;
    float _1755 = _1753 - _1754;
    float _1756 = P.Tangent.x * _1752;
    float _1757 = P.Tangent.z * _1750;
    float _1758 = _1756 - _1757;
    float _1759 = P.Tangent.y * _1750;
    float _1760 = P.Tangent.x * _1751;
    float _1761 = _1759 - _1760;
    float _1762 = _1692 + _1712;
    float _1763 = _1762 * 0.5f;
    float _1764 = _1694 + _1715;
    float _1765 = _1764 * 0.5f;
    float _1766 = _426 - P.Model2.w;
    float _1767 = _1766 - _965;
    float _1768 = _427 - P.Model3.w;
    float _1769 = _1768 - _969;
    float _1770 = _428 - P.Model4.w;
    float _1771 = _1770 - _973;
    float _1775 = rsqrt(dot(float3(_1767, _1769, _1771), float3(_1767, _1769, _1771)));
    float _1776 = _1767 * _1775;
    float _1777 = _1769 * _1775;
    float _1778 = _1771 * _1775;
    float _1779 = P.Model2.z * _1777;
    float _1780 = P.Model2.y * _1778;
    float _1781 = _1779 - _1780;
    float _1782 = P.Model2.x * _1778;
    float _1783 = P.Model2.z * _1776;
    float _1784 = _1782 - _1783;
    float _1785 = P.Model2.y * _1776;
    float _1786 = P.Model2.x * _1777;
    float _1787 = _1785 - _1786;
    float _1788 = _1777 * _1787;
    float _1789 = _1778 * _1784;
    float _1790 = _1788 - _1789;
    float _1791 = _1778 * _1781;
    float _1792 = _1776 * _1787;
    float _1793 = _1791 - _1792;
    float _1794 = _1776 * _1784;
    float _1795 = _1777 * _1781;
    float _1796 = _1794 - _1795;
    float _1797 = _1763 * _1781;
    float _1798 = _1776 + _1797;
    float _1799 = _1765 * _1790;
    float _1800 = _1798 + _1799;
    float _1801 = _1763 * _1784;
    float _1802 = _1777 + _1801;
    float _1803 = _1765 * _1793;
    float _1804 = _1802 + _1803;
    float _1805 = _1763 * _1787;
    float _1806 = _1778 + _1805;
    float _1807 = _1765 * _1796;
    float _1808 = _1806 + _1807;
    float _1809 = _1800 * _1800;
    float _1810 = _1804 * _1804;
    float _1811 = _1809 + _1810;
    float _1812 = _1808 * _1808;
    float _1813 = _1812 + _1811;
    float _1814 = _1813 * 2.27373675e-13f;
    float _1816 = rsqrt(_1814) * 4.76837158e-07f;
    float _1817 = _1816 * _1800;
    float _1818 = _1816 * _1804;
    float _1819 = _1816 * _1808;
    float _1820 = _999 - _996;
    float _1821 = _1820 * 0.5f;
    float _1822 = _1776 - P.Normal.x;
    float _1823 = _1777 - P.Normal.y;
    float _1824 = _1778 - P.Normal.z;
    float _1825 = _1821 * _1822;
    float _1826 = P.Normal.x + _1825;
    float _1827 = _1821 * _1823;
    float _1828 = P.Normal.y + _1827;
    float _1829 = _1821 * _1824;
    float _1830 = P.Normal.z + _1829;
    float _1831 = _1555 + 0.0f;
    float _1832 = _1831 * _1826;
    float _1833 = _1755 + _1832;
    float _1834 = (-0.0f) - _1755;
    float _1835 = _1784 * _1819;
    float _1836 = _1834 - _1835;
    float _1837 = _1787 * _1818;
    float _1838 = _1837 + _1836;
    float _1839 = _1821 * _1838;
    float _1840 = _1833 + _1839;
    float _1841 = _1831 * _1828;
    float _1842 = _1758 + _1841;
    float _1843 = (-0.0f) - _1758;
    float _1844 = _1787 * _1817;
    float _1845 = _1843 - _1844;
    float _1846 = _1781 * _1819;
    float _1847 = _1846 + _1845;
    float _1848 = _1821 * _1847;
    float _1849 = _1842 + _1848;
    float _1850 = _1831 * _1830;
    float _1851 = _1761 + _1850;
    float _1852 = (-0.0f) - _1761;
    float _1853 = _1781 * _1818;
    float _1854 = _1852 - _1853;
    float _1855 = _1784 * _1817;
    float _1856 = _1855 + _1854;
    float _1857 = _1821 * _1856;
    float _1858 = _1851 + _1857;
    float _1862 = rsqrt(dot(float3(_1840, _1849, _1858), float3(_1840, _1849, _1858)));
    float _1863 = _1862 * _1840;
    float _1864 = _1862 * _1849;
    float _1865 = _1862 * _1858;
    float _1866 = dot(float3(_1863, _1864, _1865), float3(_1617, _1618, _1619));
    float _1869 = _1866 * _1866;
    float _1870 = 1.0f - _1869;
    float _1871 = _1866 + 1.0f;
    float _1873 = min(max(_1871, 0.0f), 1.0f);
    float _1885 = (_1873 * 0.884194076f) * exp2(log2(max(abs(min(max(_1870, 0.0f), 1.0f)), 1.1920929e-07f)) * 1.77777767f);
    float _1889 = min(max(_1648 * 1.02040815f, 0.0f), 1.0f);
    float _1897 = ((max(0.0f, (_1889 * _1889) * (3.0f - (_1889 * 2.0f))) + (-1.0f)) * _997) + 1.0f;
    float _1898 = 1.0f - _993.w;
    float _1902 = (0.600000024f - (_1898 * 0.540000021f)) * _1897;
    float _1903 = sqrt(_1870);
    float _1904 = _1873 * _1903;
    float _1905 = _1904 * _1904;
    float _1912 = ((_1903 * (3.0f - (_1873 * 2.0f))) * _1905) + (-1.0f);
    float _1918 = min(max((_1912 + ((_1897 * 0.200000003f) * _1902)) / (_1897 * 0.0599999987f), 0.0f), 1.0f);
    float _1924 = min(max((_1918 * _1918) * (3.0f - (_1918 * 2.0f)), 0.0f), 1.0f);
    float _1932 = min(max((_1912 + _1902) / ((1.39999998f - (_1898 * 1.25999999f)) * _1897), 0.0f), 1.0f);
    float _1936 = min(max((_1924 * 0.300000012f) + 0.699999988f, 0.0f), 1.0f);
    float _1944 = dot(float3(min(_951 * 0.429718465f, 1.0f), min(_954 * 0.429718465f, 1.0f), min(_957 * 0.429718465f, 1.0f)), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1947 = _1656 * _995;
    float _1959 = min(max((((_1932 * _1932) * _1947) * (3.0f - (_1932 * 2.0f))) * ((((1.0f - _1936) * _1643) * _1944) + _1936), 0.0f), 1.0f);
    float _1962 = (((_1520 * _1535) - _1501) * _1410) + _1501;
    float _1965 = (((_1522 * _1535) - _1504) * _1410) + _1504;
    float _1968 = (((_1524 * _1535) - _1507) * _1410) + _1507;
    float _1977 = (_1959 * (((_1885 * _1962) * ((_1924 * 0.287500024f) + 0.3125f)) - _1667)) + _1667;
    float _1986 = (_1959 * (((_1885 * _1965) * ((_1924 * 0.315286011f) + 0.206126004f)) - _1671)) + _1671;
    float _1995 = (_1959 * (((_1885 * _1968) * ((_1924 * 0.305858016f) + 0.166015998f)) - _1675)) + _1675;
    float _1999 = P.UVPair.x + 0.0f;
    float _2001 = P.UVPair.y + 0.0f;
    float4 _2005 = StripeMasks.SampleBias(anisotropicWrap, float2(_1999, _2001), MaterialMipBias());
    float _2009 = _2005.z * 2.0f;
    float _2010 = _2009 + (-1.0f);
    float _2011 = _2005.w * 2.0f;
    float _2012 = _2011 + (-1.0f);
    float _2016 = P.UVPair.x * 5.0f;
    float _2017 = _2016 + 0.0f;
    float _2019 = P.UVPair.y + 0.0f;
    float4 _2023 = StripeMasks.SampleBias(anisotropicWrap, float2(_2017, _2019), MaterialMipBias());
    float _2027 = _2023.x * 2.0f;
    float _2028 = _2027 + (-1.0f);
    float _2029 = _2023.y * 2.0f;
    float _2030 = _2029 + (-1.0f);
    float _2031 = P.Tangent.x * _2028;
    float _2032 = _2030 * _64;
    float _2033 = _2032 + _2031;
    float _2034 = P.Tangent.x * _2010;
    float _2035 = _2012 * _64;
    float _2036 = _2035 + _2034;
    float _2037 = _2033 + _2036;
    float _2038 = _1716 + _2037;
    float _2039 = _2038 * 0.5f;
    float _2040 = P.Tangent.y * _2028;
    float _2041 = _2030 * _68;
    float _2042 = _2041 + _2040;
    float _2043 = P.Tangent.y * _2010;
    float _2044 = _2012 * _68;
    float _2045 = _2044 + _2043;
    float _2046 = _2042 + _2045;
    float _2047 = _1717 + _2046;
    float _2048 = _2047 * 0.5f;
    float _2049 = P.Tangent.z * _2028;
    float _2050 = _2030 * _72;
    float _2051 = _2050 + _2049;
    float _2052 = P.Tangent.z * _2010;
    float _2053 = _2012 * _72;
    float _2054 = _2053 + _2052;
    float _2055 = _2051 + _2054;
    float _2056 = _1718 + _2055;
    float _2057 = _2056 * 0.5f;
    float _2061 = rsqrt(dot(float3(_2039, _2048, _2057), float3(_2039, _2048, _2057)));
    float _2062 = _2039 * _2061;
    float _2063 = _2048 * _2061;
    float _2064 = _2061 * _2057;
    float _2065 = P.Tangent.z * _2063;
    float _2066 = P.Tangent.y * _2064;
    float _2067 = _2065 - _2066;
    float _2068 = P.Tangent.x * _2064;
    float _2069 = P.Tangent.z * _2062;
    float _2070 = _2068 - _2069;
    float _2071 = P.Tangent.y * _2062;
    float _2072 = P.Tangent.x * _2063;
    float _2073 = _2071 - _2072;
    float _2074 = _2010 + _2028;
    float _2075 = _2074 * 0.5f;
    float _2076 = _2012 + _2030;
    float _2077 = _2076 * 0.5f;
    float _2078 = _1790 * _2077;
    float _2079 = _1776 + _2078;
    float _2080 = _1781 * _2075;
    float _2081 = _2080 + _2079;
    float _2082 = _1793 * _2077;
    float _2083 = _1777 + _2082;
    float _2084 = _1784 * _2075;
    float _2085 = _2084 + _2083;
    float _2086 = _1796 * _2077;
    float _2087 = _1778 + _2086;
    float _2088 = _1787 * _2075;
    float _2089 = _2088 + _2087;
    float _2090 = _2081 * _2081;
    float _2091 = _2085 * _2085;
    float _2092 = _2090 + _2091;
    float _2093 = _2089 * _2089;
    float _2094 = _2093 + _2092;
    float _2095 = _2094 * 2.27373675e-13f;
    float _2097 = rsqrt(_2095) * 4.76837158e-07f;
    float _2098 = _2081 * _2097;
    float _2099 = _2085 * _2097;
    float _2100 = _2089 * _2097;
    float _2101 = _1555 + (-0.600000024f);
    float _2103 = (-0.0f) - _2067;
    float _2104 = _1784 * _2100;
    float _2105 = _2103 - _2104;
    float _2106 = _1787 * _2099;
    float _2107 = _2106 + _2105;
    float _2108 = _1821 * _2107;
    float _2109 = _2067 + _2108;
    float _2110 = _2101 * _1826;
    float _2111 = _2110 + _2109;
    float _2112 = (-0.0f) - _2070;
    float _2113 = _1787 * _2098;
    float _2114 = _2112 - _2113;
    float _2115 = _1781 * _2100;
    float _2116 = _2115 + _2114;
    float _2117 = _1821 * _2116;
    float _2118 = _2070 + _2117;
    float _2119 = _2101 * _1828;
    float _2120 = _2119 + _2118;
    float _2121 = (-0.0f) - _2073;
    float _2122 = _1781 * _2099;
    float _2123 = _2121 - _2122;
    float _2124 = _1784 * _2098;
    float _2125 = _2124 + _2123;
    float _2126 = _1821 * _2125;
    float _2127 = _2073 + _2126;
    float _2128 = _2101 * _1830;
    float _2129 = _2128 + _2127;
    float _2133 = rsqrt(dot(float3(_2111, _2120, _2129), float3(_2111, _2120, _2129)));
    float _2134 = _2133 * _2111;
    float _2135 = _2133 * _2120;
    float _2136 = _2133 * _2129;
    float _2137 = dot(float3(_2134, _2135, _2136), float3(_1617, _1618, _1619));
    float _2140 = _2137 * _2137;
    float _2141 = 1.0f - _2140;
    float _2142 = _2137 + 1.0f;
    float _2144 = min(max(_2142, 0.0f), 1.0f);
    float _2155 = (_2144 * 1.05226398f) * exp2(log2(max(abs(min(max(_2141, 0.0f), 1.0f)), 1.1920929e-07f)) * 2.30578494f);
    float _2156 = sqrt(_2141);
    float _2157 = _2144 * _2156;
    float _2158 = _2157 * _2157;
    float _2174 = min(max((((-0.987349987f) - (_1898 * 0.0103500001f)) + ((_2156 * (3.0f - (_2144 * 2.0f))) * _2158)) / (0.0192499999f - (_1898 * 0.0157500003f)), 0.0f), 1.0f);
    float _2182 = min(max(((_2174 * _2174) * (_1656 * _886.z)) * (3.0f - (_2174 * 2.0f)), 0.0f), 1.0f);
    float _2187 = (_2182 * (((_1962 * 0.5f) * _2155) - _1977)) + _1977;
    float _2193 = (_2182 * (((_1965 * 0.214582995f) * _2155) - _1986)) + _1986;
    float _2199 = (_2182 * (((_1968 * 0.143228993f) * _2155) - _1995)) + _1995;
    float _2200 = _1555 + (-0.349999994f);
    float _2202 = _2200 * _1826;
    float _2203 = _1548 + _2202;
    float _2204 = _2200 * _1828;
    float _2205 = _1551 + _2204;
    float _2206 = _2200 * _1830;
    float _2207 = _1554 + _2206;
    float _2211 = rsqrt(dot(float3(_2203, _2205, _2207), float3(_2203, _2205, _2207)));
    float _2212 = _2203 * _2211;
    float _2213 = _2205 * _2211;
    float _2214 = _2207 * _2211;
    float _2215 = dot(float3(_2212, _2213, _2214), float3(_1617, _1618, _1619));
    float _2218 = _2215 * _2215;
    float _2219 = 1.0f - _2218;
    float _2220 = _2215 + 1.0f;
    float _2222 = min(max(_2220, 0.0f), 1.0f);
    float _2224 = _2222 * sqrt(_2219);
    float _2225 = _2224 * _2224;
    float _2240 = min(max((((-0.799999952f) - (_1898 * 0.180000022f)) + (_2225 * (3.0f - (_2222 * 2.0f)))) / (0.360000014f - (_1898 * 0.324000001f)), 0.0f), 1.0f);
    float _2265 = (min(max(((_2240 * _2240) * ((((_1643 * 0.5f) * _1944) + 0.5f) * _1947)) * (3.0f - (_2240 * 2.0f)), 0.0f), 1.0f) * _995) * StripePattern.SampleBias(anisotropicWrap, float2(P.UVPair.x * 60.0f, P.UVPair.y), MaterialMipBias()).x;
    float _2277 = ((_2222 * 0.64961201f) * _2265) * exp2(log2(max(abs(min(max(_2219, 0.0f), 1.0f)), 1.1920929e-07f)) * 1.04081631f);
    float _2283 = ((((_1962 * 0.369792014f) * _2277) - _2187) * _2265) + _2187;
    float _2289 = ((((_1965 * 0.139946997f) * _2277) - _2193) * _2265) + _2193;
    float _2295 = ((((_1968 * 0.0808919966f) * _2277) - _2199) * _2265) + _2199;
    float _2297 = (_1643 * 0.400000006f) + 1.10000002f;
    float _2298 = _209 - _1003;
    float _2299 = _210 - _1007;
    float _2300 = _211 - _1011;
    float _2315 = min(max((min(max(dot(float3((_2298 * 0.899999976f) + _1003, (_2299 * 0.899999976f) + _1007, (_2300 * 0.899999976f) + _1011), float3(_151, _150, _152)), 0.0f), 1.0f) + (-0.5f)) * 2.0f, 0.0f), 1.0f);
    float _2320 = ((_2315 * _2315) * _888) * (3.0f - (_2315 * 2.0f));
    float _2324 = (_2320 * ((_2283 * _2297) - _2283)) + _2283;
    float _2328 = (_2320 * ((_2289 * _2297) - _2289)) + _2289;
    float _2332 = (_2320 * ((_2295 * _2297) - _2295)) + _2295;
    float _2350 = min(max((min(max(dot(float3((_2298 * 0.100000001f) + _1003, (_2299 * 0.100000001f) + _1007, (_2300 * 0.100000001f) + _1011), float3(_151, _150, _152)), 0.0f), 1.0f) + (-0.400000006f)) * (-4.16666651f), 0.0f), 1.0f);
    float _2354 = (_2350 * _2350) * (3.0f - (_2350 * 2.0f));
    float _2368 = (_888 * 0.100000024f) + 0.899999976f;
    float _2369 = ((((_2324 * (-0.300000012f)) * _2354) + _2324) * _893) * _2368;
    float _2370 = ((((_2328 * (-0.300000012f)) * _2354) + _2328) * _893) * _2368;
    float _2371 = ((((_2332 * (-0.300000012f)) * _2354) + _2332) * _893) * _2368;
    float4 _2442 = StreakGradient.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    if ((((((_1175 + (-1.49900007f)) * _742) + 1.0f) * ((_742 > 0.99000001f) ? 0.0f : 1.0f)) + (-0.333299994f)) < 0.0f)
    {
        discard;
    }
    float4 _2481 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _2483 = _2481.w;
    float _2505 = rsqrt(dot(float3(P.Model2.xyz), float3(P.Model2.xyz)));
    float _2506 = P.Model2.x * _2505;
    float _2507 = P.Model2.y * _2505;
    float _2508 = P.Model2.z * _2505;
    float _2512 = rsqrt(dot(float3(P.Model3.xyz), float3(P.Model3.xyz)));
    float _2513 = P.Model3.x * _2512;
    float _2514 = P.Model3.y * _2512;
    float _2515 = P.Model3.z * _2512;
    float _2519 = rsqrt(dot(float3(P.Model4.xyz), float3(P.Model4.xyz)));
    float _2520 = P.Model4.x * _2519;
    float _2521 = P.Model4.y * _2519;
    float _2522 = P.Model4.z * _2519;
    float _2535 = P.Model2.w + dot(float3(dot(float3(_2506, _2507, _2508), float3(1.0f, 0.0f, 0.0f)), dot(float3(_2513, _2514, _2515), float3(1.0f, 0.0f, 0.0f)), dot(float3(_2520, _2521, _2522), float3(1.0f, 0.0f, 0.0f))), float3(3.0f, 0.0f, 0.0f));
    float _2548 = P.Model3.w + dot(float3(dot(float3(_2506, _2507, _2508), float3(0.0f, 1.0f, 0.0f)), dot(float3(_2513, _2514, _2515), float3(0.0f, 1.0f, 0.0f)), dot(float3(_2520, _2521, _2522), float3(0.0f, 1.0f, 0.0f))), float3(3.0f, 0.0f, 0.0f));
    float _2561 = P.Model4.w + dot(float3(dot(float3(_2506, _2507, _2508), float3(0.0f, 0.0f, 1.0f)), dot(float3(_2513, _2514, _2515), float3(0.0f, 0.0f, 1.0f)), dot(float3(_2520, _2521, _2522), float3(0.0f, 0.0f, 1.0f))), float3(3.0f, 0.0f, 0.0f));
    float _2562 = _426 - _2535;
    float _2563 = _427 - _2548;
    float _2564 = _428 - _2561;
    float _2568 = rsqrt(dot(float3(_2562, _2563, _2564), float3(_2562, _2563, _2564)));
    float _2569 = _2562 * _2568;
    float _2570 = _2563 * _2568;
    float _2571 = _2564 * _2568;
    float _2577 = min(max(dot(float3(_2569, _2570, _2571), float3(P.Model3.xyz)), 0.0f), 1.0f) + (-0.200000003f);
    float _2578 = _2577 / 0.800000012f;
    float _2580 = min(max(_2578, 0.0f), 1.0f);
    float _2585 = min(max(dot(float3(_2569, _2570, _2571), float3(P.Model2.xyz)), 0.0f), 1.0f);
    float _2586 = _2585 + 2.0f;
    float _2587 = _2586 / 3.0f;
    float _2589 = min(max(_2587, 0.0f), 1.0f);
    float _2590 = 1.0f - _2585;
    float _2591 = _2590 + 2.0f;
    float _2592 = _2591 / 3.0f;
    float _2594 = min(max(_2592, 0.0f), 1.0f);
    float _2598 = _2535 - P.Camera.x;
    float _2599 = (-0.0f) - _2598;
    float _2601 = _2548 - P.Camera.y;
    float _2602 = (-0.0f) - _2601;
    float _2604 = _2561 - P.Camera.z;
    float _2605 = (-0.0f) - _2604;
    float _2606 = dot(float3(_2599, _2602, _2605), float3(_151, _150, _152));
    float _2612 = _2606 * _2606;
    float _2613 = dot(float3(_2599, _2602, _2605), float3(_2599, _2602, _2605)) - _2612;
    float _2614 = max(_2613, 0.0f);
    float _2617 = min(max(_2614 * 0.00826446246f, 0.0f), 1.0f);
    float _2618 = 4.0f - _2614;
    float _2621 = _2606 + sqrt(max(_2618, 0.0f));
    float _2622 = _500 + _2621;
    float _2623 = _2622 * 0.0500000007f;
    float _2625 = min(max(_2623, 0.0f), 1.0f);
    float _2628 = _2625 * ((_2621 < 0.0f) ? 0.0f : 1.0f);
    float _2629 = _2628 * _2628;
    float _2630 = _109 - P.Model2.w;
    float _2631 = _111 - P.Model3.w;
    float _2632 = _113 - P.Model4.w;
    float _2638 = (((_2631 * _2631) + (_2630 * _2630)) + (_2632 * _2632)) * 2.27373675e-13f;
    float _2643 = min(max((sqrt(_2638) * 190650.203f) + (-0.909090996f), 0.0f), 1.0f);
    float _2644 = _2580 * _2589;
    float _2645 = _2644 * _2594;
    float _2646 = _2645 * _2645;
    float _2675 = min(max((((((3.0f - (_2589 * 2.0f)) * (3.0f - (_2580 * 2.0f))) * (3.0f - (_2594 * 2.0f))) * _2646) * min(max(((3.0f - (_2625 * 2.0f)) * (1.0f - ((_2617 * _2617) * (3.0f - (_2617 * 2.0f))))) * _2629, 0.0f), 1.0f)) * (1.0f - ((_2643 * _2643) * (3.0f - (_2643 * 2.0f)))), 0.0f), 1.0f);
    float _2677 = min(max(_2675, 0.0f), 1.0f);
    float _2686 = (_2483 + (-1.0f)) + (((_2677 * _2677) * (min(_2483, 0.200000003f) - _2483)) * (3.0f - (_2677 * 2.0f)));
    float _2688 = (_2686 * 0.200000003f) + 1.0f;
    float _2692 = P.Visibility.x * P.Visibility.x;
    float _2696;
    float _2697;
    float _2698;
    float _2699;
    if (_253)
    {
        _2696 = P.KeyDirection.x;
        _2697 = P.KeyDirection.y;
        _2698 = P.KeyDirection.z;
        _2699 = ((_2692 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _2696 = -0.383022219f;
        _2697 = -0.178606197f;
        _2698 = 0.906307817f;
        _2699 = _2692;
    }
    float _2703 = rsqrt(dot(float3(_2696, _2697, _2698), float3(_2696, _2697, _2698)));
    float _2704 = _2703 * _2696;
    float _2705 = _2703 * _2697;
    float _2706 = _2703 * _2698;
    float _2710 = rsqrt(dot(float3(_2704, _2705, _2706), float3(_2704, _2705, _2706)));
    float _2711 = _2710 * _2704;
    float _2712 = _2710 * _2705;
    float _2713 = _2710 * _2706;
    float _2714 = dot(float3(_151, _150, _152), float3(_2711, _2712, _2713));
    float _2719 = min(max(_2675 * 1.66666663f, 0.0f), 1.0f);
    float _2724 = ((_2719 * _2719) * 0.400000006f) * (3.0f - (_2719 * 2.0f));
    float _2761 = min(max(((((-1.39999998f) - (((min(max(_2714, 0.0f), 1.0f) * 0.200000018f) + (-0.099999994f)) * abs(_2714))) + ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias()).y) + ((dot(float3((_2724 * (_2569 - _360)) + _360, (_2724 * (_2570 - _362)) + _362, (_2724 * (_2571 - _364)) + _364), float3(_2711, _2712, _2713)) + 1.0f) * 0.5f)) * 5.0f, 0.0f), 1.0f);
    float _2763 = rsqrt(_2638) * 4.76837158e-07f;
    Result.x = min(max((((((_745 * (3.5f - (_637 * 2.0f))) + ((_610 * _242) * _625)) + (((((_1232 * ((_958 - _849) + ((_962 - _958) * 0.200000003f))) + _849) * _1343) * _1324) * (((min(max(abs(_1336 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1257) + 1.0f))) + _2369) + ((_2283 - _2369) * _568)) + ((_225 * 8.0f) * _2442.x), 0.0f), 32256.0f);
    Result.y = min(max((((((_745 * ((_638 + 1.23076892f) + (((0.0281457901f - _638) - (_727 * 1.19419813f)) * 0.5f))) + (((_242 * 0.356400013f) * _610) * _625)) + _2370) + ((((_1343 * 0.533334017f) * ((_1232 * ((_960 - _850) + ((_962 - _960) * 0.200000003f))) + _850)) * _1324) * (((min(max(2.0f - abs(_1336 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1257) + 1.0f))) + ((_2289 - _2370) * _568)) + ((_225 * 1.53999996f) * _2442.y), 0.0f), 32256.0f);
    Result.z = min(max((((_2371 + (((_744 * 0.5f) * (0.799999952f - (_727 * 0.799999952f))) * _742)) + ((_2295 - _2371) * _568)) + ((((_1343 * 0.199999988f) * ((_1232 * ((_961 - _851) + ((_962 - _961) * 0.200000003f))) + _851)) * _1324) * (((min(max(2.0f - abs(_1336 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1257) + 1.0f))) + ((_225 * 0.400000095f) * _2442.z), 0.0f), 32256.0f);
    Result.w = ((min(max((min((_2761 * _2761) * (3.0f - (_2761 * 2.0f)), _2699) * (((_2686 * 0.5f) + 1.0f) - _2688)) + _2688, 0.0f), 1.0f) + (-1.0f)) * min(max(dot(float3(_2763 * _2630, _2763 * _2631, _2763 * _2632), float3(_151, _150, _152)), 0.0f), 1.0f)) + 1.0f;
    if (scenePass.surfaceLayerPass != SurfaceLayerColor) { Result.rgb += EvaluateHairSpots(Input, FrontFace); }
    return SurfaceOutput(ApplySurfaceFog(Input, Result.rgb), Result.a);
}

void CustomDepthPSMain(VertexOutput Input)
{
    clip(GetHairCoverage(Input, CustomTipDissolve));
}
