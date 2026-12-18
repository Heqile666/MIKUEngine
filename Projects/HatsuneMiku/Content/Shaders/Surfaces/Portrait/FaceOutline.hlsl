// @domain Surface
// @pass CartoonOutline
// @vertexModifier ModifySurfaceVertex
// Generated from the outline pixel program. See Docs/CharacterMaterialPrograms.md.
float3 OutlineSettings = float3(10, 0.001, 0.5); // @group("Outline")
float3 HeadUpLocal = float3(0, 1, 0); // @group("Face")
float3 HeadForwardLocal = float3(0, 0, 1); // @group("Face")
float3 HeadSideLocal = float3(-1, 0, 0); // @group("Face")
float4 FaceLightRotation = float4(0, 0, 0, 1); // @group("Face")
float2 DirectionControl = float2(1, 0); // @group("Face") @label("Direction override and mask bias")
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 1, 1);
Texture2D MouthMasks; // @default(black)
Texture2D BaseColorMap; // @srgb
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
float3 SDFDirectionLocator = float3(0, 0, 0); // @group("Face")
#include "Lighting/BoneTransform.hlsli"
Texture2D ShadingMasks; // @default(black)
Texture2D SideMask; // @default(black)
Texture2D DetailMask; // @default(black)
Texture2D DitherNoise; // @default(black)
#define PORTRAIT_UNMASKED_OUTLINE 1
#include "PortraitViewInputs.hlsli"
#include "PortraitOutline.hlsli"
#include "PortraitDither.hlsli"

// Only the outline depth draw clips alpha. The color draw tests equal depth.
float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    float Alpha = BaseColorMap.SampleLevel(anisotropicClamp, Input.uv, -1).a;
    clip(PortraitDitherCoverage(Input, Alpha));
    SurfaceMask = float4(1, 1, 1, 1);
    return 0;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FPortraitInputs P = GetPortraitViewInputs(Input, false);
    float4 Result = 0;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _57 = Expanded.x;
    float _58 = Expanded.y;
    float _59 = Expanded.z;
    float _60 = (-0.0f) - _57;
    float _62 = (-0.0f) - _58;
    float _63 = (-0.0f) - _59;
    float _69 = rsqrt(dot(float3(_60, _62, _63), float3(_60, _62, _63)));
    float _74 = P.Projection.w * 0.0f;
    // Transform the primitive head axes to the same basis as the live key.
    float3x3 HeadTransform = mul((float3x3)GetViewUniforms().worldToReference, (float3x3)GetDrawTransform(Input).localToWorld);
    float3 HeadUp = normalize(mul(HeadTransform, RotateByBone(HeadUpLocal, HeadRotation)));
    float3 HeadForward = normalize(mul(HeadTransform, RotateByBone(HeadForwardLocal, HeadRotation)));
    float3 HeadSide = normalize(mul(HeadTransform, RotateByBone(HeadSideLocal, HeadRotation)));
    float4 Q = normalize(FaceLightRotation);
    float3 KeyVector = P.KeyDirection.xyz;
    float3 Adjusted = KeyVector + 2 * cross(Q.xyz, cross(Q.xyz, KeyVector) + Q.w * KeyVector);
    if (any(SDFDirectionLocator != 0))
    {
        Adjusted = normalize(HeadUp * SDFDirectionLocator.x + HeadForward * SDFDirectionLocator.y
                             + HeadSide * SDFDirectionLocator.z);
    }
    float4 FaceDirection = float4(DirectionControl.x, Adjusted);
    float4 _87 = BaseColorMap.SampleLevel(anisotropicClamp, float2(P.UVPair.xy), -1.0f);
    float _90 = _87.x;
    float _100 = 1.0f - (dot(float3(_90, _87.yz), float3(0.300000012f, 0.589999974f, 0.109999999f)) * 0.300000012f);
    float _101 = _100 * _90;
    float _102 = _100 * _87.y;
    float _103 = _100 * _87.z;
    float _108 = P.Visibility.x * P.Visibility.x;
    float _125;
    float _127;
    float _128;
    float _129;
    float _131;
    float _133;
    float _135;
    float _136;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _120 = _108 + (-1.0f);
        float _121 = P.KeyDirection.w * _120;
        float _122 = _121 + 1.0f;
        float _123 = P.KeyDirection.w * 0.0f;
        float _124 = _123 + 1.0f;
        _125 = P.KeyEnergy.x;
        _127 = P.KeyEnergy.y;
        _128 = P.KeyEnergy.z;
        _129 = P.KeyDirection.x;
        _131 = P.KeyDirection.y;
        _133 = P.KeyDirection.z;
        _135 = _122;
        _136 = _124;
    }
    else
    {
        _125 = 3.5f;
        _127 = 3.5f;
        _128 = 3.5f;
        _129 = -0.383022219f;
        _131 = -0.178606197f;
        _133 = 0.906307817f;
        _135 = _108;
        _136 = 1.0f;
    }
    float _230;
    float _232;
    float _234;
    float _141;
    float _147;
    float _152;
    float _157;
    float _158;
    float _159;
    float _163;
    float _164;
    float _165;
    float _172;
    float _176;
    float _179;
    float _180;
    float _203;
    float _208;
    float _212;
    float _216;
    float4 _219;
    float _220;
    bool _221;
    for (;;)
    {
        float _137 = 1.0f - _136;
        _141 = max(min(max(_137, 0.0f), 1.0f), 0.0f) * 0.0f;
        float4 _145 = MouthMasks.SampleBias(anisotropicClamp, float2(P.UVPair.xy), MaterialMipBias());
        _147 = _145.y;
        _152 = max(_145.w + (-0.0399999991f), 0.0f) * 1.04166675f;
        _157 = HeadForward.x;
        _158 = HeadForward.y;
        _159 = HeadForward.z;
        _163 = HeadSide.x;
        _164 = HeadSide.y;
        _165 = HeadSide.z;
        float _166 = min(_135, 1.0f);
        float _167 = _166 * _125;
        float _168 = _166 * _127;
        float _169 = _166 * _128;
        _172 = (_167 - (_167 * _141)) * 0.318309993f;
        _176 = (_168 - (_168 * _141)) * 0.318309993f;
        _179 = (_169 - (_169 * _141)) * 0.318309993f;
        _180 = dot(float3(_172, _176, _179), float3(0.300000012f, 0.589999974f, 0.109999999f));
        float _185 = (_135 < 0.00100000005f) ? 0.0f : 1.0f;
        float _186 = _129 + _157;
        float _187 = _185 * _186;
        float _188 = _187 - _157;
        float _189 = _131 + _158;
        float _190 = _185 * _189;
        float _191 = _190 - _158;
        float _192 = _133 + _159;
        float _193 = _185 * _192;
        float _194 = _193 - _159;
        float _199 = P.ViewForward.x * (-0.707106769f);
        float _201 = _199 - _188;
        float _202 = _141 * _201;
        _203 = _188 + _202;
        float _205 = P.ViewForward.y * (-0.707106769f);
        float _206 = _205 - _191;
        float _207 = _141 * _206;
        _208 = _191 + _207;
        float _209 = 0.707106769f - _194;
        float _211 = _141 * _209;
        _212 = _194 + _211;
        _216 = rsqrt(dot(float3(_203, _208, _212), float3(_203, _208, _212)));
        _219 = FaceDirection;
        _220 = _219.x;
        _221 = !(_220 >= 0.00100000005f);
        if (!_221)
        {
            float _225 = _220 + (-0.00100000005f);
            if (abs(_225) > 9.99999975e-06f)
            {
                _230 = _219.z;
                _232 = _219.y;
                _234 = _219.w;
                break;
            }
        }
        float _222 = _216 * _203;
        float _223 = _216 * _208;
        float _224 = _212 * _216;
        _230 = _223;
        _232 = _222;
        _234 = _224;
        break;
    }
    float _239 = ((_232 + _157) * 0.899999976f) - _157;
    float _242 = ((_230 + _158) * 0.899999976f) - _158;
    float _245 = ((_234 + _159) * 0.899999976f) - _159;
    float _260 = min(max((1.0f - abs(dot(float3(_232, _230, _234), float3(HeadUp.xyz)))) * 16.6666679f, 0.0f), 1.0f);
    float _266 = (_260 * _260) * (3.0f - (_260 * 2.0f));
    float _267 = _266 * _266;
    float _270 = (_267 * (_232 - _239)) + _239;
    float _273 = (_267 * (_230 - _242)) + _242;
    float _276 = (_267 * (_234 - _245)) + _245;
    float _280 = rsqrt(dot(float3(_270, _273, _276), float3(_270, _273, _276)));
    float _281 = _270 * _280;
    float _282 = _273 * _280;
    float _283 = _276 * _280;
    float _287 = dot(float3((-0.0f) - _163, (-0.0f) - _164, (-0.0f) - _165), float3(_281, _282, _283));
    float _295 = (!(_287 >= 0.0f)) ? (1.0f - P.UVPair.z) : P.UVPair.z;
    float4 _301 = ShadingMasks.SampleLevel(anisotropicClamp, float2(_295, P.UVPair.w), -1.0f);
    float _305 = dot(float3(_157, _158, _159), float3(_281, _282, _283));
    float _308 = dot(float3(_163, _164, _165), float3(_281, _282, _283));
    float _338 = min(max((((min(max((min(max(_301.x, 0.0f), 1.0f) + min(max(_301.y, 0.0f), 1.0f)) * 0.5f, 0.0f), 1.0f) * 0.908999979f) + 0.0954999998f) - min(max(1.0f - (((rsqrt(dot(float3(0.0f, _305, _308), float3(0.0f, _305, _308))) * _305) + 1.0f) * 0.5f), 0.0f), 1.0f)) * 10.0f, 0.0f), 1.0f);
    float _346 = min(max(((_338 * _338) * (3.0f - (_338 * 2.0f))) + DirectionControl.y, 0.0f), 1.0f);
    float _347 = dot(float3(_232, _230, _234), float3(_157, _158, _159));
    float _355 = min(max((_347 * 1.66666675f) + 1.16666675f, 0.0f), 1.0f);
    float _357 = P.UVPair.z + (-0.5f);
    float _359 = P.UVPair.w + (-0.5f);
    float _368 = min(max((0.149999976f - dot(float2(_357, _359), float2(_357, _359))) * 6.66666794f, 0.0f), 1.0f);
    float _372 = (_368 * _368) * (3.0f - (_368 * 2.0f));
    float _373 = 1.0f - _346;
    float _389 = ((_372 * (1.0f - (_373 * _373))) * ((((_372 * (max((_355 * _355) * (3.0f - (_355 * 2.0f)), 0.150000006f) + (-1.0f))) + 1.0f) * _346) - _346)) + _346;
    float _395 = min(max((_347 + (-0.200000003f)) * 3.33333325f, 0.0f), 1.0f);
    float _399 = (_395 * _395) * (3.0f - (_395 * 2.0f));
    float4 _405 = SideMask.SampleBias(anisotropicClamp, float2(P.UVPair.xy), MaterialMipBias());
    float _407 = _405.x;
    float _414 = min(max((_405.w + (-0.200000003f)) * 1.66666663f, 0.0f), 1.0f);
    float _423 = (((_414 * _414) * (3.0f - (_414 * 2.0f))) * (max(_389, min(_399, 0.5f)) - _389)) + _389;
    float _435;
    float _436;
    float _437;
    if (!(_74 >= 1.0f))
    {
        float _424 = _69 * _60;
        float _425 = _69 * _62;
        float _426 = _69 * _63;
        _435 = _425;
        _436 = _424;
        _437 = _426;
    }
    else
    {
        float _430 = (-0.0f) - P.ViewForward.x;
        float _432 = (-0.0f) - P.ViewForward.y;
        float _434 = (-0.0f) - P.ViewForward.z;
        _435 = _432;
        _436 = _430;
        _437 = _434;
    }
    float _438 = dot(float3(_436, _435, _437), float3(_157, _158, _159));
    float _442 = min(max(_438, 0.0f), 1.0f);
    float _443 = _442 * _442;
    float _444 = _443 * _443;
    float _445 = _407 + (-0.600000024f);
    float _447 = _347 * 2.0f;
    float _448 = _447 + 2.0f;
    float _452 = _444 * max(min(max(_448, 0.0f), 1.0f), 0.5f);
    float _453 = _445 + _452;
    float _454 = _453 * 2.5f;
    float _457 = min(max(_454, 0.0f), 1.0f);
    float _458 = _407 + (-0.199999988f);
    float _460 = _458 * 3.33333325f;
    float _462 = min(max(_460, 0.0f), 1.0f);
    float _468 = min(max(min(max(_287, 0.0f), 1.0f) * 6.66666651f, 0.0f), 1.0f);
    float _474 = min(max(min(max((-0.0f) - _287, 0.0f), 1.0f) * 6.66666651f, 0.0f), 1.0f);
    float _478 = P.UVPair.w + (-0.419999987f);
    float _480 = _478 * 2.63157868f;
    float _483 = min(max(_480, 0.0f), 1.0f);
    float _484 = _457 * _462;
    float _485 = _484 * _483;
    float _486 = _485 * _485;
    float _487 = dot(float3(_232, _230, _234), float3(_163, _164, _165));
    float _492 = min(max((-0.0f) - _487, 0.0f), 1.0f);
    float _506 = min(max(_405.y / max((1.0f - _492) - (((P.UVPair.x < 0.5f) ? 0.0f : 1.0f) * (min(max(_487, 0.0f), 1.0f) - _492)), 0.100000001f), 0.0f), 1.0f);
    float _510 = (_506 * _506) * (3.0f - (_506 * 2.0f));
    float _524 = min(max((((((_438 * 0.400000006f) + 0.200000048f) + _444) + (abs(_487) * (1.0f - _444))) + _510) * 0.625f, 0.0f), 1.0f);
    float _527 = (_141 * (1.0f - _135)) + _135;
    float _528 = _407 + (-0.529999971f);
    float _530 = _438 * 0.0300000012f;
    float _532 = _528 + _530;
    float _533 = _347 * _444;
    float _534 = _532 + _533;
    float _535 = _534 * 2.49999976f;
    float _538 = min(max(_535, 0.0f), 1.0f);
    float _539 = _407 + (-0.195000008f);
    float _541 = _539 * 2.19780231f;
    float _544 = min(max(_541, 0.0f), 1.0f);
    float _545 = _538 * _544;
    float _546 = _545 * _545;
    float _601 = min(((_152 * ((((((((1.0f - _423) * ((_295 < 0.5f) ? 0.0f : 1.0f)) * (3.0f - (_457 * 2.0f))) * (3.0f - (_462 * 2.0f))) * (3.0f - (_483 * 2.0f))) * _486) * max((_468 * _468) * (3.0f - (_468 * 2.0f)), (_474 * _474) * (3.0f - (_474 * 2.0f)))) + _423)) * (1.0f - ((((_524 * _524) * _510) * (3.0f - (_524 * 2.0f))) * (1.0f - min(_399, 0.300000012f))))) * min(min(_527, 1.0f - (((3.0f - (_544 * 2.0f)) * (3.0f - (_538 * 2.0f))) * _546)), min(1.0f - DetailMask.SampleLevel(anisotropicClamp, float2(P.UVPair.xy), -1.0f).z, _147)), _527);
    float _605 = _601 * (((_180 - _172) * 0.5f) + _172);
    float _609 = _601 * (((_180 - _176) * 0.5f) + _176);
    float _613 = _601 * (((_180 - _179) * 0.5f) + _179);
    float _615 = max(_605, max(_609, _613));
    float _618 = 0.5f - (_527 * 0.400000006f);
    float _622;
    float _623;
    float _624;
    if (_615 > 1.0f)
    {
        _622 = _609 / _615;
        _623 = _605 / _615;
        _624 = _613 / _615;
    }
    else
    {
        _622 = _609;
        _623 = _605;
        _624 = _613;
    }
    float _625 = _101 * _623;
    float _626 = _102 * _622;
    float _627 = _625 - _101;
    float _628 = _626 - _102;
    float _629 = _618 * _627;
    float _630 = _618 * _628;
    float _631 = _101 + _629;
    float _632 = _102 + _630;
    float _636 = (((_624 * _103) - _103) * _618) + _103;
    bool _637 = _632 < _636;
    float _638 = _637 ? _636 : _632;
    float _639 = _637 ? _632 : _636;
    bool _640 = _631 < _638;
    float _641 = _640 ? _638 : _631;
    float _642 = _640 ? _631 : _638;
    float _644 = _641 - min(_642, _639);
    float _648 = (_644 / (_641 + 1.00000001e-10f)) * 1.20000005f;
    float _654 = _641 * ((_601 * 0.099999994f) + 0.349999994f);
    float _667 = abs((_640 ? (_637 ? 0.666666687f : (-0.333333343f)) : (_637 ? (-1.0f) : 0.0f)) + ((_642 - _639) / ((_644 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_654 * _605) * (((min(max(abs(_667 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _648) + 1.0f);
    Result.y = (_654 * _609) * (((min(max(2.0f - abs(_667 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _648) + 1.0f);
    Result.z = (_654 * _613) * (((min(max(2.0f - abs(_667 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _648) + 1.0f);
    Result.w = 0.0f;    return SurfaceOutput(Result.rgb, 1);
}
