#define _12 SourceSceneTexture(0u)
#define _18 TextureBinding3_6
#define _19 SourceSceneTexture(2u)
#define _9 pointClamp
#define _10 linearMipPointClamp
struct _16
{
    float4 _m0;
    float4 _m1;
    float4 _m2;
};

// Captured constant buffer _6_7 (1312 bytes).
#define _7_m0 (SourceWorldToView())
#define _7_m1 (SourceViewToWorld())
#define _7_m2 (SourceViewToClip())
#define _7_m3 (SourceClipToView())
#define _7_m4 (SourceWorldToClip(true))
#define _7_m5 (SourceRelativeToClip(true))
#define _7_m6 (SourceClipToWorld(true))
#define _7_m7 (SourceWorldToClip(false))
#define _7_m8 (SourceRelativeToClip(false))
#define _7_m9 (SourceClipToWorld(false))
static const float4x4 _7_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define _7_m11 (float4(SourceCameraPosition(), 0))
#define _7_m12 (SourceWorldToClip(false))
static const float4x4 _7_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _7_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 _7_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _7_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 _7_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 _7_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 _7_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 _7_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 _7_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer _13_14 (128 bytes).
static const float4 _14_m0 = float4(asfloat(0x409d41ddu), asfloat(0x40956445u), asfloat(0xc09d41ddu), asfloat(0xc0956445u));
static const float4 _14_m1 = float4(asfloat(0x418b5d98u), asfloat(0x4118e06bu), asfloat(0xc18b5d98u), asfloat(0xc118e06bu));
static const float4 _14_m2 = float4(asfloat(0x3f800000u), asfloat(0x3ea16095u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _14_m3 = float4(asfloat(0x3e5b57c6u), asfloat(0x00000000u), asfloat(0x44f00000u), asfloat(0x44870000u));
static const float4 _14_m4 = float4(asfloat(0x3f4ccccdu), asfloat(0x40a00000u), asfloat(0x3a088889u), asfloat(0x3a72b9d6u));
static const uint4 _14_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);
static const float4 _14_m6 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

// Captured constant buffer _15_17 (6160 bytes).
static const float4 _17_m0 = float4(asfloat(0x41200000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const _16 _17_m1_Element0 = {float4(asfloat(0xc395e387u), asfloat(0x43967aaau), asfloat(0xc395fc06u), asfloat(0x3d8f5c29u)), float4(asfloat(0xc395e5dbu), asfloat(0x4396529cu), asfloat(0xc395ff7eu), asfloat(0x3ee8c467u)), float4(asfloat(0xbd6d2efbu), asfloat(0xbf7e9db9u), asfloat(0xbdb0863bu), asfloat(0x3f800000u))};







static float4 gl_FragCoord;
static uint _4;
static float4 _5;

struct SPIRV_Cross_Input
{
    nointerpolation uint _4 : TEXCOORD2;
    float4 gl_FragCoord : SV_Position;
};

struct SPIRV_Cross_Output
{
    float4 _5 : SV_Target0;
};

void frag_main()
{
    float2 _79 = gl_FragCoord.xy * _14_m4.zw;
    float2 _88 = (_79 * 2.0f) - 1.0f.xx;
    float4 _91 = float4(_88, _12.SampleLevel(_9, _79, 0.0f).x, 1.0f);
    _91.y = -_88.y;
    float4 _94 = mul(_7_m6, _91);
    float3 _98 = _94.xyz / _94.w.xxx;
    float2 _105 = (_19.SampleLevel(_10, _79, 0.0f).xy * 2.0f) - 1.0f.xx;
    float _109 = 1.0f - dot(1.0f.xx, abs(_105));
    float3 _111 = float3(_105.x, _109, _105.y);
    float3 _123;
    if (_109 < 0.0f)
    {
        float2 _118 = _111.xz;
        bool2 _119 = bool2(_118.x >= 0.0f.xx.x, _118.y >= 0.0f.xx.y);
        float2 _121 = (1.0f.xx - abs(_111.zx)) * float2(_119.x ? 1.0f.xx.x : (-1.0f).xx.x, _119.y ? 1.0f.xx.y : (-1.0f).xx.y);
        _123 = float3(_121.x, _111.y, _121.y);
    }
    else
    {
        _123 = _111;
    }
    float3 _124 = normalize(_123);
    float4 _256;
    do
    {
        float _141 = (0.5f * _14_m4.y) * _17_m1_Element0._m1.w;
        float _142 = distance((_17_m1_Element0._m0.xyz + _17_m1_Element0._m1.xyz) * 0.5f, _98);
        if (_142 > _141)
        {
            _256 = 0.0f.xxxx;
            break;
        }
        float _150 = (_14_m4.x * 1.2000000476837158203125f) * _17_m1_Element0._m0.w;
        uint _154 = min(uint(ceil(_17_m1_Element0._m1.w / _150)), 8u);
        float3 _159 = _17_m1_Element0._m2.xyz * _150;
        float3 _161;
        float4 _164;
        _161 = _17_m1_Element0._m0.xyz + (_17_m1_Element0._m2.xyz * ((-_17_m1_Element0._m0.w) + _150));
        _164 = 0.0f.xxxx;
        float3 _162;
        float4 _165;
        for (uint _166 = 1u; _166 < _154; _161 = _162, _164 = _165, _166++)
        {
            float4 _246;
            do
            {
                float3 _173 = _161 - _98;
                float _174 = length(_173);
                float _175 = dot(_173, _124);
                float _176 = _175 + _17_m1_Element0._m0.w;
                bool _180 = _175 <= 0.0f;
                if ((_176 <= 0.0f) || ((_174 < (_17_m1_Element0._m0.w + 9.9999997473787516355514526367188e-06f)) && _180))
                {
                    _246 = 0.0f.xxxx;
                    break;
                }
                float _185 = abs(_175);
                float _211;
                float _212;
                float3 _213;
                if (_185 <= _17_m1_Element0._m0.w)
                {
                    float3 _192 = _161 - (_124 * _175);
                    float3 _195 = (((_161 + (_124 * _17_m1_Element0._m0.w)) + _192) * 0.5f) - _98;
                    float _208;
                    if (_180)
                    {
                        float _202 = sqrt((_17_m1_Element0._m0.w * _17_m1_Element0._m0.w) - (_185 * _185));
                        _208 = min(1.0f, (length(_98 - _192) - _202) / _202);
                    }
                    else
                    {
                        _208 = 1.0f;
                    }
                    _211 = (0.5f * _176) * _208;
                    _212 = length(_195);
                    _213 = _195;
                }
                else
                {
                    _211 = _17_m1_Element0._m0.w;
                    _212 = _174;
                    _213 = _173;
                }
                float3 _214 = normalize(_213);
                _246 = float4(((_18.SampleLevel(_10, float2((((sqrt((_212 * _212) - (_211 * _211)) / _212) * 255.0f) + 0.5f) * 0.00390625f, 0.5f), 0.0f).zw * _14_m1.xy) + _14_m1.zw).xyyy) * float4(0.2820948064327239990234375f, (-0.4886024892330169677734375f) * _214.y, 0.4886024892330169677734375f * _214.z, (-0.4886024892330169677734375f) * _214.x);
                break;
            } while(false);
            _165 = _164 + _246;
            _162 = _161 + _159;
        }
        _256 = _164 * ((1.0f - clamp((clamp(_142 / _141, 0.0f, 1.0f) - 0.300000011920928955078125f) * 1.4285714626312255859375f, 0.0f, 1.0f)) * _17_m1_Element0._m2.w);
        break;
    } while(false);
    _5 = _256;
}


float4 EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -0.184791785152, 1.88724113794e-10, 0.998875742711, -0.0474046046288, -1.11190017257, 0.0393561840829, 0.0473678746383, 0.998101822089, -3.78342154193, 0, 0, 0, 1);

    gl_FragCoord = input.position;
    gl_FragCoord.y = GetViewUniforms().viewportSize.y * 0.5 - gl_FragCoord.y;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    _4 = 0u;
    frag_main();
    return _5;
}
