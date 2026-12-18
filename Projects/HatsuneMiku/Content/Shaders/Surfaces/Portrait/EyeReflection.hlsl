// @domain Surface
// @vertexModifier ModifySurfaceVertex
#include "PortraitParameters.hlsli" // @parameters
Texture2D HighlightMap; // @group("Eye reflection") @default(gray)
Texture2D DirectionMask; // @group("Eye reflection") @default(gray)
Texture2D RadialMask; // @group("Eye reflection") @default(gray)
Texture2D DitherNoise; // @group("Eye reflection") @default(gray)
float3 HeadUpLocal = float3(0.0, 1.0, 0.0);
float3 HeadForwardLocal = float3(0.0, 0.0, 1.0);
float3 HeadSideLocal = float3(-1.0, 0.0, 0.0);
float4 FaceLightRotation = float4(0.0, 0.0, 0.0, 1.0);
float4 SkyTint = float4(1.0, 1.0, 1.0, 1.0);
float4 GlintTint = float4(0.3, 1.0, 1.0, 1.0);
float4 GlintEnergy = float4(3.0, 3.0, 0.0, 1.875);
float4 LayerBlend = float4(1.0, 1.0, 0.600000024, 1.0);
#include "PortraitProbeParameters.hlsli" // @parameters
#include "Lighting/SphereProbe.hlsli"
#include "Lighting/HeightFog.hlsli"
#include "PortraitLighting.hlsli"
Texture2D FaceShadowAnchors; // @group("Face shadow") @default(black)
float FaceShadowTransition = 833.3332; // @group("Face shadow")
float3 SpotRadianceScale = float3(1, 1, 1); // @group("Spot response") @color
float3 LocalRadianceScale = float3(1, 1, 1); // @group("Local response") @color
#include "Lighting/Portrait/PortraitFaceShadow.hlsli"

// Forward translucency receives only the diffuse component from the local
// light list. It shares the iris' face anchors and light response scales.
float3 EyeLocalDiffuse(VertexOutput Input, float3 BaseColor, float Opacity, float FaceVisibility)
{
    if (Opacity < 0.01) { return 0; }
    float3 Forward = normalize(mul((float3x3)GetDrawTransform(Input).localToWorld, HeadForwardLocal));
    float3 N = normalize(Input.normal);
    float3 Sum = 0;
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.intensity <= 0 || Light.diffuseScale <= 0) { continue; }

        float3 Offset = Light.position - Input.worldPosition;
        float Distance2 = dot(Offset, Offset);
        float Fraction2 = Distance2 / max(Light.range * Light.range, 1e-10);
        if (Fraction2 >= 1) { continue; }
        float3 L = Offset * rsqrt(max(Distance2, 1e-12));
        bool IsSpot = Light.type == 2u;
        float Cone = IsSpot ? saturate((dot(-L, Light.direction) - Light.coneCosine)
                            / max(Light.innerConeCosine - Light.coneCosine, 1e-5)) : 1;
        if (Cone <= 0) { continue; }

        float DistanceScale = 1;
        bool Portrait = false;
        if (IsSpot && scenePass.lightParametersIndex != 0xffffffffu)
        {
            StructuredBuffer<LightParameters> Styles = ResourceDescriptorHeap[scenePass.lightParametersIndex];
            Portrait = Styles[Index].model == 1u;
            DistanceScale -= clamp(Styles[Index].portraitDistanceCompression, 0, 0.999);
        }
        float Attenuation = pow(saturate(1 - Fraction2), Light.falloffExponent);
        if (Light.inverseSquaredFalloff)
        {
            // The forward shader integrates the line in centimetres and
            // regularizes the denominator by one square centimetre.
            float3 HalfSegment = 0.5 * Light.sourceLength * Light.sourceTangent;
            float3 A = (Offset - HalfSegment) * DistanceScale;
            float3 B = (Offset + HalfSegment) * DistanceScale;
            float Denom = Light.sourceLength > 0
                ? 0.5 * (sqrt(dot(A, A) * dot(B, B)) + dot(A, B)) : dot(A, A);
            float Window = 1 - Fraction2 * Fraction2;
            Attenuation = Window * Window / (Denom + 0.0001);
        }
        float Visibility = SampleFaceShadow(Input, Forward, Light, Index);
        if (Portrait) { Visibility = min(Visibility, FaceVisibility); }
        // The captured spots use wrap width 1, shift -1. This gives one
        // over the full hemisphere. The point lights use cosine response.
        float NoL = IsSpot ? 1 : saturate(dot(N, L));
        float3 Scale = IsSpot ? (Portrait ? SpotRadianceScale : LocalRadianceScale) : 1;
        Sum += Light.color * Scale * (Light.intensity * Light.diffuseScale *
            Attenuation * Cone * Cone * Visibility * NoL);
    }
    return Sum * (BaseColor * (Opacity * 0.318309993));
}

// Forward reflections use the mirror ray and the analytic roughness-0.5
// BRDF. The opaque probe path bends the ray and uses a lookup texture.
float3 EyeProbe(VertexOutput Input)
{
    float3 Delta = Input.worldPosition - ReflectionCenter;
    float Dist2 = dot(Delta, Delta);
    if (ReflectionRadius <= 0 || Dist2 >= ReflectionRadius * ReflectionRadius) { return 0; }
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 N = normalize(Input.normal);
    float4 Radiance = SampleSphereProbe(Delta, Dist2, reflect(-V, N), 0.5);
    float Grazing = min(0.25, exp2(-9.28 * saturate(dot(N, V)))) * 0.52;
    float BRDF = (0.7241 - Grazing) * 0.04 + (Grazing + 0.0009);
    return Radiance.rgb * (Radiance.a * BRDF);
}

// The source vertex shader computes height fog before interpolation.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = StageHeightFog(Input.worldPosition, FogHeight, 1);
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
    float4 HeadUp = float4(normalize(mul(Rotation, HeadUpLocal)), 0);
    float4 HeadForward = float4(normalize(mul(Rotation, HeadForwardLocal)), 0);
    float4 HeadSide = float4(normalize(mul(Rotation, HeadSideLocal)), 0);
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
    float4 Target = 0;
    // The highlight texture tracks the eye direction in the head basis.
    precise float _48 = 1.0f / Screen.w;
    precise float _50 = Tangent.z * Normal.y;
    precise float _51 = Tangent.y * Normal.z;
    precise float _52 = _50 - _51;
    precise float _53 = Tangent.x * Normal.z;
    precise float _54 = Tangent.z * Normal.x;
    precise float _55 = _53 - _54;
    precise float _56 = Tangent.y * Normal.x;
    precise float _57 = Tangent.x * Normal.y;
    precise float _58 = _56 - _57;
    precise float _59 = Normal.w * _52;
    precise float _60 = Normal.w * _55;
    precise float _61 = Normal.w * _58;
    precise float _75 = Screen.x * 0.0f;
    precise float _77 = Screen.y * 0.0f;
    precise float _78 = _77 + _75;
    precise float _79 = Screen.z * 0.0f;
    precise float _80 = _79 + _78;
    precise float _85 = _80 + RelativePosition.x;
    precise float _87 = _80 + RelativePosition.y;
    precise float _89 = _80 + RelativePosition.z;
    precise float _90 = _80 + 1.0f;
    precise float _91 = _85 / _90;
    precise float _92 = _87 / _90;
    precise float _93 = _89 / _90;
    precise float _94 = (-0.0f) - _93;
    precise float _96 = (-0.0f) - _91;
    precise float _97 = (-0.0f) - _92;
    float _103 = rsqrt(dot(float3(_96, _97, _94), float3(_96, _97, _94)));
    precise float _104 = _103 * _96;
    precise float _105 = _103 * _97;
    precise float _106 = _103 * _94;
    precise float _111 = (-0.0f) - ViewForward.x;
    precise float _113 = (-0.0f) - ViewForward.y;
    precise float _115 = (-0.0f) - ViewForward.z;
    precise float _120 = Projection.w * 0.0f;
    bool _122 = _120 >= 1.0f;
    float _123 = _122 ? _111 : _104;
    float _124 = _122 ? _113 : _105;
    float _125 = _122 ? _115 : _106;
    precise float _126 = Tangent.x * 0.0f;
    precise float _127 = _59 * 0.0f;
    precise float _128 = _126 + _127;
    precise float _129 = Normal.x + _128;
    precise float _130 = Tangent.y * 0.0f;
    precise float _131 = _60 * 0.0f;
    precise float _132 = _130 + _131;
    precise float _133 = Normal.y + _132;
    precise float _134 = Tangent.z * 0.0f;
    precise float _135 = _61 * 0.0f;
    precise float _136 = _134 + _135;
    precise float _137 = Normal.z + _136;
    float _141 = rsqrt(dot(float3(_129, _133, _137), float3(_129, _133, _137)));
    precise float _142 = _129 * _141;
    precise float _143 = _133 * _141;
    precise float _144 = _137 * _141;
    float4 _155 = BaseColorMap.SampleLevel(anisotropicClamp, float2(UVPair.xy), -1.0f);
    precise float _162 = 1.0f - _155.w;
    float OccluderCm;
    float _202 = FaceFreeFraction(Input, OccluderCm);
    float _204 = UVPair.z + (-0.5f);
    float _207 = UVPair.w + (-1.0f);
    float _217 = min(max((sqrt((_207 * _207) + (_204 * _204)) + (-0.210000008f)) * 2.04081631f, 0.0f), 1.0f);
    float _227 = ((1.0f - ((_217 * _217) * (3.0f - (_217 * 2.0f)))) * (1.0f - _202)) + _202;
    float _240;
    if (_122)
    {
        precise float _234 = Screen.z * _48;
        _240 = 1.0f / ((_234 * 0.5f) + 9.99999994e-09f);
    }
    else
    {
        _240 = _48;
    }
    float _252 = lerp(_227, 1, saturate(abs(OccluderCm - _240) - 15));
    float _272 = 1.0f;
    float _281;
    float _283;
    float _284;
    float _285;
    float _286;
    if (dot(float3(KeyDirection.xyz), float3(KeyDirection.xyz)) > 9.99999975e-05f)
    {
        _281 = KeyEnergy.x;
        _283 = KeyEnergy.y;
        _284 = KeyEnergy.z;
        _285 = ((_272 + (-1.0f)) * KeyDirection.w) + 1.0f;
        _286 = 2.0f;
    }
    else
    {
        _281 = 3.5f;
        _283 = 3.5f;
        _284 = 3.5f;
        _285 = _272;
        _286 = 1.0f;
    }
    float _289 = (HeadForward.y * HeadUp.z) - (HeadForward.z * HeadUp.y);
    float _292 = (HeadForward.z * HeadUp.x) - (HeadForward.x * HeadUp.z);
    float _295 = (HeadForward.x * HeadUp.y) - (HeadForward.y * HeadUp.x);
    float4 _322 = HighlightMap.SampleBias(anisotropicClamp, float2((mad(_125, _295, mad(_124, _292, _289 * _123)) * GlintTint.x) + UVPair.x, (mad(_125, (_292 * HeadForward.x) - (_289 * HeadForward.y), mad(_124, (_289 * HeadForward.z) - (_295 * HeadForward.x), ((_295 * HeadForward.y) - (_292 * HeadForward.z)) * _123)) * GlintTint.x) + UVPair.y), MaterialMipBias());
    float _328 = min(_285, 1.0f);
    float _329 = _328 * _281;
    float _330 = _328 * _283;
    float _331 = _328 * _284;
    float _338 = _142 * _143;
    float _339 = _143 * _144;
    float _340 = _144 * _144;
    float _341 = _144 * _142;
    float _344 = (_142 * _142) - (_143 * _143);
    float _376 = _344 * 0.0175211839f;
    float _405 = ((LightDirection.x + HeadForward.x) * 0.899999976f) - HeadForward.x;
    float _408 = ((LightDirection.y + HeadForward.y) * 0.899999976f) - HeadForward.y;
    float _411 = ((LightDirection.z + HeadForward.z) * 0.899999976f) - HeadForward.z;
    float _420 = min(max((1.0f - abs(dot(float3(LightDirection.xyz), float3(HeadUp.xyz)))) * 16.6666679f, 0.0f), 1.0f);
    float _424 = (_420 * _420) * (3.0f - (_420 * 2.0f));
    float _425 = _424 * _424;
    float _428 = (_425 * (LightDirection.x - _405)) + _405;
    float _431 = (_425 * (LightDirection.y - _408)) + _408;
    float _434 = (_425 * (LightDirection.z - _411)) + _411;
    float _438 = rsqrt(dot(float3(_428, _431, _434), float3(_428, _431, _434)));
    float _439 = _428 * _438;
    float _440 = _431 * _438;
    float _441 = _434 * _438;
    float _443 = LightDirection.w * 2.0f;
    float4 _467 = DirectionMask.SampleLevel(anisotropicClamp, float2((!(dot(float3((-0.0f) - HeadSide.x, (-0.0f) - HeadSide.y, (-0.0f) - HeadSide.z), float3(_439 - (_439 * _443), _440 - (_440 * _443), _441 - (_441 * _443))) >= 0.0f)) ? (1.0f - UVPair.z) : UVPair.z, UVPair.w), -1.0f);
    float _471 = dot(float3(HeadForward.xyz), float3(_439, _440, _441));
    float _474 = dot(float3(HeadSide.xyz), float3(_439, _440, _441));
    float _503 = min(max((((min(max((min(max(_467.x, 0.0f), 1.0f) + min(max(_467.y, 0.0f), 1.0f)) * 0.5f, 0.0f), 1.0f) * 0.908999979f) + 0.0954999998f) - min(max(1.0f - (((rsqrt(dot(float3(0.0f, _471, _474), float3(0.0f, _471, _474))) * _471) + 1.0f) * 0.5f), 0.0f), 1.0f)) * 10.0f, 0.0f), 1.0f);
    float _509 = min(max((_503 * _503) * (3.0f - (_503 * 2.0f)), 0.0f), 1.0f);
    float _512 = min(min(1.0f, min(_252, _509)), _285);
    float _519 = ((GlintEnergy.x - GlintEnergy.y) * _512) + GlintEnergy.y;
    float _523 = ((_286 * 1.20000005f) * SkyTint.x) * max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_338, _339, _340, _341)) + _376) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_142, _143, _144, 1.0f)));
    float _527 = ((_286 * 1.10589826f) * SkyTint.y) * max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_338, _339, _340, _341)) + _376) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_142, _143, _144, 1.0f)));
    float _531 = ((_286 * 1.07552326f) * SkyTint.z) * max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_338, _339, _340, _341)) + (_344 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_142, _143, _144, 1.0f)));
    float _540 = (_512 * ((_329 * 0.429718494f) - _523)) + _523;
    float _544 = (_512 * ((_330 * 0.429718494f) - _527)) + _527;
    float _548 = (_512 * ((_331 * 0.429718494f) - _531)) + _531;
    float _549 = dot(float3(_540, _544, _548), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _563 = ((GlintTint.y * _322.x) * _519) * (((_549 - _540) * 0.5f) + _540);
    float _570 = ((_519 * _322.y) * GlintTint.z) * (((_549 - _544) * 0.5f) + _544);
    float _577 = ((_519 * _322.z) * (((_549 - _548) * 0.5f) + _548)) * GlintTint.w;
    float _578 = dot(float3(_281, _283, _284), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _582 = max(_523, max(_527, _531));
    float _587;
    float _588;
    float _589;
    if (_582 > 0.0f)
    {
        _587 = _527 / _582;
        _588 = _523 / _582;
        _589 = _531 / _582;
    }
    else
    {
        _587 = _527;
        _588 = _523;
        _589 = _531;
    }
    float _600 = min(max(((dot(float3(_523, _527, _531), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _578)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _578;
    float _601 = _600 * _588;
    float _602 = _600 * _587;
    float _603 = _600 * _589;
    float _612 = 1.0f - (min(1.0f - min(max(dot(float3(LightDirection.xyz), float3(_123, _124, _125)), 0.0f), 1.0f), 1.0f) * 0.25f);
    float4 _618 = RadialMask.SampleBias(anisotropicClamp, float2(UVPair.xy), MaterialMipBias());
    float _620 = _618.x;
    float _626 = (GlintEnergy.z * (1.0f - _620)) + _620;
    float _627 = _523 * 2.0f;
    float _628 = _527 * 2.0f;
    float _629 = _531 * 2.0f;
    float _634 = dot(float3(_329 * 0.318309993f, _330 * 0.318309993f, _331 * 0.318309993f), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _637 = _512 * 0.600000024f;
    float _655 = min(max((_637 + 0.400000006f) + min(max(LayerBlend.x * max(0.0f, (_240 * 0.00999999978f) + (-1.0f)), 0.0f), 0.300000012f), 0.0f), _637 + 0.700000048f);
    float _662 = ((((_285 * (1.0f - _252)) * _509) + _252) * 0.199999988f) + 0.800000012f;
    float _665 = LayerBlend.z * _322.w;
    float _695 = ((float(((uint(Animation.x + Screen.y) << 1u) + uint(Animation.x + Screen.x)) % 5u) + DitherNoise.SampleBias(anisotropicWrap, float2(Screen.x * 0.015625f, Screen.y * 0.015625f), MaterialMipBias()).x) * 0.166649997f) + LayerBlend.w;
    Target.x = min(max(LayerBlend.y * ((((((((((((_329 * 1.35000002f) - _601) * _512) + _601) * 0.318309993f) * _612) + (_662 * _523)) + (((((_634 - _627) * _512) + _627) * _626) * _655)) * ((_162 * (_155.x + (-1.0f))) + 1.0f)) - _563) * _162) + _563), 0.0f), 32256.0f);
    Target.y = min(max(LayerBlend.y * ((((((((((((_330 * 1.35000002f) - _602) * _512) + _602) * 0.318309993f) * _612) + (_662 * _527)) + (((((_634 - _628) * _512) + _628) * _626) * _655)) * ((_162 * (_155.y + (-1.0f))) + 1.0f)) - _570) * _162) + _570), 0.0f), 32256.0f);
    Target.z = min(max(LayerBlend.y * ((((((((((((_331 * 1.35000002f) - _603) * _512) + _603) * 0.318309993f) * _612) + (_662 * _531)) + (((((_634 - _629) * _512) + _629) * _626) * _655)) * ((_162 * (_155.z + (-1.0f))) + 1.0f)) - _577) * _162) + _577), 0.0f), 32256.0f);
    Target.w = min(max(((((_695 + (-0.5f)) + (((LayerBlend.w < 0.99000001f) ? 0.0f : 1.0f) * (1.5f - _695))) < 0.333299994f) ? 0.0f : 1.0f) * (((1.0f - _665) * _162) + _665), 0.0f), 1.0f);
    float3 EyeDiffuse = EyeLocalDiffuse(Input, lerp(1, _155.rgb, _162), _162, _252);
    float4 Fog = Input.color;
    return SurfaceOutput((Target.rgb + EyeDiffuse + EyeProbe(Input)) * Fog.a + Fog.rgb, Target.a);
}
