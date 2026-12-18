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
    float _94 = (-0.0f) - _91;
    float _96 = (-0.0f) - _92;
    float _97 = (-0.0f) - _93;
    float _103 = rsqrt(dot(float3(_94, _96, _97), float3(_94, _96, _97)));
    float4 _113 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float4 _127 = CoverageMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _129 = _127.y;
    float _138 = ((_129 * 0.200000048f) + 1.29999995f) * P.Model1.y;
    float _149;
    if (!(_138 <= 2.98023295e-08f))
    {
        _149 = exp2(log2(_138) * ((_129 * 1.5f) + 2.5f));
    }
    else
    {
        _149 = 0.0f;
    }
    float _151 = min(max(_149, 0.0f), 1.0f);
    float _158 = ((((-0.5f) - (_151 * 0.099999994f)) * _151) + 1.0f) * _113.x;
    float _165 = ((((-0.706590414f) - (_151 * 0.0529469252f)) * _151) + 1.0f) * _113.y;
    float _172 = ((((-0.986860752f) - (_151 * 0.01313922f)) * _151) + 1.0f) * _113.z;
    float _180 = 1.0f - (dot(float3(_158, _165, _172), float3(0.300000012f, 0.589999974f, 0.109999999f)) * 0.300000012f);
    float _181 = _158 * _180;
    float _182 = _165 * _180;
    float _183 = _172 * _180;
    float _189 = P.Visibility.z * P.Visibility.z;
    float _190 = P.Visibility.x * P.Visibility.x;
    float _204;
    float _206;
    float _207;
    float _208;
    float _210;
    float _212;
    float _214;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _200 = P.KeyEnergy.x * 0.318309993f;
        float _202 = P.KeyEnergy.y * 0.318309993f;
        float _203 = P.KeyEnergy.z * 0.318309993f;
        _204 = _200;
        _206 = _202;
        _207 = _203;
        _208 = P.KeyDirection.x;
        _210 = P.KeyDirection.y;
        _212 = P.KeyDirection.z;
        _214 = ((_190 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _204 = 1.11408496f;
        _206 = 1.11408496f;
        _207 = 1.11408496f;
        _208 = -0.383022219f;
        _210 = -0.178606197f;
        _212 = 0.906307817f;
        _214 = _190;
    }
    float _215 = min(_214, _189);
    float _216 = _204 * _215;
    float _217 = _206 * _215;
    float _218 = _207 * _215;
    float _219 = dot(float3(_216, _217, _218), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _225 = rsqrt(dot(float3(_208, _210, _212), float3(_208, _210, _212)));
    float _226 = _225 * _208;
    float _227 = _225 * _210;
    float _228 = _225 * _212;
    float _232 = rsqrt(dot(float3(_226, _227, _228), float3(_226, _227, _228)));
    float _233 = _232 * _226;
    float _234 = _232 * _227;
    float _235 = _232 * _228;
    float _239 = dot(float3(_103 * _94, _103 * _96, _103 * _97), float3(_233, _234, _235));
    float _243 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _246 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _252 = 1.0f - dot(1.0f.xx, float2(abs(_243), abs(_246)));
    float _254 = max((-0.0f) - _252, 0.0f);
    float _255 = (-0.0f) - _254;
    float _258 = ((_243 >= 0.0f) ? _255 : _254) + _243;
    float _261 = ((_246 >= 0.0f) ? _255 : _254) + _246;
    float _265 = rsqrt(dot(float3(_258, _261, _252), float3(_258, _261, _252)));
    float _266 = _258 * _265;
    float _267 = _261 * _265;
    float _268 = _265 * _252;
    float _271 = mad(_268, P.Normal.x, mad(_267, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _266 * P.Tangent.x));
    float _274 = mad(_268, P.Normal.y, mad(_267, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _266 * P.Tangent.y));
    float _277 = mad(_268, P.Normal.z, mad(_267, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _266 * P.Tangent.z));
    float _333 = min(max(((((-1.39999998f) - (((min(max(_239, 0.0f), 1.0f) * 0.200000018f) + (-0.099999994f)) * abs(_239))) + ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias()).y) + ((dot(float2(mad(_277, P.ViewRight.z, mad(_274, P.ViewRight.y, P.ViewRight.x * _271)), mad(_277, P.ViewUp.z, mad(_274, P.ViewUp.y, P.ViewUp.x * _271))), float2(mad(_235, P.ViewRight.z, mad(_234, P.ViewRight.y, P.ViewRight.x * _233)), mad(_235, P.ViewUp.z, mad(_234, P.ViewUp.y, P.ViewUp.x * _233)))) + 1.0f) * 0.5f)) * 5.0f, 0.0f), 1.0f);
    float _341 = min(((_333 * _333) * HairOutlineAccessoryVisibility(Input)) * (3.0f - (_333 * 2.0f)) * _189, _214);
    float _345 = _341 * (((_219 - _216) * 0.5f) + _216);
    float _349 = _341 * (((_219 - _217) * 0.5f) + _217);
    float _353 = _341 * (((_219 - _218) * 0.5f) + _218);
    float _355 = max(_345, max(_349, _353));
    float _359 = 0.5f - (_214 * 0.400000006f);
    float _363;
    float _364;
    float _365;
    if (_355 > 1.0f)
    {
        _363 = _349 / _355;
        _364 = _345 / _355;
        _365 = _353 / _355;
    }
    else
    {
        _363 = _349;
        _364 = _345;
        _365 = _353;
    }
    float _366 = _181 * _364;
    float _367 = _182 * _363;
    float _368 = _366 - _181;
    float _369 = _367 - _182;
    float _370 = _359 * _368;
    float _371 = _359 * _369;
    float _372 = _181 + _370;
    float _373 = _182 + _371;
    float _377 = (((_365 * _183) - _183) * _359) + _183;
    bool _378 = _373 < _377;
    float _379 = _378 ? _377 : _373;
    float _380 = _378 ? _373 : _377;
    bool _381 = _372 < _379;
    float _382 = _381 ? _379 : _372;
    float _383 = _381 ? _372 : _379;
    float _385 = _382 - min(_383, _380);
    float _389 = (_385 / (_382 + 1.00000001e-10f)) * 1.20000005f;
    float _394 = _382 * ((_341 * 0.099999994f) + 0.349999994f);
    float _407 = abs((_381 ? (_378 ? 0.666666687f : (-0.333333343f)) : (_378 ? (-1.0f) : 0.0f)) + ((_383 - _380) / ((_385 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_394 * _345) * (((min(max(abs(_407 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _389) + 1.0f);
    Result.y = (_394 * _349) * (((min(max(2.0f - abs(_407 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _389) + 1.0f);
    Result.z = (_394 * _353) * (((min(max(2.0f - abs(_407 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _389) + 1.0f);
    Result.w = 0.0f;
    return GetViewUniforms().linearOutput ? Result : SurfaceOutput(Result.rgb, 1);
}
