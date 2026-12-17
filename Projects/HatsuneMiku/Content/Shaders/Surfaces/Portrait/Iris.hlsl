// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "PortraitCaster.hlsli"
#include "PortraitParameters.hlsli" // @parameters
#include "PortraitSpotParameters.hlsli" // @parameters
#include "PortraitProbeParameters.hlsli" // @parameters
Texture2D DirectionMask; // @group("Iris") @default(gray)
Texture2D RadialMask; // @group("Iris") @default(gray)
Texture2D DitherNoise; // @group("Iris") @default(gray)
Texture2D FaceShadowAnchors; // @group("Face shadow") @default(black)
float FaceShadowTransition = 833.3332;
float3 HeadOrigin = float3(0.0, 0.0, 0.0);
float3 ModelCenter = float3(0.0, 0.0, 0.0);
float3 HeadUpLocal = float3(0.0, 1.0, 0.0);
float3 HeadForwardLocal = float3(0.0, 0.0, 1.0);
float3 HeadSideLocal = float3(-1.0, 0.0, 0.0);
float4 SkyTint = float4(1.0, 1.0, 1.0, 1.0);
float4 FaceLightRotation = float4(0.0, 0.0, 0.0, 1.0);
float4 IrisBase = float4(1.0, 0.349999994, 0.449999988, 0.0);
float4 IrisTint = float4(0.453125, 0.248631999, 0.312887013, 1.5);
float4 EyeShape = float4(1.0, 0.0, 0.0, 1.0);

#include "PortraitLighting.hlsli"
#include "PortraitSpot.hlsli"
#include "PortraitProbe.hlsli"
#include "PortraitFaceShadow.hlsli"

#include "PortraitDither.hlsli"

float2 IrisParallaxUV(VertexOutput Input)
{
    // Depth and custom depth use the color pass UV including the iris parallax.
    float3x3 Rotation = (float3x3)GetDrawTransform(Input).localToWorld;
    float3 Forward = normalize(mul(Rotation, HeadForwardLocal));
    float3 Up = normalize(mul(Rotation, HeadUpLocal));
    float3 Side = Forward * (Input.uv1.x < 0.5 ? -1 : 1);
    float3 Across = cross(Up, Side);
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float2 Surface = float2(dot(Input.tangent.xyz, V), dot(cross(Input.normal, Input.tangent.xyz) * Input.tangent.w, V));
    float2 Eye = float2(dot(Across, V), dot(cross(Across, Side), V));
    float Scale = saturate((1 - 2.5 * length(Input.uv - 0.5)) * (5.0 / 3.0));
    float2 UV = Input.uv - 0.1 * Scale * lerp(Surface, Eye, saturate(dot(V, Forward)));
    return UV;
}

float GetMaterialCoverage(VertexOutput Input)
{
    float2 UV = IrisParallaxUV(Input);
    return PortraitDitherCoverage(Input, BaseColorMap.SampleBias(anisotropicClamp, UV, MaterialMipBias()).a);
}

float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    clip(GetMaterialCoverage(Input));
    // Quantized log2(1.2 + 1/256) / 16 + 0.5 in GBuffer E.
    SurfaceMask = PortraitSurfaceMask(0);
    return float4(normalize(Input.normal) * 0.5 + 0.5, -(4 + 132.0 / 256.0));
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    ViewUniforms View = GetViewUniforms();
    SceneLight Key = GetPortraitKeyLight();
    DrawTransform Model = GetDrawTransform(Input);
    float3x3 Basis = (float3x3)View.worldToReference;
    float3x3 Rotation = mul(Basis, (float3x3)Model.localToWorld);
    float4 Normal = float4(mul(Basis, Input.normal), -Input.tangent.w);
    float4 Tangent = float4(mul(Basis, Input.tangent.xyz), 0);
    float4 UVPair = float4(Input.uv, Input.uv1);
    float4 ViewForward = float4(mul(Basis, -View.worldToView[2].xyz), 0);
    float4 RelativePosition = float4(mul(Basis, Input.worldPosition - View.cameraPosition.xyz) * 100, 1);
    float4 Camera = float4(mul(Basis, View.cameraPosition.xyz) * 100, 1);
    float4 Center = float4(mul(Basis, mul(Model.localToWorld, float4(ModelCenter, 1)).xyz) * 100, 1);
    float3 Origin = mul(Basis, mul(Model.localToWorld, float4(HeadOrigin, 1)).xyz) * 100;
    float4 HeadUp = float4(normalize(mul(Rotation, HeadUpLocal)), Origin.x);
    float4 HeadForward = float4(normalize(mul(Rotation, HeadForwardLocal)), Origin.y);
    float4 HeadSide = float4(normalize(mul(Rotation, HeadSideLocal)), Origin.z);
    float4 KeyEnergy = float4(Key.color * Key.intensity, 0);
    float4 KeyDirection = float4(mul(Basis, Key.direction), 0);
    // The material light override is stored relative to the live key direction.
    float4 Q = normalize(FaceLightRotation);
    float3 Adjusted = KeyDirection.xyz + 2 * cross(Q.xyz, cross(Q.xyz, KeyDirection.xyz) + Q.w * KeyDirection.xyz);
    float4 LightDirection = float4(Adjusted, 0);

    float4 Animation = float4(View.sampleIndex, 0, 0, 0);
    float4 Projection = 0;
    float W = 1 / max(SurfaceViewDepth(Input.position.z) * 100, 1e-6);
    float4 Screen = float4(Input.position.xy, W * 2, W);
    float DeviceDepth = Screen.z;
    if (scenePass.sceneDepthTextureIndex != 0xffffffffu)
    {
        Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
        float Z = Depth.Load(int3(Input.position.xy, 0));
        DeviceDepth = Z > 0 ? 0.02 / SurfaceViewDepth(Z) : Screen.z;
    }
    float4 Visibility = float4(1, 0, 1, DeviceDepth);
    // Specialized source pixel program, with shared material and scene bindings.
    float4 Target = 0;
    float _47 = 1.0f / Screen.w;
    precise float _58 = Screen.x * 0.0f;
    precise float _60 = Screen.y * 0.0f;
    precise float _61 = _60 + _58;
    precise float _62 = Screen.z * 0.0f;
    precise float _63 = _62 + _61;
    precise float _68 = _63 + RelativePosition.x;
    precise float _70 = _63 + RelativePosition.y;
    precise float _72 = _63 + RelativePosition.z;
    precise float _73 = _63 + 1.0f;
    precise float _74 = _68 / _73;
    precise float _75 = _70 / _73;
    precise float _76 = _72 / _73;
    float _77 = (-0.0f) - _74;
    float _79 = (-0.0f) - _75;
    float _80 = (-0.0f) - _76;
    float _86 = rsqrt(dot(float3(_77, _79, _80), float3(_77, _79, _80)));
    float _87 = _86 * _77;
    float _88 = _86 * _79;
    float _89 = _86 * _80;
    float _93 = rsqrt(dot(float3(Normal.xyz), float3(Normal.xyz)));
    float _94 = _93 * Normal.x;
    float _95 = _93 * Normal.y;
    float _96 = _93 * Normal.z;
    float _97 = (-0.0f) - _74;
    float _98 = (-0.0f) - _75;
    float _99 = (-0.0f) - _76;
    float _103 = rsqrt(dot(float3(_97, _98, _99), float3(_97, _98, _99)));
    float _104 = _103 * _97;
    float _105 = _103 * _98;
    float _106 = _103 * _99;
    float _109 = mad(Tangent.z, _106, mad(Tangent.y, _105, _104 * Tangent.x));
    float _124 = mad(((Normal.x * Tangent.y) - (Normal.y * Tangent.x)) * Normal.w, _106, mad(((Normal.z * Tangent.x) - (Normal.x * Tangent.z)) * Normal.w, _105, (((Normal.y * Tangent.z) - (Normal.z * Tangent.y)) * Normal.w) * _104));
    float _150 = (UVPair.z < 0.5f) ? 0.0f : 2.0f;
    float _152 = _150 + (-1.0f);
    float _154 = _152 * HeadForward.x;
    float _155 = _152 * HeadForward.y;
    float _156 = _152 * HeadForward.z;
    float _159 = (_155 * HeadUp.z) - (_156 * HeadUp.y);
    float _162 = (_156 * HeadUp.x) - (_154 * HeadUp.z);
    float _165 = (_154 * HeadUp.y) - (_155 * HeadUp.x);
    float _170 = min(max(dot(float3(_104, _105, _106), float3(HeadForward.xyz)), 0.0f), 1.0f);
    float _172 = UVPair.x + (-0.5f);
    float _175 = UVPair.y + (-0.5f);
    float _192 = min(max(1.66666663f - (sqrt((_175 * _175) + (_172 * _172)) * 4.16666651f), 0.0f), 1.0f) * 0.100000001f;
    float _195 = UVPair.x - (_192 * (((mad(_106, _165, mad(_105, _162, _159 * _104)) - _109) * _170) + _109));
    float _212 = UVPair.y - (_192 * (((mad(_106, (_162 * _154) - (_159 * _155), mad(_105, (_159 * _156) - (_165 * _154), ((_165 * _155) - (_162 * _156)) * _104)) - _124) * _170) + _124));
    float4 _217 = BaseColorMap.SampleBias(anisotropicClamp, float2(_195, _212), MaterialMipBias());
    float _220 = _217.x;
    float _221 = _217.y;
    float _222 = _217.z;
    float _223 = _217.w;
    float _228 = Visibility.x * Visibility.x;
    float _241;
    float _243;
    float _244;
    float _245;
    float _246;
    if (dot(float3(KeyDirection.xyz), float3(KeyDirection.xyz)) > 9.99999975e-05f)
    {
        _241 = KeyEnergy.x;
        _243 = KeyEnergy.y;
        _244 = KeyEnergy.z;
        _245 = ((_228 + (-1.0f)) * KeyDirection.w) + 1.0f;
        _246 = 2.0f;
    }
    else
    {
        _241 = 3.5f;
        _243 = 3.5f;
        _244 = 3.5f;
        _245 = _228;
        _246 = 1.0f;
    }
    float _253 = _94 * _95;
    float _254 = _95 * _96;
    float _255 = _96 * _96;
    float _256 = _96 * _94;
    float _259 = (_94 * _94) - (_95 * _95);
    float _291 = _259 * 0.0175211839f;
    float _314 = ((_246 * 1.20000005f) * SkyTint.x) * max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_253, _254, _255, _256)) + _291) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_94, _95, _96, 1.0f)));
    float _318 = ((_246 * 1.10589826f) * SkyTint.y) * max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_253, _254, _255, _256)) + _291) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_94, _95, _96, 1.0f)));
    float _322 = ((_246 * 1.07552326f) * SkyTint.z) * max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_253, _254, _255, _256)) + (_259 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_94, _95, _96, 1.0f)));
    float _323 = dot(float3(_241, _243, _244), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _330 = max(_314, max(_318, _322));
    float _335;
    float _336;
    float _337;
    if (_330 > 0.0f)
    {
        _335 = _318 / _330;
        _336 = _314 / _330;
        _337 = _322 / _330;
    }
    else
    {
        _335 = _318;
        _336 = _314;
        _337 = _322;
    }
    float _348 = min(max(((dot(float3(_314, _318, _322), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _323)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _323;
    float _349 = _348 * _336;
    float _350 = _348 * _335;
    float _351 = _348 * _337;
    float _352 = min(_245, 1.0f);
    float _353 = _352 * _241;
    float _354 = _352 * _243;
    float _355 = _352 * _244;
    float OccluderCm;
    float _387 = FaceFreeFraction(Input, OccluderCm);
    float _391 = UVPair.z + (-0.5f);
    float _393 = UVPair.w + (-1.0f);
    float _403 = min(max((sqrt((_393 * _393) + (_391 * _391)) + (-0.210000008f)) * 2.04081631f, 0.0f), 1.0f);
    float _412 = ((1.0f - ((_403 * _403) * (3.0f - (_403 * 2.0f)))) * (1.0f - _387)) + _387;
    float _431 = lerp(_412, 1, saturate(abs(OccluderCm - _47) - 15));
    float _441 = ((LightDirection.x + HeadForward.x) * 0.899999976f) - HeadForward.x;
    float _444 = ((LightDirection.y + HeadForward.y) * 0.899999976f) - HeadForward.y;
    float _447 = ((LightDirection.z + HeadForward.z) * 0.899999976f) - HeadForward.z;
    float _456 = min(max((1.0f - abs(dot(float3(LightDirection.xyz), float3(HeadUp.xyz)))) * 16.6666679f, 0.0f), 1.0f);
    float _460 = (_456 * _456) * (3.0f - (_456 * 2.0f));
    float _461 = _460 * _460;
    float _464 = (_461 * (LightDirection.x - _441)) + _441;
    float _467 = (_461 * (LightDirection.y - _444)) + _444;
    float _470 = (_461 * (LightDirection.z - _447)) + _447;
    float _474 = rsqrt(dot(float3(_464, _467, _470), float3(_464, _467, _470)));
    float _475 = _464 * _474;
    float _476 = _467 * _474;
    float _477 = _470 * _474;
    float _479 = LightDirection.w * 2.0f;
    float4 _497 = DirectionMask.SampleLevel(anisotropicClamp, float2((!(dot(float3((-0.0f) - HeadSide.x, (-0.0f) - HeadSide.y, (-0.0f) - HeadSide.z), float3(_475 - (_475 * _479), _476 - (_476 * _479), _477 - (_477 * _479))) >= 0.0f)) ? (1.0f - UVPair.z) : UVPair.z, UVPair.w), -1.0f);
    float _501 = dot(float3(HeadForward.xyz), float3(_475, _476, _477));
    float _504 = dot(float3(HeadSide.xyz), float3(_475, _476, _477));
    float _533 = min(max((((min(max((min(max(_497.x, 0.0f), 1.0f) + min(max(_497.y, 0.0f), 1.0f)) * 0.5f, 0.0f), 1.0f) * 0.908999979f) + 0.0954999998f) - min(max(1.0f - (((rsqrt(dot(float3(0.0f, _501, _504), float3(0.0f, _501, _504))) * _501) + 1.0f) * 0.5f), 0.0f), 1.0f)) * 10.0f, 0.0f), 1.0f);
    float _539 = min(max((_533 * _533) * (3.0f - (_533 * 2.0f)), 0.0f), 1.0f);
    float _542 = min(min(1.0f, min(_431, _539)), _245);
    float _551 = 1.0f - (min(1.0f - min(max(dot(float3(LightDirection.xyz), float3(_87, _88, _89)), 0.0f), 1.0f), 1.0f) * 0.25f);
    float _558 = min(max((_353 * 1.07429636f) + (-1.50000024f), 0.0f), 1.0f);
    float _566 = (((((_558 * _558) * 0.5f) * (3.0f - (_558 * 2.0f))) + (-0.5f)) * _542) + 1.0f;
    float _568 = (_195 * 2.0f) + (-1.0f);
    float _570 = (_212 * 2.0f) + (-1.0f);
    float _579 = min(max((1.0f - dot(float2(_568, _570), float2(_568, _570))) * 4.0f, 0.0f), 1.0f) * 0.100000001f;
    float _580 = _579 * _570;
    float _588 = ((_568 * (1.0f - _150)) * _579) * IrisBase.x;
    float _591 = (HeadForward.y * HeadUp.z) - (HeadForward.z * HeadUp.y);
    float _594 = (HeadForward.z * HeadUp.x) - (HeadForward.x * HeadUp.z);
    float _597 = (HeadForward.x * HeadUp.y) - (HeadForward.y * HeadUp.x);
    float _604 = ((_580 * ((_597 * HeadForward.y) - (_594 * HeadForward.z))) + HeadForward.x) + (_588 * _591);
    float _611 = ((_580 * ((_591 * HeadForward.z) - (_597 * HeadForward.x))) + HeadForward.y) + (_588 * _594);
    float _618 = ((_580 * ((_594 * HeadForward.x) - (_591 * HeadForward.y))) + HeadForward.z) + (_588 * _597);
    float _627 = rsqrt((((_604 * _604) + (_611 * _611)) + (_618 * _618)) * 2.27373675e-13f) * 4.76837158e-07f;
    float _629 = _604 * _627;
    float _630 = _611 * _627;
    float _631 = _618 * _627;
    float _633 = HeadForward.x + (_87 - HeadUp.x);
    float _635 = HeadForward.y + (_88 - HeadUp.y);
    float _637 = HeadForward.z + (_89 - HeadUp.z);
    float _641 = rsqrt(dot(float3(_633, _635, _637), float3(_633, _635, _637)));
    float _642 = _641 * _633;
    float _643 = _641 * _635;
    float _644 = _641 * _637;
    float _649 = min(max(dot(float3(_629, _630, _631), float3(_642, _643, _644)), 0.0f), 1.0f);
    float _655 = max(((IrisBase.y - IrisBase.z) * _542) + IrisBase.z, 0.0199999996f);
    float _664 = min(max(abs(dot(float3(_629, _630, _631), float3(_87, _88, _89))) + 9.99999975e-06f, 0.0f), 1.0f);
    float _665 = _642 + _87;
    float _666 = _643 + _88;
    float _667 = _644 + _89;
    float _671 = rsqrt(dot(float3(_665, _666, _667), float3(_665, _666, _667)));
    float _672 = _671 * _665;
    float _673 = _671 * _666;
    float _674 = _671 * _667;
    float _679 = min(max(dot(float3(_629, _630, _631), float3(_672, _673, _674)), 0.0f), 1.0f);
    float _680 = _655 * _655;
    float _681 = _680 * _680;
    float _685 = (((_679 * _681) - _679) * _679) + 1.0f;
    float _687 = sqrt(max(9.99999975e-06f, _681));
    float _688 = 1.0f - _687;
    float _694 = 1.0f - min(max(dot(float3(_87, _88, _89), float3(_672, _673, _674)), 0.0f), 1.0f);
    float _695 = _694 * _694;
    float _697 = (_695 * _695) * _694;
    float _702 = _697 * min(max(_221 * 50.0f, 0.0f), 1.0f);
    float _703 = 1.0f - _697;
    float _717 = ((0.5f / ((((_688 * _664) + _687) * _649) + (((_688 * _649) + _687) * _664))) * _649) * (_681 / ((_685 * _685) * 3.14159274f));
    float _720 = ((_703 * _220) + _702) * _717;
    float _723 = ((_703 * _221) + _702) * _717;
    float _726 = ((_703 * _222) + _702) * _717;
    float _727 = dot(float3(_720, _723, _726), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float4 _733 = RadialMask.SampleBias(anisotropicClamp, float2(_195, _212), MaterialMipBias());
    float _735 = _733.x;
    float _736 = _733.y;
    float _741 = (IrisTint.w + (-1.0f)) * _542;
    float _747 = max(0.0f, (_47 * 0.00999999978f) + (-1.0f));
    float _752 = min(max((_741 + 1.0f) + min(max(_747, 0.0f), 0.5f), 0.0f), _741 + 1.5f);
    float _753 = _314 * 2.0f;
    float _754 = _318 * 2.0f;
    float _755 = _322 * 2.0f;
    float _760 = dot(float3(_353 * 0.318309993f, _354 * 0.318309993f, _355 * 0.318309993f), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _765 = (_542 * 0.600000024f) + 0.400000006f;
    float _776 = min(max(min(max(EyeShape.x * _747, 0.0f), 0.0f) + _765, 0.0f), _765);
    float _782 = (((((1.0f - _431) * _245) * _539) + _431) * 0.199999988f) + 0.800000012f;
    float _815 = (((((((_542 * ((_353 * 1.35000002f) - _349)) + _349) * 0.318309993f) * _551) + (_782 * _314)) + (((((_760 - _753) * _542) + _753) * _735) * _776)) * _220) + (((((_566 * ((_542 * ((_353 * 0.429718494f) - _314)) + _314)) * _736) * _752) * IrisTint.x) * ((IrisBase.w * (_727 - _720)) + _720));
    float _843 = (((((((_542 * ((_354 * 1.35000002f) - _350)) + _350) * 0.318309993f) * _551) + (_782 * _318)) + (((((_760 - _754) * _542) + _754) * _735) * _776)) * _221) + (((((_566 * ((_542 * ((_354 * 0.429718494f) - _318)) + _318)) * _736) * _752) * IrisTint.y) * ((IrisBase.w * (_727 - _723)) + _723));
    float _871 = (((((((_542 * ((_355 * 1.35000002f) - _351)) + _351) * 0.318309993f) * _551) + (_782 * _322)) + (((((_760 - _755) * _542) + _755) * _735) * _776)) * _222) + (((((_566 * ((_542 * ((_355 * 0.429718494f) - _322)) + _322)) * _736) * _752) * IrisTint.z) * ((IrisBase.w * (_727 - _726)) + _726));
    float _872 = dot(float3(_815, _843, _871), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _901 = ((float(((uint(Animation.x + Screen.y) << 1u) + uint(Animation.x + Screen.x)) % 5u) + DitherNoise.SampleBias(anisotropicWrap, float2(Screen.x * 0.015625f, Screen.y * 0.015625f), MaterialMipBias()).x) * 0.166649997f) + _223;
    if (((_901 + (-0.833299994f)) + ((1.5f - _901) * ((_223 < 0.99000001f) ? 0.0f : 1.0f))) < 0.0f)
    {
        discard;
    }
    if ((10.0f - abs((1.0f / ((Visibility.w * 0.5f) + 9.99999994e-09f)) - (1.0f / ((Screen.z * 0.5f) + 9.99999994e-09f)))) < 0.0f)
    {
        discard;
    }
    Target.x = min(max((EyeShape.y * (_872 - _815)) + _815, 0.0f), 32256.0f);
    Target.y = min(max((EyeShape.y * (_872 - _843)) + _843, 0.0f), 32256.0f);
    Target.z = min(max((EyeShape.y * (_872 - _871)) + _871, 0.0f), 32256.0f);
    Target.w = 0.0f;
    if (scenePass.surfaceLayerPass == SurfaceLayerColor) { return SurfaceOutput(ApplySurfaceFog(Input, Target.rgb), 1); }
    if (scenePass.surfaceLayerPass == SurfaceLayerBase) { Target.rgb = 0; }
    // GBuffer C uses the same parallax-corrected iris sample.
    float3 N = normalize(Input.normal);
    float3 V = GetPortraitView(Input);
    float3 Albedo = saturate(_217.rgb);
    [loop] for (uint Index = View.directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.intensity <= 0) { continue; }
        float Shadow = SampleFaceShadow(Input, normalize(mul((float3x3)Model.localToWorld, HeadForwardLocal)), Light, Index);
        Target.rgb += EvaluatePortraitLight(Index, Input, Light, N, V, Albedo, 0, 1,
            Input.tangent.xyz, 0, 4u, 1, Shadow);
    }
    Target.rgb += EvaluatePortraitProbe(Input, N, Albedo, 1, 0);
    return SurfaceOutput(ApplySurfaceFog(Input, Target.rgb), 1);
}

void CustomDepthPSMain(VertexOutput Input)
{
    clip(GetMaterialCoverage(Input));
}
