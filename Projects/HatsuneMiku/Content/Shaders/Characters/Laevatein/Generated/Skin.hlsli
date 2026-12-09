#define _32 DataBinding0_17
#define _41 DataBinding0_53
#define _39 SourceSceneTexture(8u)
#define _42 SourceSceneTexture(1u)
#define _52 TextureBinding1_2
#define _53 TextureBinding1_1
#define _54 TextureBinding0_41
#define _55 TextureBinding1_4
#define _56 TextureBinding1_3
#define _57 TextureBinding0_29
#define _25 linearMipPointClamp
#define _26 linearMipPointWrap
#define _27 shadowGreaterClamp
struct _22
{
    column_major float4x4 _m0;
    float4 _m1;
    float4 _m2;
    column_major float4x4 _m3;
    float4 _m4;
    float4 _m5;
    float4 _m6;
    float4 _m7;
    float4 _m8;
    float4 _m9;
};

static float _393;
static float3 _394;
static float _399;
static uint _400;

static const int2 _367[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _368[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

// Captured constant buffer _17_18 (1312 bytes).
#define _18_m0 (SourceWorldToView())
#define _18_m1 (SourceViewToWorld())
#define _18_m2 (SourceViewToClip())
#define _18_m3 (SourceClipToView())
#define _18_m4 (SourceWorldToClip(true))
#define _18_m5 (SourceRelativeToClip(true))
#define _18_m6 (SourceClipToWorld(true))
#define _18_m7 (SourceWorldToClip(false))
#define _18_m8 (SourceRelativeToClip(false))
#define _18_m9 (SourceClipToWorld(false))
static const float4x4 _18_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define _18_m11 (float4(SourceCameraPosition(), 0))
#define _18_m12 (SourceWorldToClip(false))
static const float4x4 _18_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _18_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 _18_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _18_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 _18_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 _18_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 _18_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 _18_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 _18_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer _19_20 (3328 bytes).
#define _20_m0 (GetViewUniforms().viewportSize)
#define _20_m1 (GetViewUniforms().viewportSize)
#define _20_m2 (SourceLinearDepthParameters())
#define _20_m3 (SourceNearFarParameters())
#define _20_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define _20_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 _20_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define _20_m8 (_20_m8_Value())
#define _20_m9 (GetViewUniforms().temporalJitter)
static const float4 _20_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 _20_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 _20_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 _20_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 _20_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 _20_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float _20_m16 = asfloat(0xbf800000u);
static const float _20_m17 = asfloat(0x3f000000u);
static const float _20_m18 = asfloat(0x00000000u);
static const uint _20_m19 = 0x00001592u;
float4 _20_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define _20_m20 (_20_m20_Value())
static const int4 _20_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 _20_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _20_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 _20_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 _20_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 _20_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 _20_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 _20_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 _20_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 _20_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 _20_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _20_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _20_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 _20_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 _20_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 _20_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 _20_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 _20_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 _20_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 _20_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _20_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _20_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 _20_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _20_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 _20_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _20_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 _20_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 _20_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define _20_m87 SourceMainLightRadiance()
static const float4 _20_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _20_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _20_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 _20_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define _20_m93 SourceMainLightDirection()
static const float4 _20_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 _20_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 _20_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 _20_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float _20_m104 = asfloat(0x00000000u);
static const float _20_m105 = asfloat(0x00000000u);
static const float _20_m106 = asfloat(0x00000000u);
static const float _20_m107 = asfloat(0x00000000u);
static const float4 _20_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 _20_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 _20_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 _20_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _20_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _20_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _20_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 _20_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 _20_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _20_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 _20_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 _20_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 _20_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 _20_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 _20_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 _20_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 _20_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 _20_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 _20_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer _21_23 (65536 bytes).
static const _22 _23_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fc3cu), asfloat(0x0007f6a5u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



// Captured constant buffer _33_34 (32864 bytes).
#define _34_m0 (-SourcePhysicalMainLightDirection())
#define _34_m1 (SourcePhysicalMainLightColor())
#define _34_m2 (SourcePhysicalMainLightRadiance())
#define _34_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _34_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _34_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _35_36 (64 bytes).
static const int _36_m0 = asint(0x0000000au);
static const int _36_m1 = asint(0x00001fe0u);
static const int _36_m2 = asint(0x00000000u);
static const int _36_m3 = asint(0x0000ff00u);
static const int _36_m4 = asint(0x00000001u);
static const int _36_m5 = asint(0x00000f00u);
static const int _36_m6 = asint(0x00000870u);
static const int _36_m7 = asint(0x00000000u);
static const float _36_m8 = asfloat(0x42000000u);
static const float _36_m9 = asfloat(0x42f00000u);
static const float _36_m10 = asfloat(0x42880000u);
static const float _36_m11 = asfloat(0x45000000u);
static const float _36_m12 = asfloat(0x3dcccccdu);
static const float _36_m13 = asfloat(0x42480000u);
static const float _36_m14 = asfloat(0x3f800000u);
static const float _36_m15 = asfloat(0x3f800000u);

// Captured constant buffer _37_38 (6320 bytes).




static const float4 _38_m4 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));
static const float4 _38_m5 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _38_m6 = float4(asfloat(0x3f800000u), asfloat(0x40000000u), asfloat(0x39e38e39u), asfloat(0x45c80000u));
static const float4 _38_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _38_m8 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _38_m10 = float4(asfloat(0x392aaaabu), asfloat(0x39800000u), asfloat(0x45c00000u), asfloat(0x45800000u));
static const float4 _38_m11 = float4(asfloat(0x000d27b0u), asfloat(0x000e8fb0u), asfloat(0x00000000u), asfloat(0x00000000u));





static const float4 _38_m17 = float4(asfloat(0x39800000u), asfloat(0x3a000000u), asfloat(0x45800000u), asfloat(0x45000000u));
static const float4 _38_m18 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40a00000u), asfloat(0x00000000u));

static const float4x4 _38_m20 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4x4 _38_m21 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _38_m22 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _38_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _38_m24 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));



// Captured constant buffer _50_51 (368 bytes).
static const float _51_m0 = asfloat(0x3e841893u);
static const float _51_m1 = asfloat(0x3ee872b0u);
static const float _51_m2 = asfloat(0x00000000u);
static const float _51_m3 = asfloat(0x3f800000u);
static const float _51_m4 = asfloat(0x00000000u);
static const float _51_m5 = asfloat(0x00000000u);
static const float _51_m6 = asfloat(0x00000000u);
static const float _51_m7 = asfloat(0x00000000u);
static const float _51_m8 = asfloat(0x00000000u);
static const float _51_m9 = asfloat(0x00000000u);
static const float _51_m10 = asfloat(0x00000000u);
static const float _51_m11 = asfloat(0x00000000u);
static const float _51_m12 = asfloat(0x00000000u);
static const float _51_m13 = asfloat(0x3f800000u);
static const float _51_m14 = asfloat(0x3f800000u);
static const float _51_m15 = asfloat(0x3f800000u);
static const float _51_m16 = asfloat(0x3eb33333u);
static const float _51_m17 = asfloat(0x40800000u);
static const float _51_m18 = asfloat(0x00000000u);
static const float _51_m19 = asfloat(0x00000000u);
static const float _51_m20 = asfloat(0x00000000u);
static const float _51_m21 = asfloat(0x00000000u);
static const float _51_m22 = asfloat(0x00000000u);
static const float _51_m23 = asfloat(0x00000000u);
static const float4 _51_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _51_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _51_m26 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _51_m27 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _51_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _51_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _51_m30 = asfloat(0x3f333333u);
static const float _51_m31 = asfloat(0x00000000u);
static const float _51_m32 = asfloat(0x00000000u);
static const float _51_m33 = asfloat(0x00000000u);
static const float4 _51_m34 = float4(asfloat(0x3ec33d2du), asfloat(0x3dff8861u), asfloat(0x3e0dc105u), asfloat(0x3f800000u));
static const float _51_m35 = asfloat(0x00000000u);
static const float _51_m36 = asfloat(0x00000000u);
static const float _51_m37 = asfloat(0x00000000u);
static const float _51_m38 = asfloat(0x00000000u);
static const float4 _51_m39 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _51_m40 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _51_m41 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _51_m42 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _51_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _51_m44 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _51_m45 = asfloat(0x00000000u);
static const float _51_m46 = asfloat(0x00000000u);
static const float _51_m47 = asfloat(0x00000000u);
static const float _51_m48 = asfloat(0x00000000u);
static const float _51_m49 = asfloat(0x00000000u);
static const float _51_m50 = asfloat(0x00000000u);
static const float _51_m51 = asfloat(0x00000000u);
static const float _51_m52 = asfloat(0x00000000u);

// Captured constant buffer _58_59 (2560 bytes).
static const float4 _59_m0[32] = {
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0xffffaf6eu), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0xffffaf6cu), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0xffffaf6au), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0xffffaf68u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0xffffaf66u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0xffffaf64u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0xffffaf62u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0xffffaf60u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
static const float4x4 _59_m1[32] = {
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf5eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf5cu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf5au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf58u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf56u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf54u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf52u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf50u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf4eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf4cu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf4au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf48u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf46u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf44u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf42u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf40u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf3eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf3cu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf3au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf38u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf36u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf34u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf32u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf30u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf2eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf2cu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf2au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf28u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf26u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf24u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf22u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffaf20u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};






Texture3D<float4> _44 : register(t37, space0);
Texture3D<float4> _45 : register(t34, space0);
Texture3D<float4> _46 : register(t36, space0);
Texture3D<float4> _47 : register(t33, space0);
Texture3D<float4> _48 : register(t35, space0);
Texture3D<float4> _49 : register(t32, space0);






Texture3D<float4> _62 : register(t38, space0);

static float4 gl_FragCoord;
static bool gl_FrontFacing;
static float2 _3;
static float3 _4;
static float3 _5;
static float4 _6;
static float3 _7;
static float3 _8;
static float3 _9;
static float4 _10;
static float3 _11;
static uint _13;
static float4 _15;
static float4 _16;

struct SPIRV_Cross_Input
{
    float2 _3 : TEXCOORD0;
    float3 _4 : TEXCOORD1;
    float3 _5 : TEXCOORD2;
    float4 _6 : TEXCOORD3;
    float3 _7 : TEXCOORD4;
    float3 _8 : TEXCOORD5;
    float3 _9 : TEXCOORD6;
    float4 _10 : TEXCOORD7;
    float3 _11 : TEXCOORD8;
    nointerpolation uint _13 : TEXCOORD9;
    float4 gl_FragCoord : SV_Position;
    bool gl_FrontFacing : SV_IsFrontFace;
};

struct SPIRV_Cross_Output
{
    float4 _15 : SV_Target0;
    float4 _16 : SV_Target1;
};

uint spvPackHalf2x16(float2 value)
{
    uint2 Packed = f32tof16(value);
    return Packed.x | (Packed.y << 16);
}

float2 spvUnpackHalf2x16(uint value)
{
    return f16tof32(uint2(value & 0xffff, value >> 16));
}

void frag_main()
{
    float _416 = 1.0f / gl_FragCoord.w;
    float3 _431 = lerp(-_4, float3(_18_m0[2u].x, _18_m0[2u].y, _18_m0[2u].z), _20_m4.w.xxx);
    float _432 = dot(_431, _431);
    float _434 = rsqrt(max(_432, 9.9999999392252902907785028219223e-09f));
    float3 _435 = _431 * _434;
    float _436 = _432 * _434;
    uint _439 = asuint(_23_m0_Element0._m2.x);
    bool _444 = (asuint(_23_m0_Element0._m1.w) & 16u) != 0u;
    float4 _457;
    float4 _458;
    if (_444)
    {
        _457 = _32.Load<float4>((_439 + 2u) * 16 + 0);
        _458 = _32.Load<float4>(_439 * 16 + 0);
    }
    else
    {
        _457 = _23_m0_Element0._m0[2];
        _458 = _23_m0_Element0._m0[0];
    }
    float4 _464 = _55.SampleBias(_26, _3, _20_m16);
    float3 _469 = _464.xyz * _51_m24.xyz;
    float _476 = 1.0f - _51_m0;
    float _477 = _464.w;
    float3 _481 = _4 + _18_m11.xyz;
    float3 _485 = _481 - float3(_458.w, _399, _457.w);
    _485.y = 6.103515625e-05f;
    float3 _488 = normalize(_485);
    float3 _494 = _6.xyz * 1.0f;
    float3 _495 = (cross(_5, _6.xyz) * _6.w) * 1.0f;
    float3 _496 = _5 * 1.0f;
    float4 _501 = _56.SampleBias(_26, _3, _20_m16);
    _501.w = _501.w * _501.x;
    float2 _510 = (_501.wy * 2.0f) - 1.0f.xx;
    float3 _511 = float3(_510.x, _510.y, _394.z);
    float2 _512 = _510.xy;
    _511.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_512, _512), 0.0f, 1.0f)));
    float2 _520 = _511.xy * _51_m3;
    float3 _522 = _469 * 12.9200000762939453125f;
    float3 _526 = (pow(abs(_469), 0.4166666567325592041015625f.xxx) * 1.05499994754791259765625f) - 0.054999999701976776123046875f.xxx;
    bool3 _527 = bool3(_469.x <= 0.003130800090730190277099609375f.xxx.x, _469.y <= 0.003130800090730190277099609375f.xxx.y, _469.z <= 0.003130800090730190277099609375f.xxx.z);
    float3 _529 = clamp(float3(_527.x ? _522.x : _526.x, _527.y ? _522.y : _526.y, _527.z ? _522.z : _526.z), 0.0f.xxx, 1.0f.xxx);
    float _533 = _529.z * 31.0f;
    float _534 = floor(_533);
    float2 _538 = ((_529.xy * 31.0f) * float2(0.0009765625f, 0.03125f)) + float2(0.00048828125f, 0.015625f);
    float3 _539 = float3(_538.x, _538.y, _529.z);
    _539.x = _538.x + (_534 * 0.03125f);
    float3 _554 = lerp(_53.SampleLevel(_25, _539.xy, 0.0f).xyz, _53.SampleLevel(_25, _539.xy + float2(0.03125f, 0.0f), 0.0f).xyz, (_533 - _534).xxx);
    float3 _555 = mul(float3(_520.x, _520.y, _511.z), float3x3(_494, _495, _496));
    float _564 = gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _51_m5));
    float3 _565 = (_555 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_555, _555)))) * _564;
    float3 _566 = normalize(_5) * _564;
    uint2 _568 = uint2(gl_FragCoord.xy);
    float3 _578 = mul(float3x3(_18_m1[0].xyz, _18_m1[1].xyz, _18_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    uint _587 = asuint((_20_m92.x > 0.5f) ? _20_m92.y : _23_m0_Element0._m7.x);
    float4 _600 = float4(float(_587 & 255u), float((_587 >> 8u) & 255u), float((_587 >> 16u) & 255u), float((_587 >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _601 = _600.x;
    float _604 = _600.w;
    float _610 = _481.y;
    float _614 = max(_600.z, smoothstep(-0.20000000298023223876953125f, 0.1500000059604644775390625f, lerp(_23_m0_Element0._m7.y, _20_m92.w, _20_m92.x) - _610) * _600.y);
    float _622 = lerp(_20_m22.x, 1.0f, _20_m94.w) * _20_m20.x;
    float _624 = _565.z;
    float3 _626 = normalize(float3(_565.x, 6.103515625e-05f, _624));
    float4 _1121;
    float3 _1122;
    float3 _1123;
    float _1124;
    if (_20_m83.y < 0.5f)
    {
        float3 _641 = _481 - (_20_m108.xyz + (_578 * (-_20_m110.w)));
        float _656 = max(min(max((max(abs(_641.x), abs(_641.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_641.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _958;
        float4 _959;
        float4 _960;
        float _961;
        float _962;
        if ((_20_m108.w != 0.0f) && (_656 < 1.0f))
        {
            float3 _669 = _481 - (_20_m108.xyz + (_578 * (-_20_m110.y)));
            float _683 = max(clamp((max(abs(_669.x), abs(_669.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_669.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _759;
            float4 _760;
            float4 _761;
            float4 _762;
            if (_683 < 1.0f)
            {
                float3 _692 = ((_481 * 2.0f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _694 = _692 - floor(_692);
                float4 _698 = _44.SampleLevel(_26, _694, 0.0f);
                float _699 = 1.0f - _683;
                float _703 = _20_m109.y * 0.5f;
                float _708 = _694.x;
                float _709 = clamp(_694.y, _703, 1.0f - _703) * 0.3333333432674407958984375f;
                float _710 = _694.z;
                float4 _713 = _45.SampleLevel(_25, float3(_708, _709, _710), 0.0f);
                float _729 = _698.x;
                float _739 = _698.y;
                float _749 = _698.z;
                _759 = _656 + (_713.w * _699);
                _760 = float4(((_45.SampleLevel(_25, float3(_708, _709 + 0.666666686534881591796875f, _710), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _749, _749) * _699;
                _761 = float4(((_45.SampleLevel(_25, float3(_708, _709 + 0.3333333432674407958984375f, _710), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _739, _739) * _699;
                _762 = float4(((_713.xyz * 4.0f) - 2.0f.xxx) * _729, _729) * _699;
            }
            else
            {
                _759 = _656;
                _760 = 0.0f.xxxx;
                _761 = 0.0f.xxxx;
                _762 = 0.0f.xxxx;
            }
            float3 _768 = _481 - (_20_m108.xyz + (_578 * (-_20_m110.z)));
            float _782 = max(clamp((max(abs(_768.x), abs(_768.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_768.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _862;
            float4 _863;
            float4 _864;
            float4 _865;
            if (_782 < 1.0f)
            {
                float3 _791 = ((_481 * 0.5f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _793 = _791 - floor(_791);
                float4 _797 = _46.SampleLevel(_26, _793, 0.0f);
                float _799 = _683 * (1.0f - _782);
                float _803 = _20_m109.y * 0.5f;
                float _808 = _793.x;
                float _809 = clamp(_793.y, _803, 1.0f - _803) * 0.3333333432674407958984375f;
                float _810 = _793.z;
                float4 _813 = _47.SampleLevel(_25, float3(_808, _809, _810), 0.0f);
                float _829 = _797.x;
                float _840 = _797.y;
                float _851 = _797.z;
                _862 = _759 + (_813.w * _799);
                _863 = _760 + (float4(((_47.SampleLevel(_25, float3(_808, _809 + 0.666666686534881591796875f, _810), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _851, _851) * _799);
                _864 = _761 + (float4(((_47.SampleLevel(_25, float3(_808, _809 + 0.3333333432674407958984375f, _810), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _840, _840) * _799);
                _865 = _762 + (float4(((_813.xyz * 4.0f) - 2.0f.xxx) * _829, _829) * _799);
            }
            else
            {
                _862 = _759;
                _863 = _760;
                _864 = _761;
                _865 = _762;
            }
            float4 _948;
            float4 _949;
            float4 _950;
            float _951;
            if (_782 > 0.0f)
            {
                float3 _874 = ((_481 * 0.125f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _877 = _20_m109.xyz * 0.5f;
                float3 _879 = clamp(_874 - floor(_874), _877, 1.0f.xxx - _877);
                float4 _883 = _48.SampleLevel(_26, _879, 0.0f);
                float _885 = _782 * (1.0f - _656);
                float _889 = _20_m109.y * 0.5f;
                float _894 = _879.x;
                float _895 = clamp(_879.y, _889, 1.0f - _889) * 0.3333333432674407958984375f;
                float _896 = _879.z;
                float4 _899 = _49.SampleLevel(_25, float3(_894, _895, _896), 0.0f);
                float _915 = _883.x;
                float _926 = _883.y;
                float _937 = _883.z;
                _948 = _863 + (float4(((_49.SampleLevel(_25, float3(_894, _895 + 0.666666686534881591796875f, _896), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _937, _937) * _885);
                _949 = _864 + (float4(((_49.SampleLevel(_25, float3(_894, _895 + 0.3333333432674407958984375f, _896), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _926, _926) * _885);
                _950 = _865 + (float4(((_899.xyz * 4.0f) - 2.0f.xxx) * _915, _915) * _885);
                _951 = _862 + (_899.w * _885);
            }
            else
            {
                _948 = _863;
                _949 = _864;
                _950 = _865;
                _951 = _862;
            }
            float _954 = clamp((_951 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _958 = _948;
            _959 = _949;
            _960 = _950;
            _961 = _954 - _656;
            _962 = (_954 + _656) * 0.5f;
        }
        else
        {
            _958 = 0.0f.xxxx;
            _959 = 0.0f.xxxx;
            _960 = 0.0f.xxxx;
            _961 = 0.0f;
            _962 = 1.0f;
        }
        float4 _982 = _960 + float4(_20_m111.x * _962, (_20_m111.y * _962) + ((_20_m111.w * _961) * 0.5f), _20_m111.z * _962, (_20_m111.w * _962) + ((_20_m111.y * _961) * 0.375f));
        float4 _1002 = _959 + float4(_20_m112.x * _962, (_20_m112.y * _962) + ((_20_m112.w * _961) * 0.5f), _20_m112.z * _962, (_20_m112.w * _962) + ((_20_m112.y * _961) * 0.375f));
        float4 _1022 = _958 + float4(_20_m113.x * _962, (_20_m113.y * _962) + ((_20_m113.w * _961) * 0.5f), _20_m113.z * _962, (_20_m113.w * _962) + ((_20_m113.y * _961) * 0.375f));
        float4 _1026 = float4(_626, 1.0f);
        float3 _1032 = max(float3(dot(_982, _1026), dot(_1002, _1026), dot(_1022, _1026)), 0.0f.xxx) * _622;
        float3 _1040 = ((_982.xyz * 0.2125999927520751953125f) + (_1002.xyz * 0.715200006961822509765625f)) + (_1022.xyz * 0.072200000286102294921875f);
        float3 _1044 = _1040 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1040, _1040)));
        float _1046 = abs(_1044.y);
        float3 _1047 = _1044;
        _1047.y = _1046;
        float4 _1048 = float4(_1047.x, _1047.y, _1047.z, 0.0f.xxxx.w);
        _1048.w = 1.0f;
        float4 _1052 = float4(_1044.x, _1046, _1044.z, 1.0f);
        float3 _1057 = max(float3(dot(_982, _1052), dot(_1002, _1052), dot(_1022, _1052)), 0.0f.xxx);
        float _1065 = _1032.z;
        float _1066 = _1032.y;
        float4 _1071 = lerp(float4(_1065, _1066, -1.0f, 0.666666686534881591796875f), float4(_1066, _1065, 0.0f, -0.3333333432674407958984375f), step(_1065, _1066).xxxx);
        float _1072 = _1032.x;
        float _1073 = _1071.x;
        float4 _1081 = lerp(float4(_1073, _1071.yw, _1072), float4(_1072, _1071.yz, _1073), step(_1073, _1072).xxxx);
        float _1082 = _1081.x;
        float _1083 = _1081.w;
        float _1084 = _1081.y;
        float _1086 = _1082 - min(_1083, _1084);
        float _1096 = frac(abs(_1081.z + ((_1083 - _1084) / ((6.0f * _1086) + 9.9999997473787516355514526367188e-05f))));
        float _1103 = min(_1086 / (_1082 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_1096 - 0.5f))) * clamp(_1082, 0.0f, 1.0f));
        float _1105 = 2.0f / (2.0f - _1103);
        _1121 = _1048;
        _1122 = _1032;
        _1123 = lerp(1.0f.xxx, clamp(abs((frac(float3(_1096, _1103, _1105).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _1103.xxx) * _1105;
        _1124 = max(max(max(_1057.x, _1057.y), _1057.z), 0.0f) * _622;
    }
    else
    {
        _1121 = 0.0f.xxxx;
        _1122 = 1.0f.xxx;
        _1123 = _20_m85.xyz;
        _1124 = _622;
    }
    float _1143 = clamp(dot(_565, _435), 0.0f, 1.0f);
    float _1149 = clamp((1.0f - clamp((_1143 * 0.85000002384185791015625f) + 0.1500000059604644775390625f, 0.0f, 1.0f)) * _51_m30, 0.0f, 1.0f);
    float3 _1157 = _469 * ((1.0f - _1149).xxx + (_51_m34.xyz * _1149));
    float3 _1925;
    float _1926;
    float _1927;
    float _1928;
    float _1929;
    float3 _1930;
    float3 _1931;
    [branch]
    if ((clamp(_601 + _614, 0.0f, 1.0f) - _51_m20) > 0.00999999977648258209228515625f)
    {
        float _1288;
        bool _1289;
        bool _1169 = (step(_601, 0.00999999977648258209228515625f) * step(0.00999999977648258209228515625f, _614)) != 0.0f;
        bool3 _1170 = _444.xxx;
        float3 _1172 = _11.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1176 = float3(_1170.x ? _1172.x : _11.x, _1170.y ? _1172.y : _11.y, _1170.z ? _1172.z : _11.z) * _20_m92.z;
        float3 _1186 = float3(0.0f, -1.0f, 0.0f) + (_496 * _496.y);
        float3 _1194 = ((_10.xyz * dot(_1186, _494)) + ((cross(_9, _10.xyz) * _10.w) * dot(_1186, _495))) + (_9 * dot(_1186, _496));
        float3 _1196 = _1194.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1197 = float3(_1170.x ? _1196.x : _1194.x, _1170.y ? _1196.y : _1194.y, _1170.z ? _1196.z : _1194.z);
        float3 _1205 = frac(floor(_1176.xz * 20.0f).xyx * 0.103100001811981201171875f);
        float3 _1210 = _1205 + dot(_1205, _1205.yzx + 33.3300018310546875f.xxx).xxx;
        float _1219 = lerp(0.300000011920928955078125f, 0.64999997615814208984375f, frac((_1176.y * (-3.0f)) + frac((_1210.x + _1210.y) * _1210.z)));
        bool _1220 = !_1169;
        bool2 _1221 = _1220.xx;
        float2 _1223 = (1.0f - _614).xx;
        float2 _1224 = float2(_1221.x ? float2(3.0f, 4.345600128173828125f).x : _1223.x, _1221.y ? float2(3.0f, 4.345600128173828125f).y : _1223.y);
        float _1227 = 1.0f - (0.800000011920928955078125f * (_1169 ? _614 : _601));
        float _1230 = _1220 ? _20_m10.x : 1.0f;
        float _1232 = _1230 * _1224.x;
        float _1234 = _1230 * _1224.y;
        float3 _1235 = _1176 * 24.0f;
        float3 _1236 = _1176 * 36.270000457763671875f;
        float3 _1240 = pow(max(abs(float3(_1170.x ? _9.xzy.x : _9.x, _1170.y ? _9.xzy.y : _9.y, _1170.z ? _9.xzy.z : _9.z)) - 0.20000000298023223876953125f.xxx, 0.0f.xxx), 10.0f.xxx);
        float3 _1244 = _1240 / max(dot(_1240, 1.0f.xxx), 6.103515625e-05f).xxx;
        float2 _1246 = _1197.xz;
        float _1247 = _1244.y;
        float2 _1248 = _1235.xz * 1.0f;
        float2 _1249 = floor(_1248);
        float2 _1252 = frac(_1249 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1256 = _1252 + dot(_1252, _1252 + 34.345001220703125f.xx).xx;
        float _1257 = _1256.x;
        float _1258 = _1256.y;
        float2 _1262 = frac(float2(_1257 * _1258, _1257 + _1258));
        float2 _1265 = frac((_1249 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1269 = _1265 + dot(_1265, _1265 + 34.345001220703125f.xx).xx;
        float _1270 = _1269.x;
        float _1271 = _1269.y;
        float2 _1275 = frac(float2(_1270 * _1271, _1270 + _1271));
        float _1281 = _1262.x;
        float _1284 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1281)) * _1219;
        float2 _1285 = ((_1248 - _1249) + ((((_1275 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1302;
        do
        {
            _1288 = dot(_1246, _1246);
            _1289 = _1288 <= 9.9999997473787516355514526367188e-06f;
            if (_1289)
            {
                _1302 = _1285;
                break;
            }
            float2 _1293 = _1246 * rsqrt(_1288);
            _1302 = float2(dot(_1285, float2(-_1293.y, _1293.x)), -dot(_1285, _1293));
            break;
        } while(false);
        float _1385;
        bool _1386;
        float2 _1309 = float2(_1302.x * 1.25f, _1302.y * ((_1302.y < 0.0f) ? 1.25f : 0.75f));
        float _1310 = length(_1309);
        float _1312 = _1232 + _1281;
        float _1316 = _1220 ? frac(_1312) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1312, 0.0f, 1.0f));
        float _1328 = _1262.y;
        float _1331 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1316) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1316)) * step(0.001000000047497451305389404296875f, smoothstep(_1284, 0.0f, _1310))) * step(_1227, _1328 - 0.100000001490116119384765625f);
        float _1334 = _1331 * _1247;
        float2 _1343 = _1197.xy;
        float _1344 = _1244.z;
        float2 _1345 = _1235.xy * 1.0f;
        float2 _1346 = floor(_1345);
        float2 _1349 = frac(_1346 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1353 = _1349 + dot(_1349, _1349 + 34.345001220703125f.xx).xx;
        float _1354 = _1353.x;
        float _1355 = _1353.y;
        float2 _1359 = frac(float2(_1354 * _1355, _1354 + _1355));
        float2 _1362 = frac((_1346 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1366 = _1362 + dot(_1362, _1362 + 34.345001220703125f.xx).xx;
        float _1367 = _1366.x;
        float _1368 = _1366.y;
        float2 _1372 = frac(float2(_1367 * _1368, _1367 + _1368));
        float _1378 = _1359.x;
        float _1381 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1378)) * _1219;
        float2 _1382 = ((_1345 - _1346) + ((((_1372 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1399;
        do
        {
            _1385 = dot(_1343, _1343);
            _1386 = _1385 <= 9.9999997473787516355514526367188e-06f;
            if (_1386)
            {
                _1399 = _1382;
                break;
            }
            float2 _1390 = _1343 * rsqrt(_1385);
            _1399 = float2(dot(_1382, float2(-_1390.y, _1390.x)), -dot(_1382, _1390));
            break;
        } while(false);
        float _1482;
        bool _1483;
        float2 _1406 = float2(_1399.x * 1.25f, _1399.y * ((_1399.y < 0.0f) ? 1.25f : 0.75f));
        float _1407 = length(_1406);
        float _1409 = _1232 + _1378;
        float _1413 = _1220 ? frac(_1409) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1409, 0.0f, 1.0f));
        float _1425 = _1359.y;
        float _1428 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1413) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1413)) * step(0.001000000047497451305389404296875f, smoothstep(_1381, 0.0f, _1407))) * step(_1227, _1425 - 0.100000001490116119384765625f);
        float _1431 = _1428 * _1344;
        float2 _1440 = _1197.zy;
        float _1441 = _1244.x;
        float2 _1442 = _1235.zy * 1.0f;
        float2 _1443 = floor(_1442);
        float2 _1446 = frac(_1443 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1450 = _1446 + dot(_1446, _1446 + 34.345001220703125f.xx).xx;
        float _1451 = _1450.x;
        float _1452 = _1450.y;
        float2 _1456 = frac(float2(_1451 * _1452, _1451 + _1452));
        float2 _1459 = frac((_1443 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1463 = _1459 + dot(_1459, _1459 + 34.345001220703125f.xx).xx;
        float _1464 = _1463.x;
        float _1465 = _1463.y;
        float2 _1469 = frac(float2(_1464 * _1465, _1464 + _1465));
        float _1475 = _1456.x;
        float _1478 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1475)) * _1219;
        float2 _1479 = ((_1442 - _1443) + ((((_1469 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1496;
        do
        {
            _1482 = dot(_1440, _1440);
            _1483 = _1482 <= 9.9999997473787516355514526367188e-06f;
            if (_1483)
            {
                _1496 = _1479;
                break;
            }
            float2 _1487 = _1440 * rsqrt(_1482);
            _1496 = float2(dot(_1479, float2(-_1487.y, _1487.x)), -dot(_1479, _1487));
            break;
        } while(false);
        float2 _1503 = float2(_1496.x * 1.25f, _1496.y * ((_1496.y < 0.0f) ? 1.25f : 0.75f));
        float _1504 = length(_1503);
        float _1506 = _1232 + _1475;
        float _1510 = _1220 ? frac(_1506) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1506, 0.0f, 1.0f));
        float _1522 = _1456.y;
        float _1525 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1510) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1510)) * step(0.001000000047497451305389404296875f, smoothstep(_1478, 0.0f, _1504))) * step(_1227, _1522 - 0.100000001490116119384765625f);
        float _1528 = _1525 * _1441;
        float2 _1537 = max(float2(_1284 * _1331, _1284 - _1310) * _1247, max(float2(_1381 * _1428, _1381 - _1407) * _1344, float2(_1478 * _1525, _1478 - _1504) * _1441));
        float2 _1542 = (float4(((clamp(_1309 / _1284.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1275.x)) * _1331) * _1247, _1334, _1328).xy + float4(((clamp(_1406 / _1381.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1372.x)) * _1428) * _1344, _1431, _1425).xy) + float4(((clamp(_1503 / _1478.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1469.x)) * _1525) * _1441, _1528, _1522).xy;
        float _1544 = max(_1528, max(_1334, _1431));
        float4 _1547 = float4(_1542, _1544, 0.0f);
        float2 _1549 = _1236.xz * 1.0f;
        float2 _1550 = floor(_1549);
        float2 _1553 = frac(_1550 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1557 = _1553 + dot(_1553, _1553 + 34.345001220703125f.xx).xx;
        float _1558 = _1557.x;
        float _1559 = _1557.y;
        float2 _1563 = frac(float2(_1558 * _1559, _1558 + _1559));
        float2 _1566 = frac((_1550 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1570 = _1566 + dot(_1566, _1566 + 34.345001220703125f.xx).xx;
        float _1571 = _1570.x;
        float _1572 = _1570.y;
        float2 _1576 = frac(float2(_1571 * _1572, _1571 + _1572));
        float _1582 = _1563.x;
        float _1585 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1582)) * _1219;
        float2 _1586 = ((_1549 - _1550) + ((((_1576 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1601;
        do
        {
            if (_1289)
            {
                _1601 = _1586;
                break;
            }
            float2 _1592 = _1246 * rsqrt(_1288);
            _1601 = float2(dot(_1586, float2(-_1592.y, _1592.x)), -dot(_1586, _1592));
            break;
        } while(false);
        float2 _1608 = float2(_1601.x * 1.25f, _1601.y * ((_1601.y < 0.0f) ? 1.25f : 0.75f));
        float _1609 = length(_1608);
        float _1611 = _1234 + _1582;
        float _1615 = _1220 ? frac(_1611) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1611, 0.0f, 1.0f));
        float _1627 = _1563.y;
        float _1630 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1615) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1615)) * step(0.001000000047497451305389404296875f, smoothstep(_1585, 0.0f, _1609))) * step(_1227, _1627 - 0.100000001490116119384765625f);
        float _1633 = _1630 * _1247;
        float2 _1642 = _1236.xy * 1.0f;
        float2 _1643 = floor(_1642);
        float2 _1646 = frac(_1643 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1650 = _1646 + dot(_1646, _1646 + 34.345001220703125f.xx).xx;
        float _1651 = _1650.x;
        float _1652 = _1650.y;
        float2 _1656 = frac(float2(_1651 * _1652, _1651 + _1652));
        float2 _1659 = frac((_1643 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1663 = _1659 + dot(_1659, _1659 + 34.345001220703125f.xx).xx;
        float _1664 = _1663.x;
        float _1665 = _1663.y;
        float2 _1669 = frac(float2(_1664 * _1665, _1664 + _1665));
        float _1675 = _1656.x;
        float _1678 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1675)) * _1219;
        float2 _1679 = ((_1642 - _1643) + ((((_1669 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1694;
        do
        {
            if (_1386)
            {
                _1694 = _1679;
                break;
            }
            float2 _1685 = _1343 * rsqrt(_1385);
            _1694 = float2(dot(_1679, float2(-_1685.y, _1685.x)), -dot(_1679, _1685));
            break;
        } while(false);
        float2 _1701 = float2(_1694.x * 1.25f, _1694.y * ((_1694.y < 0.0f) ? 1.25f : 0.75f));
        float _1702 = length(_1701);
        float _1704 = _1234 + _1675;
        float _1708 = _1220 ? frac(_1704) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1704, 0.0f, 1.0f));
        float _1720 = _1656.y;
        float _1723 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1708) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1708)) * step(0.001000000047497451305389404296875f, smoothstep(_1678, 0.0f, _1702))) * step(_1227, _1720 - 0.100000001490116119384765625f);
        float _1726 = _1723 * _1344;
        float2 _1735 = _1236.zy * 1.0f;
        float2 _1736 = floor(_1735);
        float2 _1739 = frac(_1736 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1743 = _1739 + dot(_1739, _1739 + 34.345001220703125f.xx).xx;
        float _1744 = _1743.x;
        float _1745 = _1743.y;
        float2 _1749 = frac(float2(_1744 * _1745, _1744 + _1745));
        float2 _1752 = frac((_1736 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1756 = _1752 + dot(_1752, _1752 + 34.345001220703125f.xx).xx;
        float _1757 = _1756.x;
        float _1758 = _1756.y;
        float2 _1762 = frac(float2(_1757 * _1758, _1757 + _1758));
        float _1768 = _1749.x;
        float _1771 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1768)) * _1219;
        float2 _1772 = ((_1735 - _1736) + ((((_1762 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1787;
        do
        {
            if (_1483)
            {
                _1787 = _1772;
                break;
            }
            float2 _1778 = _1440 * rsqrt(_1482);
            _1787 = float2(dot(_1772, float2(-_1778.y, _1778.x)), -dot(_1772, _1778));
            break;
        } while(false);
        float2 _1794 = float2(_1787.x * 1.25f, _1787.y * ((_1787.y < 0.0f) ? 1.25f : 0.75f));
        float _1795 = length(_1794);
        float _1797 = _1234 + _1768;
        float _1801 = _1220 ? frac(_1797) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1797, 0.0f, 1.0f));
        float _1813 = _1749.y;
        float _1816 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1801) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1801)) * step(0.001000000047497451305389404296875f, smoothstep(_1771, 0.0f, _1795))) * step(_1227, _1813 - 0.100000001490116119384765625f);
        float _1819 = _1816 * _1441;
        float2 _1833 = (float4(((clamp(_1608 / _1585.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1576.x)) * _1630) * _1247, _1633, _1627).xy + float4(((clamp(_1701 / _1678.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1669.x)) * _1723) * _1344, _1726, _1720).xy) + float4(((clamp(_1794 / _1771.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1762.x)) * _1816) * _1441, _1819, _1813).xy;
        float4 _1838 = float4(_1833, max(_1819, max(_1633, _1726)), 0.0f);
        float _1840 = step(_1537.x, 0.00999999977648258209228515625f);
        float2 _1853 = max(_1537, (max(float2(_1585 * _1630, _1585 - _1609) * _1247, max(float2(_1678 * _1723, _1678 - _1702) * _1344, float2(_1771 * _1816, _1771 - _1795) * _1441)) * float2(0.661703884601593017578125f, 1.0f)) * _1840);
        float _1859 = max(_1547.zw * step(0.00999999977648258209228515625f, _1544), _1838.zw * _1840).x * clamp(dot(_435, _565), 0.0f, 1.0f);
        float2 _1860 = (_1547.xy + (_1838.xy * _1840)).xy;
        float3 _1870 = normalize(float3(_1860 * 2.5f, max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1860, _1860), 0.0f, 1.0f)))));
        float3 _1871 = float3(_1870.x, _1870.y, 0.0f.xxx.z);
        float2 _1872 = _1870.xy;
        _1871.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1872, _1872), 0.0f, 1.0f)));
        float3 _1879 = normalize(_1871);
        float3 _1880 = cross(_565, float3(0.0f, 1.0f, 0.0f));
        bool3 _1883 = (dot(_1880, _1880) > 6.103515625e-05f).xxx;
        float3 _1884 = normalize(_1880);
        float3 _1885 = float3(_1883.x ? _1884.x : float3(1.0f, 0.0f, 0.0f).x, _1883.y ? _1884.y : float3(1.0f, 0.0f, 0.0f).y, _1883.z ? _1884.z : float3(1.0f, 0.0f, 0.0f).z);
        float _1889 = _1879.y;
        float _1896 = _1853.x * 4.0f;
        float _1906 = clamp(dot(_1879, normalize(float3(0.0f, -1.0f, 0.75f))), 0.0f, 1.0f);
        float _1912 = (0.60000002384185791015625f * _1859) * _1896;
        float _1915 = (1.0f - _1912) + (clamp(clamp(clamp(_1853.y * 17.54000091552734375f, 0.0f, 1.0f), 0.0f, 1.0f) + clamp(1.60000002384185791015625f * _1889, 0.0f, 1.0f), 0.0f, 1.0f) * _1912);
        float _1918 = smoothstep(0.60000002384185791015625f, 1.0f, _1915);
        float _1921 = _1859 * _1896;
        _1925 = normalize(((_1885 * _1879.x) + (cross(_1885, _565) * _1889)) + (_565 * _1879.z));
        _1926 = _1921;
        _1927 = ((lerp(0.0500000007450580596923828125f, 1.7999999523162841796875f, (_1906 * _1906) * _1906) * _1896) * _1918) * _1859;
        _1928 = lerp(1.0f, 0.800000011920928955078125f * lerp(0.5f, 1.0f, _1918), _1859);
        _1929 = _1921;
        _1930 = _554 * _1915;
        _1931 = _1157 * _1915;
    }
    else
    {
        _1925 = _565;
        _1926 = 0.0f;
        _1927 = 0.0f;
        _1928 = 1.0f;
        _1929 = 0.0f;
        _1930 = _554;
        _1931 = _1157;
    }
    float3 _2048;
    float _2049;
    float3 _2050;
    float3 _2051;
    float _2052;
    [branch]
    if ((_604 - _51_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _1936 = _444.xxx;
        float3 _1938 = _11.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1939 = float3(_1936.x ? _1938.x : _11.x, _1936.y ? _1938.y : _11.y, _1936.z ? _1938.z : _11.z);
        float3 _1942 = _1939 * _20_m92.z;
        float3 _1944 = float3(_1936.x ? _9.xzy.x : _9.x, _1936.y ? _9.xzy.y : _9.y, _1936.z ? _9.xzy.z : _9.z);
        float3 _1946 = abs(_1944) - 0.20000000298023223876953125f.xxx;
        float3 _1949 = max((_1946 * _1946) * _1946, 6.103515625e-05f.xxx);
        float3 _1952 = _1949 / dot(_1949, 1.0f.xxx).xxx;
        float4 _1975 = ((_54.SampleBias(_26, _1942.xz, _20_m16) * _1952.y) + (_54.SampleBias(_26, _1942.xy, _20_m16) * _1952.z)) + (_54.SampleBias(_26, _1942.zy, _20_m16) * _1952.x);
        float _1983 = clamp(_604 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _1939.y) * clamp(_604 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _1989 = _1983 * (2.0f - _1983);
        float _1996 = smoothstep(2.0f - _1989, 2.349999904632568359375f - _1989, (smoothstep(-1.0f, 0.0f, _1944.y) + _1975.z) * 0.60000002384185791015625f) * ((_477 * _477) * float(gl_FrontFacing));
        float3 _1998 = _1996.xxx;
        float2 _2004 = (_1975.xy * 2.0f) - 1.0f.xx;
        float3 _2005 = float3(_2004.x, _2004.y, _394.z);
        float2 _2006 = _2004.xy;
        _2005.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_2006, _2006), 0.0f, 1.0f)));
        float2 _2014 = _2005.xy * 2.0f;
        float3 _2016 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_2014.x, _2014.y, _2005.z), _1998);
        float3 _2020 = _2016 * rsqrt(max(6.103515625e-05f, dot(_2016, _2016)));
        float _2021 = _565.y;
        float _2024 = step(0.00999999977648258209228515625f, 1.0f - (_2021 * _2021));
        float _2027 = lerp(_624, _2021, _2024);
        float3 _2034 = (float3(0.0f, _2024, 1.0f - _2024) - (_565 * _2027)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_2027 * _2027)));
        _2048 = ((cross(_2034, _565) * _2020.x) + (_2034 * _2020.y)) + (_565 * _2020.z);
        _2049 = lerp(_476, 0.89999997615814208984375f, clamp(_1996 * 4.0f, 0.0f, 1.0f));
        _2050 = lerp(_1930 * 1.0f, 0.3079999983310699462890625f.xxx, _1998);
        _2051 = lerp(_1931 * 1.0f, 0.87999999523162841796875f.xxx, _1998);
        _2052 = lerp(_51_m2, 0.0f, _1996);
    }
    else
    {
        _2048 = _565;
        _2049 = _476;
        _2050 = _1930;
        _2051 = _1931;
        _2052 = _51_m2;
    }
    float _2054 = 0.959999978542327880859375f - (_2052 * 0.959999978542327880859375f);
    float3 _2055 = _2051 * _2054;
    float3 _2058 = lerp(0.039999999105930328369140625f.xxx * _51_m1, _2051, _2052.xxx);
    float3 _2059 = _2050 * _2054;
    float _2061 = max(_2049 * _2049, 0.0078125f);
    float2 _2074 = (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx) - (_8.xy / max(_8.z, 9.9999999392252902907785028219223e-09f).xx);
    _2074.y = -_2074.y;
    float2 _2087 = ((sqrt(sqrt(abs(_2074 * 0.5f))) * float2(int2(sign(_2074)))) * 0.5f) + 0.5f.xx;
    float4 _2090 = float4(_2087.x, _2087.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _2090.z = 1.0f;
    _2090.w = (_1929 > 0.100000001490116119384765625f) ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _2103 = lerp(-_34_m0.xyz, _20_m93.xyz, _20_m83.w.xxx);
    float3 _2107 = normalize(float3(_2103.x, 6.103515625e-05f, _2103.z));
    float3 _2117 = lerp(_34_m3.xyz, _20_m86.xyz, _20_m94.y.xxx);
    float3 _2123 = _2117 * lerp(_34_m3.w, _20_m87.w, _20_m94.w);
    int _2127 = int(_568.x);
    int _2128 = int(_568.y);
    float4 _2132 = _42.Load(int3(int3(_2127, _2128, 0).xy, 0));
    float _2137 = _2132.y;
    float _2140 = lerp(lerp(1.0f, _2132.x, _38_m6.x), 1.0f, _20_m83.z);
    float3 _2148 = _2059 * _20_m82.z;
    float3 _2149 = _2148 * 0.64999997615814208984375f;
    float _2153 = dot(_2055, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float4 _2169 = _52.SampleLevel(_25, float2((clamp(dot(_2048, _2103) + (_20_m93.w * _20_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2170 = _2169.w;
    float _2172 = _2169.x;
    float _2173 = _2169.y;
    float _2174 = _2169.z;
    float _2179 = max(max(_2172, _2173), _2174) - min(min(_2172, _2173), _2174);
    float _2180 = _477 * _2137;
    float _2186 = min(min(_2137, _477), _2170);
    float3 _2190 = ((clamp(dot(_626, _20_m88.xyz) + _20_m89.x, 0.0f, 1.0f) * _20_m89.y) + _20_m89.z).xxx * lerp(_1123, 1.0f.xxx, (_20_m83.y * _2186).xxx);
    float3 _2192 = _2186.xxx;
    float3 _2215 = _2140.xxx;
    float3 _2216 = lerp((_2190 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1124), 1.5f), clamp(_1124, 1.25f, 1.75f), _20_m83.x)) * _20_m82.w, (lerp(dot(_2123, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2123, _2192) + ((_2190 * clamp(_1124, 0.0f, 1.5f)) * ((1.0f - _20_m94.y).xxx + (_2117 * _20_m94.y)))) * _20_m82.y, _2215);
    float3 _2217 = lerp(lerp(lerp(dot(_2149, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2149, 1.2000000476837158203125f.xxx), _2148, clamp(_2180 + _2170, 0.0f, 1.0f).xxx), _2055, _2192);
    float3 _2223 = _2217 * ((1.0f - _2179).xxx + (_2169.xyz * _2179));
    float3 _2232 = lerp(lerp(_2148, lerp(_2153.xxx, _2055, 1.2000000476837158203125f.xxx), _2180.xxx), _2223 * clamp(dot(_2217, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_2223, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _2215);
    float4 _2236 = float4(_2232, _2140);
    float3 _2237 = _2216 * _2232;
    float _2238 = lerp(_2180, _2186, _2140);
    float3 _2244 = (_2216 * (((_2238 * 0.5f) + 0.5f) * lerp(_20_m82.z, 1.0f, _2238))) * 1.0f;
    float3 _2249 = float3(_578.x, lerp(0.5f, _2103.y, _2140), _578.z);
    float3 _2260 = normalize(((_2103 * _2140) + ((_2249 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2249, _2249)))) * 2.0f)) + (_435 * (2.0f + _2140)));
    float _2261 = dot(_565, _2260);
    float _2262 = _2061 * _2061;
    float _2266 = (((_2261 * _2262) - _2261) * _2261) + 1.0f;
    float _2267 = _2266 * _2266;
    float _2271 = 2.0f * _1143;
    float _2273 = (1.0f + _1143) - _1143;
    float3 _2285 = ((_2058 * clamp((((_2262 != _2267) ? (_2262 / _2267) : 1.0f) * (0.5f / ((_2271 + (_2061 * _2273)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * _2244) * _20_m95.w;
    float3 _2293 = normalize(float3(-_1925.z, 0.001000000047497451305389404296875f, _1925.x));
    float3 _2312 = (_2237 * 1.0f) + ((_2285 * _1928) + (((_2237 + _2285) * _1927) + (((((smoothstep(0.1500000059604644775390625f, 0.100000001490116119384765625f, abs(dot(_2260, _2293))) * smoothstep(0.070000000298023223876953125f, 0.0199999995529651641845703125f, abs(dot(_2260, cross(_1925, _2293))))) * max(0.0f, dot(_1925, _2260))) * 2.0f) * _1926).xxx * _2244)));
    float _2313 = dot(_2312, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2316 = clamp(_2313 - 0.5f, 0.0f, 0.5f);
    float3 _2352 = normalize(cross(_578, lerp(float3(_20_m91.xy, 0.0f), (float3(_18_m0[0].x, _18_m0[0].y, _18_m0[0].z) * _20_m91.x) + (float3(_18_m0[1].x, _18_m0[1].y, _18_m0[1].z) * _20_m91.y), _20_m97.w.xxx)));
    float _2358 = dot(_435, _2048);
    float _2360 = 1.0f - abs(_2358);
    float _2382 = dot(_2107, _2048);
    float _2396 = 1.0f - _2140;
    float3 _2424 = lerp(_2313.xxx, _2312, ((_2316 * _2316) + 1.0f).xxx) + (((((_20_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _20_m91.w), lerp(0.89999997615814208984375f, 0.5f, _20_m91.w), _2360)) * _20_m90.w) * min(min(clamp(dot(_488, _2352) + 1.0f, 0.0f, 1.0f), _477), _2137)) * (lerp(0.25f.xxx, _2055, _20_m91.z.xxx) * clamp(dot(_2352, _2048), 0.0f, 1.0f))) + ((((((lerp(_1122 * (1.0f / max(max(max(_1122.x, _1122.y), _1122.z) * 0.5f, 1.0f)), _2123, _2215) * clamp(lerp(dot(_1121.xyz, _2048) * _1121.w, ((-_2382) * ((_2382 * 0.5f) - 1.0f)) + 0.5f, _2140), 0.0f, 1.0f)) * ((_2396 + (clamp(-dot(_2107.xz, normalize(_578.xz)), 0.0f, 1.0f) * _2140)) * (1.0f - _20_m94.x))) * smoothstep(0.60000002384185791015625f, 0.800000011920928955078125f, _2360)) * min(_477, _2137)) * (_2396 + (smoothstep(0.100000001490116119384765625f, 0.039999999105930328369140625f, _2153) * _2140))) * max(0.1500000059604644775390625f.xxx, _2055)));
    float2 _2425 = float2(_568);
    float2 _2427 = floor(_2425 * 0.03125f);
    int _2435 = int((_2427.x + (_2427.y * _36_m9)) * 8.0f);
    float _2442 = floor(_416 - (_20_m3.y * _36_m15));
    float _2446 = clamp(_2442, 0.0f, _36_m11 - 1.0f);
    int _2448 = int(_2446 * 8.0f);
    float3 _2450;
    _2450 = _2424;
    float3 _2451;
    [loop]
    for (int _2453 = 0; _2453 < int(SourceLightWordCount()); _2450 = _2451, _2453++)
    {
        uint _2474 = SourceLightMask(uint(_2453));
        uint _2475 = uint(_2453);
        _2451 = _2450;
        uint _2480;
        float3 _2477;
        [loop]
        for (uint _2479 = _2474; _2479 != 0u; _2451 = _2477, _2479 = _2480)
        {
            uint _2484 = firstbitlow(_2479);
            _2480 = _2479 ^ (1u << (_2484 & 31u));
            int _2490 = int((32u * _2475) + _2484) * 8;
            int _2493 = _2490 + 1;
            int _2496 = _2490 + 2;
            int _2499 = _2490 + 3;
            int _2502 = _2490 + 4;
            int _2505 = _2490 + 5;
            int _2508 = _2490 + 6;
            int _2511 = _2490 + 7;
            uint _2515 = uint(SourceLightRecord(_2505).w);
            float _2590;
            if ((_2515 & 1u) == 1u)
            {
                uint _2521 = asuint(SourceLightRecord(_2505).x);
                uint _2528 = asuint(SourceLightRecord(_2505).y);
                uint _2535 = asuint(SourceLightRecord(_2505).z);
                uint _2542 = asuint(SourceLightRecord(_2508).x);
                uint _2549 = asuint(SourceLightRecord(_2508).y);
                uint _2556 = asuint(SourceLightRecord(_2508).z);
                float3 _2575 = abs(mul(float4(_481 - SourceLightRecord(_2493).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_2521).x, spvUnpackHalf2x16(_2535).x, spvUnpackHalf2x16(_2549).x, 0.0f), float4(spvUnpackHalf2x16(_2521 >> 16u).x, spvUnpackHalf2x16(_2535 >> 16u).x, spvUnpackHalf2x16(_2549 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_2528).x, spvUnpackHalf2x16(_2542).x, spvUnpackHalf2x16(_2556).x, 0.0f), float4(spvUnpackHalf2x16(_2528 >> 16u).x, spvUnpackHalf2x16(_2542 >> 16u).x, spvUnpackHalf2x16(_2556 >> 16u).x, 0.0f))).xyz);
                float _2582 = SourceLightRecord(_2511).x * 0.5f;
                float _2588 = 1.0f - clamp((max(max(_2575.x, _2575.y), _2575.z) - (_2582 + 0.5f)) / (0.5f - _2582), 0.0f, 1.0f);
                _2590 = _2588 * _2588;
            }
            else
            {
                _2590 = 1.0f;
            }
            if (false || (_2590 < 0.001000000047497451305389404296875f))
            {
                _2477 = _2451;
                continue;
            }
            float3 _3385;
            do
            {
                uint _2598 = uint(SourceLightRecord(_2490).w);
                [branch]
                if (_2598 >= 4u)
                {
                    _3385 = _2451;
                    break;
                }
                float3 _3384;
                if (SourceLightRecord(_2490).w < 1.5f)
                {
                    float3 _3383;
                    do
                    {
                        uint _2609 = asuint(SourceLightRecord(_2499).w);
                        if ((_2609 == 16u) || ((SourceLightRecord(_2499).z + _20_m94.z) < 0.5f))
                        {
                            _3383 = _2451;
                            break;
                        }
                        bool _2620 = (_2598 & 1u) == 0u;
                        bool _2624 = (!_2620) && (SourceLightRecord(_2496).z > 0.0f);
                        bool _2625 = _2609 == 4u;
                        float _2626 = float(_2620);
                        float _2634 = (0.5f + (0.5f * SourceLightRecord(_2496).y)) - abs(SourceLightRecord(_2496).x);
                        float _2635 = SourceLightRecord(_2496).y - _2634;
                        float _2642 = abs(max((1.0f - abs(_2634)) - abs(_2635), 0.00048828125f));
                        float3 _2646 = normalize(float3(_2634, _2635, (SourceLightRecord(_2496).x >= 0.0f) ? _2642 : (-_2642)));
                        float _2652 = lerp(SourceLightRecord(_2508).w, max(2.0f * SourceLightRecord(_2502).y, 0.100000001490116119384765625f), float(_2625));
                        float3 _2657 = SourceLightRecord(_2493).xyz - _481;
                        float3 _2658 = -_2646;
                        float3 _2663 = lerp(_2657, _2658 * dot(_2657, _2658), (float(_2625 && (SourceLightRecord(_2502).z > 0.5f)) * _2626).xxx);
                        float _2664 = dot(_2663, _2663);
                        float _2665 = rsqrt(_2664);
                        float3 _2666 = _2663 * _2665;
                        float3 _2699;
                        float _2700;
                        if (_2624)
                        {
                            float3 _2670 = (_2646 * SourceLightRecord(_2496).z) * 0.5f;
                            float3 _2671 = _2663 - _2670;
                            float3 _2672 = _2663 + _2670;
                            float _2673 = length(_2671);
                            float _2674 = length(_2672);
                            float3 _2683 = normalize(cross(cross(_2646, _2666), _2646));
                            _2699 = _2683;
                            _2700 = ((1.0f / ((((_2673 * _2674) + dot(_2671, _2672)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_2683, _2671) / _2673) + (dot(_2683, _2672) / _2674)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_2496).z * _2665, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _2699 = _2666;
                            _2700 = 1.0f;
                        }
                        float _2722;
                        if (_2652 < 0.0f)
                        {
                            float _2710 = _2664 * (SourceLightRecord(_2493).w * SourceLightRecord(_2493).w);
                            float _2713 = clamp(1.0f - (_2710 * _2710), 0.0f, 1.0f);
                            _2722 = lerp(1.0f / (_2664 + 1.0f), _2700, float(_2624)) * (_2713 * _2713);
                        }
                        else
                        {
                            float3 _2716 = _2663 * SourceLightRecord(_2493).w;
                            _2722 = _2700 * pow(1.0f - clamp(dot(_2716, _2716), 0.0f, 1.0f), _2652);
                        }
                        float _2727 = clamp((dot(_2699, _2658) - SourceLightRecord(_2496).z) * SourceLightRecord(_2496).w, 0.0f, 1.0f);
                        float _2730 = _2722 * lerp(1.0f, _2727 * _2727, _2626);
                        int _2732 = int(SourceLightRecord(_2511).w);
                        float _2836;
                        if ((!_2624) && (_2732 >= 0))
                        {
                            uint _2738 = uint(_2732);
                            float2 _2829;
                            [branch]
                            if (_2626 != 0.0f)
                            {
                                float4 _2750 = mul(_59_m1[_2738], float4(_481.x, _610, _481.z, 1.0f));
                                _2829 = _59_m0[_2738].xy + (clamp(_2750.xy / _2750.w.xx, 0.0f.xx, 1.0f.xx) * _59_m0[_2738].zw);
                            }
                            else
                            {
                                float3 _2770 = mul(float4(-_2663, 0.0f), _59_m1[_2738]).xyz;
                                float3 _404 = _2770;
                                float3 _403 = _2770;
                                float3 _402 = abs(_2770);
                                uint _2779 = uint(int(_402.y > _402.x));
                                uint _2785 = (_402.z > _402[_2779]) ? 2u : _2779;
                                uint _2791 = (_2785 * 2u) + uint(_403[_2785] < 0.0f);
                                float _2795 = abs(_404[_2791 / 2u]);
                                float _2815 = 0.5f - (0.000244140625f / _59_m0[_2738].w);
                                _2829 = _59_m0[_2738].xy + (clamp(float2((float(_2791) + ((((_404[uint(_367[_2791].x)] * _368[_2791].x) / _2795) * _2815) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_404[uint(_367[_2791].y)] * _368[_2791].y) / _2795) * _2815)), 0.0f.xx, 1.0f.xx) * _59_m0[_2738].zw);
                            }
                            _2836 = _2730 * _57.SampleLevel(_25, _2829, 0.0f).x;
                        }
                        else
                        {
                            _2836 = _2730;
                        }
                        float _2837 = _2836 * _2590;
                        float3 _3382;
                        do
                        {
                            float3 _3381;
                            [branch]
                            if (_2837 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_2625)
                                {
                                    _3382 = lerp(_2451, SourceLightRecord(_2490).xyz, (_2837 * (SourceLightRecord(_2502).x * ((1.0f - SourceLightRecord(_2502).w) + (smoothstep(-0.5f, 0.5f, dot(_566, _2699)) * SourceLightRecord(_2502).w)))).xxx);
                                    break;
                                }
                                float _2857 = dot(_2048, _2699);
                                float _2858 = clamp(_2857, 0.0f, 1.0f);
                                float _3257;
                                if (_2609 != 0u)
                                {
                                    bool _2864 = _2620 || ((_2515 & 2u) != 0u);
                                    int _2914;
                                    if (_2864)
                                    {
                                        _2914 = int(SourceLightRecord(_2499).x);
                                    }
                                    else
                                    {
                                        uint _2871 = asuint(SourceLightRecord(_2496).w);
                                        uint _2872 = asuint(SourceLightRecord(_2499).x);
                                        float3 _2873 = _481 - SourceLightRecord(_2493).xyz;
                                        float3 _2874 = abs(_2873);
                                        float _2875 = _2874.x;
                                        float _2876 = _2874.y;
                                        float _2878 = _2874.z;
                                        int _2911;
                                        if ((_2875 > _2876) && (_2875 > _2878))
                                        {
                                            _2911 = int((_2873.x > 0.0f) ? (_2871 & 1023u) : ((_2871 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _2910;
                                            if (_2876 > _2878)
                                            {
                                                _2910 = int((_2873.y > 0.0f) ? ((_2871 >> 20u) & 1023u) : (_2872 & 1023u));
                                            }
                                            else
                                            {
                                                _2910 = int((_2873.z > 0.0f) ? ((_2872 >> 10u) & 1023u) : ((_2872 >> 20u) & 1023u));
                                            }
                                            _2911 = _2910;
                                        }
                                        _2914 = (_2911 == 1023) ? (-1) : _2911;
                                    }
                                    bool _2915 = _2914 >= 0;
                                    float _3256;
                                    if (_2915)
                                    {
                                        float3 _2919 = _481 - SourceLightRecord(_2493).xyz;
                                        uint _2929 = asuint(_38_m11.x) + (uint(_2914) * 96u);
                                        uint _2931 = (_2929 + 64u) >> 2u;
                                        uint _2934 = _2931 + 1u;
                                        uint _2937 = _2931 + 2u;
                                        uint _2940 = _2931 + 3u;
                                        float4 _2944 = asfloat(uint4(_41.Load<uint>(_2931 * 4 + 0), _41.Load<uint>(_2934 * 4 + 0), _41.Load<uint>(_2937 * 4 + 0), _41.Load<uint>(_2940 * 4 + 0)));
                                        uint _2952 = _2929 >> 2u;
                                        uint _2967 = (_2929 + 16u) >> 2u;
                                        uint _2982 = (_2929 + 32u) >> 2u;
                                        uint _2997 = (_2929 + 48u) >> 2u;
                                        float4 _3017 = mul(transpose(float4x4(asfloat(uint4(_41.Load<uint>(_2952 * 4 + 0), _41.Load<uint>((_2952 + 1u) * 4 + 0), _41.Load<uint>((_2952 + 2u) * 4 + 0), _41.Load<uint>((_2952 + 3u) * 4 + 0))), asfloat(uint4(_41.Load<uint>(_2967 * 4 + 0), _41.Load<uint>((_2967 + 1u) * 4 + 0), _41.Load<uint>((_2967 + 2u) * 4 + 0), _41.Load<uint>((_2967 + 3u) * 4 + 0))), asfloat(uint4(_41.Load<uint>(_2982 * 4 + 0), _41.Load<uint>((_2982 + 1u) * 4 + 0), _41.Load<uint>((_2982 + 2u) * 4 + 0), _41.Load<uint>((_2982 + 3u) * 4 + 0))), asfloat(uint4(_41.Load<uint>(_2997 * 4 + 0), _41.Load<uint>((_2997 + 1u) * 4 + 0), _41.Load<uint>((_2997 + 2u) * 4 + 0), _41.Load<uint>((_2997 + 3u) * 4 + 0))))), float4((_481 - ((_2919 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2919, _2919)))) * _2944.x)) + (_566 * (_2944.y * 5.0f)), 1.0f));
                                        float3 _3021 = _3017.xyz / _3017.w.xxx;
                                        uint _3023 = (_2929 + 80u) >> 2u;
                                        float4 _3036 = asfloat(uint4(_41.Load<uint>(_3023 * 4 + 0), _41.Load<uint>((_3023 + 1u) * 4 + 0), _41.Load<uint>((_3023 + 2u) * 4 + 0), _41.Load<uint>((_3023 + 3u) * 4 + 0)));
                                        float2 _3037 = _3021.xy;
                                        float2 _3039 = _3036.xy;
                                        float3 _3043 = _3021.xyz;
                                        bool3 _3044 = bool3(_3043.x <= 0.0f.xxx.x, _3043.y <= 0.0f.xxx.y, _3043.z <= 0.0f.xxx.z);
                                        bool3 _3045 = bool3(_3043.x >= 1.0f.xxx.x, _3043.y >= 1.0f.xxx.y, _3043.z >= 1.0f.xxx.z);
                                        float _3048 = _3021.z;
                                        float2 _3059 = ((_3037 * (_3036.zw - _3039)) + _3039).xy * _38_m10.zw;
                                        float2 _3061 = floor(_3059 + 0.5f.xx);
                                        float2 _3062 = _3059 - _3061;
                                        float _3063 = _3062.x;
                                        float _3064 = _3063 + 0.5f;
                                        float _3065 = _3064 * _3064;
                                        float _3068 = 1.0f - _3063;
                                        float _3069 = min(_3063, 0.0f);
                                        float _3072 = _3063 + 1.0f;
                                        float _3073 = max(_3063, 0.0f);
                                        float _3084 = _3062.y;
                                        float _3085 = _3084 + 0.5f;
                                        float _3086 = _3085 * _3085;
                                        float _3089 = 1.0f - _3084;
                                        float _3090 = min(_3084, 0.0f);
                                        float _3093 = _3084 + 1.0f;
                                        float _3094 = max(_3084, 0.0f);
                                        float3 _3106 = float3(0.1599999964237213134765625f * _3068, 0.1599999964237213134765625f * ((_3072 - (_3073 * _3073)) + 1.0f), _3065 * 0.07999999821186065673828125f);
                                        float3 _3107 = float3(0.1599999964237213134765625f * ((_3065 * 0.5f) - _3063), 0.1599999964237213134765625f * ((_3068 - (_3069 * _3069)) + 1.0f), 0.1599999964237213134765625f * _3072) + _3106;
                                        float3 _3109 = float3(0.1599999964237213134765625f * _3089, 0.1599999964237213134765625f * ((_3093 - (_3094 * _3094)) + 1.0f), _3086 * 0.07999999821186065673828125f);
                                        float3 _3110 = float3(0.1599999964237213134765625f * ((_3086 * 0.5f) - _3084), 0.1599999964237213134765625f * ((_3089 - (_3090 * _3090)) + 1.0f), 0.1599999964237213134765625f * _3093) + _3109;
                                        float3 _3116 = ((_3106 / _3107) + float3(-2.5f, -0.5f, 1.5f)) * _38_m10.xxx;
                                        float3 _3118 = ((_3109 / _3110) + float3(-2.5f, -0.5f, 1.5f)) * _38_m10.yyy;
                                        float2 _3120 = _3061 * _38_m10.xy;
                                        float _3121 = _3116.x;
                                        float _3122 = _3118.x;
                                        float _3125 = _3116.y;
                                        float _3128 = _3116.z;
                                        float _3131 = _3118.y;
                                        float _3138 = _3118.z;
                                        float _3145 = _3107.x;
                                        float _3146 = _3110.x;
                                        float _3148 = _3107.y;
                                        float _3150 = _3107.z;
                                        float _3152 = _3110.y;
                                        float _3156 = _3110.z;
                                        float _3214 = (((((((_3145 * _3146) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3121, _3122), _393).xy, _3048)) + ((_3148 * _3146) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3125, _3122), _393).xy, _3048))) + ((_3150 * _3146) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3128, _3122), _393).xy, _3048))) + ((_3145 * _3152) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3121, _3131), _393).xy, _3048))) + ((_3148 * _3152) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3125, _3131), _393).xy, _3048))) + ((_3150 * _3152) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3128, _3131), _393).xy, _3048))) + ((_3145 * _3156) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3121, _3138), _393).xy, _3048));
                                        float4 _3237 = asfloat(uint4(_41.Load<uint>(_2931 * 4 + 0), _41.Load<uint>(_2934 * 4 + 0), _41.Load<uint>(_2937 * 4 + 0), _41.Load<uint>(_2940 * 4 + 0)));
                                        float _3238 = _3237.w;
                                        float2 _3240 = min(_3037, 1.0f.xx - _3037);
                                        _3256 = _2915 ? lerp(1.0f, (any(bool3(_3044.x || _3045.x, _3044.y || _3045.y, _3044.z || _3045.z)) || ((asuint(_3048) & 2147483647u) > 2139095040u)) ? 1.0f : ((_3214 + ((_3148 * _3156) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3125, _3138), _393).xy, _3048))) + ((_3150 * _3156) * _39.SampleCmpLevelZero(_27, float3(_3120 + float2(_3128, _3138), _393).xy, _3048))), _2864 ? min(_3238, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_3237.z - _3017.w) * 0.25f, min(_3240.x, _3240.y)))) : _3238) : 1.0f;
                                    }
                                    else
                                    {
                                        _3256 = clamp(dot(_488, _2699) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _3257 = _3256;
                                }
                                else
                                {
                                    _3257 = 1.0f;
                                }
                                float _3337;
                                float3 _3338;
                                float _3339;
                                float3 _3340;
                                float3 _3341;
                                float _3342;
                                float _3343;
                                [branch]
                                if (_2609 == 0u)
                                {
                                    float3 _3263 = SourceLightRecord(_2490).xyz * _2837;
                                    float3 _3276 = _2236.xyz;
                                    _3337 = _2837;
                                    _3338 = (SourceLightRecord(_2490).xyz * ((1.0f - SourceLightRecord(_2502).y) + ((1.0f / max(1.0f, max(max(_3263.x, _3263.y), _3263.z) * lerp(0.75f, 0.5f, _2396))) * SourceLightRecord(_2502).y))) * lerp(0.5f * SourceLightRecord(_2502).x, 1.0f, clamp(_2857 + 0.5f, 0.0f, 1.0f));
                                    _3339 = _2858;
                                    _3340 = _3276;
                                    _3341 = _3276;
                                    _3342 = 1.0f;
                                    _3343 = 0.0f;
                                }
                                else
                                {
                                    float _3331;
                                    float _3332;
                                    float3 _3333;
                                    float3 _3334;
                                    float _3335;
                                    float _3336;
                                    if (_2609 == 3u)
                                    {
                                        _3331 = _2837 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_2502).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_2502).x), _2360) * _3257);
                                        _3332 = clamp(dot(_2048, -normalize(cross(_578, cross(_578, _2699)))), 0.0f, 1.0f);
                                        _3333 = lerp(0.5f.xxx, _2055, SourceLightRecord(_2502).y.xxx);
                                        _3334 = 0.0f.xxx;
                                        _3335 = 1.0f;
                                        _3336 = 0.0f;
                                    }
                                    else
                                    {
                                        bool _3301 = _2609 == 1u;
                                        float _3325;
                                        float3 _3326;
                                        float _3327;
                                        float _3328;
                                        if (_3301)
                                        {
                                            _3325 = clamp(clamp(_2857 + SourceLightRecord(_2502).x, -1.0f, 1.0f), 0.0f, 1.0f) * _3257;
                                            _3326 = _2059 * SourceLightRecord(_2502).y;
                                            _3327 = 1.0f;
                                            _3328 = 0.0f;
                                        }
                                        else
                                        {
                                            bool _3311 = _2609 == 2u;
                                            float _3323;
                                            if (_3311)
                                            {
                                                _3323 = smoothstep(SourceLightRecord(_2502).x + 0.0500000007450580596923828125f, SourceLightRecord(_2502).x - 0.0500000007450580596923828125f, _2049) * ((1.0f - SourceLightRecord(_2502).z) + (step(0.5f, _2052) * SourceLightRecord(_2502).z));
                                            }
                                            else
                                            {
                                                _3323 = 1.0f;
                                            }
                                            _3325 = _2858;
                                            _3326 = 0.0f.xxx;
                                            _3327 = _3323;
                                            _3328 = _3311 ? SourceLightRecord(_2502).y : 0.0f;
                                        }
                                        bool3 _3329 = _3301.xxx;
                                        _3331 = _2837;
                                        _3332 = _3325;
                                        _3333 = float3(_3329.x ? _2055.x : 0.0f.xxx.x, _3329.y ? _2055.y : 0.0f.xxx.y, _3329.z ? _2055.z : 0.0f.xxx.z);
                                        _3334 = _3326;
                                        _3335 = _3327;
                                        _3336 = _3328;
                                    }
                                    _3337 = _3331;
                                    _3338 = SourceLightRecord(_2490).xyz;
                                    _3339 = _3332;
                                    _3340 = _3333;
                                    _3341 = _3334;
                                    _3342 = _3335;
                                    _3343 = _3336;
                                }
                                float3 _3371;
                                [branch]
                                if (_2609 != 3u)
                                {
                                    float _3348 = lerp(_2061, 0.00999999977648258209228515625f, _3343);
                                    float _3351 = dot(_565, normalize(_2699 + _435));
                                    float _3352 = _3348 * _3348;
                                    float _3356 = (((_3351 * _3352) - _3351) * _3351) + 1.0f;
                                    float _3357 = _3356 * _3356;
                                    _3371 = ((_2058 * clamp((((_3352 != _3357) ? (_3352 / _3357) : 1.0f) * (0.5f / ((_2271 + (_3348 * _2273)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * _3342) * SourceLightRecord(_2511).z;
                                }
                                else
                                {
                                    _3371 = 0.0f.xxx;
                                }
                                float3 _3374 = _3338 * _3337;
                                _3381 = _2451 + (((_3374 * lerp(_3341, _3340, _3339.xxx)) * 1.0f) + ((_3374 * _3371) * _3339));
                            }
                            else
                            {
                                _3381 = _2451;
                            }
                            _3382 = _3381;
                            break;
                        } while(false);
                        _3383 = _3382;
                        break;
                    } while(false);
                    _3384 = _3383;
                }
                else
                {
                    _3384 = _2451;
                }
                _3385 = _3384;
                break;
            } while(false);
            _2477 = _3385;
        }
    }
    float3 _3425;
    [branch]
    if (_51_m12 > 0.5f)
    {
        _3425 = lerp(lerp(0.5f.xxx, lerp(dot(_2450, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2450, _51_m14.xxx), _51_m15.xxx) * _51_m13, _51_m26.xyz, _51_m26.w.xxx) + ((_51_m27.xyz * smoothstep(1.0f - _51_m16, 1.0f, 1.0f - clamp(_2358, 0.0f, 1.0f))) * _51_m17);
    }
    else
    {
        _3425 = _2450;
    }
    float4 _3432 = float4(_3425 * _20_m20.y, 1.0f);
    _3432.w = 1.0f;
    float4 _3816;
    [branch]
    if (_20_m94.w < 0.5f)
    {
        float3 _3437 = -_435;
        float _3453 = _610 * _20_m46.w;
        float _3458 = max(0.00999999977648258209228515625f, _3453 + _20_m47.w);
        float3 _3472 = exp(_20_m45.xyz * ((-max(0.0f, (_436 * _20_m44.w) - _20_m43.w)) * (((1.0f - exp(-_3458)) / _3458) * exp(_3453 + _20_m48.w))));
        float _3475 = dot(_3437, _20_m44.xyz);
        float _3481 = _20_m45.w * _20_m45.w;
        float _3485 = (1.0f + _3481) - ((2.0f * _20_m45.w) * _3475);
        float3 _3808;
        float _3809;
        if (_20_m55.z > 0.0f)
        {
            uint3 _3530 = (uint3(int3(_2127, _2128, int(_20_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _3531 = _3530.y;
            uint _3532 = _3530.z;
            uint _3535 = _3530.x + (_3531 * _3532);
            uint _3537 = _3531 + (_3532 * _3535);
            uint _3539 = _3532 + (_3535 * _3537);
            uint _3541 = _3535 + (_3537 * _3539);
            float _3566 = dot(_3437, -_18_m0[2].xyz);
            float3 _3573 = _481 - _18_m11.xyz;
            float _3575 = (_20_m55.w * ((_3566 > 5.9604644775390625e-08f) ? (1.0f / _3566) : 0.0f)) * (1.0f / _436);
            float _3576 = _3573.y;
            float _3577 = _3575 * _3576;
            float _3579 = _18_m11.y + _3577;
            float _3580 = _3576 - _3577;
            float _3582 = (1.0f - _3575) * _436;
            float _3596 = max(-127.0f, _20_m49.z * _3580);
            float _3620 = max(-127.0f, _20_m52.x * _3580);
            float _3631 = ((_20_m49.y * exp2(-max(-127.0f, _20_m49.z * (_3579 - _20_m49.x)))) * ((abs(_3596) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3596)) / _3596) : (0.693147182464599609375f - (0.2402265071868896484375f * _3596)))) + ((_20_m52.y * exp2(-max(-127.0f, _20_m52.x * (_3579 - _20_m52.z)))) * ((abs(_3620) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3620)) / _3620) : (0.693147182464599609375f - (0.2402265071868896484375f * _3620))));
            float _3653 = clamp((_436 * _20_m50.w) + _20_m50.z, 0.0f, 1.0f);
            float _3656 = clamp((max(clamp(exp2(-(_3631 * _3582)), 0.0f, 1.0f), _20_m51.w) + clamp((_436 * _20_m50.y) + _20_m50.x, 0.0f, 1.0f)) + _3653, 0.0f, 1.0f);
            float4 _3696 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _62.SampleLevel(_25, float3((_2425 + ((((float3(uint3(_3541, _3537 + (_3539 * _3541), _400) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _20_m59.w).xy) * _20_m57.xy, (log2((_416 * _20_m56.x) + _20_m56.y) * _20_m56.z) / _20_m55.z), 0.0f), clamp((_416 - _20_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _3808 = _3696.xyz + (((_20_m51.xyz * (1.0f - _3656)) + (((_20_m54.xyz * pow(clamp(dot(_435, _20_m53.xyz), 0.0f, 1.0f), _20_m54.w)) * (1.0f - clamp(exp2(-(_3631 * max(_3582 - _20_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3653))) * _3696.w);
            _3809 = _3696.w * _3656;
        }
        else
        {
            float3 _3702 = _481 - _18_m11.xyz;
            float _3704 = _3702.y;
            float _3718 = max(-127.0f, _20_m49.z * _3704);
            float _3742 = max(-127.0f, _20_m52.x * _3704);
            float _3753 = ((_20_m49.y * exp2(-max(-127.0f, _20_m49.z * (_18_m11.y - _20_m49.x)))) * ((abs(_3718) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3718)) / _3718) : (0.693147182464599609375f - (0.2402265071868896484375f * _3718)))) + ((_20_m52.y * exp2(-max(-127.0f, _20_m52.x * (_18_m11.y - _20_m52.z)))) * ((abs(_3742) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3742)) / _3742) : (0.693147182464599609375f - (0.2402265071868896484375f * _3742))));
            float _3775 = clamp((_436 * _20_m50.w) + _20_m50.z, 0.0f, 1.0f);
            float _3778 = clamp((max(clamp(exp2(-(_3753 * _436)), 0.0f, 1.0f), _20_m51.w) + clamp((_436 * _20_m50.y) + _20_m50.x, 0.0f, 1.0f)) + _3775, 0.0f, 1.0f);
            _3808 = (_20_m51.xyz * (1.0f - _3778)) + (((_20_m54.xyz * pow(clamp(dot(_435, _20_m53.xyz), 0.0f, 1.0f), _20_m54.w)) * (1.0f - clamp(exp2(-(_3753 * max(_436 - _20_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3775));
            _3809 = _3778;
        }
        float3 _3814 = (_3432.xyz * (_3472 * _3809)) + ((((clamp(((_20_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_3475 * _3475)))) + _20_m48.xyz) + (_20_m47.xyz * ((1.0f - _3481) / max((12.56637096405029296875f * _3485) * sqrt(_3485), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _3472)) * _3809) + _3808);
        _3816 = float4(_3814.x, _3814.y, _3814.z, _3432.w);
    }
    else
    {
        _3816 = _3432;
    }
    _15 = _3816;
    _16 = _2090;
}


float4 EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -0.184791785152, 1.88724113794e-10, 0.998875742711, -0.0474046046288, -1.11190017257, 0.0393561840829, 0.0473678746383, 0.998101822089, -3.78342154193, 0, 0, 0, 1);

    gl_FragCoord = input.position;
    gl_FragCoord.y = GetViewUniforms().viewportSize.y - gl_FragCoord.y;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    gl_FrontFacing = frontFace;
    _3 = input.uv;
    _4 = SourceRelativeWorldPosition(input.worldPosition);
    _5 = input.custom[0].xyz;
    _6 = input.custom[1];
    _7 = mul(SourceRelativeToClip(false), float4(_4, 1)).xyw;
    _8 = mul(SourceRelativeToClip(false), float4(_4, 1)).xyw;
    _9 = input.custom[4].xyz;
    _10 = input.custom[5];
    _11 = input.custom[6].xyz;
    _13 = 0u;
    frag_main();
    return _15;
}
