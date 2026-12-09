#define _31 DataBinding0_17
#define _40 DataBinding0_53
#define _38 SourceSceneTexture(8u)
#define _41 SourceSceneTexture(1u)
#define _51 TextureBinding1_5
#define _52 TextureBinding1_1
#define _53 TextureBinding1_2
#define _54 TextureBinding0_46
#define _55 TextureBinding0_43
#define _56 TextureBinding0_41
#define _57 TextureBinding1_7
#define _58 TextureBinding1_3
#define _59 TextureBinding1_6
#define _60 TextureBinding1_4
#define _62 TextureBinding0_47
#define _63 TextureBinding0_29
#define _24 linearMipPointClamp
#define _25 linearMipPointWrap
#define _26 shadowGreaterClamp
struct _21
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

static float _428;
static float3 _429;
static float _432;
static uint _433;

static const int2 _382[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _383[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

// Captured constant buffer _16_17 (1312 bytes).
#define _17_m0 (SourceWorldToView())
#define _17_m1 (SourceViewToWorld())
#define _17_m2 (SourceViewToClip())
#define _17_m3 (SourceClipToView())
#define _17_m4 (SourceWorldToClip(true))
#define _17_m5 (SourceRelativeToClip(true))
#define _17_m6 (SourceClipToWorld(true))
#define _17_m7 (SourceWorldToClip(false))
#define _17_m8 (SourceRelativeToClip(false))
#define _17_m9 (SourceClipToWorld(false))
static const float4x4 _17_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define _17_m11 (float4(SourceCameraPosition(), 0))
#define _17_m12 (SourceWorldToClip(false))
static const float4x4 _17_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _17_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 _17_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _17_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 _17_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 _17_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 _17_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 _17_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 _17_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer _18_19 (3328 bytes).
#define _19_m0 (GetViewUniforms().viewportSize)
#define _19_m1 (GetViewUniforms().viewportSize)
#define _19_m2 (SourceLinearDepthParameters())
#define _19_m3 (SourceNearFarParameters())
#define _19_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define _19_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 _19_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define _19_m8 (_19_m8_Value())
#define _19_m9 (GetViewUniforms().temporalJitter)
static const float4 _19_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 _19_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 _19_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 _19_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 _19_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 _19_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float _19_m16 = asfloat(0xbf800000u);
static const float _19_m17 = asfloat(0x3f000000u);
static const float _19_m18 = asfloat(0x00000000u);
static const uint _19_m19 = 0x00001592u;
float4 _19_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define _19_m20 (_19_m20_Value())
static const int4 _19_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 _19_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _19_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _19_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 _19_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 _19_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 _19_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 _19_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 _19_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 _19_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 _19_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 _19_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _19_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _19_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 _19_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 _19_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 _19_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 _19_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _19_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _19_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 _19_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 _19_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 _19_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _19_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _19_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _19_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _19_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _19_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _19_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 _19_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _19_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 _19_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _19_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 _19_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 _19_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define _19_m87 SourceMainLightRadiance()
static const float4 _19_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _19_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _19_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _19_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 _19_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define _19_m93 SourceMainLightDirection()
static const float4 _19_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _19_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _19_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _19_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 _19_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 _19_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 _19_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float _19_m104 = asfloat(0x00000000u);
static const float _19_m105 = asfloat(0x00000000u);
static const float _19_m106 = asfloat(0x00000000u);
static const float _19_m107 = asfloat(0x00000000u);
static const float4 _19_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 _19_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 _19_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 _19_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _19_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _19_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _19_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 _19_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 _19_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _19_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _19_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 _19_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _19_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 _19_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 _19_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 _19_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _19_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 _19_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 _19_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 _19_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 _19_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 _19_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer _20_22 (65536 bytes).
static const _21 _22_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fd1du), asfloat(0x0007f786u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000002u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



// Captured constant buffer _32_33 (32864 bytes).
#define _33_m0 (-SourcePhysicalMainLightDirection())
#define _33_m1 (SourcePhysicalMainLightColor())
#define _33_m2 (SourcePhysicalMainLightRadiance())
#define _33_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _33_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _33_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _34_35 (64 bytes).
static const int _35_m0 = asint(0x0000000au);
static const int _35_m1 = asint(0x00001fe0u);
static const int _35_m2 = asint(0x00000000u);
static const int _35_m3 = asint(0x0000ff00u);
static const int _35_m4 = asint(0x00000001u);
static const int _35_m5 = asint(0x00000f00u);
static const int _35_m6 = asint(0x00000870u);
static const int _35_m7 = asint(0x00000000u);
static const float _35_m8 = asfloat(0x42000000u);
static const float _35_m9 = asfloat(0x42f00000u);
static const float _35_m10 = asfloat(0x42880000u);
static const float _35_m11 = asfloat(0x45000000u);
static const float _35_m12 = asfloat(0x3dcccccdu);
static const float _35_m13 = asfloat(0x42480000u);
static const float _35_m14 = asfloat(0x3f800000u);
static const float _35_m15 = asfloat(0x3f800000u);

// Captured constant buffer _36_37 (6320 bytes).




static const float4 _37_m4 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));
static const float4 _37_m5 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _37_m6 = float4(asfloat(0x3f800000u), asfloat(0x40000000u), asfloat(0x39e38e39u), asfloat(0x45c80000u));
static const float4 _37_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _37_m8 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _37_m10 = float4(asfloat(0x392aaaabu), asfloat(0x39800000u), asfloat(0x45c00000u), asfloat(0x45800000u));
static const float4 _37_m11 = float4(asfloat(0x000d27b0u), asfloat(0x000e8fb0u), asfloat(0x00000000u), asfloat(0x00000000u));





static const float4 _37_m17 = float4(asfloat(0x39800000u), asfloat(0x3a000000u), asfloat(0x45800000u), asfloat(0x45000000u));
static const float4 _37_m18 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40a00000u), asfloat(0x00000000u));

static const float4x4 _37_m20 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4x4 _37_m21 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _37_m22 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _37_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _37_m24 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));



// Captured constant buffer _49_50 (336 bytes).
static const float _50_m0 = asfloat(0x00000000u);
static const float _50_m1 = asfloat(0x00000000u);
static const float _50_m2 = asfloat(0x00000000u);
static const float _50_m3 = asfloat(0x3f800000u);
static const float _50_m4 = asfloat(0x00000000u);
static const float _50_m5 = asfloat(0x00000000u);
static const float _50_m6 = asfloat(0x00000000u);
static const float _50_m7 = asfloat(0x40800000u);
static const float _50_m8 = asfloat(0x00000000u);
static const float _50_m9 = asfloat(0x00000000u);
static const float _50_m10 = asfloat(0x00000000u);
static const float _50_m11 = asfloat(0x00000000u);
static const float _50_m12 = asfloat(0x00000000u);
static const float _50_m13 = asfloat(0x3f800000u);
static const float _50_m14 = asfloat(0x3f800000u);
static const float _50_m15 = asfloat(0x3f800000u);
static const float _50_m16 = asfloat(0x3eb33333u);
static const float _50_m17 = asfloat(0x40800000u);
static const float _50_m18 = asfloat(0x00000000u);
static const float _50_m19 = asfloat(0x00000000u);
static const float _50_m20 = asfloat(0x00000000u);
static const float _50_m21 = asfloat(0x00000000u);
static const float _50_m22 = asfloat(0x00000000u);
static const float _50_m23 = asfloat(0x00000000u);
static const float4 _50_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _50_m25 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _50_m26 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _50_m27 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _50_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _50_m30 = asfloat(0x00000000u);
static const float _50_m31 = asfloat(0x00000000u);
static const float _50_m32 = asfloat(0x00000000u);
static const float _50_m33 = asfloat(0x00000000u);
static const float4 _50_m34 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m35 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m36 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m37 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m38 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _50_m39 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _50_m40 = asfloat(0x00000000u);
static const float _50_m41 = asfloat(0x00000000u);
static const float _50_m42 = asfloat(0x00000000u);
static const float _50_m43 = asfloat(0x00000000u);
static const float _50_m44 = asfloat(0x00000000u);
static const float _50_m45 = asfloat(0x00000000u);
static const float _50_m46 = asfloat(0x00000000u);
static const float _50_m47 = asfloat(0x00000000u);

// Captured constant buffer _64_65 (2560 bytes).
static const float4 _65_m0[32] = {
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
static const float4x4 _65_m1[32] = {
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






Texture3D<float4> _43 : register(t37, space0);
Texture3D<float4> _44 : register(t34, space0);
Texture3D<float4> _45 : register(t36, space0);
Texture3D<float4> _46 : register(t33, space0);
Texture3D<float4> _47 : register(t35, space0);
Texture3D<float4> _48 : register(t32, space0);












Texture3D<float4> _68 : register(t38, space0);

static float4 gl_FragCoord;
static bool gl_FrontFacing;
static float2 _3;
static float3 _4;
static float3 _5;
static float4 _6;
static float3 _7;
static float3 _8;
static float3 _9;
static float3 _10;
static uint _12;
static float4 _14;
static float4 _15;

struct SPIRV_Cross_Input
{
    float2 _3 : TEXCOORD0;
    float3 _4 : TEXCOORD1;
    float3 _5 : TEXCOORD2;
    float4 _6 : TEXCOORD3;
    float3 _7 : TEXCOORD4;
    float3 _8 : TEXCOORD5;
    float3 _9 : TEXCOORD6;
    float3 _10 : TEXCOORD7;
    nointerpolation uint _12 : TEXCOORD8;
    float4 gl_FragCoord : SV_Position;
    bool gl_FrontFacing : SV_IsFrontFace;
};

struct SPIRV_Cross_Output
{
    float4 _14 : SV_Target0;
    float4 _15 : SV_Target1;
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
    float _448 = 1.0f / gl_FragCoord.w;
    float3 _463 = lerp(-_4, float3(_17_m0[2u].x, _17_m0[2u].y, _17_m0[2u].z), _19_m4.w.xxx);
    float _464 = dot(_463, _463);
    float _466 = rsqrt(max(_464, 9.9999999392252902907785028219223e-09f));
    float3 _467 = _463 * _466;
    float _468 = _464 * _466;
    uint _471 = asuint(_22_m0_Element0._m2.x);
    bool _476 = (asuint(_22_m0_Element0._m1.w) & 16u) != 0u;
    float4 _489;
    float4 _490;
    if (_476)
    {
        _489 = _31.Load<float4>((_471 + 2u) * 16 + 0);
        _490 = _31.Load<float4>(_471 * 16 + 0);
    }
    else
    {
        _489 = _22_m0_Element0._m0[2];
        _490 = _22_m0_Element0._m0[0];
    }
    float4 _496 = _57.SampleBias(_25, _3, _19_m16);
    float3 _501 = _496.xyz * _50_m24.xyz;
    float4 _505 = _58.SampleBias(_25, _3, _19_m16);
    float _506 = _505.x;
    float _508 = _505.z;
    float _510 = 1.0f - _505.w;
    float _514 = _496.w * _50_m24.w;
    float3 _518 = _4 + _17_m11.xyz;
    float3 _522 = _518 - float3(_490.w, _432, _489.w);
    _522.y = 6.103515625e-05f;
    float3 _525 = normalize(_522);
    float4 _538 = _59.SampleBias(_25, _3, _19_m16);
    _538.w = _538.w * _538.x;
    float2 _547 = (_538.wy * 2.0f) - 1.0f.xx;
    float3 _548 = float3(_547.x, _547.y, _429.z);
    float2 _549 = _547.xy;
    _548.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_549, _549), 0.0f, 1.0f)));
    float2 _557 = _548.xy * _50_m3;
    float3 _559 = _501 * 12.9200000762939453125f;
    float3 _563 = (pow(abs(_501), 0.4166666567325592041015625f.xxx) * 1.05499994754791259765625f) - 0.054999999701976776123046875f.xxx;
    bool3 _564 = bool3(_501.x <= 0.003130800090730190277099609375f.xxx.x, _501.y <= 0.003130800090730190277099609375f.xxx.y, _501.z <= 0.003130800090730190277099609375f.xxx.z);
    float3 _566 = clamp(float3(_564.x ? _559.x : _563.x, _564.y ? _559.y : _563.y, _564.z ? _559.z : _563.z), 0.0f.xxx, 1.0f.xxx);
    float _570 = _566.z * 31.0f;
    float _571 = floor(_570);
    float2 _575 = ((_566.xy * 31.0f) * float2(0.0009765625f, 0.03125f)) + float2(0.00048828125f, 0.015625f);
    float3 _576 = float3(_575.x, _575.y, _566.z);
    _576.x = _575.x + (_571 * 0.03125f);
    float3 _591 = lerp(_53.SampleLevel(_24, _576.xy, 0.0f).xyz, _53.SampleLevel(_24, _576.xy + float2(0.03125f, 0.0f), 0.0f).xyz, (_570 - _571).xxx);
    float4 _595 = _60.SampleBias(_25, _3, _19_m16);
    float3 _604 = mul(float3(_557.x, _557.y, _548.z), float3x3(_6.xyz * 1.0f, (cross(_5, _6.xyz) * _6.w) * 1.0f, _5 * 1.0f));
    float _613 = gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _50_m5));
    float3 _614 = (_604 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_604, _604)))) * _613;
    float3 _615 = normalize(_5) * _613;
    uint2 _617 = uint2(gl_FragCoord.xy);
    float3 _627 = mul(float3x3(_17_m1[0].xyz, _17_m1[1].xyz, _17_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    uint _636 = asuint((_19_m92.x > 0.5f) ? _19_m92.y : _22_m0_Element0._m7.x);
    float4 _649 = float4(float(_636 & 255u), float((_636 >> 8u) & 255u), float((_636 >> 16u) & 255u), float((_636 >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _650 = _649.x;
    float _653 = _649.w;
    float _659 = _518.y;
    float _662 = smoothstep(-0.20000000298023223876953125f, 0.1500000059604644775390625f, lerp(_22_m0_Element0._m7.y, _19_m92.w, _19_m92.x) - _659) * _649.y;
    float _663 = max(_649.z, _662);
    float _672 = lerp(_19_m22.x, 1.0f, _19_m94.w) * _19_m20.x;
    float4 _1167;
    float3 _1168;
    float3 _1169;
    float _1170;
    if (_19_m83.y < 0.5f)
    {
        float3 _687 = _518 - (_19_m108.xyz + (_627 * (-_19_m110.w)));
        float _702 = max(min(max((max(abs(_687.x), abs(_687.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_687.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _1004;
        float4 _1005;
        float4 _1006;
        float _1007;
        float _1008;
        if ((_19_m108.w != 0.0f) && (_702 < 1.0f))
        {
            float3 _715 = _518 - (_19_m108.xyz + (_627 * (-_19_m110.y)));
            float _729 = max(clamp((max(abs(_715.x), abs(_715.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_715.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _805;
            float4 _806;
            float4 _807;
            float4 _808;
            if (_729 < 1.0f)
            {
                float3 _738 = ((_518 * 2.0f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _740 = _738 - floor(_738);
                float4 _744 = _43.SampleLevel(_25, _740, 0.0f);
                float _745 = 1.0f - _729;
                float _749 = _19_m109.y * 0.5f;
                float _754 = _740.x;
                float _755 = clamp(_740.y, _749, 1.0f - _749) * 0.3333333432674407958984375f;
                float _756 = _740.z;
                float4 _759 = _44.SampleLevel(_24, float3(_754, _755, _756), 0.0f);
                float _775 = _744.x;
                float _785 = _744.y;
                float _795 = _744.z;
                _805 = _702 + (_759.w * _745);
                _806 = float4(((_44.SampleLevel(_24, float3(_754, _755 + 0.666666686534881591796875f, _756), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _795, _795) * _745;
                _807 = float4(((_44.SampleLevel(_24, float3(_754, _755 + 0.3333333432674407958984375f, _756), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _785, _785) * _745;
                _808 = float4(((_759.xyz * 4.0f) - 2.0f.xxx) * _775, _775) * _745;
            }
            else
            {
                _805 = _702;
                _806 = 0.0f.xxxx;
                _807 = 0.0f.xxxx;
                _808 = 0.0f.xxxx;
            }
            float3 _814 = _518 - (_19_m108.xyz + (_627 * (-_19_m110.z)));
            float _828 = max(clamp((max(abs(_814.x), abs(_814.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_814.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _908;
            float4 _909;
            float4 _910;
            float4 _911;
            if (_828 < 1.0f)
            {
                float3 _837 = ((_518 * 0.5f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _839 = _837 - floor(_837);
                float4 _843 = _45.SampleLevel(_25, _839, 0.0f);
                float _845 = _729 * (1.0f - _828);
                float _849 = _19_m109.y * 0.5f;
                float _854 = _839.x;
                float _855 = clamp(_839.y, _849, 1.0f - _849) * 0.3333333432674407958984375f;
                float _856 = _839.z;
                float4 _859 = _46.SampleLevel(_24, float3(_854, _855, _856), 0.0f);
                float _875 = _843.x;
                float _886 = _843.y;
                float _897 = _843.z;
                _908 = _805 + (_859.w * _845);
                _909 = _806 + (float4(((_46.SampleLevel(_24, float3(_854, _855 + 0.666666686534881591796875f, _856), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _897, _897) * _845);
                _910 = _807 + (float4(((_46.SampleLevel(_24, float3(_854, _855 + 0.3333333432674407958984375f, _856), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _886, _886) * _845);
                _911 = _808 + (float4(((_859.xyz * 4.0f) - 2.0f.xxx) * _875, _875) * _845);
            }
            else
            {
                _908 = _805;
                _909 = _806;
                _910 = _807;
                _911 = _808;
            }
            float4 _994;
            float4 _995;
            float4 _996;
            float _997;
            if (_828 > 0.0f)
            {
                float3 _920 = ((_518 * 0.125f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _923 = _19_m109.xyz * 0.5f;
                float3 _925 = clamp(_920 - floor(_920), _923, 1.0f.xxx - _923);
                float4 _929 = _47.SampleLevel(_25, _925, 0.0f);
                float _931 = _828 * (1.0f - _702);
                float _935 = _19_m109.y * 0.5f;
                float _940 = _925.x;
                float _941 = clamp(_925.y, _935, 1.0f - _935) * 0.3333333432674407958984375f;
                float _942 = _925.z;
                float4 _945 = _48.SampleLevel(_24, float3(_940, _941, _942), 0.0f);
                float _961 = _929.x;
                float _972 = _929.y;
                float _983 = _929.z;
                _994 = _909 + (float4(((_48.SampleLevel(_24, float3(_940, _941 + 0.666666686534881591796875f, _942), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _983, _983) * _931);
                _995 = _910 + (float4(((_48.SampleLevel(_24, float3(_940, _941 + 0.3333333432674407958984375f, _942), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _972, _972) * _931);
                _996 = _911 + (float4(((_945.xyz * 4.0f) - 2.0f.xxx) * _961, _961) * _931);
                _997 = _908 + (_945.w * _931);
            }
            else
            {
                _994 = _909;
                _995 = _910;
                _996 = _911;
                _997 = _908;
            }
            float _1000 = clamp((_997 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _1004 = _994;
            _1005 = _995;
            _1006 = _996;
            _1007 = _1000 - _702;
            _1008 = (_1000 + _702) * 0.5f;
        }
        else
        {
            _1004 = 0.0f.xxxx;
            _1005 = 0.0f.xxxx;
            _1006 = 0.0f.xxxx;
            _1007 = 0.0f;
            _1008 = 1.0f;
        }
        float4 _1028 = _1006 + float4(_19_m111.x * _1008, (_19_m111.y * _1008) + ((_19_m111.w * _1007) * 0.5f), _19_m111.z * _1008, (_19_m111.w * _1008) + ((_19_m111.y * _1007) * 0.375f));
        float4 _1048 = _1005 + float4(_19_m112.x * _1008, (_19_m112.y * _1008) + ((_19_m112.w * _1007) * 0.5f), _19_m112.z * _1008, (_19_m112.w * _1008) + ((_19_m112.y * _1007) * 0.375f));
        float4 _1068 = _1004 + float4(_19_m113.x * _1008, (_19_m113.y * _1008) + ((_19_m113.w * _1007) * 0.5f), _19_m113.z * _1008, (_19_m113.w * _1008) + ((_19_m113.y * _1007) * 0.375f));
        float4 _1072 = float4(_614, 1.0f);
        float3 _1078 = max(float3(dot(_1028, _1072), dot(_1048, _1072), dot(_1068, _1072)), 0.0f.xxx) * _672;
        float3 _1086 = ((_1028.xyz * 0.2125999927520751953125f) + (_1048.xyz * 0.715200006961822509765625f)) + (_1068.xyz * 0.072200000286102294921875f);
        float3 _1090 = _1086 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1086, _1086)));
        float _1092 = abs(_1090.y);
        float3 _1093 = _1090;
        _1093.y = _1092;
        float4 _1094 = float4(_1093.x, _1093.y, _1093.z, 0.0f.xxxx.w);
        _1094.w = 1.0f;
        float4 _1098 = float4(_1090.x, _1092, _1090.z, 1.0f);
        float3 _1103 = max(float3(dot(_1028, _1098), dot(_1048, _1098), dot(_1068, _1098)), 0.0f.xxx);
        float _1111 = _1078.z;
        float _1112 = _1078.y;
        float4 _1117 = lerp(float4(_1111, _1112, -1.0f, 0.666666686534881591796875f), float4(_1112, _1111, 0.0f, -0.3333333432674407958984375f), step(_1111, _1112).xxxx);
        float _1118 = _1078.x;
        float _1119 = _1117.x;
        float4 _1127 = lerp(float4(_1119, _1117.yw, _1118), float4(_1118, _1117.yz, _1119), step(_1119, _1118).xxxx);
        float _1128 = _1127.x;
        float _1129 = _1127.w;
        float _1130 = _1127.y;
        float _1132 = _1128 - min(_1129, _1130);
        float _1142 = frac(abs(_1127.z + ((_1129 - _1130) / ((6.0f * _1132) + 9.9999997473787516355514526367188e-05f))));
        float _1149 = min(_1132 / (_1128 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_1142 - 0.5f))) * clamp(_1128, 0.0f, 1.0f));
        float _1151 = 2.0f / (2.0f - _1149);
        _1167 = _1094;
        _1168 = _1078;
        _1169 = lerp(1.0f.xxx, clamp(abs((frac(float3(_1142, _1149, _1151).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _1149.xxx) * _1151;
        _1170 = max(max(max(_1103.x, _1103.y), _1103.z), 0.0f) * _672;
    }
    else
    {
        _1167 = 0.0f.xxxx;
        _1168 = 1.0f.xxx;
        _1169 = _19_m84.xyz;
        _1170 = _672;
    }
    float3 _1890;
    float _1891;
    float _1892;
    float _1893;
    float _1894;
    float3 _1895;
    float3 _1896;
    [branch]
    if ((clamp(_650 + _663, 0.0f, 1.0f) - _50_m20) > 0.00999999977648258209228515625f)
    {
        float _1198 = 1.0f - _506;
        float _1201 = smoothstep(0.3499999940395355224609375f, 0.100000001490116119384765625f, dot(_501 * _1198, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)));
        bool3 _1204 = _476.xxx;
        float3 _1206 = _10.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1210 = float3(_1204.x ? _1206.x : _10.x, _1204.y ? _1206.y : _10.y, _1204.z ? _1206.z : _10.z) * _19_m92.z;
        float3 _1212 = float3(_1204.x ? _9.xzy.x : _9.x, _1204.y ? _9.xzy.y : _9.y, _1204.z ? _9.xzy.z : _9.z);
        float3 _1214 = abs(_1212) - 0.20000000298023223876953125f.xxx;
        float3 _1217 = max((_1214 * _1214) * _1214, 6.103515625e-05f.xxx);
        float3 _1220 = _1217 / dot(_1217, 1.0f.xxx).xxx;
        float2 _1228 = _1210.xy;
        float2 _1233 = _1210.zy;
        float4 _1243 = ((_54.SampleBias(_25, _1210.xz, _19_m16) * _1220.y) + (_54.SampleBias(_25, _1228, _19_m16) * _1220.z)) + (_54.SampleBias(_25, _1233, _19_m16) * _1220.x);
        float _1244 = _1243.w;
        float _1246 = 1.10000002384185791015625f - _1244;
        float _1255 = max(smoothstep(0.800000011920928955078125f - _1244, _1246, clamp((_650 * _1198) + (_614.y * 0.20000000298023223876953125f), 0.0f, 1.0f)), smoothstep(0.449999988079071044921875f - _1244, _1246, clamp(_662 * _1198, 0.0f, 1.0f)));
        float _1262 = smoothstep(0.5f, 0.75f, _506);
        float _1264 = smoothstep(0.800000011920928955078125f, 0.60000002384185791015625f, _510) * _1201;
        float _1267 = clamp(_1264 + _1262, 0.0f, 1.0f) * max(_650, _663);
        bool _1271 = !((step(_650, 0.00999999977648258209228515625f) * step(0.00999999977648258209228515625f, _663)) != 0.0f);
        bool2 _1272 = _1271.xx;
        float2 _1274 = (1.0f - _663).xx;
        float2 _1275 = float2(_1272.x ? float2(3.0f, 4.345600128173828125f).x : _1274.x, _1272.y ? float2(3.0f, 4.345600128173828125f).y : _1274.y);
        float _1276 = 1.0f - _1267;
        float _1279 = _1271 ? _19_m10.x : 1.0f;
        float _1281 = _1279 * _1275.x;
        float _1283 = _1279 * _1275.y;
        float3 _1284 = _1210 * 20.0f;
        float3 _1285 = _1210 * 34.345600128173828125f;
        float3 _1287 = pow(max(_1214, 0.0f.xxx), 10.0f.xxx);
        float3 _1291 = _1287 / max(dot(_1287, 1.0f.xxx), 6.103515625e-05f).xxx;
        float _1293 = _1291.y;
        float2 _1294 = _1284.xz * 1.0f;
        float2 _1295 = floor(_1294);
        float2 _1298 = frac(_1295 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1302 = _1298 + dot(_1298, _1298 + 34.345001220703125f.xx).xx;
        float _1303 = _1302.x;
        float _1304 = _1302.y;
        float2 _1308 = frac(float2(_1303 * _1304, _1303 + _1304));
        float2 _1311 = frac((_1295 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1315 = _1311 + dot(_1311, _1311 + 34.345001220703125f.xx).xx;
        float _1316 = _1315.x;
        float _1317 = _1315.y;
        float2 _1321 = frac(float2(_1316 * _1317, _1316 + _1317));
        float _1327 = _1308.x;
        float _1329 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1327);
        float2 _1330 = ((_1294 - _1295) + ((((_1321 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1333 = _1330.y;
        float2 _1337 = float2(_1330.x * 1.25f, _1333 * ((_1333 < 0.0f) ? 1.25f : 0.75f));
        float _1340 = _1281 + _1327;
        float _1344 = _1271 ? frac(_1340) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1340, 0.0f, 1.0f));
        float _1356 = _1308.y;
        float _1359 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1344) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1344)) * step(0.001000000047497451305389404296875f, smoothstep(_1329, 0.0f, length(_1337)))) * step(_1276, _1356 - 0.100000001490116119384765625f);
        float _1362 = _1359 * _1293;
        float _1370 = _1291.z;
        float2 _1371 = _1284.xy * 1.0f;
        float2 _1372 = floor(_1371);
        float2 _1375 = frac(_1372 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1379 = _1375 + dot(_1375, _1375 + 34.345001220703125f.xx).xx;
        float _1380 = _1379.x;
        float _1381 = _1379.y;
        float2 _1385 = frac(float2(_1380 * _1381, _1380 + _1381));
        float2 _1388 = frac((_1372 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1392 = _1388 + dot(_1388, _1388 + 34.345001220703125f.xx).xx;
        float _1393 = _1392.x;
        float _1394 = _1392.y;
        float2 _1398 = frac(float2(_1393 * _1394, _1393 + _1394));
        float _1404 = _1385.x;
        float _1406 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1404);
        float2 _1407 = ((_1371 - _1372) + ((((_1398 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1410 = _1407.y;
        float2 _1414 = float2(_1407.x * 1.25f, _1410 * ((_1410 < 0.0f) ? 1.25f : 0.75f));
        float _1417 = _1281 + _1404;
        float _1421 = _1271 ? frac(_1417) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1417, 0.0f, 1.0f));
        float _1433 = _1385.y;
        float _1436 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1421) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1421)) * step(0.001000000047497451305389404296875f, smoothstep(_1406, 0.0f, length(_1414)))) * step(_1276, _1433 - 0.100000001490116119384765625f);
        float _1439 = _1436 * _1370;
        float _1447 = _1291.x;
        float2 _1448 = _1284.zy * 1.0f;
        float2 _1449 = floor(_1448);
        float2 _1452 = frac(_1449 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1456 = _1452 + dot(_1452, _1452 + 34.345001220703125f.xx).xx;
        float _1457 = _1456.x;
        float _1458 = _1456.y;
        float2 _1462 = frac(float2(_1457 * _1458, _1457 + _1458));
        float2 _1465 = frac((_1449 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1469 = _1465 + dot(_1465, _1465 + 34.345001220703125f.xx).xx;
        float _1470 = _1469.x;
        float _1471 = _1469.y;
        float2 _1475 = frac(float2(_1470 * _1471, _1470 + _1471));
        float _1481 = _1462.x;
        float _1483 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1481);
        float2 _1484 = ((_1448 - _1449) + ((((_1475 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1487 = _1484.y;
        float2 _1491 = float2(_1484.x * 1.25f, _1487 * ((_1487 < 0.0f) ? 1.25f : 0.75f));
        float _1494 = _1281 + _1481;
        float _1498 = _1271 ? frac(_1494) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1494, 0.0f, 1.0f));
        float _1510 = _1462.y;
        float _1513 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1498) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1498)) * step(0.001000000047497451305389404296875f, smoothstep(_1483, 0.0f, length(_1491)))) * step(_1276, _1510 - 0.100000001490116119384765625f);
        float _1516 = _1513 * _1447;
        float2 _1529 = (float4(((clamp(_1337 / _1329.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1321.x)) * _1359) * _1293, _1362, _1356).xy + float4(((clamp(_1414 / _1406.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1398.x)) * _1436) * _1370, _1439, _1433).xy) + float4(((clamp(_1491 / _1483.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1475.x)) * _1513) * _1447, _1516, _1510).xy;
        float _1531 = max(_1516, max(_1362, _1439));
        float4 _1534 = float4(_1529, _1531, 0.0f);
        float2 _1536 = _1285.xz * 1.0f;
        float2 _1537 = floor(_1536);
        float2 _1540 = frac(_1537 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1544 = _1540 + dot(_1540, _1540 + 34.345001220703125f.xx).xx;
        float _1545 = _1544.x;
        float _1546 = _1544.y;
        float2 _1550 = frac(float2(_1545 * _1546, _1545 + _1546));
        float2 _1553 = frac((_1537 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1557 = _1553 + dot(_1553, _1553 + 34.345001220703125f.xx).xx;
        float _1558 = _1557.x;
        float _1559 = _1557.y;
        float2 _1563 = frac(float2(_1558 * _1559, _1558 + _1559));
        float _1569 = _1550.x;
        float _1571 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1569);
        float2 _1572 = ((_1536 - _1537) + ((((_1563 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1575 = _1572.y;
        float2 _1579 = float2(_1572.x * 1.25f, _1575 * ((_1575 < 0.0f) ? 1.25f : 0.75f));
        float _1582 = _1283 + _1569;
        float _1586 = _1271 ? frac(_1582) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1582, 0.0f, 1.0f));
        float _1598 = _1550.y;
        float _1601 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1586) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1586)) * step(0.001000000047497451305389404296875f, smoothstep(_1571, 0.0f, length(_1579)))) * step(_1276, _1598 - 0.100000001490116119384765625f);
        float _1604 = _1601 * _1293;
        float2 _1609 = _1285.xy * 1.0f;
        float2 _1610 = floor(_1609);
        float2 _1613 = frac(_1610 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1617 = _1613 + dot(_1613, _1613 + 34.345001220703125f.xx).xx;
        float _1618 = _1617.x;
        float _1619 = _1617.y;
        float2 _1623 = frac(float2(_1618 * _1619, _1618 + _1619));
        float2 _1626 = frac((_1610 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1630 = _1626 + dot(_1626, _1626 + 34.345001220703125f.xx).xx;
        float _1631 = _1630.x;
        float _1632 = _1630.y;
        float2 _1636 = frac(float2(_1631 * _1632, _1631 + _1632));
        float _1642 = _1623.x;
        float _1644 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1642);
        float2 _1645 = ((_1609 - _1610) + ((((_1636 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1648 = _1645.y;
        float2 _1652 = float2(_1645.x * 1.25f, _1648 * ((_1648 < 0.0f) ? 1.25f : 0.75f));
        float _1655 = _1283 + _1642;
        float _1659 = _1271 ? frac(_1655) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1655, 0.0f, 1.0f));
        float _1671 = _1623.y;
        float _1674 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1659) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1659)) * step(0.001000000047497451305389404296875f, smoothstep(_1644, 0.0f, length(_1652)))) * step(_1276, _1671 - 0.100000001490116119384765625f);
        float _1677 = _1674 * _1370;
        float2 _1682 = _1285.zy * 1.0f;
        float2 _1683 = floor(_1682);
        float2 _1686 = frac(_1683 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1690 = _1686 + dot(_1686, _1686 + 34.345001220703125f.xx).xx;
        float _1691 = _1690.x;
        float _1692 = _1690.y;
        float2 _1696 = frac(float2(_1691 * _1692, _1691 + _1692));
        float2 _1699 = frac((_1683 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1703 = _1699 + dot(_1699, _1699 + 34.345001220703125f.xx).xx;
        float _1704 = _1703.x;
        float _1705 = _1703.y;
        float2 _1709 = frac(float2(_1704 * _1705, _1704 + _1705));
        float _1715 = _1696.x;
        float _1717 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1715);
        float2 _1718 = ((_1682 - _1683) + ((((_1709 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1721 = _1718.y;
        float2 _1725 = float2(_1718.x * 1.25f, _1721 * ((_1721 < 0.0f) ? 1.25f : 0.75f));
        float _1728 = _1283 + _1715;
        float _1732 = _1271 ? frac(_1728) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1728, 0.0f, 1.0f));
        float _1744 = _1696.y;
        float _1747 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1732) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1732)) * step(0.001000000047497451305389404296875f, smoothstep(_1717, 0.0f, length(_1725)))) * step(_1276, _1744 - 0.100000001490116119384765625f);
        float _1750 = _1747 * _1447;
        float2 _1758 = (float4(((clamp(_1579 / _1571.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1563.x)) * _1601) * _1293, _1604, _1598).xy + float4(((clamp(_1652 / _1644.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1636.x)) * _1674) * _1370, _1677, _1671).xy) + float4(((clamp(_1725 / _1717.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1709.x)) * _1747) * _1447, _1750, _1744).xy;
        float4 _1763 = float4(_1758, max(_1750, max(_1604, _1677)), 0.0f);
        float _1765 = step(max(float2(_1329 * _1359, _432) * _1293, max(float2(_1406 * _1436, _432) * _1370, float2(_1483 * _1513, _432) * _1447)).x, 0.00999999977648258209228515625f);
        float2 _1769 = _1534.xy + (_1763.xy * _1765);
        float3 _1778 = float3((_1243.xy * 2.0f) - 1.0f.xx, 0.0f) + float3(_1769.x, _1769.y, 0.0f.xxx.z);
        float2 _1782 = float2(0.0f, (_19_m10.x * _19_m92.z) * 0.75f);
        float3 _1785 = float3(_1212.x, 0.0f, _1212.z);
        float3 _1791 = abs(_1785 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1785, _1785)))) - 0.20000000298023223876953125f.xxx;
        float3 _1794 = max((_1791 * _1791) * _1791, 6.103515625e-05f.xxx);
        float3 _1797 = _1794 / dot(_1794, 1.0f.xxx).xxx;
        float _1816 = _1797.z;
        float _1818 = _1797.x;
        float4 _1820 = (_55.SampleBias(_25, _1228, _19_m16) * _1816) + (_55.SampleBias(_25, _1233, _19_m16) * _1818);
        float2 _1832 = _1778.xy + ((((_1820.xy * 2.0f) - 1.0f.xx) * ((_55.SampleBias(_25, _1228 + _1782, _19_m16).w * _1816) + (_55.SampleBias(_25, _1233 + _1782, _19_m16).w * _1818))) * _1267);
        float3 _1833 = float3(_1832.x, _1832.y, _1778.z);
        float _1834 = _1820.z;
        float _1839 = max(max(max(_1534.zw * step(0.00999999977648258209228515625f, _1531), _1763.zw * _1765).x, step(1.0099999904632568359375f - _1267, _1243.z)), smoothstep(1.0f - _1834, 1.10000002384185791015625f - _1834, _1267) * _1267);
        float2 _1840 = _1832.xy;
        _1833.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1840, _1840), 0.0f, 1.0f)));
        float3 _1847 = normalize(_1833);
        float3 _1848 = cross(_614, float3(0.0f, 1.0f, 0.0f));
        bool3 _1851 = (dot(_1848, _1848) > 6.103515625e-05f).xxx;
        float3 _1852 = normalize(_1848);
        float3 _1853 = float3(_1851.x ? _1852.x : float3(1.0f, 0.0f, 0.0f).x, _1851.y ? _1852.y : float3(1.0f, 0.0f, 0.0f).y, _1851.z ? _1852.z : float3(1.0f, 0.0f, 0.0f).z);
        float _1864 = min(_510, 0.0500000007450580596923828125f);
        float _1865 = lerp(_510, _1864, _1839);
        float _1882 = lerp(1.0f, 0.5f, (_1255 * (1.0f - _1201)) * (1.0f - _1264));
        _1890 = normalize(lerp(_614, normalize(((_1853 * _1847.x) + (cross(_1853, _614) * _1847.y)) + (_614 * _1847.z)), _1839.xxx));
        _1891 = _1839;
        _1892 = _1864;
        _1893 = _1839;
        _1894 = max(_1865 - ((0.20000000298023223876953125f * _1201) * _1255), min(0.20000000298023223876953125f, _1865));
        _1895 = _591 * _1882;
        _1896 = lerp(_501, _501 * ((smoothstep(0.699999988079071044921875f, 0.300000011920928955078125f, dot(_501, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f))) * 0.5f) + 1.0f).xxx, (_1839 * _1262).xxx) * _1882;
    }
    else
    {
        _1890 = _614;
        _1891 = 0.0f;
        _1892 = 0.00999999977648258209228515625f;
        _1893 = 0.0f;
        _1894 = _510;
        _1895 = _591;
        _1896 = _501;
    }
    float3 _2026;
    float _2027;
    float3 _2028;
    float3 _2029;
    float _2030;
    [branch]
    if ((_653 - _50_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _1901 = _476.xxx;
        float3 _1903 = _10.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1904 = float3(_1901.x ? _1903.x : _10.x, _1901.y ? _1903.y : _10.y, _1901.z ? _1903.z : _10.z);
        float3 _1907 = _1904 * _19_m92.z;
        float3 _1909 = float3(_1901.x ? _9.xzy.x : _9.x, _1901.y ? _9.xzy.y : _9.y, _1901.z ? _9.xzy.z : _9.z);
        float3 _1911 = abs(_1909) - 0.20000000298023223876953125f.xxx;
        float3 _1914 = max((_1911 * _1911) * _1911, 6.103515625e-05f.xxx);
        float3 _1917 = _1914 / dot(_1914, 1.0f.xxx).xxx;
        float4 _1940 = ((_56.SampleBias(_25, _1907.xz, _19_m16) * _1917.y) + (_56.SampleBias(_25, _1907.xy, _19_m16) * _1917.z)) + (_56.SampleBias(_25, _1907.zy, _19_m16) * _1917.x);
        float _1941 = _1909.y;
        float _1948 = clamp(_653 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _1904.y) * clamp(_653 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _1954 = _1948 * (2.0f - _1948);
        float _1961 = smoothstep(2.0f - _1954, 2.349999904632568359375f - _1954, ((_1941 * 0.64999997615814208984375f) + 0.3499999940395355224609375f) + _1940.z) * ((_508 * _508) * float(gl_FrontFacing));
        float _1973 = lerp(1.0f, 0.5f, ((_1948 * (1.0f - smoothstep(0.3499999940395355224609375f, 0.100000001490116119384765625f, dot(_1896 * (1.0f - _506), float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f))))) * _1940.w) * ((_1941 * 0.25f) + 0.75f));
        float3 _1975 = _1961.xxx;
        float2 _1981 = (_1940.xy * 2.0f) - 1.0f.xx;
        float3 _1982 = float3(_1981.x, _1981.y, _429.z);
        float2 _1983 = _1981.xy;
        _1982.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1983, _1983), 0.0f, 1.0f)));
        float2 _1991 = _1982.xy * 2.0f;
        float3 _1993 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_1991.x, _1991.y, _1982.z), _1975);
        float3 _1997 = _1993 * rsqrt(max(6.103515625e-05f, dot(_1993, _1993)));
        float _1998 = _614.y;
        float _2001 = step(0.00999999977648258209228515625f, 1.0f - (_1998 * _1998));
        float _2005 = lerp(_614.z, _1998, _2001);
        float3 _2012 = (float3(0.0f, _2001, 1.0f - _2001) - (_614 * _2005)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_2005 * _2005)));
        _2026 = ((cross(_2012, _614) * _1997.x) + (_2012 * _1997.y)) + (_614 * _1997.z);
        _2027 = lerp(_1894, 0.89999997615814208984375f, clamp(_1961 * 4.0f, 0.0f, 1.0f));
        _2028 = lerp(_1895 * _1973, 0.3079999983310699462890625f.xxx, _1975);
        _2029 = lerp(_1896 * _1973, 0.87999999523162841796875f.xxx, _1975);
        _2030 = lerp(_506, 0.0f, _1961);
    }
    else
    {
        _2026 = _614;
        _2027 = _1894;
        _2028 = _1895;
        _2029 = _1896;
        _2030 = _506;
    }
    float _2032 = 0.959999978542327880859375f - (_2030 * 0.959999978542327880859375f);
    float3 _2033 = _2029 * _2032;
    float3 _2036 = lerp(0.039999999105930328369140625f.xxx * _505.y, _2029, _2030.xxx);
    float3 _2037 = _2028 * _2032;
    float _2039 = max(_2027 * _2027, 0.0078125f);
    float _2040 = _2039 * _2039;
    float2 _2053 = (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx) - (_8.xy / max(_8.z, 9.9999999392252902907785028219223e-09f).xx);
    _2053.y = -_2053.y;
    float2 _2066 = ((sqrt(sqrt(abs(_2053 * 0.5f))) * float2(int2(sign(_2053)))) * 0.5f) + 0.5f.xx;
    float4 _2069 = float4(_2066.x, _2066.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _2069.z = 1.0f;
    _2069.w = (_1893 > 0.100000001490116119384765625f) ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _2082 = lerp(-_33_m0.xyz, _19_m93.xyz, _19_m83.w.xxx);
    float3 _2086 = normalize(float3(_2082.x, 6.103515625e-05f, _2082.z));
    float3 _2096 = lerp(_33_m3.xyz, _19_m87.xyz, _19_m94.y.xxx);
    float3 _2102 = _2096 * lerp(_33_m3.w, _19_m87.w, _19_m94.w);
    int _2106 = int(_617.x);
    int _2107 = int(_617.y);
    float4 _2111 = _41.Load(int3(int3(_2106, _2107, 0).xy, 0));
    float _2116 = _2111.y;
    float _2119 = lerp(lerp(1.0f, _2111.x, _37_m6.x), 1.0f, _19_m83.z);
    float _2120 = dot(_2026, _2082);
    float3 _2127 = _2037 * _19_m82.z;
    float3 _2128 = _2127 * 0.64999997615814208984375f;
    float _2132 = dot(_2033, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2145 = clamp(-dot(_2086.xz, normalize(_627.xz)), 0.0f, 1.0f);
    float _2149 = 1.0f - _19_m94.x;
    float4 _2163 = _51.SampleLevel(_24, float2((clamp(lerp(_2120, ((-_2120) * ((_2120 * 0.5f) - 1.0f)) + 0.5f, (_2145 * smoothstep(0.25f, 0.75f, 1.0f - abs(_627.y))) * _2149) + (_19_m93.w * _19_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2164 = _2163.w;
    float _2166 = _2163.x;
    float _2167 = _2163.y;
    float _2168 = _2163.z;
    float _2173 = max(max(_2166, _2167), _2168) - min(min(_2166, _2167), _2168);
    float4 _2181 = _51.SampleLevel(_24, float2((dot(_2026, _627) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2182 = _2181.w;
    float _2183 = _508 * _2116;
    float _2190 = min(min(_2116, _508), _2164);
    float _2191 = _2182 * _2183;
    float3 _2195 = ((clamp(dot(_614, _19_m88.xyz) + _19_m89.x, 0.0f, 1.0f) * _19_m89.y) + _19_m89.z).xxx * lerp(_1169, 1.0f.xxx, (_19_m83.y * _2190).xxx);
    float3 _2197 = _2190.xxx;
    float3 _2220 = _2119.xxx;
    float3 _2221 = lerp((_2195 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1170), 1.5f), clamp(_1170, 1.25f, 1.75f), _19_m83.x)) * _19_m82.w, (lerp(dot(_2102, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2102, _2197) + ((_2195 * clamp(_1170, 0.0f, 1.5f)) * ((1.0f - _19_m94.y).xxx + (_2096 * _19_m94.y)))) * _19_m82.y, _2220);
    float3 _2222 = lerp(lerp(lerp(dot(_2128, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2128, 1.2000000476837158203125f.xxx), _2127, clamp((_2183 * _2182) + _2164, 0.0f, 1.0f).xxx), _2033, _2197);
    float3 _2228 = _2222 * ((1.0f - _2173).xxx + (_2163.xyz * _2173));
    float3 _2237 = lerp(lerp(_2127, lerp(_2132.xxx, _2033, 1.2000000476837158203125f.xxx), _2191.xxx), _2228 * clamp(dot(_2222, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_2228, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _2220);
    float4 _2241 = float4(_2237, _2119);
    float _2243 = lerp(_2191, _2190, _2119);
    float _2246 = lerp(_19_m82.z, 1.0f, _2243);
    float3 _2254 = float3(_627.x, lerp(0.5f, _2082.y, _2119), _627.z);
    float _2267 = clamp(dot(_1890, _467), 0.0f, 1.0f);
    float _2268 = dot(_1890, normalize(((_2082 * _2119) + ((_2254 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2254, _2254)))) * 2.0f)) + (_467 * (2.0f + _2119))));
    float _2272 = (((_2268 * _2040) - _2268) * _2268) + 1.0f;
    float _2273 = _2272 * _2272;
    float _2276 = (_2040 != _2273) ? (_2040 / _2273) : 1.0f;
    float _2277 = 2.0f * _2267;
    float _2279 = (1.0f + _2267) - _2267;
    float _2288 = _2267 * _2267;
    float3 _2300 = _2036 * _52.SampleLevel(_24, float2(lerp(_2276 / min(1.0f / (_2040 + 9.9999997473787516355514526367188e-05f), 65504.0f), _2288, _50_m4), _2027 * (1.0f - _2030)), 0.0f).xyz;
    float3 _2302 = lerp(_2036, _2300, _50_m4.xxx);
    float _2315 = (1.0f - _50_m6) + (_514 * _50_m6);
    float3 _2317 = ((_2221 * _2237) * _2315) + (((_2300 * clamp((_2276 * (0.5f / ((_2277 + (_2039 * _2279)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * ((_2221 * (((_2243 * 0.5f) + 0.5f) * _2246)) * 1.0f)) * _19_m95.w);
    float _2318 = dot(_2317, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2321 = clamp(_2318 - 0.5f, 0.0f, 0.5f);
    float3 _2357 = normalize(cross(_627, lerp(float3(_19_m91.xy, 0.0f), (float3(_17_m0[0].x, _17_m0[0].y, _17_m0[0].z) * _19_m91.x) + (float3(_17_m0[1].x, _17_m0[1].y, _17_m0[1].z) * _19_m91.y), _19_m97.w.xxx)));
    float _2363 = dot(_467, _2026);
    float _2365 = 1.0f - abs(_2363);
    float _2387 = dot(_2086, _2026);
    float _2399 = 1.0f - _2119;
    float _2426 = lerp(_2027, _1892, _1891);
    float _2427 = _2426 * _2426;
    float _2428 = _2288 * _2267;
    float2 _2429 = float2(1.0f, _2267);
    float2 _2432 = float2(1.0f, _2427);
    float3 _2435 = float3(1.0f, _2427, (_2427 * _2427) * _2427);
    float _2440 = dot(mul(_2429, float2x2(float2(0.0365463010966777801513671875f, 9.0631999969482421875f), float2(3.3270699977874755859375f, -9.0475597381591796875f))), _2432) / dot(mul(float3(1.0f, _2288, _2428), float3x3(float3(1.0f, 9.044010162353515625f, 5.565889835357666015625f), float3(3.596849918365478515625f, -16.3173999786376953125f, 19.788600921630859375f), float3(-1.36772000789642333984375f, 9.2294902801513671875f, -20.212299346923828125f))), _2435);
    float _2445 = dot(mul(_2429, float2x2(float2(0.99044001102447509765625f, 1.29677999019622802734375f), float2(-1.28514003753662109375f, -0.755906999111175537109375f))), _2432) / dot(mul(float3(1.0f, _2267, _2428), float3x3(float3(1.0f, 20.3225002288818359375f, 121.5630035400390625f), float3(2.9233798980712890625f, -27.0301990509033203125f, 626.1300048828125f), float3(59.41880035400390625f, 222.5919952392578125f, 316.62701416015625f))), _2435);
    float3 _2448 = (_2302 * _2440) + _2445.xxx;
    float _2449 = _2440 + _2445;
    float3 _2455 = -_467;
    float3 _2456 = reflect(_2455, _1890);
    float _2461 = _2456.x;
    float _2463 = _2456.z;
    float3 _2466 = _2456;
    _2466.x = (_2461 * _19_m98.y) + (_2463 * _19_m98.x);
    _2466.z = (_2463 * _19_m98.y) - (_2461 * _19_m98.x);
    float3 _2488 = lerp(_2318.xxx, _2317, ((_2321 * _2321) + 1.0f).xxx) + (((((_19_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _19_m91.w), lerp(0.89999997615814208984375f, 0.5f, _19_m91.w), _2365)) * _19_m90.w) * min(min(clamp(dot(_525, _2357) + 1.0f, 0.0f, 1.0f), _508), _2116)) * (lerp(0.25f.xxx, _2033, _19_m91.z.xxx) * clamp(dot(_2357, _2026), 0.0f, 1.0f))) + ((((((lerp(_1168 * (1.0f / max(max(max(_1168.x, _1168.y), _1168.z) * 0.5f, 1.0f)), _2102, _2220) * clamp(lerp(dot(_1167.xyz, _2026) * _1167.w, ((-_2387) * ((_2387 * 0.5f) - 1.0f)) + 0.5f, _2119), 0.0f, 1.0f)) * ((_2399 + (_2145 * _2119)) * _2149)) * smoothstep(0.60000002384185791015625f, 0.800000011920928955078125f, _2365)) * min(_508, _2116)) * (_2399 + (smoothstep(0.100000001490116119384765625f, 0.039999999105930328369140625f, _2132) * _2119))) * max(0.1500000059604644775390625f.xxx, _2033)));
    float2 _2491 = float2(_617);
    float2 _2493 = floor(_2491 * 0.03125f);
    int _2501 = int((_2493.x + (_2493.y * _35_m9)) * 8.0f);
    float _2508 = floor(_448 - (_19_m3.y * _35_m15));
    float _2512 = clamp(_2508, 0.0f, _35_m11 - 1.0f);
    int _2514 = int(_2512 * 8.0f);
    float3 _2516;
    _2516 = (_2488 + (((_595.xyz * _50_m25.xyz) * _50_m7) * _2315)) + (((_62.SampleLevel(_24, _2466, (1.2000000476837158203125f * log2(max(_2426, 0.001000000047497451305389404296875f))) + 5.0f).xyz * ((_2448 + ((_2302 * ((1.0f - _2449) / _2449)) * _2448)) * 1.0f)) * ((clamp(_1170, 0.5f, 1.5f) * _19_m82.w) * _2246)) * _1169);
    float3 _2517;
    [loop]
    for (int _2519 = 0; _2519 < int(SourceLightWordCount()); _2516 = _2517, _2519++)
    {
        uint _2540 = SourceLightMask(uint(_2519));
        uint _2541 = uint(_2519);
        _2517 = _2516;
        uint _2546;
        float3 _2543;
        [loop]
        for (uint _2545 = _2540; _2545 != 0u; _2517 = _2543, _2545 = _2546)
        {
            uint _2550 = firstbitlow(_2545);
            _2546 = _2545 ^ (1u << (_2550 & 31u));
            int _2556 = int((32u * _2541) + _2550) * 8;
            int _2559 = _2556 + 1;
            int _2562 = _2556 + 2;
            int _2565 = _2556 + 3;
            int _2568 = _2556 + 4;
            int _2571 = _2556 + 5;
            int _2574 = _2556 + 6;
            int _2577 = _2556 + 7;
            uint _2581 = uint(SourceLightRecord(_2571).w);
            float _2656;
            if ((_2581 & 1u) == 1u)
            {
                uint _2587 = asuint(SourceLightRecord(_2571).x);
                uint _2594 = asuint(SourceLightRecord(_2571).y);
                uint _2601 = asuint(SourceLightRecord(_2571).z);
                uint _2608 = asuint(SourceLightRecord(_2574).x);
                uint _2615 = asuint(SourceLightRecord(_2574).y);
                uint _2622 = asuint(SourceLightRecord(_2574).z);
                float3 _2641 = abs(mul(float4(_518 - SourceLightRecord(_2559).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_2587).x, spvUnpackHalf2x16(_2601).x, spvUnpackHalf2x16(_2615).x, 0.0f), float4(spvUnpackHalf2x16(_2587 >> 16u).x, spvUnpackHalf2x16(_2601 >> 16u).x, spvUnpackHalf2x16(_2615 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_2594).x, spvUnpackHalf2x16(_2608).x, spvUnpackHalf2x16(_2622).x, 0.0f), float4(spvUnpackHalf2x16(_2594 >> 16u).x, spvUnpackHalf2x16(_2608 >> 16u).x, spvUnpackHalf2x16(_2622 >> 16u).x, 0.0f))).xyz);
                float _2648 = SourceLightRecord(_2577).x * 0.5f;
                float _2654 = 1.0f - clamp((max(max(_2641.x, _2641.y), _2641.z) - (_2648 + 0.5f)) / (0.5f - _2648), 0.0f, 1.0f);
                _2656 = _2654 * _2654;
            }
            else
            {
                _2656 = 1.0f;
            }
            if (false || (_2656 < 0.001000000047497451305389404296875f))
            {
                _2543 = _2517;
                continue;
            }
            float3 _3451;
            do
            {
                uint _2664 = uint(SourceLightRecord(_2556).w);
                [branch]
                if (_2664 >= 4u)
                {
                    _3451 = _2517;
                    break;
                }
                float3 _3450;
                if (SourceLightRecord(_2556).w < 1.5f)
                {
                    float3 _3449;
                    do
                    {
                        uint _2675 = asuint(SourceLightRecord(_2565).w);
                        if ((_2675 == 16u) || ((SourceLightRecord(_2565).z + _19_m94.z) < 0.5f))
                        {
                            _3449 = _2517;
                            break;
                        }
                        bool _2686 = (_2664 & 1u) == 0u;
                        bool _2690 = (!_2686) && (SourceLightRecord(_2562).z > 0.0f);
                        bool _2691 = _2675 == 4u;
                        float _2692 = float(_2686);
                        float _2700 = (0.5f + (0.5f * SourceLightRecord(_2562).y)) - abs(SourceLightRecord(_2562).x);
                        float _2701 = SourceLightRecord(_2562).y - _2700;
                        float _2708 = abs(max((1.0f - abs(_2700)) - abs(_2701), 0.00048828125f));
                        float3 _2712 = normalize(float3(_2700, _2701, (SourceLightRecord(_2562).x >= 0.0f) ? _2708 : (-_2708)));
                        float _2718 = lerp(SourceLightRecord(_2574).w, max(2.0f * SourceLightRecord(_2568).y, 0.100000001490116119384765625f), float(_2691));
                        float3 _2723 = SourceLightRecord(_2559).xyz - _518;
                        float3 _2724 = -_2712;
                        float3 _2729 = lerp(_2723, _2724 * dot(_2723, _2724), (float(_2691 && (SourceLightRecord(_2568).z > 0.5f)) * _2692).xxx);
                        float _2730 = dot(_2729, _2729);
                        float _2731 = rsqrt(_2730);
                        float3 _2732 = _2729 * _2731;
                        float3 _2765;
                        float _2766;
                        if (_2690)
                        {
                            float3 _2736 = (_2712 * SourceLightRecord(_2562).z) * 0.5f;
                            float3 _2737 = _2729 - _2736;
                            float3 _2738 = _2729 + _2736;
                            float _2739 = length(_2737);
                            float _2740 = length(_2738);
                            float3 _2749 = normalize(cross(cross(_2712, _2732), _2712));
                            _2765 = _2749;
                            _2766 = ((1.0f / ((((_2739 * _2740) + dot(_2737, _2738)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_2749, _2737) / _2739) + (dot(_2749, _2738) / _2740)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_2562).z * _2731, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _2765 = _2732;
                            _2766 = 1.0f;
                        }
                        float _2788;
                        if (_2718 < 0.0f)
                        {
                            float _2776 = _2730 * (SourceLightRecord(_2559).w * SourceLightRecord(_2559).w);
                            float _2779 = clamp(1.0f - (_2776 * _2776), 0.0f, 1.0f);
                            _2788 = lerp(1.0f / (_2730 + 1.0f), _2766, float(_2690)) * (_2779 * _2779);
                        }
                        else
                        {
                            float3 _2782 = _2729 * SourceLightRecord(_2559).w;
                            _2788 = _2766 * pow(1.0f - clamp(dot(_2782, _2782), 0.0f, 1.0f), _2718);
                        }
                        float _2793 = clamp((dot(_2765, _2724) - SourceLightRecord(_2562).z) * SourceLightRecord(_2562).w, 0.0f, 1.0f);
                        float _2796 = _2788 * lerp(1.0f, _2793 * _2793, _2692);
                        int _2798 = int(SourceLightRecord(_2577).w);
                        float _2902;
                        if ((!_2690) && (_2798 >= 0))
                        {
                            uint _2804 = uint(_2798);
                            float2 _2895;
                            [branch]
                            if (_2692 != 0.0f)
                            {
                                float4 _2816 = mul(_65_m1[_2804], float4(_518.x, _659, _518.z, 1.0f));
                                _2895 = _65_m0[_2804].xy + (clamp(_2816.xy / _2816.w.xx, 0.0f.xx, 1.0f.xx) * _65_m0[_2804].zw);
                            }
                            else
                            {
                                float3 _2836 = mul(float4(-_2729, 0.0f), _65_m1[_2804]).xyz;
                                float3 _437 = _2836;
                                float3 _436 = _2836;
                                float3 _435 = abs(_2836);
                                uint _2845 = uint(int(_435.y > _435.x));
                                uint _2851 = (_435.z > _435[_2845]) ? 2u : _2845;
                                uint _2857 = (_2851 * 2u) + uint(_436[_2851] < 0.0f);
                                float _2861 = abs(_437[_2857 / 2u]);
                                float _2881 = 0.5f - (0.000244140625f / _65_m0[_2804].w);
                                _2895 = _65_m0[_2804].xy + (clamp(float2((float(_2857) + ((((_437[uint(_382[_2857].x)] * _383[_2857].x) / _2861) * _2881) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_437[uint(_382[_2857].y)] * _383[_2857].y) / _2861) * _2881)), 0.0f.xx, 1.0f.xx) * _65_m0[_2804].zw);
                            }
                            _2902 = _2796 * _63.SampleLevel(_24, _2895, 0.0f).x;
                        }
                        else
                        {
                            _2902 = _2796;
                        }
                        float _2903 = _2902 * _2656;
                        float3 _3448;
                        do
                        {
                            float3 _3447;
                            [branch]
                            if (_2903 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_2691)
                                {
                                    _3448 = lerp(_2517, SourceLightRecord(_2556).xyz, (_2903 * (SourceLightRecord(_2568).x * ((1.0f - SourceLightRecord(_2568).w) + (smoothstep(-0.5f, 0.5f, dot(_615, _2765)) * SourceLightRecord(_2568).w)))).xxx);
                                    break;
                                }
                                float _2923 = dot(_2026, _2765);
                                float _2924 = clamp(_2923, 0.0f, 1.0f);
                                float _3323;
                                if (_2675 != 0u)
                                {
                                    bool _2930 = _2686 || ((_2581 & 2u) != 0u);
                                    int _2980;
                                    if (_2930)
                                    {
                                        _2980 = int(SourceLightRecord(_2565).x);
                                    }
                                    else
                                    {
                                        uint _2937 = asuint(SourceLightRecord(_2562).w);
                                        uint _2938 = asuint(SourceLightRecord(_2565).x);
                                        float3 _2939 = _518 - SourceLightRecord(_2559).xyz;
                                        float3 _2940 = abs(_2939);
                                        float _2941 = _2940.x;
                                        float _2942 = _2940.y;
                                        float _2944 = _2940.z;
                                        int _2977;
                                        if ((_2941 > _2942) && (_2941 > _2944))
                                        {
                                            _2977 = int((_2939.x > 0.0f) ? (_2937 & 1023u) : ((_2937 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _2976;
                                            if (_2942 > _2944)
                                            {
                                                _2976 = int((_2939.y > 0.0f) ? ((_2937 >> 20u) & 1023u) : (_2938 & 1023u));
                                            }
                                            else
                                            {
                                                _2976 = int((_2939.z > 0.0f) ? ((_2938 >> 10u) & 1023u) : ((_2938 >> 20u) & 1023u));
                                            }
                                            _2977 = _2976;
                                        }
                                        _2980 = (_2977 == 1023) ? (-1) : _2977;
                                    }
                                    bool _2981 = _2980 >= 0;
                                    float _3322;
                                    if (_2981)
                                    {
                                        float3 _2985 = _518 - SourceLightRecord(_2559).xyz;
                                        uint _2995 = asuint(_37_m11.x) + (uint(_2980) * 96u);
                                        uint _2997 = (_2995 + 64u) >> 2u;
                                        uint _3000 = _2997 + 1u;
                                        uint _3003 = _2997 + 2u;
                                        uint _3006 = _2997 + 3u;
                                        float4 _3010 = asfloat(uint4(_40.Load<uint>(_2997 * 4 + 0), _40.Load<uint>(_3000 * 4 + 0), _40.Load<uint>(_3003 * 4 + 0), _40.Load<uint>(_3006 * 4 + 0)));
                                        uint _3018 = _2995 >> 2u;
                                        uint _3033 = (_2995 + 16u) >> 2u;
                                        uint _3048 = (_2995 + 32u) >> 2u;
                                        uint _3063 = (_2995 + 48u) >> 2u;
                                        float4 _3083 = mul(transpose(float4x4(asfloat(uint4(_40.Load<uint>(_3018 * 4 + 0), _40.Load<uint>((_3018 + 1u) * 4 + 0), _40.Load<uint>((_3018 + 2u) * 4 + 0), _40.Load<uint>((_3018 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_3033 * 4 + 0), _40.Load<uint>((_3033 + 1u) * 4 + 0), _40.Load<uint>((_3033 + 2u) * 4 + 0), _40.Load<uint>((_3033 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_3048 * 4 + 0), _40.Load<uint>((_3048 + 1u) * 4 + 0), _40.Load<uint>((_3048 + 2u) * 4 + 0), _40.Load<uint>((_3048 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_3063 * 4 + 0), _40.Load<uint>((_3063 + 1u) * 4 + 0), _40.Load<uint>((_3063 + 2u) * 4 + 0), _40.Load<uint>((_3063 + 3u) * 4 + 0))))), float4((_518 - ((_2985 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2985, _2985)))) * _3010.x)) + (_615 * (_3010.y * 5.0f)), 1.0f));
                                        float3 _3087 = _3083.xyz / _3083.w.xxx;
                                        uint _3089 = (_2995 + 80u) >> 2u;
                                        float4 _3102 = asfloat(uint4(_40.Load<uint>(_3089 * 4 + 0), _40.Load<uint>((_3089 + 1u) * 4 + 0), _40.Load<uint>((_3089 + 2u) * 4 + 0), _40.Load<uint>((_3089 + 3u) * 4 + 0)));
                                        float2 _3103 = _3087.xy;
                                        float2 _3105 = _3102.xy;
                                        float3 _3109 = _3087.xyz;
                                        bool3 _3110 = bool3(_3109.x <= 0.0f.xxx.x, _3109.y <= 0.0f.xxx.y, _3109.z <= 0.0f.xxx.z);
                                        bool3 _3111 = bool3(_3109.x >= 1.0f.xxx.x, _3109.y >= 1.0f.xxx.y, _3109.z >= 1.0f.xxx.z);
                                        float _3114 = _3087.z;
                                        float2 _3125 = ((_3103 * (_3102.zw - _3105)) + _3105).xy * _37_m10.zw;
                                        float2 _3127 = floor(_3125 + 0.5f.xx);
                                        float2 _3128 = _3125 - _3127;
                                        float _3129 = _3128.x;
                                        float _3130 = _3129 + 0.5f;
                                        float _3131 = _3130 * _3130;
                                        float _3134 = 1.0f - _3129;
                                        float _3135 = min(_3129, 0.0f);
                                        float _3138 = _3129 + 1.0f;
                                        float _3139 = max(_3129, 0.0f);
                                        float _3150 = _3128.y;
                                        float _3151 = _3150 + 0.5f;
                                        float _3152 = _3151 * _3151;
                                        float _3155 = 1.0f - _3150;
                                        float _3156 = min(_3150, 0.0f);
                                        float _3159 = _3150 + 1.0f;
                                        float _3160 = max(_3150, 0.0f);
                                        float3 _3172 = float3(0.1599999964237213134765625f * _3134, 0.1599999964237213134765625f * ((_3138 - (_3139 * _3139)) + 1.0f), _3131 * 0.07999999821186065673828125f);
                                        float3 _3173 = float3(0.1599999964237213134765625f * ((_3131 * 0.5f) - _3129), 0.1599999964237213134765625f * ((_3134 - (_3135 * _3135)) + 1.0f), 0.1599999964237213134765625f * _3138) + _3172;
                                        float3 _3175 = float3(0.1599999964237213134765625f * _3155, 0.1599999964237213134765625f * ((_3159 - (_3160 * _3160)) + 1.0f), _3152 * 0.07999999821186065673828125f);
                                        float3 _3176 = float3(0.1599999964237213134765625f * ((_3152 * 0.5f) - _3150), 0.1599999964237213134765625f * ((_3155 - (_3156 * _3156)) + 1.0f), 0.1599999964237213134765625f * _3159) + _3175;
                                        float3 _3182 = ((_3172 / _3173) + float3(-2.5f, -0.5f, 1.5f)) * _37_m10.xxx;
                                        float3 _3184 = ((_3175 / _3176) + float3(-2.5f, -0.5f, 1.5f)) * _37_m10.yyy;
                                        float2 _3186 = _3127 * _37_m10.xy;
                                        float _3187 = _3182.x;
                                        float _3188 = _3184.x;
                                        float _3191 = _3182.y;
                                        float _3194 = _3182.z;
                                        float _3197 = _3184.y;
                                        float _3204 = _3184.z;
                                        float _3211 = _3173.x;
                                        float _3212 = _3176.x;
                                        float _3214 = _3173.y;
                                        float _3216 = _3173.z;
                                        float _3218 = _3176.y;
                                        float _3222 = _3176.z;
                                        float _3280 = (((((((_3211 * _3212) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3187, _3188), _428).xy, _3114)) + ((_3214 * _3212) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3191, _3188), _428).xy, _3114))) + ((_3216 * _3212) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3194, _3188), _428).xy, _3114))) + ((_3211 * _3218) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3187, _3197), _428).xy, _3114))) + ((_3214 * _3218) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3191, _3197), _428).xy, _3114))) + ((_3216 * _3218) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3194, _3197), _428).xy, _3114))) + ((_3211 * _3222) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3187, _3204), _428).xy, _3114));
                                        float4 _3303 = asfloat(uint4(_40.Load<uint>(_2997 * 4 + 0), _40.Load<uint>(_3000 * 4 + 0), _40.Load<uint>(_3003 * 4 + 0), _40.Load<uint>(_3006 * 4 + 0)));
                                        float _3304 = _3303.w;
                                        float2 _3306 = min(_3103, 1.0f.xx - _3103);
                                        _3322 = _2981 ? lerp(1.0f, (any(bool3(_3110.x || _3111.x, _3110.y || _3111.y, _3110.z || _3111.z)) || ((asuint(_3114) & 2147483647u) > 2139095040u)) ? 1.0f : ((_3280 + ((_3214 * _3222) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3191, _3204), _428).xy, _3114))) + ((_3216 * _3222) * _38.SampleCmpLevelZero(_26, float3(_3186 + float2(_3194, _3204), _428).xy, _3114))), _2930 ? min(_3304, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_3303.z - _3083.w) * 0.25f, min(_3306.x, _3306.y)))) : _3304) : 1.0f;
                                    }
                                    else
                                    {
                                        _3322 = clamp(dot(_525, _2765) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _3323 = _3322;
                                }
                                else
                                {
                                    _3323 = 1.0f;
                                }
                                float _3403;
                                float3 _3404;
                                float _3405;
                                float3 _3406;
                                float3 _3407;
                                float _3408;
                                float _3409;
                                [branch]
                                if (_2675 == 0u)
                                {
                                    float3 _3329 = SourceLightRecord(_2556).xyz * _2903;
                                    float3 _3342 = _2241.xyz;
                                    _3403 = _2903;
                                    _3404 = (SourceLightRecord(_2556).xyz * ((1.0f - SourceLightRecord(_2568).y) + ((1.0f / max(1.0f, max(max(_3329.x, _3329.y), _3329.z) * lerp(0.75f, 0.5f, _2399))) * SourceLightRecord(_2568).y))) * lerp(0.25f * SourceLightRecord(_2568).x, 1.0f, clamp(_2923 + 0.5f, 0.0f, 1.0f));
                                    _3405 = _2924;
                                    _3406 = _3342;
                                    _3407 = _3342;
                                    _3408 = 1.0f;
                                    _3409 = 0.0f;
                                }
                                else
                                {
                                    float _3397;
                                    float _3398;
                                    float3 _3399;
                                    float3 _3400;
                                    float _3401;
                                    float _3402;
                                    if (_2675 == 3u)
                                    {
                                        _3397 = _2903 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_2568).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_2568).x), _2365) * _3323);
                                        _3398 = clamp(dot(_2026, -normalize(cross(_627, cross(_627, _2765)))), 0.0f, 1.0f);
                                        _3399 = lerp(0.5f.xxx, _2033, SourceLightRecord(_2568).y.xxx);
                                        _3400 = 0.0f.xxx;
                                        _3401 = 1.0f;
                                        _3402 = 0.0f;
                                    }
                                    else
                                    {
                                        bool _3367 = _2675 == 1u;
                                        float _3391;
                                        float3 _3392;
                                        float _3393;
                                        float _3394;
                                        if (_3367)
                                        {
                                            _3391 = clamp(clamp(_2923 + SourceLightRecord(_2568).x, -1.0f, 1.0f), 0.0f, 1.0f) * _3323;
                                            _3392 = _2037 * SourceLightRecord(_2568).y;
                                            _3393 = 1.0f;
                                            _3394 = 0.0f;
                                        }
                                        else
                                        {
                                            bool _3377 = _2675 == 2u;
                                            float _3389;
                                            if (_3377)
                                            {
                                                _3389 = smoothstep(SourceLightRecord(_2568).x + 0.0500000007450580596923828125f, SourceLightRecord(_2568).x - 0.0500000007450580596923828125f, _2027) * ((1.0f - SourceLightRecord(_2568).z) + (step(0.5f, _2030) * SourceLightRecord(_2568).z));
                                            }
                                            else
                                            {
                                                _3389 = 1.0f;
                                            }
                                            _3391 = _2924;
                                            _3392 = 0.0f.xxx;
                                            _3393 = _3389;
                                            _3394 = _3377 ? SourceLightRecord(_2568).y : 0.0f;
                                        }
                                        bool3 _3395 = _3367.xxx;
                                        _3397 = _2903;
                                        _3398 = _3391;
                                        _3399 = float3(_3395.x ? _2033.x : 0.0f.xxx.x, _3395.y ? _2033.y : 0.0f.xxx.y, _3395.z ? _2033.z : 0.0f.xxx.z);
                                        _3400 = _3392;
                                        _3401 = _3393;
                                        _3402 = _3394;
                                    }
                                    _3403 = _3397;
                                    _3404 = SourceLightRecord(_2556).xyz;
                                    _3405 = _3398;
                                    _3406 = _3399;
                                    _3407 = _3400;
                                    _3408 = _3401;
                                    _3409 = _3402;
                                }
                                float3 _3437;
                                [branch]
                                if (_2675 != 3u)
                                {
                                    float _3414 = lerp(_2039, 0.00999999977648258209228515625f, _3409);
                                    float _3417 = dot(_1890, normalize(_2765 + _467));
                                    float _3418 = _3414 * _3414;
                                    float _3422 = (((_3417 * _3418) - _3417) * _3417) + 1.0f;
                                    float _3423 = _3422 * _3422;
                                    _3437 = ((_2300 * clamp((((_3418 != _3423) ? (_3418 / _3423) : 1.0f) * (0.5f / ((_2277 + (_3414 * _2279)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * _3408) * SourceLightRecord(_2577).z;
                                }
                                else
                                {
                                    _3437 = 0.0f.xxx;
                                }
                                float3 _3440 = _3404 * _3403;
                                _3447 = _2517 + (((_3440 * lerp(_3407, _3406, _3405.xxx)) * _2315) + ((_3440 * _3437) * _3405));
                            }
                            else
                            {
                                _3447 = _2517;
                            }
                            _3448 = _3447;
                            break;
                        } while(false);
                        _3449 = _3448;
                        break;
                    } while(false);
                    _3450 = _3449;
                }
                else
                {
                    _3450 = _2517;
                }
                _3451 = _3450;
                break;
            } while(false);
            _2543 = _3451;
        }
    }
    float3 _3491;
    [branch]
    if (_50_m12 > 0.5f)
    {
        _3491 = lerp(lerp(0.5f.xxx, lerp(dot(_2516, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2516, _50_m14.xxx), _50_m15.xxx) * _50_m13, _50_m26.xyz, _50_m26.w.xxx) + ((_50_m27.xyz * smoothstep(1.0f - _50_m16, 1.0f, 1.0f - clamp(_2363, 0.0f, 1.0f))) * _50_m17);
    }
    else
    {
        _3491 = _2516;
    }
    float4 _3498 = float4(_3491 * _19_m20.y, _514);
    _3498.w = (_50_m8 == 1.0f) ? _514 : 1.0f;
    float4 _3885;
    [branch]
    if (_19_m94.w < 0.5f)
    {
        float _3522 = _659 * _19_m46.w;
        float _3527 = max(0.00999999977648258209228515625f, _3522 + _19_m47.w);
        float3 _3541 = exp(_19_m45.xyz * ((-max(0.0f, (_468 * _19_m44.w) - _19_m43.w)) * (((1.0f - exp(-_3527)) / _3527) * exp(_3522 + _19_m48.w))));
        float _3544 = dot(_2455, _19_m44.xyz);
        float _3550 = _19_m45.w * _19_m45.w;
        float _3554 = (1.0f + _3550) - ((2.0f * _19_m45.w) * _3544);
        float3 _3877;
        float _3878;
        if (_19_m55.z > 0.0f)
        {
            uint3 _3599 = (uint3(int3(_2106, _2107, int(_19_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _3600 = _3599.y;
            uint _3601 = _3599.z;
            uint _3604 = _3599.x + (_3600 * _3601);
            uint _3606 = _3600 + (_3601 * _3604);
            uint _3608 = _3601 + (_3604 * _3606);
            uint _3610 = _3604 + (_3606 * _3608);
            float _3635 = dot(_2455, -_17_m0[2].xyz);
            float3 _3642 = _518 - _17_m11.xyz;
            float _3644 = (_19_m55.w * ((_3635 > 5.9604644775390625e-08f) ? (1.0f / _3635) : 0.0f)) * (1.0f / _468);
            float _3645 = _3642.y;
            float _3646 = _3644 * _3645;
            float _3648 = _17_m11.y + _3646;
            float _3649 = _3645 - _3646;
            float _3651 = (1.0f - _3644) * _468;
            float _3665 = max(-127.0f, _19_m49.z * _3649);
            float _3689 = max(-127.0f, _19_m52.x * _3649);
            float _3700 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_3648 - _19_m49.x)))) * ((abs(_3665) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3665)) / _3665) : (0.693147182464599609375f - (0.2402265071868896484375f * _3665)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_3648 - _19_m52.z)))) * ((abs(_3689) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3689)) / _3689) : (0.693147182464599609375f - (0.2402265071868896484375f * _3689))));
            float _3722 = clamp((_468 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _3725 = clamp((max(clamp(exp2(-(_3700 * _3651)), 0.0f, 1.0f), _19_m51.w) + clamp((_468 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _3722, 0.0f, 1.0f);
            float4 _3765 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _68.SampleLevel(_24, float3((_2491 + ((((float3(uint3(_3610, _3606 + (_3608 * _3610), _433) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _19_m59.w).xy) * _19_m57.xy, (log2((_448 * _19_m56.x) + _19_m56.y) * _19_m56.z) / _19_m55.z), 0.0f), clamp((_448 - _19_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _3877 = _3765.xyz + (((_19_m51.xyz * (1.0f - _3725)) + (((_19_m54.xyz * pow(clamp(dot(_467, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_3700 * max(_3651 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3722))) * _3765.w);
            _3878 = _3765.w * _3725;
        }
        else
        {
            float3 _3771 = _518 - _17_m11.xyz;
            float _3773 = _3771.y;
            float _3787 = max(-127.0f, _19_m49.z * _3773);
            float _3811 = max(-127.0f, _19_m52.x * _3773);
            float _3822 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_17_m11.y - _19_m49.x)))) * ((abs(_3787) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3787)) / _3787) : (0.693147182464599609375f - (0.2402265071868896484375f * _3787)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_17_m11.y - _19_m52.z)))) * ((abs(_3811) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3811)) / _3811) : (0.693147182464599609375f - (0.2402265071868896484375f * _3811))));
            float _3844 = clamp((_468 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _3847 = clamp((max(clamp(exp2(-(_3822 * _468)), 0.0f, 1.0f), _19_m51.w) + clamp((_468 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _3844, 0.0f, 1.0f);
            _3877 = (_19_m51.xyz * (1.0f - _3847)) + (((_19_m54.xyz * pow(clamp(dot(_467, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_3822 * max(_468 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3844));
            _3878 = _3847;
        }
        float3 _3883 = (_3498.xyz * (_3541 * _3878)) + ((((clamp(((_19_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_3544 * _3544)))) + _19_m48.xyz) + (_19_m47.xyz * ((1.0f - _3550) / max((12.56637096405029296875f * _3554) * sqrt(_3554), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _3541)) * _3878) + _3877);
        _3885 = float4(_3883.x, _3883.y, _3883.z, _3498.w);
    }
    else
    {
        _3885 = _3498;
    }
    _14 = _3885;
    _15 = _2069;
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
    _10 = input.custom[5].xyz;
    _12 = 0u;
    frag_main();
    return _14;
}
