// @domain Surface
// @gbuffer Layer
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "PortraitCaster.hlsli"
// Shared skin program specialized from the original pixel shader, with
// per-material coefficients and the live scene light bound by the engine.
#include "Lighting/BoneTransform.hlsli"
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
Texture2D BaseColorMap; // @group("Textures") @srgb
Texture2D NormalMap; // @default(normal)
Texture2D SurfaceMasks; // @default(gray)
Texture2D ScatteringMasks; // @default(gray)
Texture2D DetailMask; // @default(black)
Texture2D DitherNoise; // @default(gray)
Texture2D EmissionNoise; // @default(gray)
float3 ProbeCenter = float3(0, 0, 0); // @group("Skin") @label("Local probe center (m)")
float3 HeadCenter = float3(0, 0, 0); // @label("Rest head position (m)")
float3 HeadAxis = float3(0, 0, 1); // @label("Head forward (local)")
float3 IrradianceTint = float3(1, 1, 1); // @color
float3 SkyTint = float3(1, 1, 1); // @color
float3 RimTint = float3(1, 1, 1); // @color
float3 RimEnergy = float3(1, 1, 1);
float PhaseSeconds = 0;
float EmissionStrength = 0; // @range(0, 2)
float2 BloomResponse = float2(1.2, 1.2); // @label("Near and far bloom")
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 0.5, 0.5);
// @vertexAttribute("MATERIAL_DATA")
float4 ModelData = float4(0, 0, 0, 0);
#include "PortraitSpotParameters.hlsli" // @parameters
#include "PortraitProbeParameters.hlsli" // @parameters
#include "Lighting/SurfaceView.hlsli"
#include "Lighting/Portrait/PortraitSpot.hlsli"
#include "Lighting/Portrait/PortraitSpotShadow.hlsli"
#include "Lighting/Portrait/PortraitProbe.hlsli"
#include "PortraitSurfaceInputs.hlsli"

float3 SkinReferenceNormal(FPortraitInputs P)
{
    float2 XY = NormalMap.SampleBias(anisotropicClamp, P.UVPair.xy, MaterialMipBias()).rg * 2 - 1;
    float3 Bitangent = cross(P.Normal.xyz, P.Tangent.xyz) * P.Normal.w;
    float3 Local = normalize(float3(XY, sqrt(saturate(1 - dot(XY, XY)))));
    return normalize(mad(Local.z, P.Normal.xyz, mad(Local.y, Bitangent, Local.x * P.Tangent.xyz)));
}

struct FSkinChannels
{
    float3 ReferenceNormal;
    float4 BaseColor;
    float4 Surface;
    float4 Scattering;
    float Roughness;
    float Mask;
};

FSkinChannels GetSkinChannels(VertexOutput Input, FPortraitInputs P)
{
    FSkinChannels Channels;
    Channels.ReferenceNormal = SkinReferenceNormal(P);
    Channels.BaseColor = BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, MaterialMipBias() - 1);
    Channels.Surface = SurfaceMasks.SampleLevel(anisotropicClamp, Input.uv, -1);
    Channels.Scattering = ScatteringMasks.SampleBias(anisotropicClamp, Input.uv, MaterialMipBias());
    Channels.Roughness = lerp(1, max(Channels.Surface.g, 0.007), Channels.Scattering.a);
    Channels.Mask = max(Channels.Scattering.a - 0.04, 0) * 1.04166675;
    // The color program also tests the alpha at its own mip level.
    clip(PortraitDitherCoverage(Input, Channels.BaseColor.a));
    return Channels;
}

float GetMaterialCoverage(VertexOutput Input)
{
    return PortraitDitherCoverage(Input, BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, 0).a);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    FPortraitInputs P = GetSurfaceGeometry(Input, FrontFace);
    float Mask = SurfaceMasks.SampleLevel(anisotropicClamp, Input.uv, 0).a;
    float Weight = lerp(BloomResponse.x, BloomResponse.y, saturate(SurfaceViewDepth(Input.position.z) / 8));
    float Response = lerp(1.2, Weight, Mask);
    float Encoded = saturate(0.5 + log2(max(0, Response) + 1.0 / 256.0) / 16);
    float Tag = -(3 + round(Encoded * 255) / 256);
    SurfaceMask = PortraitSurfaceMask(SurfaceMasks.SampleLevel(anisotropicClamp, Input.uv, -1).r);
    return float4(ReferenceToWorld(SkinReferenceNormal(P)) * 0.5 + 0.5, Tag);
}

GBufferOutput GBufferPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace)
{
    FSkinChannels Channels = GetSkinChannels(Input, GetSurfaceGeometry(Input, FrontFace));
    return EncodeGBuffer(Input, ReferenceToWorld(Channels.ReferenceNormal), saturate(Channels.BaseColor.rgb),
        saturate(Channels.Surface.r), Channels.Roughness, Input.tangent.xyz, 0, 1, GBufferSkin, saturate(Channels.Mask));
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace);
    P.Model2 = float4(P.Model1.yz, P.Model1.w, P.Model1.x);
    P.Model1.w = P.Model1.x;
    P.Animation.z += PhaseSeconds;
    float4 HeadOrigin = float4(HeadCenter.xzy * 100, 1);
    float3 Axis = mul((float3x3)GetDrawTransform(Input).localToWorld, RotateByBone(HeadAxis, HeadRotation));
    float3 HeadForward = normalize(mul((float3x3)GetViewUniforms().worldToReference, Axis));

    float4 Target = 0;
    // Construct the normal and the head-space scattering probe.
    float _55 = 1.0f / P.Screen.w;
    float _60 = ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w;
    float _64 = ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w;
    float _68 = ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w;
    precise float _82 = P.Screen.x * 0.0f;
    precise float _84 = P.Screen.y * 0.0f;
    precise float _85 = _84 + _82;
    precise float _86 = P.Screen.z * 0.0f;
    precise float _87 = _86 + _85;
    precise float _92 = _87 + P.RelativePosition.x;
    precise float _94 = _87 + P.RelativePosition.y;
    precise float _96 = _87 + P.RelativePosition.z;
    precise float _97 = _87 + 1.0f;
    precise float _98 = _92 / _97;
    precise float _99 = _94 / _97;
    precise float _100 = _96 / _97;
    float _107 = (-0.0f) - _98;
    float _109 = (-0.0f) - _99;
    float _110 = (-0.0f) - _100;
    float _116 = rsqrt(dot(float3(_107, _109, _110), float3(_107, _109, _110)));
    float _117 = _116 * _107;
    float _118 = _116 * _109;
    float _119 = _116 * _110;
    FSkinChannels Channels = GetSkinChannels(Input, P);
    float _167 = Channels.ReferenceNormal.x;
    float _168 = Channels.ReferenceNormal.y;
    float _169 = Channels.ReferenceNormal.z;
    float _174 = P.Model1.z * 0.00999999978f;
    float _184 = min(max((min(max(_174 + (-0.25f), 0.0f), 1.0f) + (-0.25f)) * 1.33333337f, 0.0f), 1.0f);
    float4 _192 = Channels.Scattering;
    float _195 = _192.y;
    float _197 = _192.w;
    float _201 = Channels.Mask;
    float _212 = min(max((P.Model2.z + 0.300000012f) * 1.11111104f, 0.0f), 1.0f);
    float _217 = (_212 * _212) * (3.0f - (_212 * 2.0f));
    float _225;
    float _227;
    float _229;
    if (_217 > 0.0f)
    {
        float frontier_phi_2_1_ladder;
        float frontier_phi_2_1_ladder_1;
        float frontier_phi_2_1_ladder_2;
        if (HeadOrigin.w > 0.0f)
        {
            float _339 = P.Model1.w - HeadOrigin.x;
            float _342 = P.Model2.x - HeadOrigin.y;
            float _345 = P.Model2.y - HeadOrigin.z;
            float _357 = min(max((sqrt(((_342 * _342) + (_339 * _339)) + (_345 * _345)) + (-20.0f)) * 0.200000003f, 0.0f), 1.0f);
            float _366 = min(max((_217 * _201) * (1.0f - ((_357 * _357) * (3.0f - (_357 * 2.0f)))), 0.0f), 1.0f);
            float _373 = ((HeadForward.x - _167) * _366) + _167;
            float _377 = ((HeadForward.y - _168) * _366) + _168;
            float _381 = ((HeadForward.z - _169) * _366) + _169;
            float _385 = rsqrt(dot(float3(_373, _377, _381), float3(_373, _377, _381)));
            float _386 = _373 * _385;
            float _387 = _377 * _385;
            float _388 = _381 * _385;
            float _392 = rsqrt(dot(float3(_386, _387, _388), float3(_386, _387, _388)));
            frontier_phi_2_1_ladder = _392 * _386;
            frontier_phi_2_1_ladder_1 = _392 * _387;
            frontier_phi_2_1_ladder_2 = _388 * _392;
        }
        else
        {
            frontier_phi_2_1_ladder = _167;
            frontier_phi_2_1_ladder_1 = _168;
            frontier_phi_2_1_ladder_2 = _169;
        }
        _225 = frontier_phi_2_1_ladder;
        _227 = frontier_phi_2_1_ladder_1;
        _229 = frontier_phi_2_1_ladder_2;
    }
    else
    {
        _225 = _167;
        _227 = _168;
        _229 = _169;
    }
    float _231 = _227 * _225;
    float _232 = _229 * _227;
    float _233 = _229 * _229;
    float _234 = _229 * _225;
    float _237 = (_225 * _225) - (_227 * _227);
    float _274 = _237 * 0.0175211839f;
    // Evaluate sky irradiance and the primary directional light.
    float4 _306 = Channels.BaseColor;
    float _308 = _306.x;
    float _309 = _306.y;
    float _310 = _306.z;
    float4 _314 = Channels.Surface;
    float _322 = min(max(_314.x, 0.0f), 1.0f);
    float _328 = P.Visibility.z * P.Visibility.z;
    float _329 = P.Visibility.x * P.Visibility.x;
    float _396;
    float _398;
    float _399;
    float _400;
    float _402;
    float _404;
    float _406;
    float _407;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        _396 = P.KeyEnergy.x;
        _398 = P.KeyEnergy.y;
        _399 = P.KeyEnergy.z;
        _400 = P.KeyDirection.x;
        _402 = P.KeyDirection.y;
        _404 = P.KeyDirection.z;
        _406 = ((_329 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _407 = 2.0f;
    }
    else
    {
        _396 = 3.5f;
        _398 = 3.5f;
        _399 = 3.5f;
        _400 = -0.383022219f;
        _402 = -0.178606197f;
        _404 = 0.906307817f;
        _406 = _329;
        _407 = 1.0f;
    }
    float _415 = ((IrradianceTint.x * max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_231, _232, _233, _234)) + _274) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_225, _227, _229, 1.0f)))) * _407) * SkyTint.x;
    float _417 = ((IrradianceTint.y * max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_231, _232, _233, _234)) + _274) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_225, _227, _229, 1.0f)))) * _407) * SkyTint.y;
    float _419 = ((IrradianceTint.z * max(0.0f, (dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_225, _227, _229, 1.0f)) + dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_231, _232, _233, _234))) + (_237 * 0.0175378546f))) * _407) * SkyTint.z;
    float _420 = min(_406, _328);
    float _421 = _420 * _396;
    float _422 = _420 * _398;
    float _423 = _420 * _399;
    float _424 = _421 * 0.318319261f;
    float _426 = _422 * 0.318319261f;
    float _427 = _423 * 0.318319261f;
    float _428 = dot(float3(_424, _426, _427), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _436 = min(max(_195 * 5.0f, 0.0f), 1.0f);
    float _441 = ((_436 * _436) * _328) * (3.0f - (_436 * 2.0f));
    float _445 = rsqrt(dot(float3(_400, _402, _404), float3(_400, _402, _404)));
    float _446 = _445 * _400;
    float _447 = _445 * _402;
    float _448 = _445 * _404;
    float _452 = rsqrt(dot(float3(_446, _447, _448), float3(_446, _447, _448)));
    float _453 = _452 * _446;
    float _454 = _452 * _447;
    float _455 = _452 * _448;
    float _456 = dot(float3(_117, _118, _119), float3(_453, _454, _455));
    float _460 = min(max(_456, 0.0f), 1.0f);
    float _469 = (((_460 * 0.24999997f) + (-0.099999994f)) * abs(_456)) + (1.5f - _195);
    float _472 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _474 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _479 = (dot(float3(_167, _168, _169), float3(_453, _454, _455)) + 1.0f) * 0.5f;
    float _487 = min(max(((_479 + 0.264999986f) - _469) * 1.88679254f, 0.0f), 1.0f);
    float _491 = (_487 * _487) * (3.0f - (_487 * 2.0f));
    float _492 = _491 * _441;
    float _493 = 1.0f - _492;
    float _494 = _493 * _493;
    float _497 = (1.0f - (_494 * _494)) * _420;
    float _502 = (-0.0f) - P.ViewForward.x;
    float _504 = (-0.0f) - P.ViewForward.y;
    float _506 = (-0.0f) - P.ViewForward.z;
    float _510 = rsqrt(dot(float3(_502, _504, _506), float3(_502, _504, _506)));
    float _511 = _510 * _502;
    float _512 = _510 * _504;
    float _513 = _510 * _506;
    float _521 = min(max((dot(float3(_511, _512, _513), float3(_453, _454, _455)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _525 = (_521 * _521) * (3.0f - (_521 * 2.0f));
    float _533 = (((((2.0f - _525) * 0.699999988f) + (-0.699999988f)) * _497) + 0.699999988f) * 0.200000003f;
    float _539 = 1.0f - dot(1.0f.xx, float2(abs(_472), abs(_474)));
    float _541 = max((-0.0f) - _539, 0.0f);
    float _542 = (-0.0f) - _541;
    float _545 = ((_472 >= 0.0f) ? _542 : _541) + _472;
    float _548 = ((_474 >= 0.0f) ? _542 : _541) + _474;
    float _552 = rsqrt(dot(float3(_545, _548, _539), float3(_545, _548, _539)));
    float _553 = _545 * _552;
    float _554 = _548 * _552;
    float _555 = _552 * _539;
    float _558 = mad(_555, P.Normal.x, mad(_554, _60, _553 * P.Tangent.x));
    float _561 = mad(_555, P.Normal.y, mad(_554, _64, _553 * P.Tangent.y));
    float _564 = mad(_555, P.Normal.z, mad(_554, _68, _553 * P.Tangent.z));
    float _594 = (((((P.Projection.z / _55) * _533) * mad(_564, P.ViewRight.z, mad(_561, P.ViewRight.y, P.ViewRight.x * _558))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _602 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _617 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _602.x;
    float _618 = _617 * 0.166649997f;
    float _671 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_594 * 0.300000012f)) + ((_594 * 1.29999995f) * _618), (((((((P.Projection.w / _55) * _533) * (0.300000012f - (_617 * 0.216644987f))) * mad(_564, P.ViewUp.z, mad(_561, P.ViewUp.y, P.ViewUp.x * _558))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)) + (P.Viewport.w * P.Screen.y))).x * 0.5f) + 9.99999994e-09f)) - _55;
    float _674 = max((_671 < 1.5f) ? 0.0f : 1.0f, _525);
    float _684 = min(max((min(max(_174 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _692 = ((((_684 * _684) * (1.0f - _674)) * (3.0f - (_684 * 2.0f))) + _674) * _497;
    bool _693 = _309 < _310;
    float _694 = _693 ? _310 : _309;
    float _695 = _693 ? _309 : _310;
    bool _696 = _308 < _694;
    float _697 = _696 ? _694 : _308;
    float _698 = _696 ? _308 : _694;
    float _700 = _697 - min(_698, _695);
    float _704 = (_700 / (_697 + 1.00000001e-10f)) * 0.699999988f;
    float _709 = RimEnergy.y * 0.5f;
    float _711 = RimEnergy.z * 0.400000006f;
    float _716 = dot(float3(_167, _168, _169), float3(_117, _118, _119));
    float _726 = min(max((min(max(1.0f - _716, 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _731 = P.Center.x - P.Camera.x;
    float _733 = P.Center.y - P.Camera.y;
    float _735 = P.Center.z - P.Camera.z;
    float _782 = (((max(((_726 * _726) * 0.800000012f) * (3.0f - (_726 * 2.0f)), (_671 < 4.0f) ? 0.0f : 1.0f) * (((_697 + (-1.0f)) * 0.5f) + 1.0f)) * (1.0f - ((_525 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_511, _512, _513)) * 0.5f) + 0.5f)))) * (((((_711 - _709) - (_711 * _525)) + (RimEnergy.x * 0.5f)) * _692) + _709)) * (1.0f - min(max((sqrt(((_733 * _733) + (_731 * _731)) + (_735 * _735)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _795 = abs(((_698 - _695) / ((_700 * 6.0f) + 1.00000001e-10f)) + (_696 ? (_693 ? 0.666666687f : (-0.333333343f)) : (_693 ? (-1.0f) : 0.0f))) * 6.0f;
    float _802 = _192.x * ((((_184 * _184) * 0.5f) * (3.0f - (_184 * 2.0f))) + 0.5f);
    float _806 = _421 * 1.35000002f;
    float _808 = _422 * 1.35000002f;
    float _809 = _423 * 1.35000002f;
    float _810 = _492 * _406;
    float _811 = _810 * _201;
    float _812 = _453 + _117;
    float _813 = _454 + _118;
    float _814 = _455 + _119;
    float _818 = rsqrt(dot(float3(_812, _813, _814), float3(_812, _813, _814)));
    float _819 = _818 * _812;
    float _820 = _818 * _813;
    float _821 = _818 * _814;
    float _826 = min(max(dot(float3(_117, _118, _119), float3(_819, _820, _821)), -1.0f), 1.0f);
    float _828 = _819 - (_826 * _117);
    float _830 = _820 - (_826 * _118);
    float _832 = _821 - (_826 * _119);
    float _838 = rsqrt(max(dot(float3(_828, _830, _832), float3(_828, _830, _832)), 9.99999997e-07f));
    float _841 = (_491 * _406) * acos(_826);
    float _842 = sin(_841);
    float _843 = cos(_841);
    float _847 = (_843 * _117) + ((_838 * _828) * _842);
    float _851 = (_843 * _118) + ((_838 * _830) * _842);
    float _855 = (_843 * _119) + ((_838 * _832) * _842);
    float _859 = rsqrt(dot(float3(_847, _851, _855), float3(_847, _851, _855)));
    float _860 = _847 * _859;
    float _861 = _851 * _859;
    float _862 = _855 * _859;
    float _865 = (_322 * (_309 + (-0.0399999991f))) + 0.0399999991f;
    float _871 = min(max(dot(float3(_167, _168, _169), float3(_860, _861, _862)), 0.0f), 1.0f);
    float _872 = max(((max(_314.y, 0.00700000022f) + (-1.0f)) * _197) + 1.0f, 0.0199999996f);
    float _878 = min(max(abs(_716) + 9.99999975e-06f, 0.0f), 1.0f);
    float _879 = _860 + _117;
    float _880 = _861 + _118;
    float _881 = _862 + _119;
    float _885 = rsqrt(dot(float3(_879, _880, _881), float3(_879, _880, _881)));
    float _886 = _885 * _879;
    float _887 = _885 * _880;
    float _888 = _885 * _881;
    float _893 = min(max(dot(float3(_167, _168, _169), float3(_886, _887, _888)), 0.0f), 1.0f);
    float _894 = _872 * _872;
    float _895 = _894 * _894;
    float _899 = (((_893 * _895) - _893) * _893) + 1.0f;
    float _901 = sqrt(max(9.99999975e-06f, _895));
    float _902 = 1.0f - _901;
    float _908 = 1.0f - min(max(dot(float3(_117, _118, _119), float3(_886, _887, _888)), 0.0f), 1.0f);
    float _909 = _908 * _908;
    float _911 = (_909 * _909) * _908;
    float _916 = _911 * min(max(_865 * 50.0f, 0.0f), 1.0f);
    float _917 = 1.0f - _911;
    float _930 = (_895 / ((_899 * _899) * 3.14159274f)) * (0.5f / ((((_902 * _878) + _901) * _871) + (((_902 * _871) + _901) * _878)));
    float _931 = 1.0f - _322;
    float _932 = _931 * _308;
    float _933 = _931 * _309;
    float _934 = _931 * _310;
    float _939 = ((_811 * 0.11215198f) + 0.726390004f) * _933;
    float _944 = (_811 * 0.5f) + 0.5f;
    float _946 = min(max(_716, 0.0f), 1.0f);
    float _947 = _117 * 2.0f;
    float _948 = _118 * 2.0f;
    float _949 = _119 * 2.0f;
    float _953 = rsqrt(dot(float3(_947, _948, _949), float3(_947, _948, _949)));
    float _954 = _953 * _947;
    float _955 = _953 * _948;
    float _956 = _953 * _949;
    float _961 = min(max(dot(float3(_167, _168, _169), float3(_954, _955, _956)), 0.0f), 1.0f);
    float _965 = 1.0f - ((_961 * _961) * 0.68359375f);
    float _971 = 1.0f - min(max(dot(float3(_117, _118, _119), float3(_954, _955, _956)), 0.0f), 1.0f);
    float _972 = _971 * _971;
    float _974 = (_972 * _972) * _971;
    float _978 = _974 * min(max(_939 * 50.0f, 0.0f), 1.0f);
    float _979 = 1.0f - _974;
    float _993 = (0.100715235f / (_965 * _965)) * (0.5f / ((((_878 * 0.4375f) + 0.5625f) * _946) + (_878 * ((_946 * 0.4375f) + 0.5625f))));
    float _1003 = dot(float3(_396, _398, _399), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1007 = max(_415, max(_417, _419));
    float _1012;
    float _1013;
    float _1014;
    if (_1007 > 0.0f)
    {
        _1012 = _417 / _1007;
        _1013 = _415 / _1007;
        _1014 = _419 / _1007;
    }
    else
    {
        _1012 = _417;
        _1013 = _415;
        _1014 = _419;
    }
    float _1024 = min(max(((dot(float3(_415, _417, _419), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _1003)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _1003;
    float _1026 = (_1013 * (((_932 - _308) * _201) + _308)) * _1024;
    float _1028 = (_1012 * (((_933 - _309) * _201) + _309)) * _1024;
    float _1030 = (_1014 * (((_934 - _310) * _201) + _310)) * _1024;
    float _1031 = max(_415, 0.0f);
    float _1032 = max(_417, 0.0f);
    float _1033 = max(_419, 0.0f);
    float _1034 = dot(float3(_1031, _1032, _1033), float3(0.212599993f, 0.715200007f, 0.0722000003f));
    float _1041 = max(_1031, max(_1032, _1033));
    float _1043 = (_1032 + _1031) * 0.5f;
    float _1044 = _1034 + 9.99999975e-05f;
    float _1048 = min(max((_1033 - _1043) / _1044, 0.0f), 1.0f);
    float _1053 = min(max(min(max(_1034 * 0.5f, 0.0f), 1.0f), 0.0f), 1.0f);
    float _1059 = ((_1053 * _1053) * 0.150000006f) * (3.0f - (_1053 * 2.0f));
    float _1069 = min(max(min(max((_1041 - min(_1031, min(_1032, _1033))) / (_1041 + 9.99999975e-05f), 0.0f), 1.0f) * 4.0f, 0.0f), 1.0f);
    float _1073 = (_1069 * _1069) * (3.0f - (_1069 * 2.0f));
    float _1078 = _1048 - min(max((_1043 - _1033) / _1044, 0.0f), 1.0f);
    float _1083 = min(max((_1034 + (-1.0f)) * 0.142857149f, 0.0f), 1.0f);
    float _1086 = min(max(_1078 * _1073, 0.0f), 1.0f);
    float _1101 = min(max((((_1083 * _1083) * (0.850000024f - _1059)) * (3.0f - (_1083 * 2.0f))) + ((_1073 * (_1059 + 0.150000006f)) * (_1078 + _1048)), 0.0f), 1.0f) * 0.949999988f;
    float _1107 = ((_1086 * 0.254455447f) + 0.716000021f) * _932;
    float _1112 = (0.488000005f - (_1086 * 0.0875445753f)) * _933;
    float _1117 = (0.39675501f - (_1086 * 0.224412069f)) * _934;
    float _1132 = ((_460 * 0.400000006f) * ((min(max(((0.264999986f - _469) + _479) / (1.26499999f - _469), 0.0f), 1.0f) * _491) - _491)) + _491;
    float _1133 = (_1107 * _806) - _1026;
    float _1134 = (_1112 * _808) - _1028;
    float _1135 = (_1117 * _809) - _1030;
    float _1145 = _1132 * (min(_441, _406) * _201);
    float _1147 = (_1145 * (((_1133 + _1133) + (((_932 - _1107) * _806) * _1132)) - (_1132 * _1133))) + _1026;
    float _1156 = (_1145 * (((_1134 + _1134) + (((_933 - _1112) * _808) * _1132)) - (_1132 * _1134))) + _1028;
    float _1165 = (_1145 * (((_1135 + _1135) + (((_934 - _1117) * _809) * _1132)) - (_1132 * _1135))) + _1030;
    float _1169 = ((_421 * 0.815625429f) - _1147) * _810;
    float _1173 = ((_422 * 0.417149991f) - _1156) * _810;
    float _1177 = ((_423 * 0.26730001f) - _1165) * _810;
    float _1179 = ((_167 - P.Normal.x) * 1.5f) + P.Normal.x;
    float _1181 = ((_168 - P.Normal.y) * 1.5f) + P.Normal.y;
    float _1183 = ((_169 - P.Normal.z) * 1.5f) + P.Normal.z;
    float _1187 = rsqrt(dot(float3(_1179, _1181, _1183), float3(_1179, _1181, _1183)));
    float _1191 = dot(float3(_117, _118, _119), float3(_1187 * _1179, _1187 * _1181, _1187 * _1183));
    float _1199 = min(max((_1191 * 0.833333313f) + 0.333333313f, 0.0f), 1.0f);
    float _1202 = (_1101 + 0.550000012f) * _314.z;
    float _1207 = ((_1199 * _1199) * _1202) * (3.0f - (_1199 * 2.0f));
    float _1214 = min(max((min(max(_1191, 0.0f), 1.0f) + (-0.099999994f)) * 1.25000012f, 0.0f), 1.0f);
    float _1225 = ((0.449999988f - _1101) + _1207) + (((((_1214 * _1214) * _1202) * (3.0f - (_1214 * 2.0f))) - _1207) * _810);
    float _1227 = (_201 * _192.z) * _931;
    float _1237 = 0.318309993f - (min(1.0f - min(max(dot(float3(_453, _454, _455), float3(_117, _118, _119)), 0.0f), 1.0f), 1.0f) * 0.0795774981f);
    float _1240 = (_1032 < _1033) ? 0.0f : 1.0f;
    float _1243 = (_1240 * (_1032 - _1033)) + _1033;
    float _1246 = (_1240 * (_1033 - _1032)) + _1032;
    float _1247 = 0.666666687f - _1240;
    float _1249 = (_1031 < _1243) ? 0.0f : 1.0f;
    float _1252 = (_1249 * (_1031 - _1243)) + _1243;
    float _1255 = (_1249 * (_1243 - _1031)) + _1031;
    float _1257 = _1252 - min(_1255, _1246);
    float _1268 = frac(abs((_1247 + ((_1255 - _1246) / ((_1257 * 6.0f) + 9.99999975e-05f))) + (_1249 * ((_1240 + (-1.0f)) - _1247))));
    float _1276 = min(max((abs(_1268 + (-0.5f)) + (-0.449999988f)) * (-10.000001f), 0.0f), 1.0f);
    float _1289 = min(_1257 / (_1252 + 9.99999975e-05f), (0.699999988f - (((_1276 * _1276) * 0.349999994f) * (3.0f - (_1276 * 2.0f)))) * min(max(_1252, 0.0f), 1.0f));
    float _1291 = 2.0f / (2.0f - _1289);
    float _1304 = (((min(max(abs((frac(_1268 + 1.0f) * 6.0f) + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1289) + 1.0f) * _1291;
    float _1316 = (((min(max(abs((frac(_1289 + 0.666666687f) * 6.0f) + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1289) + 1.0f) * _1291;
    float _1329 = (((min(max(abs((frac(_1291 + 0.333333343f) * 6.0f) + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1289) + 1.0f) * _1291;
    float _1340 = dot(float3(_1031, _1032, _1033), float3(0.212672904f, 0.715152204f, 0.0721750036f)) / max(dot(float3(_1304, _1316, _1329), float3(0.212672904f, 0.715152204f, 0.0721750036f)), 9.99999975e-05f);
    float _1356 = (_1225 * (_932 + (-0.5f))) + 0.5f;
    float _1360 = (_1225 * (_933 + (-0.122074001f))) + 0.122074001f;
    float _1365 = (_1225 * (_934 + (-0.0877190009f))) + 0.0877190009f;
    float _1373 = (_811 * (_806 - _415)) + _415;
    float _1381 = _931 * 0.200000003f;
    float _1403 = (_811 * (_809 - _419)) + _419;
    float _1431 = (_811 * (_808 - _417)) + _417;
    float _1455 = (P.UVPair.x * 6.0f) + (-0.5f);
    float _1458 = (P.UVPair.y * 4.0f) + (-0.5f);
    // Animated three-lattice emission, masked by the crack texture.
    float _1460 = P.Animation.z * 1.3888889e-05f;
    float _1463 = frac(abs(_1460));
    float _1464 = P.Animation.z * 8.33333343e-06f;
    float _1466 = P.Animation.z * 2.08333349e-05f;
    float _1469 = frac(abs(_1464));
    float _1471 = frac(abs(_1466));
    float4 _1490 = EmissionNoise.SampleBias(anisotropicWrap, float2((P.UVPair.x * 4.0f) + (((_1464 >= ((-0.0f) - _1464)) ? _1469 : ((-0.0f) - _1469)) * 7200.0f), (P.UVPair.y * 2.0f) + (((_1466 >= ((-0.0f) - _1466)) ? _1471 : ((-0.0f) - _1471)) * 7200.0f)), MaterialMipBias());
    float _1504 = (((_1460 >= ((-0.0f) - _1460)) ? _1463 : ((-0.0f) - _1463)) * 7200.0f) + 0.5f;
    float _1506 = (_1504 + dot(float2(_1455, _1458), float2(1.0f, 0.0f))) + ((_1490.x + (-0.5f)) * 0.200000003f);
    float _1513 = (_1504 + dot(float2(_1455, _1458), float2(0.0f, 1.0f))) + ((_1490.z + (-0.5f)) * 0.5f);
    float _1517 = P.Animation.z * 2.77777781e-05f;
    float _1520 = frac(abs(_1517));
    float _1525 = ((_1517 >= ((-0.0f) - _1517)) ? _1520 : ((-0.0f) - _1520)) * 7200.0f;
    float _1527 = mad(-1.0f, _1525, mad(0.5f, _1513, _1506));
    float _1530 = mad(0.5f, _1525, mad(-1.0f, _1513, _1506 * 1.5f));
    float _1533 = (_1513 + (_1506 * 0.5f)) + _1525;
    float _1536 = mad(-0.800000012f, _1533, mad(0.400000006f, _1530, _1527 * 0.800000012f));
    float _1540 = mad(0.400000006f, _1533, mad(-0.800000012f, _1530, _1527 * 1.20000005f));
    float _1543 = mad(0.800000012f, _1533, mad(0.800000012f, _1530, _1527 * 0.400000006f));
    float _1545 = frac(_1536) + (-0.5f);
    float _1547 = frac(_1540) + (-0.5f);
    float _1549 = frac(_1543) + (-0.5f);
    float _1551 = frac(_1527) + (-0.5f);
    float _1553 = frac(_1530) + (-0.5f);
    float _1555 = frac(_1533) + (-0.5f);
    float _1561 = frac(mad(-0.600000024f, _1543, mad(0.300000012f, _1540, _1536 * 0.600000024f))) + (-0.5f);
    float _1567 = frac(mad(0.300000012f, _1543, mad(-0.600000024f, _1540, _1536 * 0.900000036f))) + (-0.5f);
    float _1572 = frac(mad(0.600000024f, _1543, mad(0.600000024f, _1540, _1536 * 0.300000012f))) + (-0.5f);
    float _1596 = min(max((0.600000024f - min(min(sqrt(((_1553 * _1553) + (_1551 * _1551)) + (_1555 * _1555)), sqrt(((_1547 * _1547) + (_1545 * _1545)) + (_1549 * _1549))), sqrt(((_1567 * _1567) + (_1561 * _1561)) + (_1572 * _1572)))) * 1.66666663f, 0.0f), 1.0f);
    float _1600 = (_1596 * _1596) * (3.0f - (_1596 * 2.0f));
    float _1601 = _1600 * 0.808798015f;
    float _1605 = _1600 * 0.119960994f;
    float _1611 = (_1600 * 0.0131640006f) + 0.00439100014f;
    float _1613 = _1600 * _1600;
    float _1614 = _1613 * _1613;
    float _1616 = (_810 * 1.5f) + 1.5f;
    float4 _1624 = DetailMask.SampleBias(anisotropicClamp, float2(P.UVPair.xy), MaterialMipBias());
    float _1626 = _1624.x * EmissionStrength;
    float _1665 = (((((((_1169 - (_1225 * _1169)) * _1227) + _1147) * _1237) + (((((((_1381 * _1373) * _944) * _946) * _993) * (((((_811 * 0.448216021f) + 0.140199006f) * _932) * _979) + _978)) + (((_871 * _1373) * _930) * ((_917 * ((_322 * (_308 + (-0.0399999991f))) + 0.0399999991f)) + _916))) * _201)) + ((((_1601 + 0.191202f) + (_1614 * (7.80879784f - _1601))) * _1616) * _1626)) + ((((((_692 * ((_424 - _415) + ((_428 - _424) * 0.200000003f))) + _415) * _802) * _782) * RimTint.x) * (((min(max(abs(_795 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _704) + 1.0f))) + ((((((_932 - _1356) * _810) + (_1356 - _932)) * _1227) + _932) * ((((_1340 * _1304) - _1031) * 0.180000007f) + _1031));
    float _1700 = (((((((_1177 - (_1225 * _1177)) * _1227) + _1165) * _1237) + (((((((_1381 * _1403) * _944) * _946) * _993) * ((((1.0f - (_811 * 0.211878002f)) * _934) * _979) + _978)) + (((_871 * _1403) * _930) * ((_917 * ((_322 * (_310 + (-0.0399999991f))) + 0.0399999991f)) + _916))) * _201)) + (((_1611 - (_1611 * _1614)) * _1616) * _1626)) + ((((((_692 * ((_427 - _419) + ((_428 - _427) * 0.200000003f))) + _419) * _802) * _782) * RimTint.z) * (((min(max(2.0f - abs(_795 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _704) + 1.0f))) + ((((((_934 - _1365) * _810) + (_1365 - _934)) * _1227) + _934) * ((((_1329 * _1340) - _1033) * 0.180000007f) + _1033));
    float _1747 = (((((((_1173 - (_1225 * _1173)) * _1227) + _1156) * _1237) + (((((((_1381 * _1431) * _944) * _946) * _993) * ((_979 * _939) + _978)) + (((_871 * _1431) * _930) * ((_917 * _865) + _916))) * _201)) + ((((_1605 + 0.0382039994f) + (_1614 * (1.46179605f - _1605))) * _1616) * _1626)) + ((((((_692 * ((_426 - _417) + ((_428 - _426) * 0.200000003f))) + _417) * _802) * _782) * RimTint.y) * (((min(max(2.0f - abs(_795 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _704) + 1.0f))) + ((((((_933 - _1360) * _810) + (_1360 - _933)) * _1227) + _933) * ((((_1340 * _1316) - _1032) * 0.180000007f) + _1032));
    Target.x = min(max(_1665, 0.0f), 32256.0f);
    Target.y = min(max(_1747, 0.0f), 32256.0f);
    Target.z = min(max(_1700, 0.0f), 32256.0f);
    Target.w = 0.0f;

    if (scenePass.cartoonPass == CartoonBasePass) { return SurfaceOutput(ApplySurfaceFog(Input, Target.rgb), 1); }
    float3 N = ReferenceToWorld(float3(_167, _168, _169));
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float Roughness = Channels.Roughness;
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.intensity <= 0) { continue; }
        float Shadow = SamplePortraitSpotShadow(Input.worldPosition, N, Light, Index, 149.999985);
        Target.rgb += EvaluatePortraitLight(Index, Input, Light, N, V, saturate(_306.rgb), saturate(_314.r),
            Roughness, Input.tangent.xyz, 0, 3u, saturate(_201), Shadow);
    }
    Target.rgb += EvaluatePortraitProbe(Input, N, saturate(_306.rgb), Roughness, saturate(_314.r));
    return SurfaceOutput(ApplySurfaceFog(Input, Target.rgb), _306.a);
}
