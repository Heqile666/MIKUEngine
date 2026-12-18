// @domain Surface
// @pass CartoonOutline
// @vertexModifier ModifySurfaceVertex
float3 OutlineSettings = float3(10, 0.001, 0.5); // @group("Outline")
// Generated from DXIL. See the material program manifest for stage and resource bindings.
#include "PortraitHairParameters.hlsli" // @parameters
#include "PortraitSpotParameters.hlsli" // @parameters
#include "PortraitProbeParameters.hlsli" // @parameters
#include "PortraitHairInputs.hlsli"
#include "PortraitHairOutlineInputs.hlsli"
#include "Lighting/BoneTransform.hlsli"
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
float4 HeadPosition = float4(0, 0, 0, 0); // @primitiveData
#define PORTRAIT_UNMASKED_OUTLINE 1
#include "PortraitOutline.hlsli"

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
    if (HeadPosition.w > 0)
    {
        float4x4 Model = GetDrawTransform(Input).localToWorld;
        float3x3 Basis = (float3x3)GetViewUniforms().worldToReference;
        float3 Origin = mul(Basis, mul(Model, float4(HeadPosition.xyz, 1)).xyz) * 100;
        float3x3 Transform = mul(Basis, (float3x3)Model);
        P.Model2 = float4(normalize(mul(Transform, RotateByBone(HeadUp, HeadRotation))), Origin.x);
        P.Model3 = float4(normalize(mul(Transform, RotateByBone(HeadForward, HeadRotation))), Origin.y);
        P.Model4 = float4(normalize(mul(Transform, RotateByBone(HeadRight, HeadRotation))), Origin.z);
    }
    float4 Result = 0;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _89 = Expanded.x;
    float _90 = Expanded.y;
    float _91 = Expanded.z;
    float _96 = _89 + P.Camera.x;
    float _98 = _90 + P.Camera.y;
    float _100 = _91 + P.Camera.z;
    float _101 = (-0.0f) - _89;
    float _103 = (-0.0f) - _90;
    float _104 = (-0.0f) - _91;
    float _110 = rsqrt(dot(float3(_101, _103, _104), float3(_101, _103, _104)));
    float _115 = P.Projection.w * 0.0f;
    float _130;
    float _131;
    float _132;
    if (!(_115 >= 1.0f))
    {
        float _118 = _110 * _101;
        float _119 = _110 * _103;
        float _120 = _110 * _104;
        _130 = _119;
        _131 = _118;
        _132 = _120;
    }
    else
    {
        float _125 = (-0.0f) - P.ViewForward.x;
        float _127 = (-0.0f) - P.ViewForward.y;
        float _129 = (-0.0f) - P.ViewForward.z;
        _130 = _127;
        _131 = _125;
        _132 = _129;
    }
    float4 _142 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _145 = _142.x;
    float _146 = _142.y;
    float _147 = _142.z;
    float _172 = rsqrt(dot(float3(P.Model2.xyz), float3(P.Model2.xyz)));
    float _173 = P.Model2.x * _172;
    float _174 = P.Model2.y * _172;
    float _175 = P.Model2.z * _172;
    float _179 = rsqrt(dot(float3(P.Model3.xyz), float3(P.Model3.xyz)));
    float _180 = P.Model3.x * _179;
    float _181 = P.Model3.y * _179;
    float _182 = P.Model3.z * _179;
    float _186 = rsqrt(dot(float3(P.Model4.xyz), float3(P.Model4.xyz)));
    float _187 = P.Model4.x * _186;
    float _188 = P.Model4.y * _186;
    float _189 = P.Model4.z * _186;
    float _203 = P.Model2.w + dot(float3(dot(float3(_173, _174, _175), float3(1.0f, 0.0f, 0.0f)), dot(float3(_180, _181, _182), float3(1.0f, 0.0f, 0.0f)), dot(float3(_187, _188, _189), float3(1.0f, 0.0f, 0.0f))), float3(3.0f, 0.0f, 0.0f));
    float _216 = P.Model3.w + dot(float3(dot(float3(_173, _174, _175), float3(0.0f, 1.0f, 0.0f)), dot(float3(_180, _181, _182), float3(0.0f, 1.0f, 0.0f)), dot(float3(_187, _188, _189), float3(0.0f, 1.0f, 0.0f))), float3(3.0f, 0.0f, 0.0f));
    float _229 = P.Model4.w + dot(float3(dot(float3(_173, _174, _175), float3(0.0f, 0.0f, 1.0f)), dot(float3(_180, _181, _182), float3(0.0f, 0.0f, 1.0f)), dot(float3(_187, _188, _189), float3(0.0f, 0.0f, 1.0f))), float3(3.0f, 0.0f, 0.0f));
    float _230 = _96 + 0.0f;
    float _231 = _230 - _203;
    float _232 = _98 + 0.0f;
    float _233 = _232 - _216;
    float _234 = _100 + 0.0f;
    float _235 = _234 - _229;
    float _239 = rsqrt(dot(float3(_231, _233, _235), float3(_231, _233, _235)));
    float _240 = _231 * _239;
    float _241 = _233 * _239;
    float _242 = _235 * _239;
    float _248 = min(max(dot(float3(_240, _241, _242), float3(P.Model3.xyz)), 0.0f), 1.0f) + (-0.200000003f);
    float _250 = _248 / 0.800000012f;
    float _253 = min(max(_250, 0.0f), 1.0f);
    float _258 = min(max(dot(float3(_240, _241, _242), float3(P.Model2.xyz)), 0.0f), 1.0f);
    float _259 = _258 + 2.0f;
    float _261 = _259 / 3.0f;
    float _263 = min(max(_261, 0.0f), 1.0f);
    float _264 = 1.0f - _258;
    float _266 = min(max(_264, 0.0f), 1.0f);
    float _270 = _203 - P.Camera.x;
    float _271 = (-0.0f) - _270;
    float _273 = _216 - P.Camera.y;
    float _274 = (-0.0f) - _273;
    float _276 = _229 - P.Camera.z;
    float _277 = (-0.0f) - _276;
    float _278 = dot(float3(_271, _274, _277), float3(_131, _130, _132));
    float _284 = _278 * _278;
    float _285 = dot(float3(_271, _274, _277), float3(_271, _274, _277)) - _284;
    float _286 = max(_285, 0.0f);
    float _290 = min(max(_286 * 0.00826446246f, 0.0f), 1.0f);
    float _291 = 4.0f - _286;
    float _295 = _278 + sqrt(max(_291, 0.0f));
    float _296 = _90 * _90;
    float _297 = _89 * _89;
    float _298 = _297 + _296;
    float _299 = _91 * _91;
    float _300 = _298 + _299;
    float _304 = 9.5f - max(sqrt(_300), 9.99999975e-05f);
    float _306 = _295 + _304;
    float _307 = _306 * 0.0500000007f;
    float _310 = min(max(_307, 0.0f), 1.0f);
    float _313 = ((_295 < 0.0f) ? 0.0f : 1.0f) * _310;
    float _314 = _313 * _313;
    float _315 = _96 - P.Model2.w;
    float _316 = _98 - P.Model3.w;
    float _317 = _100 - P.Model4.w;
    float _331 = min(max((sqrt((((_316 * _316) + (_315 * _315)) + (_317 * _317)) * 2.27373675e-13f) * 190650.203f) + (-0.909090996f), 0.0f), 1.0f);
    float _332 = _253 * _263;
    float _333 = _332 * _266;
    float _334 = _333 * _333;
    float _364 = min(max((((((3.0f - (_263 * 2.0f)) * (3.0f - (_253 * 2.0f))) * (3.0f - (_266 * 2.0f))) * _334) * min(max(((3.0f - (_310 * 2.0f)) * (1.0f - ((_290 * _290) * (3.0f - (_290 * 2.0f))))) * _314, 0.0f), 1.0f)) * (1.0f - ((_331 * _331) * (3.0f - (_331 * 2.0f)))), 0.0f), 1.0f) * 0.5f;
    float _369 = (_364 * (0.701102018f - _145)) + _145;
    float _373 = (_364 * (0.368012995f - _146)) + _146;
    float _377 = (_364 * (0.326072991f - _147)) + _147;
    float _385 = 1.0f - (dot(float3(_369, _373, _377), float3(0.300000012f, 0.589999974f, 0.109999999f)) * 0.300000012f);
    float _386 = _369 * _385;
    float _387 = _373 * _385;
    float _388 = _377 * _385;
    float _394 = P.Visibility.z * P.Visibility.z;
    float _395 = P.Visibility.x * P.Visibility.x;
    float _408;
    float _410;
    float _411;
    float _412;
    float _414;
    float _416;
    float _418;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _404 = P.KeyEnergy.x * 0.318309993f;
        float _406 = P.KeyEnergy.y * 0.318309993f;
        float _407 = P.KeyEnergy.z * 0.318309993f;
        _408 = _404;
        _410 = _406;
        _411 = _407;
        _412 = P.KeyDirection.x;
        _414 = P.KeyDirection.y;
        _416 = P.KeyDirection.z;
        _418 = ((_395 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _408 = 1.11408496f;
        _410 = 1.11408496f;
        _411 = 1.11408496f;
        _412 = -0.383022219f;
        _414 = -0.178606197f;
        _416 = 0.906307817f;
        _418 = _395;
    }
    float _419 = min(_418, _394);
    float _420 = _408 * _419;
    float _421 = _410 * _419;
    float _422 = _411 * _419;
    float _423 = dot(float3(_420, _421, _422), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _429 = rsqrt(dot(float3(_412, _414, _416), float3(_412, _414, _416)));
    float _430 = _429 * _412;
    float _431 = _429 * _414;
    float _432 = _429 * _416;
    float _436 = rsqrt(dot(float3(_430, _431, _432), float3(_430, _431, _432)));
    float _437 = _436 * _430;
    float _438 = _436 * _431;
    float _439 = _436 * _432;
    float _440 = dot(float3(_131, _130, _132), float3(_437, _438, _439));
    float _445 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _447 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _453 = 1.0f - dot(1.0f.xx, float2(abs(_445), abs(_447)));
    float _455 = max((-0.0f) - _453, 0.0f);
    float _456 = (-0.0f) - _455;
    float _459 = ((_445 >= 0.0f) ? _456 : _455) + _445;
    float _462 = ((_447 >= 0.0f) ? _456 : _455) + _447;
    float _466 = rsqrt(dot(float3(_459, _462, _453), float3(_459, _462, _453)));
    float _467 = _459 * _466;
    float _468 = _462 * _466;
    float _469 = _466 * _453;
    float _472 = mad(_469, P.Normal.x, mad(_468, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _467 * P.Tangent.x));
    float _475 = mad(_469, P.Normal.y, mad(_468, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _467 * P.Tangent.y));
    float _478 = mad(_469, P.Normal.z, mad(_468, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _467 * P.Tangent.z));
    float _533 = min(max(((((-1.39999998f) - (((min(max(_440, 0.0f), 1.0f) * 0.200000018f) + (-0.099999994f)) * abs(_440))) + ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias()).y) + ((dot(float2(mad(_478, P.ViewRight.z, mad(_475, P.ViewRight.y, P.ViewRight.x * _472)), mad(_478, P.ViewUp.z, mad(_475, P.ViewUp.y, P.ViewUp.x * _472))), float2(mad(_439, P.ViewRight.z, mad(_438, P.ViewRight.y, P.ViewRight.x * _437)), mad(_439, P.ViewUp.z, mad(_438, P.ViewUp.y, P.ViewUp.x * _437)))) + 1.0f) * 0.5f)) * 5.0f, 0.0f), 1.0f);
    float _540 = min(((_533 * _533) * HairOutlineAccessoryVisibility(Input)) * (3.0f - (_533 * 2.0f)) * _394, _418);
    float _544 = _540 * (((_423 - _420) * 0.5f) + _420);
    float _548 = _540 * (((_423 - _421) * 0.5f) + _421);
    float _552 = _540 * (((_423 - _422) * 0.5f) + _422);
    float _554 = max(_544, max(_548, _552));
    float _558 = 0.5f - (_418 * 0.400000006f);
    float _562;
    float _563;
    float _564;
    if (_554 > 1.0f)
    {
        _562 = _548 / _554;
        _563 = _544 / _554;
        _564 = _552 / _554;
    }
    else
    {
        _562 = _548;
        _563 = _544;
        _564 = _552;
    }
    float _565 = _386 * _563;
    float _566 = _387 * _562;
    float _567 = _565 - _386;
    float _568 = _566 - _387;
    float _569 = _558 * _567;
    float _570 = _558 * _568;
    float _571 = _386 + _569;
    float _572 = _387 + _570;
    float _576 = (((_564 * _388) - _388) * _558) + _388;
    bool _577 = _572 < _576;
    float _578 = _577 ? _576 : _572;
    float _579 = _577 ? _572 : _576;
    bool _580 = _571 < _578;
    float _581 = _580 ? _578 : _571;
    float _582 = _580 ? _571 : _578;
    float _584 = _581 - min(_582, _579);
    float _588 = (_584 / (_581 + 1.00000001e-10f)) * 1.20000005f;
    float _594 = _581 * ((_540 * 0.099999994f) + 0.349999994f);
    float _607 = abs((_580 ? (_577 ? 0.666666687f : (-0.333333343f)) : (_577 ? (-1.0f) : 0.0f)) + ((_582 - _579) / ((_584 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_594 * _544) * (((min(max(abs(_607 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _588) + 1.0f);
    Result.y = (_594 * _548) * (((min(max(2.0f - abs(_607 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _588) + 1.0f);
    Result.z = (_594 * _552) * (((min(max(2.0f - abs(_607 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _588) + 1.0f);
    Result.w = 0.0f;
    return GetViewUniforms().linearOutput ? Result : SurfaceOutput(Result.rgb, 1);
}
