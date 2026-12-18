// @domain Surface
// @vertexModifier ModifySurfaceVertex
#include "PortraitParameters.hlsli" // @parameters
Texture2D DitherNoise; // @group("Eye reflection") @default(gray)
float3 HeadUpLocal = float3(0.0, 1.0, 0.0);
float3 HeadForwardLocal = float3(0.0, 0.0, 1.0);
float3 HeadSideLocal = float3(-1.0, 0.0, 0.0);
float4 FaceLightRotation = float4(0.0, 0.0, 0.0, 1.0);
float4 SkyTint = float4(1.0, 1.0, 1.0, 1.0);
float4 HighlightTint = float4(1.0, 1.0, 1.0, 1.0);
float4 LayerBlend = float4(0.0, 1.0, 0.0, 0.0);
float FogHeight = 0; // @group("Atmosphere") @label("Base height (m)")
#include "Lighting/HeightFog.hlsli"
#include "PortraitLighting.hlsli"
#include "Lighting/Portrait/PortraitFaceCoverage.hlsli"

// The source vertex shader computes height fog before interpolation.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = float4(0, 0, 0, StageHeightFog(Input.worldPosition, FogHeight, 1).a);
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
    float4 LightDirection = float4(1, Adjusted);

    float4 Animation = float4(View.sampleIndex, 0, 0, 0);
    float4 Projection = 0;
    float W = 1 / max(SurfaceViewDepth(Input.position.z) * 100, 1e-6);
    float4 Screen = float4(Input.position.xy, W * 2, W);
    float4 Target = 0;
    // The eye atlas supplies both radiance and the additive coverage mask.
    float _544 = 0;
    float _545 = 0;
    float _546 = 0;
    float _547 = 0;
    float _548 = 0;
    float _549 = 0;
    float _550 = 0;
    float _551 = 0;
    precise float _45 = 1.0f / Screen.w;
    precise float _47 = Tangent.z * Normal.y;
    precise float _48 = Tangent.y * Normal.z;
    precise float _49 = _47 - _48;
    precise float _50 = Tangent.x * Normal.z;
    precise float _51 = Tangent.z * Normal.x;
    precise float _52 = _50 - _51;
    precise float _53 = Tangent.y * Normal.x;
    precise float _54 = Tangent.x * Normal.y;
    precise float _55 = _53 - _54;
    precise float _56 = Normal.w * _49;
    precise float _57 = Normal.w * _52;
    precise float _58 = Normal.w * _55;
    precise float _72 = Screen.x * 0.0f;
    precise float _74 = Screen.y * 0.0f;
    precise float _75 = _74 + _72;
    precise float _76 = Screen.z * 0.0f;
    precise float _77 = _76 + _75;
    precise float _82 = _77 + RelativePosition.x;
    precise float _84 = _77 + RelativePosition.y;
    precise float _86 = _77 + RelativePosition.z;
    precise float _87 = _77 + 1.0f;
    precise float _88 = _82 / _87;
    precise float _89 = _84 / _87;
    precise float _90 = _86 / _87;
    precise float _91 = (-0.0f) - _90;
    precise float _93 = (-0.0f) - _88;
    precise float _94 = (-0.0f) - _89;
    float _100 = rsqrt(dot(float3(_93, _94, _91), float3(_93, _94, _91)));
    precise float _101 = _100 * _93;
    precise float _102 = _100 * _94;
    precise float _103 = _100 * _91;
    precise float _108 = (-0.0f) - ViewForward.x;
    precise float _110 = (-0.0f) - ViewForward.y;
    precise float _112 = (-0.0f) - ViewForward.z;
    precise float _117 = Projection.w * 0.0f;
    bool _119 = _117 >= 1.0f;
    precise float _123 = Tangent.x * 0.0f;
    precise float _124 = _56 * 0.0f;
    precise float _125 = _123 + _124;
    precise float _126 = Normal.x + _125;
    precise float _127 = Tangent.y * 0.0f;
    precise float _128 = _57 * 0.0f;
    precise float _129 = _127 + _128;
    precise float _130 = Normal.y + _129;
    precise float _131 = Tangent.z * 0.0f;
    precise float _132 = _58 * 0.0f;
    precise float _133 = _131 + _132;
    precise float _134 = Normal.z + _133;
    float _138 = rsqrt(dot(float3(_126, _130, _134), float3(_126, _130, _134)));
    precise float _139 = _126 * _138;
    precise float _140 = _130 * _138;
    precise float _141 = _134 * _138;
    float4 _151 = BaseColorMap.SampleBias(anisotropicClamp, float2(UVPair.xy), MaterialMipBias());
    precise float _171 = Screen.x + Animation.x;
    precise float _172 = Screen.y + Animation.x;
    precise float _173 = Screen.x * 0.015625f;
    precise float _175 = Screen.y * 0.015625f;
    precise float _190 = float(((uint(_172) << 1u) + uint(_171)) % 5u) + DitherNoise.SampleBias(anisotropicWrap, float2(_173, _175), MaterialMipBias()).x;
    precise float _191 = _190 * 0.166649997f;
    precise float _196 = HighlightTint.w + _191;
    precise float _197 = _196 + (-0.5f);
    precise float _199 = 1.0f - _197;
    precise float _203 = ((HighlightTint.w < 0.99000001f) ? 0.0f : 1.0f) * _199;
    precise float _204 = _197 + _203;
    precise float _208 = _151.w * ((_204 < 0.333299994f) ? 0.0f : 1.0f);
    float OccluderCm;
    float _239 = FaceFreeFraction(Input, OccluderCm);
    float _243 = UVPair.z + (-0.5f);
    float _245 = UVPair.w + (-1.0f);
    float _256 = min(max((sqrt((_245 * _245) + (_243 * _243)) + (-0.210000008f)) * 2.04081631f, 0.0f), 1.0f);
    float _266 = ((1.0f - ((_256 * _256) * (3.0f - (_256 * 2.0f)))) * (1.0f - _239)) + _239;
    float _282;
    if (_119)
    {
        precise float _278 = Screen.z * _45;
        _282 = 1.0f / ((_278 * 0.5f) + 9.99999994e-09f);
    }
    else
    {
        _282 = _45;
    }
    float _291 = lerp(_266, 1, saturate(abs(OccluderCm - _282) - 15));
    float _293 = 1.0f;
    float _306;
    float _308;
    float _309;
    float _310;
    float _312;
    float _314;
    float _316;
    float _317;
    if (dot(float3(KeyDirection.xyz), float3(KeyDirection.xyz)) > 9.99999975e-05f)
    {
        precise float _302 = KeyEnergy.x * 0.429718494f;
        precise float _304 = KeyEnergy.y * 0.429718494f;
        precise float _305 = KeyEnergy.z * 0.429718494f;
        _306 = _302;
        _308 = _304;
        _309 = _305;
        _310 = KeyDirection.x;
        _312 = KeyDirection.y;
        _314 = KeyDirection.z;
        _316 = ((_293 + (-1.0f)) * KeyDirection.w) + 1.0f;
        _317 = 2.0f;
    }
    else
    {
        _306 = 1.50401473f;
        _308 = 1.50401473f;
        _309 = 1.50401473f;
        _310 = -0.383022219f;
        _312 = -0.178606197f;
        _314 = 0.906307817f;
        _316 = _293;
        _317 = 1.0f;
    }
    float _418;
    float _420;
    float _422;
    float _324;
    float _328;
    float _329;
    float _330;
    float _356;
    float _373;
    float _388;
    float _394;
    float _397;
    float _400;
    float _404;
    float4 _407;
    float _408;
    bool _409;
    for (;;)
    {
        _324 = min(_316, 1.0f);
        _328 = SkyTint.x;
        _329 = SkyTint.y;
        _330 = SkyTint.z;
        float _331 = _139 * _140;
        float _332 = _140 * _141;
        float _333 = _141 * _141;
        float _334 = _141 * _139;
        float _337 = (_139 * _139) - (_140 * _140);
        _356 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_331, _332, _333, _334)) + (_337 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_139, _140, _141, 1.0f)));
        float _369 = _337 * 0.0175211839f;
        _373 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_331, _332, _333, _334)) + _369) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_139, _140, _141, 1.0f)));
        _388 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_331, _332, _333, _334)) + _369) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_139, _140, _141, 1.0f)));
        float _391 = (_316 < 0.00100000005f) ? 0.0f : 1.0f;
        _394 = ((HeadForward.x + _310) * _391) - HeadForward.x;
        _397 = ((HeadForward.y + _312) * _391) - HeadForward.y;
        _400 = ((HeadForward.z + _314) * _391) - HeadForward.z;
        _404 = rsqrt(dot(float3(_394, _397, _400), float3(_394, _397, _400)));
        _407 = LightDirection;
        _408 = _407.x;
        _409 = !(_408 >= 0.00100000005f);
        if (!_409)
        {
            if (abs(_408 + (-0.00100000005f)) > 9.99999975e-06f)
            {
                _418 = _407.z;
                _420 = _407.y;
                _422 = _407.w;
                break;
            }
        }
        _418 = _404 * _397;
        _420 = _404 * _394;
        _422 = _404 * _400;
        break;
    }
    float _429 = min(max(dot(float3(_420, _418, _422), float3(Normal.xyz)) * 2.0f, 0.0f), 1.0f);
    float _433 = (_429 * _429) * (3.0f - (_429 * 2.0f));
    float _435 = min(min(1.0f, _433), _316);
    float _444 = 1.0f - (min(1.0f - min(max(dot(float3(_420, _418, _422), float3(_119 ? _108 : _101, _119 ? _110 : _102, _119 ? _112 : _103)), 0.0f), 1.0f), 1.0f) * 0.25f);
    float _451 = ((((_316 * (1.0f - _291)) * _433) + _291) * 0.199999988f) + 0.800000012f;
    float _462 = (HighlightTint.x * _151.x) * ((((_306 * _324) * _435) * _444) + ((((_317 * 1.20000005f) * _328) * _388) * _451));
    float _472 = (HighlightTint.y * _151.y) * ((((_308 * _324) * _435) * _444) + ((((_317 * 1.10589826f) * _329) * _373) * _451));
    float _482 = (HighlightTint.z * _151.z) * ((((_309 * _324) * _435) * _444) + ((((_317 * 1.07552326f) * _330) * _356) * _451));
    float _483 = dot(float3(_462, _472, _482), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _490 = min(max(_208, 0.0f), 1.0f);
    Target.x = min((max((((_483 - _462) * LayerBlend.x) + _462) * LayerBlend.y, 0.0f) * _490), 32256.0f);
    Target.y = min((max(((LayerBlend.x * (_483 - _472)) + _472) * LayerBlend.y, 0.0f) * _490), 32256.0f);
    Target.z = min((max(((LayerBlend.x * (_483 - _482)) + _482) * LayerBlend.y, 0.0f) * _490), 32256.0f);
    Target.w = 0.0f;
    float4 Fog = Input.color;
    return SurfaceOutput(Target.rgb * Fog.a, Target.a);
}
