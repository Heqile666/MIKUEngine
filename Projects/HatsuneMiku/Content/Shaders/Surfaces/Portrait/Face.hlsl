// @domain Surface
// @gbuffer Layer
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "PortraitCaster.hlsli"
#include "Lighting/BoneTransform.hlsli"
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
float4 HeadPosition = float4(0, 0, 0, 0); // @primitiveData
Texture2D BaseColorMap; // @group("Textures") @srgb
#include "PortraitSpotParameters.hlsli" // @parameters
#include "PortraitProbeParameters.hlsli" // @parameters
Texture2D MouthMasks; // @group("Face") @default(gray)
Texture2D TransparentMask; // @group("Face") @default(gray)
Texture2D DirectionMask; // @group("Face") @default(gray)
Texture2D SideMask; // @group("Face") @default(gray)
Texture2D DetailMask; // @group("Face") @default(gray)
Texture2D DitherNoise; // @group("Face") @default(gray)
Texture2D FaceShadowAnchors; // @group("Face shadow") @default(black)
float FaceShadowTransition = 833.3332;
float3 HeadOrigin = float3(0.0, 0.0, 0.0);
float3 ModelCenter = float3(0.0, 0.0, 0.0);
float3 HeadUpLocal = float3(0.0, 1.0, 0.0);
float3 HeadForwardLocal = float3(0.0, 0.0, 1.0);
float3 HeadSideLocal = float3(-1.0, 0.0, 0.0);
float4 SkyTint = float4(1.0, 1.0, 1.0, 1.0);
float4 RimTint = float4(1.0, 1.0, 1.0, 1.0);
float4 RimEnergy = float4(1.0, 1.0, 1.0, 0.0);
float4 FaceBase = float4(0.0, 0.333225012, 0.385417014, 0.365740001);
float4 FaceAccent = float4(0.0, 1.0, 0.727652013, 0.697916985);
float2 DirectionControl = float2(1, 0); // @group("Face") @label("Direction override and mask bias")
float4 FaceLightRotation = float4(0.0, 0.0, 0.0, 1.0);
float3 SDFDirectionLocator = float3(0, 0, 0); // @group("Face") @label("SDF locator in head space (cm)")
float4 EyeSurface = float4(0.100000001, 0.0599999987, 0.0, 1.0);
float4 HighlightTint = float4(0.215860993, 0.610495985, 1.0, 0.0);
float4 ContrastTint = float4(0.140199006, 0.726390004, 1.0, 0.119999997);
float4 EyeOffset = float4(0.0100000007, 0.00799999945, -0.00599999959, 0.0);
float4 ShadowTint = float4(1.0, 0.682291985, 0.682291985, 1.0);
float4 JawTint = float4(1.0, 0.529100001, 0.397917002, 0.0);
float4 Reddening = float4(1.0, 0.468174994, 0.378307015, 1.0);
float4 NoseBounds = float4(-0.319999993, 0.550000012, 1.5, 0.638000011);
float4 NoseShape = float4(12.0, 0.400000006, 0.699999988, 0.0);

#include "PortraitKeyLight.hlsli"
#include "Lighting/Portrait/PortraitSpot.hlsli"
#include "Lighting/Portrait/PortraitProbe.hlsli"
#include "Lighting/Portrait/PortraitFaceShadow.hlsli"
#include "PortraitFaceSurface.hlsli"


// Test the face bit around the offset sample, independently of scene depth.
float SampleFaceBoundary(VertexOutput Input, float DistanceCm, float ReachCm, float Jitter, float CenterCm)
{
    if (scenePass.customStencilTextureIndex == 0xffffffffu ||
        scenePass.sceneDepthTextureIndex == 0xffffffffu) { return 0; }
    ViewUniforms View = GetViewUniforms();
    float2 Size = View.viewportSize.xy;
    float2 Pixel = Input.position.xy;
    float2 UV = Pixel * View.viewportSize.zw;
    float2 ViewXY = mul((float3x3)View.worldToView, normalize(Input.normal)).xy;
    float2 Focal = float2(View.viewToClip[0][0], View.viewToClip[1][1]);
    float2 Border = saturate((min(Pixel, Size - Pixel) - 0.5) * 0.01);
    float2 Offset = ViewXY * float2(1, -1) * Focal * Border * (ReachCm / max(DistanceCm, 1e-5));
    float2 SampleUV = UV + Offset * (0.7 + Jitter * 0.3);
    Texture2D<uint2> Stencil = ResourceDescriptorHeap[scenePass.customStencilTextureIndex];
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    bool Outside = any((Stencil.GatherGreen(pointClamp, SampleUV) & 128u) == 0u);
    float Raw = Depth.SampleLevel(linearClamp, SampleUV, 0);
    float Delta = Raw > 0 ? SurfaceViewDepth(Raw) * 100 - DistanceCm : 1e8;
    return (Outside && DistanceCm - CenterCm < 0.1) || Delta > 20.00001 ? 1 : 0;
}

#include "PortraitDither.hlsli"

float4 SampleFaceBase(VertexOutput Input)
{
    return BaseColorMap.SampleLevel(anisotropicClamp, Input.uv, -1);
}

struct FFaceChannels
{
    float3 BaseColor;
    float4 Mouth;
    float Mask;
};

FFaceChannels GetFaceChannels(VertexOutput Input)
{
    float2 Weights = TransparentMask.SampleBias(anisotropicClamp, Input.uv, MaterialMipBias()).rg;
    float3 Tint = lerp(1, FaceBase.yzw, FaceBase.x * Weights.r);
    Tint = lerp(Tint, FaceAccent.yzw, FaceAccent.x * Weights.g);
    FFaceChannels Channels;
    Channels.BaseColor = SampleFaceBase(Input).rgb * Tint;
    Channels.Mouth = MouthMasks.SampleBias(anisotropicClamp, Input.uv, MaterialMipBias());
    Channels.Mask = max(Channels.Mouth.a - 0.04, 0) * 1.04166675;
    return Channels;
}

float GetMaterialCoverage(VertexOutput Input)
{
    return PortraitDitherCoverage(Input, SampleFaceBase(Input).a);
}

float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    // Quantized log2(1.2 + 1/256) / 16 + 0.5 in GBuffer E.
    SurfaceMask = PortraitSurfaceMask(0);
    return float4(normalize(Input.normal) * 0.5 + 0.5, -(4 + 132.0 / 256.0));
}

GBufferOutput GBufferPSMain(VertexOutput Input)
{
    FFaceChannels Channels = GetFaceChannels(Input);
    return EncodePortraitFace(Input, Channels.BaseColor, Channels.Mask);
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
    float3 Offset = BoneOffset(HeadOrigin, HeadPosition, HeadRotation);
    float3 FaceCenter = RotateByBone(ModelCenter, HeadRotation) + Offset;
    float3 Joint = HeadPosition.w > 0 ? HeadPosition.xyz : HeadOrigin;
    float4 Center = float4(mul(Basis, mul(Model.localToWorld, float4(FaceCenter, 1)).xyz) * 100, 1);
    float3 Origin = mul(Basis, mul(Model.localToWorld, float4(Joint, 1)).xyz) * 100;
    float3 Forward = RotateByBone(HeadForwardLocal, HeadRotation);
    float4 HeadUp = float4(normalize(mul(Rotation, RotateByBone(HeadUpLocal, HeadRotation))), Origin.x);
    float4 HeadForward = float4(normalize(mul(Rotation, Forward)), Origin.y);
    float4 HeadSide = float4(normalize(mul(Rotation, RotateByBone(HeadSideLocal, HeadRotation))), Origin.z);
    float4 KeyEnergy = float4(Key.color * Key.intensity, 0);
    float4 KeyDirection = float4(mul(Basis, Key.direction), 0);
    // The material light override is stored relative to the live key direction.
    float4 Q = normalize(FaceLightRotation);
    float3 Adjusted = KeyDirection.xyz + 2 * cross(Q.xyz, cross(Q.xyz, KeyDirection.xyz) + Q.w * KeyDirection.xyz);
    // Animated heads use the socket relative to the head joint. Static
    // captures with no socket retain the captured world-space rotation.
    if (any(SDFDirectionLocator != 0))
    {
        Adjusted = normalize(HeadUp.xyz * SDFDirectionLocator.x + HeadForward.xyz * SDFDirectionLocator.y
                             + HeadSide.xyz * SDFDirectionLocator.z);
    }
    float4 LightDirection = float4(DirectionControl.x, Adjusted);

    float4 Animation = float4(View.sampleIndex, 0, 0, 0);
    float4 Projection = 0;
    float DeviceDepth;
    float4 Screen = GetFaceScreen(Input, DeviceDepth);
    float4 Visibility = float4(1, 0, 1, DeviceDepth);
    // Specialized source pixel program, with shared material and scene bindings.
    float _2052 = 0;
    float _2053 = 0;
    float _2054 = 0;
    float _2055 = 0;
    float _2056 = 0;
    float _2057 = 0;
    float _2058 = 0;
    float _2059 = 0;
    float _2060 = 0;
    float4 Target = 0;
    float _44 = 1.0f / Screen.w;
    precise float _59 = Screen.x * 0.0f;
    precise float _61 = Screen.y * 0.0f;
    precise float _62 = _61 + _59;
    precise float _63 = Screen.z * 0.0f;
    precise float _64 = _63 + _62;
    precise float _69 = _64 + RelativePosition.x;
    precise float _71 = _64 + RelativePosition.y;
    precise float _73 = _64 + RelativePosition.z;
    precise float _74 = _64 + 1.0f;
    precise float _75 = _69 / _74;
    precise float _76 = _71 / _74;
    precise float _77 = _73 / _74;
    precise float _84 = (-0.0f) - _75;
    precise float _86 = (-0.0f) - _76;
    precise float _87 = (-0.0f) - _77;
    float _93 = rsqrt(dot(float3(_84, _86, _87), float3(_84, _86, _87)));
    precise float _98 = Projection.w * 0.0f;
    bool _100 = _98 >= 1.0f;
    float _113;
    float _114;
    float _115;
    if (_100)
    {
        precise float _105 = (-0.0f) - ViewForward.x;
        precise float _107 = (-0.0f) - ViewForward.y;
        precise float _109 = (-0.0f) - ViewForward.z;
        _113 = _107;
        _114 = _105;
        _115 = _109;
    }
    else
    {
        precise float _110 = _93 * _84;
        precise float _111 = _93 * _86;
        precise float _112 = _93 * _87;
        _113 = _111;
        _114 = _110;
        _115 = _112;
    }
    float _119 = rsqrt(dot(float3(Normal.xyz), float3(Normal.xyz)));
    float _120 = _119 * Normal.x;
    float _121 = _119 * Normal.y;
    float _122 = _119 * Normal.z;
    FFaceChannels Channels = GetFaceChannels(Input);
    float4 _132 = Channels.Mouth;
    float _141 = Channels.Mask;
    float _143 = _120 * _121;
    float _144 = _121 * _122;
    float _145 = _122 * _122;
    float _146 = _122 * _120;
    float _149 = (_120 * _120) - (_121 * _121);
    float _164 = _149 * 0.0175211839f;
    float _169 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_143, _144, _145, _146)) + _164) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_120, _121, _122, 1.0f))) * 1.10589826f;
    float _186 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_143, _144, _145, _146)) + _164) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_120, _121, _122, 1.0f))) * 1.20000005f;
    float _205 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_143, _144, _145, _146)) + (_149 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_120, _121, _122, 1.0f))) * 1.07552326f;
    float _261 = Channels.BaseColor.x;
    float _262 = Channels.BaseColor.y;
    float _263 = Channels.BaseColor.z;
    precise float _268 = Visibility.x * Visibility.x;
    float _279;
    float _281;
    float _282;
    float _283;
    float _285;
    float _287;
    float _289;
    float _290;
    float _291;
    if (dot(float3(KeyDirection.xyz), float3(KeyDirection.xyz)) > 9.99999975e-05f)
    {
        precise float _274 = _268 + (-1.0f);
        precise float _275 = KeyDirection.w * _274;
        precise float _276 = _275 + 1.0f;
        precise float _277 = KeyDirection.w * 0.0f;
        precise float _278 = _277 + 1.0f;
        _279 = KeyEnergy.x;
        _281 = KeyEnergy.y;
        _282 = KeyEnergy.z;
        _283 = KeyDirection.x;
        _285 = KeyDirection.y;
        _287 = KeyDirection.z;
        _289 = _276;
        _290 = _278;
        _291 = 2.0f;
    }
    else
    {
        _279 = 3.5f;
        _281 = 3.5f;
        _282 = 3.5f;
        _283 = -0.383022219f;
        _285 = -0.178606197f;
        _287 = 0.906307817f;
        _289 = _268;
        _290 = 1.0f;
        _291 = 1.0f;
    }
    float _431;
    float _433;
    float _435;
    precise float _297;
    float _319;
    float _320;
    float _321;
    float _322;
    float _326;
    float _327;
    float _328;
    float _329;
    float _333;
    float _334;
    float _335;
    float _336;
    float _338;
    float _340;
    float _342;
    float _366;
    float _367;
    float _368;
    float _371;
    float _374;
    float _377;
    float _378;
    float _380;
    float _381;
    float _382;
    precise float _404;
    precise float _409;
    precise float _413;
    float _417;
    float4 _420;
    float _421;
    bool _422;
    for (;;)
    {
        precise float _293 = 1.0f - _290;
        _297 = max(min(max(_293, 0.0f), 1.0f), 0.0f) * 0.0f;
        float _304 = ((SkyTint.x + (-1.0f)) * _290) + 1.0f;
        float _308 = ((SkyTint.y + (-1.0f)) * _290) + 1.0f;
        float _312 = ((SkyTint.z + (-1.0f)) * _290) + 1.0f;
        float _315 = (_297 * (1.0f - _291)) + _291;
        _319 = HeadUp.x;
        _320 = HeadUp.y;
        _321 = HeadUp.z;
        _322 = HeadUp.w;
        _326 = HeadForward.x;
        _327 = HeadForward.y;
        _328 = HeadForward.z;
        _329 = HeadForward.w;
        _333 = HeadSide.x;
        _334 = HeadSide.y;
        _335 = HeadSide.z;
        _336 = HeadSide.w;
        _338 = (_315 * _186) * _304;
        _340 = (_315 * _169) * _308;
        _342 = (_315 * _205) * _312;
        float _343 = min(_289, 1.0f);
        float _344 = _343 * _279;
        float _345 = _343 * _281;
        float _346 = _343 * _282;
        float _360 = 1.0f - dot(float3(_261 * 0.25f, _262 * 0.25f, _263 * 0.25f), float3(0.300000012f, 0.589999974f, 0.109999999f));
        float _364 = ((_360 * _360) * 0.449999988f) + 0.550000012f;
        _366 = (_304 * _186) * _364;
        _367 = (_308 * _169) * _364;
        _368 = (_312 * _205) * _364;
        _371 = ((_366 - _344) * _297) + _344;
        _374 = ((_367 - _345) * _297) + _345;
        _377 = ((_368 - _346) * _297) + _346;
        _378 = _371 * 0.318309963f;
        _380 = _374 * 0.318309963f;
        _381 = _377 * 0.318309963f;
        _382 = dot(float3(_378, _380, _381), float3(0.300000012f, 0.589999974f, 0.109999999f));
        float _387 = (_289 < 0.00100000005f) ? 0.0f : 1.0f;
        precise float _388 = _283 + _326;
        precise float _389 = _387 * _388;
        precise float _390 = _389 - _326;
        precise float _391 = _285 + _327;
        precise float _392 = _387 * _391;
        precise float _393 = _392 - _327;
        precise float _394 = _287 + _328;
        precise float _395 = _387 * _394;
        precise float _396 = _395 - _328;
        precise float _400 = ViewForward.x * (-0.707106769f);
        precise float _402 = _400 - _390;
        precise float _403 = _297 * _402;
        _404 = _390 + _403;
        precise float _406 = ViewForward.y * (-0.707106769f);
        precise float _407 = _406 - _393;
        precise float _408 = _297 * _407;
        _409 = _393 + _408;
        precise float _410 = 0.707106769f - _396;
        precise float _412 = _297 * _410;
        _413 = _396 + _412;
        _417 = rsqrt(dot(float3(_404, _409, _413), float3(_404, _409, _413)));
        _420 = LightDirection;
        _421 = _420.x;
        _422 = !(_421 >= 0.00100000005f);
        if (!_422)
        {
            precise float _426 = _421 + (-0.00100000005f);
            if (abs(_426) > 9.99999975e-06f)
            {
                _431 = _420.z;
                _433 = _420.y;
                _435 = _420.w;
                break;
            }
        }
        precise float _423 = _417 * _404;
        precise float _424 = _417 * _409;
        precise float _425 = _413 * _417;
        _431 = _424;
        _433 = _423;
        _435 = _425;
        break;
    }
    float _440 = ((_433 + _326) * 0.899999976f) - _326;
    float _443 = ((_431 + _327) * 0.899999976f) - _327;
    float _446 = ((_435 + _328) * 0.899999976f) - _328;
    float _455 = min(max((1.0f - abs(dot(float3(_433, _431, _435), float3(_319, _320, _321)))) * 16.6666679f, 0.0f), 1.0f);
    float _460 = (_455 * _455) * (3.0f - (_455 * 2.0f));
    float _461 = _460 * _460;
    float _464 = (_461 * (_433 - _440)) + _440;
    float _467 = (_461 * (_431 - _443)) + _443;
    float _470 = (_461 * (_435 - _446)) + _446;
    float _474 = rsqrt(dot(float3(_464, _467, _470), float3(_464, _467, _470)));
    float _475 = _464 * _474;
    float _476 = _467 * _474;
    float _477 = _470 * _474;
    float _478 = (-0.0f) - _333;
    float _479 = (-0.0f) - _334;
    float _480 = (-0.0f) - _335;
    float _481 = dot(float3(_478, _479, _480), float3(_475, _476, _477));
    float _489 = (!(_481 >= 0.0f)) ? (1.0f - UVPair.z) : UVPair.z;
    float4 _495 = DirectionMask.SampleLevel(anisotropicClamp, float2(_489, UVPair.w), -1.0f);
    float _499 = dot(float3(_326, _327, _328), float3(_475, _476, _477));
    float _502 = dot(float3(_333, _334, _335), float3(_475, _476, _477));
    float _532 = min(max((((min(max((min(max(_495.x, 0.0f), 1.0f) + min(max(_495.y, 0.0f), 1.0f)) * 0.5f, 0.0f), 1.0f) * 0.908999979f) + 0.0954999998f) - min(max(1.0f - (((rsqrt(dot(float3(0.0f, _499, _502), float3(0.0f, _499, _502))) * _499) + 1.0f) * 0.5f), 0.0f), 1.0f)) * 10.0f, 0.0f), 1.0f);
    float _538 = saturate((_532 * _532) * (3.0f - (_532 * 2.0f)) + DirectionControl.y);
    precise float _539 = dot(float3(_433, _431, _435), float3(_326, _327, _328));
    float _547 = min(max((_539 * 1.66666675f) + 1.16666675f, 0.0f), 1.0f);
    float _549 = UVPair.z + (-0.5f);
    float _551 = UVPair.w + (-0.5f);
    float _560 = min(max((0.149999976f - dot(float2(_549, _551), float2(_549, _551))) * 6.66666794f, 0.0f), 1.0f);
    float _564 = (_560 * _560) * (3.0f - (_560 * 2.0f));
    float _565 = 1.0f - _538;
    float _581 = ((_564 * (1.0f - (_565 * _565))) * ((((_564 * (max((_547 * _547) * (3.0f - (_547 * 2.0f)), 0.150000006f) + (-1.0f))) + 1.0f) * _538) - _538)) + _538;
    float _587 = min(max((_539 + (-0.200000003f)) * 3.33333325f, 0.0f), 1.0f);
    float _591 = (_587 * _587) * (3.0f - (_587 * 2.0f));
    float4 _597 = SideMask.SampleBias(anisotropicClamp, float2(UVPair.xy), MaterialMipBias());
    float _599 = _597.x;
    float _600 = _597.y;
    float _601 = _597.z;
    float _602 = _597.w;
    float _607 = min(max((_602 + (-0.200000003f)) * 1.66666663f, 0.0f), 1.0f);
    float _616 = (((_607 * _607) * (3.0f - (_607 * 2.0f))) * (max(_581, min(_591, 0.5f)) - _581)) + _581;
    precise float _617 = dot(float3(_114, _113, _115), float3(_326, _327, _328));
    float _621 = min(max(_617, 0.0f), 1.0f);
    precise float _622 = _621 * _621;
    precise float _623 = _622 * _622;
    precise float _624 = _599 + (-0.600000024f);
    precise float _626 = _539 * 2.0f;
    precise float _627 = _626 + 2.0f;
    precise float _631 = _623 * max(min(max(_627, 0.0f), 1.0f), 0.5f);
    precise float _632 = _624 + _631;
    precise float _633 = _632 * 2.5f;
    float _636 = min(max(_633, 0.0f), 1.0f);
    precise float _637 = _599 + (-0.199999988f);
    precise float _639 = _637 * 3.33333325f;
    float _641 = min(max(_639, 0.0f), 1.0f);
    float _647 = min(max(min(max(_481, 0.0f), 1.0f) * 6.66666651f, 0.0f), 1.0f);
    float _653 = min(max(min(max((-0.0f) - _481, 0.0f), 1.0f) * 6.66666651f, 0.0f), 1.0f);
    precise float _657 = UVPair.w + (-0.419999987f);
    precise float _659 = _657 * 2.63157868f;
    float _662 = min(max(_659, 0.0f), 1.0f);
    precise float _663 = _636 * _641;
    precise float _664 = _663 * _662;
    precise float _665 = _664 * _664;
    float _666 = _617 * (-0.400000006f);
    float _668 = dot(float3(_433, _431, _435), float3(_333, _334, _335));
    float _673 = min(max((-0.0f) - _668, 0.0f), 1.0f);
    float _687 = min(max(_600 / max((1.0f - _673) - (((UVPair.x < 0.5f) ? 0.0f : 1.0f) * (min(max(_668, 0.0f), 1.0f) - _673)), 0.100000001f), 0.0f), 1.0f);
    float _691 = (_687 * _687) * (3.0f - (_687 * 2.0f));
    float _703 = min(max(((((0.200000048f - _666) + _623) + (abs(_668) * (1.0f - _623))) + _691) * 0.625f, 0.0f), 1.0f);
    float _711 = (((_703 * _703) * _691) * (3.0f - (_703 * 2.0f))) * (1.0f - min(_591, 0.300000012f));
    float _738 = (1.0f - _711) * ((((((((1.0f - _616) * ((_489 < 0.5f) ? 0.0f : 1.0f)) * (3.0f - (_636 * 2.0f))) * (3.0f - (_641 * 2.0f))) * (3.0f - (_662 * 2.0f))) * _665) * max((_647 * _647) * (3.0f - (_647 * 2.0f)), (_653 * _653) * (3.0f - (_653 * 2.0f)))) + _616);
    float _741 = (_297 * (1.0f - _289)) + _289;
    precise float _742 = _539 * _623;
    precise float _743 = _599 + (-0.529999971f);
    precise float _745 = _617 * 0.0300000012f;
    precise float _747 = _743 + _745;
    precise float _748 = _747 + _742;
    precise float _749 = _748 * 2.49999976f;
    float _752 = min(max(_749, 0.0f), 1.0f);
    precise float _753 = _599 + (-0.195000008f);
    precise float _755 = _753 * 2.19780231f;
    float _758 = min(max(_755, 0.0f), 1.0f);
    precise float _759 = _752 * _758;
    precise float _760 = _759 * _759;
    float _768 = min(_741, 1.0f - (((3.0f - (_758 * 2.0f)) * (3.0f - (_752 * 2.0f))) * _760));
    float _776 = min(1.0f - DetailMask.SampleLevel(anisotropicClamp, float2(UVPair.xy), -1.0f).z, _132.y);
    float _778 = min(_768, _776) * _738;
    float _781 = (_778 * _141) * min(_741, 1.0f);
    bool _782 = _262 < _263;
    float _783 = _782 ? _263 : _262;
    float _784 = _782 ? _262 : _263;
    bool _785 = _261 < _783;
    float _786 = _785 ? _783 : _261;
    float _787 = _785 ? _261 : _783;
    float _789 = _786 - min(_787, _784);
    float _793 = (_789 / (_786 + 1.00000001e-10f)) * 0.699999988f;
    float _798 = (-0.0f) - ViewForward.x;
    float _800 = (-0.0f) - ViewForward.y;
    float _802 = (-0.0f) - ViewForward.z;
    float _806 = rsqrt(dot(float3(_798, _800, _802), float3(_798, _800, _802)));
    float _807 = _806 * _798;
    float _808 = _806 * _800;
    float _809 = _806 * _802;
    float _824 = (((ViewForward.x * (-0.707106769f)) - _283) * _297) + _283;
    float _828 = (((ViewForward.y * (-0.707106769f)) - _285) * _297) + _285;
    float _831 = (_297 * (0.707106769f - _287)) + _287;
    float _835 = rsqrt(dot(float3(_824, _828, _831), float3(_824, _828, _831)));
    float _836 = _824 * _835;
    float _837 = _828 * _835;
    float _838 = _835 * _831;
    float _842 = rsqrt(dot(float3(_836, _837, _838), float3(_836, _837, _838)));
    float _843 = _836 * _842;
    float _844 = _837 * _842;
    float _845 = _842 * _838;
    float _853 = min(max((dot(float3(_807, _808, _809), float3(_843, _844, _845)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _861;
    if (_100)
    {
        _861 = 1.0f / (((Screen.z * 0.5f) * _44) + 9.99999994e-09f);
    }
    else
    {
        _861 = _44;
    }
    float4 _869 = DitherNoise.SampleBias(anisotropicWrap, float2(Screen.x * 0.015625f, Screen.y * 0.015625f), MaterialMipBias());
    float _901 = 1.0f / ((Visibility.w * 0.5f) + 9.99999994e-09f);
    float Facing = saturate(dot(float3(_326, _327, _328), float3(_807, _808, _809)));
    float Angle = _853 * _853 * (3 - 2 * _853);
    float Reach = _132.x * 0.2 * (1 - Facing * 0.5 * Angle) * (0.18 * (1 - Angle) * _781 + 0.3);
    float Random = (float(((uint(Animation.x + Screen.y) << 1u) + uint(Animation.x + Screen.x)) % 5u) + _869.x) * 0.16665;
    float Boundary = SampleFaceBoundary(Input, _861, Reach, Random, _901);
    float _940 = Center.x - Camera.x;
    float _942 = Center.y - Camera.y;
    float _944 = Center.z - Camera.z;
    float Fade = 1 - saturate(length(float3(_940, _942, _944)) * 0.0005 - 0.3);
    float Energy = lerp(RimEnergy.y, RimEnergy.x + (1 - Angle) * RimEnergy.z, _781);
    float _980 = (1 - Facing * 0.95) * lerp(1, _786, 0.5) * Boundary * Fade * Energy * 0.3;
    float _993 = abs(((_787 - _784) / ((_789 * 6.0f) + 1.00000001e-10f)) + (_785 ? (_782 ? 0.666666687f : (-0.333333343f)) : (_782 ? (-1.0f) : 0.0f))) * 6.0f;
    float _994 = _141 * _132.x;
    float _995 = _768 * _141;
    float OccluderCm;
    float _1009 = FaceFreeFraction(Input, OccluderCm);
    float _1026 = lerp(_1009, 1, saturate(abs(OccluderCm - _861) - 20));
    float _1030 = UVPair.w + (-1.0f);
    float _1040 = min(max((sqrt((_1030 * _1030) + (_549 * _549)) + (-0.210000008f)) * 2.04081631f, 0.0f), 1.0f);
    float _1048 = ((1.0f - ((_1040 * _1040) * (3.0f - (_1040 * 2.0f)))) * (1.0f - _1026)) + _1026;
    float _1050 = (_995 * _738) * _1048;
    float _1058 = (_1050 * (EyeSurface.x - EyeSurface.y)) + EyeSurface.y;
    float _1072 = abs(UVPair.x + (-0.5f)) - ContrastTint.w;
    float _1079 = (UVPair.y + (-0.5f)) - EyeOffset.x;
    float _1089 = min(max((dot(float2(_1072, _1079), float2(_1072, _1079)) - EyeOffset.z) / (EyeOffset.y - EyeOffset.z), 0.0f), 1.0f);
    float _1090 = _371 * 1.35000002f;
    float _1092 = _374 * 1.35000002f;
    float _1093 = _377 * 1.35000002f;
    float _1094 = 1.0f - _297;
    float _1100 = max((_778 * ((_371 * 0.42993629f) - _338)) + _338, 0.0f);
    float _1105 = max((_778 * ((_374 * 0.42993629f) - _340)) + _340, 0.0f);
    float _1110 = max((_778 * ((_377 * 0.42993629f) - _342)) + _342, 0.0f);
    float _1111 = dot(float3(_1100, _1105, _1110), float3(0.212599993f, 0.715200007f, 0.0722000003f));
    float _1118 = max(_1100, max(_1105, _1110));
    float _1120 = (_1105 + _1100) * 0.5f;
    float _1121 = _1111 + 9.99999975e-05f;
    float _1132 = min(max(min(max((_1118 - min(_1100, min(_1105, _1110))) / (_1118 + 9.99999975e-05f), 0.0f), 1.0f) * 4.0f, 0.0f), 1.0f);
    float _1137 = min(max(min(max(_778 * _1094, 0.0f), 1.0f), 0.0f), 1.0f);
    float _1141 = (_1137 * _1137) * (3.0f - (_1137 * 2.0f));
    float _1148 = min(max(_1111 / ((_1141 * 0.75f) + 0.649999976f), 0.0f), 1.0f);
    float _1189 = min(max(((((((_1148 * _1148) * 0.649999976f) * (3.0f - (_1148 * 2.0f))) + 0.349999994f) * ((_1141 * 0.199999988f) + 0.800000012f)) * (1.0f - ((((_1132 * _1132) * 0.350000024f) * (3.0f - (_1132 * 2.0f))) * min(max((_1120 - _1110) / _1121, 0.0f), 1.0f)))) * ((min(max((_1110 - _1120) / _1121, 0.0f), 1.0f) * 0.100000024f) + 0.899999976f), 0.0f), 1.0f) * (1.0f - ((_1089 * _1089) * (3.0f - (_1089 * 2.0f))));
    float _1208 = (((((_261 * _141) * _602) * _1058) * (((HighlightTint.x - ContrastTint.x) * _1050) + ContrastTint.x)) + _261) * (((ShadowTint.x + (-1.0f)) * _1189) + 1.0f);
    float _1221 = (((((_262 * _141) * _602) * _1058) * (((HighlightTint.y - ContrastTint.y) * _1050) + ContrastTint.y)) + _262) * (((ShadowTint.y + (-1.0f)) * _1189) + 1.0f);
    float _1234 = (((((_263 * _141) * _602) * _1058) * (((HighlightTint.z - ContrastTint.z) * _1050) + ContrastTint.z)) + _263) * (((ShadowTint.z + (-1.0f)) * _1189) + 1.0f);
    float _1253 = dot(float3(((_366 - _279) * _297) + _279, ((_367 - _281) * _297) + _281, ((_368 - _282) * _297) + _282), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1257 = max(_338, max(_340, _342));
    float _1262;
    float _1263;
    float _1264;
    if (_1257 > 0.0f)
    {
        _1262 = _340 / _1257;
        _1263 = _338 / _1257;
        _1264 = _342 / _1257;
    }
    else
    {
        _1262 = _340;
        _1263 = _338;
        _1264 = _342;
    }
    float _1275 = min(max(((dot(float3(_338, _340, _342), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _1253)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _1253;
    float _1277 = (_1263 * (((_1208 - _261) * _141) + _261)) * _1275;
    float _1279 = (_1262 * (((_1221 - _262) * _141) + _262)) * _1275;
    float _1281 = (_1264 * (((_1234 - _263) * _141) + _263)) * _1275;
    float _1288 = dot(float3(JawTint.xyz), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1292 = _711 * 0.800000012f;
    float _1295 = ((_1292 * (_1288 - JawTint.x)) + JawTint.x) * _1208;
    float _1299 = ((_1292 * (_1288 - JawTint.y)) + JawTint.y) * _1221;
    float _1303 = ((_1292 * (_1288 - JawTint.z)) + JawTint.z) * _1234;
    float _1307 = (_1295 * _1090) - _1277;
    float _1308 = (_1299 * _1092) - _1279;
    float _1309 = (_1303 * _1093) - _1281;
    float _1318 = min(_1048, _776) * _738;
    float _1320 = (_1318 * (((_1307 + ((_738 * _1090) * (_1208 - _1295))) + _1307) - (_1307 * _738))) + _1277;
    float _1329 = (_1318 * (((_1308 + ((_738 * _1092) * (_1221 - _1299))) + _1308) - (_1308 * _738))) + _1279;
    float _1338 = (_1318 * (((_1309 + ((_738 * _1093) * (_1234 - _1303))) + _1309) - (_1309 * _738))) + _1281;
    float _1343 = _1320 * Reddening.x;
    float _1345 = _1329 * Reddening.y;
    float _1347 = _1338 * Reddening.z;
    float _1351 = max(((_1090 - _338) * _297) + _338, 0.0f);
    float _1355 = max(((_1092 - _340) * _297) + _340, 0.0f);
    float _1359 = max(((_1093 - _342) * _297) + _342, 0.0f);
    float _1360 = dot(float3(_1351, _1355, _1359), float3(0.212599993f, 0.715200007f, 0.0722000003f));
    float _1364 = max(_1351, max(_1355, _1359));
    float _1366 = (_1355 + _1351) * 0.5f;
    float _1367 = _1360 + 9.99999975e-05f;
    float _1372 = min(max(min(max(_1360 * 0.5f, 0.0f), 1.0f), 0.0f), 1.0f);
    float _1377 = ((_1372 * _1372) * 0.150000006f) * (3.0f - (_1372 * 2.0f));
    float _1387 = min(max(min(max((_1364 - min(_1351, min(_1355, _1359))) / (_1364 + 9.99999975e-05f), 0.0f), 1.0f) * 4.0f, 0.0f), 1.0f);
    float _1392 = min(max((_1360 + (-1.0f)) * 0.142857149f, 0.0f), 1.0f);
    float _1419 = min(max(((((_1387 * _1387) * (_1377 + 0.150000006f)) * (3.0f - (_1387 * 2.0f))) * ((min(max((_1359 - _1366) / _1367, 0.0f), 1.0f) * 2.0f) - min(max((_1366 - _1359) / _1367, 0.0f), 1.0f))) + (((_1392 * _1392) * (0.850000024f - _1377)) * (3.0f - (_1392 * 2.0f))), 0.0f), 1.0f);
    float _1421 = (_601 + (-0.199999988f)) - _666;
    float _1425 = min(max((_742 + _1421) * 1.25f, 0.0f), 1.0f);
    float _1431 = min(max((_601 + 0.075000003f) * 2.66666675f, 0.0f), 1.0f);
    float _1435 = (_1431 * _1431) * (3.0f - (_1431 * 2.0f));
    float _1445 = 1.0f - ((((_1425 * _1425) * ((_1419 * 0.799999952f) + 0.5f)) * (3.0f - (_1425 * 2.0f))) * _1435);
    float _1455 = 0.318309993f - (min(1.0f - min(max(dot(float3(_433, _431, _435), float3(_114, _113, _115)), 0.0f), 1.0f), 1.0f) * 0.0795774981f);
    float _1457 = max(_338, 0.0f);
    float _1458 = max(_340, 0.0f);
    float _1459 = max(_342, 0.0f);
    float _1461 = (_1458 < _1459) ? 0.0f : 1.0f;
    float _1464 = (_1461 * (_1458 - _1459)) + _1459;
    float _1467 = (_1461 * (_1459 - _1458)) + _1458;
    float _1468 = 0.666666687f - _1461;
    float _1470 = (_1457 < _1464) ? 0.0f : 1.0f;
    float _1473 = (_1470 * (_1457 - _1464)) + _1464;
    float _1476 = (_1470 * (_1464 - _1457)) + _1457;
    float _1478 = _1473 - min(_1476, _1467);
    float _1489 = frac(abs((_1468 + ((_1476 - _1467) / ((_1478 * 6.0f) + 9.99999975e-05f))) + (_1470 * ((_1461 + (-1.0f)) - _1468))));
    float _1497 = min(max((abs(_1489 + (-0.5f)) + (-0.449999988f)) * (-10.000001f), 0.0f), 1.0f);
    float _1509 = min(_1478 / (_1473 + 9.99999975e-05f), (0.699999988f - (((_1497 * _1497) * 0.349999994f) * (3.0f - (_1497 * 2.0f)))) * min(max(_1473, 0.0f), 1.0f));
    float _1511 = 2.0f / (2.0f - _1509);
    float _1524 = (((min(max(abs((frac(_1489 + 1.0f) * 6.0f) + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1509) + 1.0f) * _1511;
    float _1536 = (((min(max(abs((frac(_1509 + 0.666666687f) * 6.0f) + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1509) + 1.0f) * _1511;
    float _1549 = (((min(max(abs((frac(_1511 + 0.333333343f) * 6.0f) + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1509) + 1.0f) * _1511;
    float _1560 = dot(float3(_1457, _1458, _1459), float3(0.212672904f, 0.715152204f, 0.0721750036f)) / max(dot(float3(_1524, _1536, _1549), float3(0.212672904f, 0.715152204f, 0.0721750036f)), 9.99999975e-05f);
    float _1565 = ((((1.0f - _1048) * _778) + _1048) * 0.199999988f) + 0.800000012f;
    float _1572 = (_1208 * _1565) * ((((_1560 * _1524) - _1457) * 0.180000007f) + _1457);
    float _1578 = (_1221 * _1565) * ((((_1560 * _1536) - _1458) * 0.180000007f) + _1458);
    float _1584 = (_1234 * _1565) * ((((_1549 * _1560) - _1459) * 0.180000007f) + _1459);
    float _1586 = _1572 * Reddening.w;
    float _1587 = _1578 * Reddening.w;
    float _1588 = _1584 * Reddening.w;
    float _1594 = min(max((((_600 + 0.200000048f) - _666) + _623) * 0.625f, 0.0f), 1.0f);
    float _1599 = ((_1594 * _1594) * _600) * (3.0f - (_1594 * 2.0f));
    float _1602 = (1.0f - _1599) + (_1599 * _778);
    float _1605 = (_1602 * (_1572 - _1586)) + _1586;
    float _1608 = (_1602 * (_1578 - _1587)) + _1587;
    float _1611 = (_1602 * (_1584 - _1588)) + _1588;
    float _1622 = min(max(((dot(float3(_433, _431, _435), float3((-0.0f) - _326, (-0.0f) - _327, (-0.0f) - _328)) * _623) + _1421) * 1.25f, 0.0f), 1.0f);
    float _1636 = ((_1622 * _1622) * ((((_623 * _141) * (1.0f - _778)) * ((_1419 * 0.319999993f) + 0.200000003f)) * _1435)) * (3.0f - (_1622 * 2.0f));
    float _1637 = Camera.x - _322;
    float _1638 = Camera.y - _329;
    float _1639 = Camera.z - _336;
    float _1648 = rsqrt((((_1638 * _1638) + (_1637 * _1637)) + (_1639 * _1639)) * 2.27373675e-13f) * 4.76837158e-07f;
    float _1654;
    float _1656;
    float _1658;
    if (!(LightDirection.x >= 0.00100000005f))
    {
        _1654 = _844;
        _1656 = _843;
        _1658 = _845;
    }
    else
    {
        float frontier_phi_14_15_ladder;
        float frontier_phi_14_15_ladder_1;
        float frontier_phi_14_15_ladder_2;
        if (abs(LightDirection.x + (-0.00100000005f)) > 9.99999975e-06f)
        {
            frontier_phi_14_15_ladder = LightDirection.z;
            frontier_phi_14_15_ladder_1 = LightDirection.y;
            frontier_phi_14_15_ladder_2 = LightDirection.w;
        }
        else
        {
            frontier_phi_14_15_ladder = _844;
            frontier_phi_14_15_ladder_1 = _843;
            frontier_phi_14_15_ladder_2 = _845;
        }
        _1654 = frontier_phi_14_15_ladder;
        _1656 = frontier_phi_14_15_ladder_1;
        _1658 = frontier_phi_14_15_ladder_2;
    }
    float _1662 = ((_1656 + _326) * 0.899999976f) - _326;
    float _1665 = ((_1654 + _327) * 0.899999976f) - _327;
    float _1668 = ((_1658 + _328) * 0.899999976f) - _328;
    float _1676 = min(max((1.0f - abs(dot(float3(_1656, _1654, _1658), float3(_319, _320, _321)))) * 16.6666679f, 0.0f), 1.0f);
    float _1680 = (_1676 * _1676) * (3.0f - (_1676 * 2.0f));
    float _1681 = _1680 * _1680;
    float _1684 = (_1681 * (_1656 - _1662)) + _1662;
    float _1687 = (_1681 * (_1654 - _1665)) + _1665;
    float _1690 = (_1681 * (_1658 - _1668)) + _1668;
    float _1694 = rsqrt(dot(float3(_1684, _1687, _1690), float3(_1684, _1687, _1690)));
    float _1695 = _1684 * _1694;
    float _1696 = _1687 * _1694;
    float _1697 = _1690 * _1694;
    float _1698 = dot(float3(_326, _327, _328), float3(_1695, _1696, _1697));
    float _1706 = abs(dot(float3(_326, _327, _328), float3(_114, _113, _115)));
    float _1711 = 1.0f - abs(dot(float3(_114, _113, _115), float3(_319, _320, _321)));
    float _1712 = dot(float3(_478, _479, _480), float3(_1695, _1696, _1697));
    float _1719 = min(max(min(max(_1712, 0.0f), 1.0f) * 10.0f, 0.0f), 1.0f);
    float _1725 = min(max(min(max((-0.0f) - _1712, 0.0f), 1.0f) * 10.0f, 0.0f), 1.0f);
    float _1728 = (_738 * _741) * min(_776, _1048);
    float _1767 = abs((UVPair.z * 2.0f) + (-1.0f));
    float _1773 = min(max((_1767 + (-0.00499999989f)) * 10.5263157f, 0.0f), 1.0f);
    float _1779 = min(max((_1767 + (-0.0199999996f)) * 5.55555534f, 0.0f), 1.0f);
    float _1844 = ((((0.300000012f - (_1698 * 0.200000003f)) * ((min(max(DetailMask.SampleLevel(anisotropicClamp, float2((!(_1712 >= 0.0f)) ? (1.0f - UVPair.x) : UVPair.x, UVPair.y), (MaterialMipBias() - 1)).x, 0.0f), 1.0f) < max(1.0f - min(min(max((_1698 * 0.5f) + 0.5f, 0.5f), _1706 * _1706), _1711 * _1711), 0.00999999978f)) ? 0.0f : 1.0f)) * ((((min(max(dot(float3(_1648 * _1637, _1648 * _1638, _1639 * _1648), float3(_1695, _1696, _1697)), 0.0f), 1.0f) * _738) + (-1.0f)) * ((_741 < 9.99999975e-05f) ? 0.0f : 1.0f)) + 1.0f)) * max((_1719 * _1719) * (3.0f - (_1719 * 2.0f)), (_1725 * _1725) * (3.0f - (_1725 * 2.0f)))) + (DirectionMask.SampleBias(anisotropicClamp, float2((((min(max(dot(float3(_333, _334, _335), float3(_798, _800, _802)), NoseBounds.x), NoseBounds.y) * 0.0500000007f) + _549) * ((((_1773 * _1773) * (3.0f - (_1773 * 2.0f))) * (NoseBounds.z + (-1.0f))) + 1.0f)) + 0.5f, (((((_1779 * _1779) * (3.0f - (_1779 * 2.0f))) * (NoseShape.x + (-1.0f))) + 1.0f) * (UVPair.w - NoseBounds.w)) + NoseBounds.w), MaterialMipBias()).z * (((_1728 * _1094) * (NoseShape.y - NoseShape.z)) + NoseShape.z));
    float _1852 = min(max(min(max(max(0.0f, (_861 * 0.00999999978f) + (-0.400000006f)), 0.0f), 0.300000012f) + 0.200000003f, 0.0f), 0.5f);
    float _1853 = _1852 * _338;
    float _1854 = _1852 * _340;
    float _1855 = _1852 * _342;
    Target.x = min(max((((_1605 + (((((_1343 - _1277) + (_1445 * (_1320 - _1343))) * _995) + _1277) * _1455)) + (((Reddening.x * _1605) - _1605) * _1636)) + (((((_371 * 0.429718465f) - _1853) * _1728) + _1853) * _1844)) + ((((((_781 * ((_378 - _338) + ((_382 - _378) * 0.200000003f))) + _338) * _994) * _980) * RimTint.x) * (((min(max(abs(_993 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _793) + 1.0f)), 0.0f), 32256.0f);
    Target.y = min(max((((_1608 + (((((_1345 - _1279) + (_1445 * (_1329 - _1345))) * _995) + _1279) * _1455)) + (((((_374 * 0.429718465f) - _1854) * _1728) + _1854) * _1844)) + (((Reddening.y * _1608) - _1608) * _1636)) + ((((((_781 * ((_380 - _340) + ((_382 - _380) * 0.200000003f))) + _340) * _994) * _980) * RimTint.y) * (((min(max(2.0f - abs(_993 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _793) + 1.0f)), 0.0f), 32256.0f);
    Target.z = min(max((((_1611 + (((((_1347 - _1281) + (_1445 * (_1338 - _1347))) * _995) + _1281) * _1455)) + (((((_377 * 0.429718465f) - _1855) * _1728) + _1855) * _1844)) + (((Reddening.z * _1611) - _1611) * _1636)) + ((((((_781 * ((_381 - _342) + ((_382 - _381) * 0.200000003f))) + _342) * _994) * _980) * RimTint.z) * (((min(max(2.0f - abs(_993 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _793) + 1.0f)), 0.0f), 32256.0f);
    Target.w = 0.0f;
    if (scenePass.cartoonPass == CartoonBasePass) { return SurfaceOutput(ApplySurfaceFog(Input, Target.rgb), 1); }
    float3 N = normalize(Input.normal);
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 Albedo = saturate(Channels.BaseColor);
    [loop] for (uint Index = View.directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.intensity <= 0) { continue; }
        float Shadow = SampleFaceShadow(Input, normalize(mul((float3x3)Model.localToWorld, Forward)), Light, Index,
                                        HeadRotation, Offset);
        Target.rgb += EvaluatePortraitLight(Index, Input, Light, N, V, Albedo, 0, 1,
            Input.tangent.xyz, 0, 4u, saturate(_141), Shadow);
    }
    Target.rgb += EvaluatePortraitProbe(Input, N, Albedo, 1, 0);
    return SurfaceOutput(ApplySurfaceFog(Input, Target.rgb), 1);
}

void CustomDepthPSMain(VertexOutput Input)
{
    float Alpha = BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, -1).a;
    clip(PortraitDitherCoverage(Input, Alpha));
}
