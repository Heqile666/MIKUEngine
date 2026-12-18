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
#define PORTRAIT_UNMASKED_OUTLINE 1
#include "../../../../Shaders/Surfaces/Portrait/PortraitOutline.hlsli"

// Only the depth draw tests coverage. Color uses the resulting equal depth.
float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    // The source depth program is opaque for this strand material.
    SurfaceMask = float4(1, 1, 1, 1);
    return 0;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FPortraitInputs P = GetHairOutlineInputs(Input);
    float4 Result = 0;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _85 = Expanded.x;
    float _86 = Expanded.y;
    float _87 = Expanded.z;
    float _88 = (-0.0f) - _85;
    float _90 = (-0.0f) - _86;
    float _91 = (-0.0f) - _87;
    float _97 = rsqrt(dot(float3(_88, _90, _91), float3(_88, _90, _91)));
    float4 _107 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _110 = _107.x;
    float _120 = 1.0f - (dot(float3(_110, _107.yz), float3(0.300000012f, 0.589999974f, 0.109999999f)) * 0.300000012f);
    float _121 = _120 * _110;
    float _122 = _120 * _107.y;
    float _123 = _120 * _107.z;
    float _129 = P.Visibility.z * P.Visibility.z;
    float _130 = P.Visibility.x * P.Visibility.x;
    float _149;
    float _151;
    float _152;
    float _153;
    float _155;
    float _157;
    float _159;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _145 = P.KeyEnergy.x * 0.318309993f;
        float _147 = P.KeyEnergy.y * 0.318309993f;
        float _148 = P.KeyEnergy.z * 0.318309993f;
        _149 = _145;
        _151 = _147;
        _152 = _148;
        _153 = P.KeyDirection.x;
        _155 = P.KeyDirection.y;
        _157 = P.KeyDirection.z;
        _159 = ((_130 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _149 = 1.11408496f;
        _151 = 1.11408496f;
        _152 = 1.11408496f;
        _153 = -0.383022219f;
        _155 = -0.178606197f;
        _157 = 0.906307817f;
        _159 = _130;
    }
    float _160 = min(_159, _129);
    float _161 = _149 * _160;
    float _162 = _151 * _160;
    float _163 = _152 * _160;
    float _164 = dot(float3(_161, _162, _163), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _170 = rsqrt(dot(float3(_153, _155, _157), float3(_153, _155, _157)));
    float _171 = _170 * _153;
    float _172 = _170 * _155;
    float _173 = _170 * _157;
    float _177 = rsqrt(dot(float3(_171, _172, _173), float3(_171, _172, _173)));
    float _178 = _177 * _171;
    float _179 = _177 * _172;
    float _180 = _177 * _173;
    float _184 = dot(float3(_97 * _88, _97 * _90, _97 * _91), float3(_178, _179, _180));
    float _189 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _192 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _198 = 1.0f - dot(1.0f.xx, float2(abs(_189), abs(_192)));
    float _200 = max((-0.0f) - _198, 0.0f);
    float _201 = (-0.0f) - _200;
    float _204 = ((_189 >= 0.0f) ? _201 : _200) + _189;
    float _207 = ((_192 >= 0.0f) ? _201 : _200) + _192;
    float _211 = rsqrt(dot(float3(_204, _207, _198), float3(_204, _207, _198)));
    float _212 = _204 * _211;
    float _213 = _207 * _211;
    float _214 = _211 * _198;
    float _217 = mad(_214, P.Normal.x, mad(_213, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _212 * P.Tangent.x));
    float _220 = mad(_214, P.Normal.y, mad(_213, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _212 * P.Tangent.y));
    float _223 = mad(_214, P.Normal.z, mad(_213, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _212 * P.Tangent.z));
    float _279 = min(max(((((-1.39999998f) - (((min(max(_184, 0.0f), 1.0f) * 0.200000018f) + (-0.099999994f)) * abs(_184))) + ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias()).y) + ((dot(float2(mad(_223, P.ViewRight.z, mad(_220, P.ViewRight.y, P.ViewRight.x * _217)), mad(_223, P.ViewUp.z, mad(_220, P.ViewUp.y, P.ViewUp.x * _217))), float2(mad(_180, P.ViewRight.z, mad(_179, P.ViewRight.y, P.ViewRight.x * _178)), mad(_180, P.ViewUp.z, mad(_179, P.ViewUp.y, P.ViewUp.x * _178)))) + 1.0f) * 0.5f)) * 5.0f, 0.0f), 1.0f);
    float _287 = min(((_279 * _279) * HairOutlineAccessoryVisibility(Input)) * (3.0f - (_279 * 2.0f)) * _129, _159);
    float _291 = _287 * (((_164 - _161) * 0.5f) + _161);
    float _295 = _287 * (((_164 - _162) * 0.5f) + _162);
    float _299 = _287 * (((_164 - _163) * 0.5f) + _163);
    float _301 = max(_291, max(_295, _299));
    float _305 = 0.5f - (_159 * 0.400000006f);
    float _309;
    float _310;
    float _311;
    if (_301 > 1.0f)
    {
        _309 = _295 / _301;
        _310 = _291 / _301;
        _311 = _299 / _301;
    }
    else
    {
        _309 = _295;
        _310 = _291;
        _311 = _299;
    }
    float _312 = _121 * _310;
    float _313 = _122 * _309;
    float _314 = _312 - _121;
    float _315 = _313 - _122;
    float _316 = _305 * _314;
    float _317 = _305 * _315;
    float _318 = _121 + _316;
    float _319 = _122 + _317;
    float _323 = (((_311 * _123) - _123) * _305) + _123;
    bool _324 = _319 < _323;
    float _325 = _324 ? _323 : _319;
    float _326 = _324 ? _319 : _323;
    bool _327 = _318 < _325;
    float _328 = _327 ? _325 : _318;
    float _329 = _327 ? _318 : _325;
    float _331 = _328 - min(_329, _326);
    float _335 = (_331 / (_328 + 1.00000001e-10f)) * 1.20000005f;
    float _341 = _328 * ((_287 * 0.099999994f) + 0.349999994f);
    float _354 = abs((_327 ? (_324 ? 0.666666687f : (-0.333333343f)) : (_324 ? (-1.0f) : 0.0f)) + ((_329 - _326) / ((_331 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_341 * _291) * (((min(max(abs(_354 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _335) + 1.0f);
    Result.y = (_341 * _295) * (((min(max(2.0f - abs(_354 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _335) + 1.0f);
    Result.z = (_341 * _299) * (((min(max(2.0f - abs(_354 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _335) + 1.0f);
    Result.w = 0.0f;
    return GetViewUniforms().linearOutput ? Result : SurfaceOutput(Result.rgb, 1);
}
