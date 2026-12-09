#define _31 DataBinding0_17
#define _40 DataBinding0_53
#define _38 SourceSceneTexture(8u)
#define _41 SourceSceneTexture(1u)
#define _51 TextureBinding1_3
#define _52 TextureBinding1_1
#define _53 TextureBinding0_46
#define _54 TextureBinding0_43
#define _55 TextureBinding0_41
#define _56 TextureBinding1_5
#define _57 TextureBinding1_2
#define _58 TextureBinding1_4
#define _60 TextureBinding0_47
#define _61 TextureBinding0_29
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

static float _413;
static float3 _414;
static float _416;
static uint _417;

static const int2 _370[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _371[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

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
static const _21 _22_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000031u)), float4(asfloat(0x0007ff8au), asfloat(0x0007f9f3u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000005u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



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
static const float _50_m7 = asfloat(0x00000000u);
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
static const float _50_m18 = asfloat(0x3f000000u);
static const float _50_m19 = asfloat(0x3f800000u);
static const float _50_m20 = asfloat(0x00000000u);
static const float _50_m21 = asfloat(0x00000000u);
static const float _50_m22 = asfloat(0x00000000u);
static const float _50_m23 = asfloat(0x00000000u);
static const float4 _50_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _50_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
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

// Captured constant buffer _62_63 (2560 bytes).
static const float4 _63_m0[32] = {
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
static const float4x4 _63_m1[32] = {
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










Texture3D<float4> _66 : register(t38, space0);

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
    float _432 = 1.0f / gl_FragCoord.w;
    float3 _447 = lerp(-_4, float3(_17_m0[2u].x, _17_m0[2u].y, _17_m0[2u].z), _19_m4.w.xxx);
    float _448 = dot(_447, _447);
    float _450 = rsqrt(max(_448, 9.9999999392252902907785028219223e-09f));
    float3 _451 = _447 * _450;
    float _452 = _448 * _450;
    uint _455 = asuint(_22_m0_Element0._m2.x);
    bool _460 = (asuint(_22_m0_Element0._m1.w) & 16u) != 0u;
    float4 _473;
    float4 _474;
    if (_460)
    {
        _473 = _31.Load<float4>((_455 + 2u) * 16 + 0);
        _474 = _31.Load<float4>(_455 * 16 + 0);
    }
    else
    {
        _473 = _22_m0_Element0._m0[2];
        _474 = _22_m0_Element0._m0[0];
    }
    float4 _480 = _56.SampleBias(_25, _3, _19_m16);
    float3 _485 = _480.xyz * _50_m24.xyz;
    float4 _489 = _57.SampleBias(_25, _3, _19_m16);
    float _490 = _489.x;
    float _492 = _489.z;
    float _494 = 1.0f - _489.w;
    float _498 = _480.w * _50_m24.w;
    float3 _502 = _4 + _17_m11.xyz;
    float3 _506 = _502 - float3(_474.w, _416, _473.w);
    _506.y = 6.103515625e-05f;
    float3 _509 = normalize(_506);
    float4 _522 = _58.SampleBias(_25, _3, _19_m16);
    _522.w = _522.w * _522.x;
    float2 _531 = (_522.wy * 2.0f) - 1.0f.xx;
    float3 _532 = float3(_531.x, _531.y, _414.z);
    float2 _533 = _531.xy;
    _532.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_533, _533), 0.0f, 1.0f)));
    float2 _541 = _532.xy * _50_m3;
    float3 _547 = _485 * _50_m18;
    float3 _551 = lerp(dot(_547, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _547, _50_m19.xxx);
    float3 _552 = mul(float3(_541.x, _541.y, _532.z), float3x3(_6.xyz * 1.0f, (cross(_5, _6.xyz) * _6.w) * 1.0f, _5 * 1.0f));
    float _561 = gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _50_m5));
    float3 _562 = (_552 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_552, _552)))) * _561;
    float3 _563 = normalize(_5) * _561;
    uint2 _565 = uint2(gl_FragCoord.xy);
    float3 _575 = mul(float3x3(_17_m1[0].xyz, _17_m1[1].xyz, _17_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    uint _584 = asuint((_19_m92.x > 0.5f) ? _19_m92.y : _22_m0_Element0._m7.x);
    float4 _597 = float4(float(_584 & 255u), float((_584 >> 8u) & 255u), float((_584 >> 16u) & 255u), float((_584 >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _598 = _597.x;
    float _601 = _597.w;
    float _607 = _502.y;
    float _610 = smoothstep(-0.20000000298023223876953125f, 0.1500000059604644775390625f, lerp(_22_m0_Element0._m7.y, _19_m92.w, _19_m92.x) - _607) * _597.y;
    float _611 = max(_597.z, _610);
    float _620 = lerp(_19_m22.x, 1.0f, _19_m94.w) * _19_m20.x;
    float4 _1115;
    float3 _1116;
    float3 _1117;
    float _1118;
    if (_19_m83.y < 0.5f)
    {
        float3 _635 = _502 - (_19_m108.xyz + (_575 * (-_19_m110.w)));
        float _650 = max(min(max((max(abs(_635.x), abs(_635.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_635.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _952;
        float4 _953;
        float4 _954;
        float _955;
        float _956;
        if ((_19_m108.w != 0.0f) && (_650 < 1.0f))
        {
            float3 _663 = _502 - (_19_m108.xyz + (_575 * (-_19_m110.y)));
            float _677 = max(clamp((max(abs(_663.x), abs(_663.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_663.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _753;
            float4 _754;
            float4 _755;
            float4 _756;
            if (_677 < 1.0f)
            {
                float3 _686 = ((_502 * 2.0f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _688 = _686 - floor(_686);
                float4 _692 = _43.SampleLevel(_25, _688, 0.0f);
                float _693 = 1.0f - _677;
                float _697 = _19_m109.y * 0.5f;
                float _702 = _688.x;
                float _703 = clamp(_688.y, _697, 1.0f - _697) * 0.3333333432674407958984375f;
                float _704 = _688.z;
                float4 _707 = _44.SampleLevel(_24, float3(_702, _703, _704), 0.0f);
                float _723 = _692.x;
                float _733 = _692.y;
                float _743 = _692.z;
                _753 = _650 + (_707.w * _693);
                _754 = float4(((_44.SampleLevel(_24, float3(_702, _703 + 0.666666686534881591796875f, _704), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _743, _743) * _693;
                _755 = float4(((_44.SampleLevel(_24, float3(_702, _703 + 0.3333333432674407958984375f, _704), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _733, _733) * _693;
                _756 = float4(((_707.xyz * 4.0f) - 2.0f.xxx) * _723, _723) * _693;
            }
            else
            {
                _753 = _650;
                _754 = 0.0f.xxxx;
                _755 = 0.0f.xxxx;
                _756 = 0.0f.xxxx;
            }
            float3 _762 = _502 - (_19_m108.xyz + (_575 * (-_19_m110.z)));
            float _776 = max(clamp((max(abs(_762.x), abs(_762.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_762.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _856;
            float4 _857;
            float4 _858;
            float4 _859;
            if (_776 < 1.0f)
            {
                float3 _785 = ((_502 * 0.5f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _787 = _785 - floor(_785);
                float4 _791 = _45.SampleLevel(_25, _787, 0.0f);
                float _793 = _677 * (1.0f - _776);
                float _797 = _19_m109.y * 0.5f;
                float _802 = _787.x;
                float _803 = clamp(_787.y, _797, 1.0f - _797) * 0.3333333432674407958984375f;
                float _804 = _787.z;
                float4 _807 = _46.SampleLevel(_24, float3(_802, _803, _804), 0.0f);
                float _823 = _791.x;
                float _834 = _791.y;
                float _845 = _791.z;
                _856 = _753 + (_807.w * _793);
                _857 = _754 + (float4(((_46.SampleLevel(_24, float3(_802, _803 + 0.666666686534881591796875f, _804), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _845, _845) * _793);
                _858 = _755 + (float4(((_46.SampleLevel(_24, float3(_802, _803 + 0.3333333432674407958984375f, _804), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _834, _834) * _793);
                _859 = _756 + (float4(((_807.xyz * 4.0f) - 2.0f.xxx) * _823, _823) * _793);
            }
            else
            {
                _856 = _753;
                _857 = _754;
                _858 = _755;
                _859 = _756;
            }
            float4 _942;
            float4 _943;
            float4 _944;
            float _945;
            if (_776 > 0.0f)
            {
                float3 _868 = ((_502 * 0.125f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _871 = _19_m109.xyz * 0.5f;
                float3 _873 = clamp(_868 - floor(_868), _871, 1.0f.xxx - _871);
                float4 _877 = _47.SampleLevel(_25, _873, 0.0f);
                float _879 = _776 * (1.0f - _650);
                float _883 = _19_m109.y * 0.5f;
                float _888 = _873.x;
                float _889 = clamp(_873.y, _883, 1.0f - _883) * 0.3333333432674407958984375f;
                float _890 = _873.z;
                float4 _893 = _48.SampleLevel(_24, float3(_888, _889, _890), 0.0f);
                float _909 = _877.x;
                float _920 = _877.y;
                float _931 = _877.z;
                _942 = _857 + (float4(((_48.SampleLevel(_24, float3(_888, _889 + 0.666666686534881591796875f, _890), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _931, _931) * _879);
                _943 = _858 + (float4(((_48.SampleLevel(_24, float3(_888, _889 + 0.3333333432674407958984375f, _890), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _920, _920) * _879);
                _944 = _859 + (float4(((_893.xyz * 4.0f) - 2.0f.xxx) * _909, _909) * _879);
                _945 = _856 + (_893.w * _879);
            }
            else
            {
                _942 = _857;
                _943 = _858;
                _944 = _859;
                _945 = _856;
            }
            float _948 = clamp((_945 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _952 = _942;
            _953 = _943;
            _954 = _944;
            _955 = _948 - _650;
            _956 = (_948 + _650) * 0.5f;
        }
        else
        {
            _952 = 0.0f.xxxx;
            _953 = 0.0f.xxxx;
            _954 = 0.0f.xxxx;
            _955 = 0.0f;
            _956 = 1.0f;
        }
        float4 _976 = _954 + float4(_19_m111.x * _956, (_19_m111.y * _956) + ((_19_m111.w * _955) * 0.5f), _19_m111.z * _956, (_19_m111.w * _956) + ((_19_m111.y * _955) * 0.375f));
        float4 _996 = _953 + float4(_19_m112.x * _956, (_19_m112.y * _956) + ((_19_m112.w * _955) * 0.5f), _19_m112.z * _956, (_19_m112.w * _956) + ((_19_m112.y * _955) * 0.375f));
        float4 _1016 = _952 + float4(_19_m113.x * _956, (_19_m113.y * _956) + ((_19_m113.w * _955) * 0.5f), _19_m113.z * _956, (_19_m113.w * _956) + ((_19_m113.y * _955) * 0.375f));
        float4 _1020 = float4(_562, 1.0f);
        float3 _1026 = max(float3(dot(_976, _1020), dot(_996, _1020), dot(_1016, _1020)), 0.0f.xxx) * _620;
        float3 _1034 = ((_976.xyz * 0.2125999927520751953125f) + (_996.xyz * 0.715200006961822509765625f)) + (_1016.xyz * 0.072200000286102294921875f);
        float3 _1038 = _1034 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1034, _1034)));
        float _1040 = abs(_1038.y);
        float3 _1041 = _1038;
        _1041.y = _1040;
        float4 _1042 = float4(_1041.x, _1041.y, _1041.z, 0.0f.xxxx.w);
        _1042.w = 1.0f;
        float4 _1046 = float4(_1038.x, _1040, _1038.z, 1.0f);
        float3 _1051 = max(float3(dot(_976, _1046), dot(_996, _1046), dot(_1016, _1046)), 0.0f.xxx);
        float _1059 = _1026.z;
        float _1060 = _1026.y;
        float4 _1065 = lerp(float4(_1059, _1060, -1.0f, 0.666666686534881591796875f), float4(_1060, _1059, 0.0f, -0.3333333432674407958984375f), step(_1059, _1060).xxxx);
        float _1066 = _1026.x;
        float _1067 = _1065.x;
        float4 _1075 = lerp(float4(_1067, _1065.yw, _1066), float4(_1066, _1065.yz, _1067), step(_1067, _1066).xxxx);
        float _1076 = _1075.x;
        float _1077 = _1075.w;
        float _1078 = _1075.y;
        float _1080 = _1076 - min(_1077, _1078);
        float _1090 = frac(abs(_1075.z + ((_1077 - _1078) / ((6.0f * _1080) + 9.9999997473787516355514526367188e-05f))));
        float _1097 = min(_1080 / (_1076 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_1090 - 0.5f))) * clamp(_1076, 0.0f, 1.0f));
        float _1099 = 2.0f / (2.0f - _1097);
        _1115 = _1042;
        _1116 = _1026;
        _1117 = lerp(1.0f.xxx, clamp(abs((frac(float3(_1090, _1097, _1099).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _1097.xxx) * _1099;
        _1118 = max(max(max(_1051.x, _1051.y), _1051.z), 0.0f) * _620;
    }
    else
    {
        _1115 = 0.0f.xxxx;
        _1116 = 1.0f.xxx;
        _1117 = _19_m84.xyz;
        _1118 = _620;
    }
    float3 _1838;
    float _1839;
    float _1840;
    float _1841;
    float _1842;
    float3 _1843;
    float3 _1844;
    [branch]
    if ((clamp(_598 + _611, 0.0f, 1.0f) - _50_m20) > 0.00999999977648258209228515625f)
    {
        float _1146 = 1.0f - _490;
        float _1149 = smoothstep(0.3499999940395355224609375f, 0.100000001490116119384765625f, dot(_485 * _1146, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)));
        bool3 _1152 = _460.xxx;
        float3 _1154 = _10.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1158 = float3(_1152.x ? _1154.x : _10.x, _1152.y ? _1154.y : _10.y, _1152.z ? _1154.z : _10.z) * _19_m92.z;
        float3 _1160 = float3(_1152.x ? _9.xzy.x : _9.x, _1152.y ? _9.xzy.y : _9.y, _1152.z ? _9.xzy.z : _9.z);
        float3 _1162 = abs(_1160) - 0.20000000298023223876953125f.xxx;
        float3 _1165 = max((_1162 * _1162) * _1162, 6.103515625e-05f.xxx);
        float3 _1168 = _1165 / dot(_1165, 1.0f.xxx).xxx;
        float2 _1176 = _1158.xy;
        float2 _1181 = _1158.zy;
        float4 _1191 = ((_53.SampleBias(_25, _1158.xz, _19_m16) * _1168.y) + (_53.SampleBias(_25, _1176, _19_m16) * _1168.z)) + (_53.SampleBias(_25, _1181, _19_m16) * _1168.x);
        float _1192 = _1191.w;
        float _1194 = 1.10000002384185791015625f - _1192;
        float _1203 = max(smoothstep(0.800000011920928955078125f - _1192, _1194, clamp((_598 * _1146) + (_562.y * 0.20000000298023223876953125f), 0.0f, 1.0f)), smoothstep(0.449999988079071044921875f - _1192, _1194, clamp(_610 * _1146, 0.0f, 1.0f)));
        float _1210 = smoothstep(0.5f, 0.75f, _490);
        float _1212 = smoothstep(0.800000011920928955078125f, 0.60000002384185791015625f, _494) * _1149;
        float _1215 = clamp(_1212 + _1210, 0.0f, 1.0f) * max(_598, _611);
        bool _1219 = !((step(_598, 0.00999999977648258209228515625f) * step(0.00999999977648258209228515625f, _611)) != 0.0f);
        bool2 _1220 = _1219.xx;
        float2 _1222 = (1.0f - _611).xx;
        float2 _1223 = float2(_1220.x ? float2(3.0f, 4.345600128173828125f).x : _1222.x, _1220.y ? float2(3.0f, 4.345600128173828125f).y : _1222.y);
        float _1224 = 1.0f - _1215;
        float _1227 = _1219 ? _19_m10.x : 1.0f;
        float _1229 = _1227 * _1223.x;
        float _1231 = _1227 * _1223.y;
        float3 _1232 = _1158 * 20.0f;
        float3 _1233 = _1158 * 34.345600128173828125f;
        float3 _1235 = pow(max(_1162, 0.0f.xxx), 10.0f.xxx);
        float3 _1239 = _1235 / max(dot(_1235, 1.0f.xxx), 6.103515625e-05f).xxx;
        float _1241 = _1239.y;
        float2 _1242 = _1232.xz * 1.0f;
        float2 _1243 = floor(_1242);
        float2 _1246 = frac(_1243 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1250 = _1246 + dot(_1246, _1246 + 34.345001220703125f.xx).xx;
        float _1251 = _1250.x;
        float _1252 = _1250.y;
        float2 _1256 = frac(float2(_1251 * _1252, _1251 + _1252));
        float2 _1259 = frac((_1243 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1263 = _1259 + dot(_1259, _1259 + 34.345001220703125f.xx).xx;
        float _1264 = _1263.x;
        float _1265 = _1263.y;
        float2 _1269 = frac(float2(_1264 * _1265, _1264 + _1265));
        float _1275 = _1256.x;
        float _1277 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1275);
        float2 _1278 = ((_1242 - _1243) + ((((_1269 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1281 = _1278.y;
        float2 _1285 = float2(_1278.x * 1.25f, _1281 * ((_1281 < 0.0f) ? 1.25f : 0.75f));
        float _1288 = _1229 + _1275;
        float _1292 = _1219 ? frac(_1288) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1288, 0.0f, 1.0f));
        float _1304 = _1256.y;
        float _1307 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1292) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1292)) * step(0.001000000047497451305389404296875f, smoothstep(_1277, 0.0f, length(_1285)))) * step(_1224, _1304 - 0.100000001490116119384765625f);
        float _1310 = _1307 * _1241;
        float _1318 = _1239.z;
        float2 _1319 = _1232.xy * 1.0f;
        float2 _1320 = floor(_1319);
        float2 _1323 = frac(_1320 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1327 = _1323 + dot(_1323, _1323 + 34.345001220703125f.xx).xx;
        float _1328 = _1327.x;
        float _1329 = _1327.y;
        float2 _1333 = frac(float2(_1328 * _1329, _1328 + _1329));
        float2 _1336 = frac((_1320 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1340 = _1336 + dot(_1336, _1336 + 34.345001220703125f.xx).xx;
        float _1341 = _1340.x;
        float _1342 = _1340.y;
        float2 _1346 = frac(float2(_1341 * _1342, _1341 + _1342));
        float _1352 = _1333.x;
        float _1354 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1352);
        float2 _1355 = ((_1319 - _1320) + ((((_1346 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1358 = _1355.y;
        float2 _1362 = float2(_1355.x * 1.25f, _1358 * ((_1358 < 0.0f) ? 1.25f : 0.75f));
        float _1365 = _1229 + _1352;
        float _1369 = _1219 ? frac(_1365) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1365, 0.0f, 1.0f));
        float _1381 = _1333.y;
        float _1384 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1369) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1369)) * step(0.001000000047497451305389404296875f, smoothstep(_1354, 0.0f, length(_1362)))) * step(_1224, _1381 - 0.100000001490116119384765625f);
        float _1387 = _1384 * _1318;
        float _1395 = _1239.x;
        float2 _1396 = _1232.zy * 1.0f;
        float2 _1397 = floor(_1396);
        float2 _1400 = frac(_1397 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1404 = _1400 + dot(_1400, _1400 + 34.345001220703125f.xx).xx;
        float _1405 = _1404.x;
        float _1406 = _1404.y;
        float2 _1410 = frac(float2(_1405 * _1406, _1405 + _1406));
        float2 _1413 = frac((_1397 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1417 = _1413 + dot(_1413, _1413 + 34.345001220703125f.xx).xx;
        float _1418 = _1417.x;
        float _1419 = _1417.y;
        float2 _1423 = frac(float2(_1418 * _1419, _1418 + _1419));
        float _1429 = _1410.x;
        float _1431 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1429);
        float2 _1432 = ((_1396 - _1397) + ((((_1423 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1435 = _1432.y;
        float2 _1439 = float2(_1432.x * 1.25f, _1435 * ((_1435 < 0.0f) ? 1.25f : 0.75f));
        float _1442 = _1229 + _1429;
        float _1446 = _1219 ? frac(_1442) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1442, 0.0f, 1.0f));
        float _1458 = _1410.y;
        float _1461 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1446) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1446)) * step(0.001000000047497451305389404296875f, smoothstep(_1431, 0.0f, length(_1439)))) * step(_1224, _1458 - 0.100000001490116119384765625f);
        float _1464 = _1461 * _1395;
        float2 _1477 = (float4(((clamp(_1285 / _1277.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1269.x)) * _1307) * _1241, _1310, _1304).xy + float4(((clamp(_1362 / _1354.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1346.x)) * _1384) * _1318, _1387, _1381).xy) + float4(((clamp(_1439 / _1431.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1423.x)) * _1461) * _1395, _1464, _1458).xy;
        float _1479 = max(_1464, max(_1310, _1387));
        float4 _1482 = float4(_1477, _1479, 0.0f);
        float2 _1484 = _1233.xz * 1.0f;
        float2 _1485 = floor(_1484);
        float2 _1488 = frac(_1485 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1492 = _1488 + dot(_1488, _1488 + 34.345001220703125f.xx).xx;
        float _1493 = _1492.x;
        float _1494 = _1492.y;
        float2 _1498 = frac(float2(_1493 * _1494, _1493 + _1494));
        float2 _1501 = frac((_1485 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1505 = _1501 + dot(_1501, _1501 + 34.345001220703125f.xx).xx;
        float _1506 = _1505.x;
        float _1507 = _1505.y;
        float2 _1511 = frac(float2(_1506 * _1507, _1506 + _1507));
        float _1517 = _1498.x;
        float _1519 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1517);
        float2 _1520 = ((_1484 - _1485) + ((((_1511 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1523 = _1520.y;
        float2 _1527 = float2(_1520.x * 1.25f, _1523 * ((_1523 < 0.0f) ? 1.25f : 0.75f));
        float _1530 = _1231 + _1517;
        float _1534 = _1219 ? frac(_1530) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1530, 0.0f, 1.0f));
        float _1546 = _1498.y;
        float _1549 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1534) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1534)) * step(0.001000000047497451305389404296875f, smoothstep(_1519, 0.0f, length(_1527)))) * step(_1224, _1546 - 0.100000001490116119384765625f);
        float _1552 = _1549 * _1241;
        float2 _1557 = _1233.xy * 1.0f;
        float2 _1558 = floor(_1557);
        float2 _1561 = frac(_1558 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1565 = _1561 + dot(_1561, _1561 + 34.345001220703125f.xx).xx;
        float _1566 = _1565.x;
        float _1567 = _1565.y;
        float2 _1571 = frac(float2(_1566 * _1567, _1566 + _1567));
        float2 _1574 = frac((_1558 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1578 = _1574 + dot(_1574, _1574 + 34.345001220703125f.xx).xx;
        float _1579 = _1578.x;
        float _1580 = _1578.y;
        float2 _1584 = frac(float2(_1579 * _1580, _1579 + _1580));
        float _1590 = _1571.x;
        float _1592 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1590);
        float2 _1593 = ((_1557 - _1558) + ((((_1584 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1596 = _1593.y;
        float2 _1600 = float2(_1593.x * 1.25f, _1596 * ((_1596 < 0.0f) ? 1.25f : 0.75f));
        float _1603 = _1231 + _1590;
        float _1607 = _1219 ? frac(_1603) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1603, 0.0f, 1.0f));
        float _1619 = _1571.y;
        float _1622 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1607) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1607)) * step(0.001000000047497451305389404296875f, smoothstep(_1592, 0.0f, length(_1600)))) * step(_1224, _1619 - 0.100000001490116119384765625f);
        float _1625 = _1622 * _1318;
        float2 _1630 = _1233.zy * 1.0f;
        float2 _1631 = floor(_1630);
        float2 _1634 = frac(_1631 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1638 = _1634 + dot(_1634, _1634 + 34.345001220703125f.xx).xx;
        float _1639 = _1638.x;
        float _1640 = _1638.y;
        float2 _1644 = frac(float2(_1639 * _1640, _1639 + _1640));
        float2 _1647 = frac((_1631 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1651 = _1647 + dot(_1647, _1647 + 34.345001220703125f.xx).xx;
        float _1652 = _1651.x;
        float _1653 = _1651.y;
        float2 _1657 = frac(float2(_1652 * _1653, _1652 + _1653));
        float _1663 = _1644.x;
        float _1665 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1663);
        float2 _1666 = ((_1630 - _1631) + ((((_1657 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1669 = _1666.y;
        float2 _1673 = float2(_1666.x * 1.25f, _1669 * ((_1669 < 0.0f) ? 1.25f : 0.75f));
        float _1676 = _1231 + _1663;
        float _1680 = _1219 ? frac(_1676) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1676, 0.0f, 1.0f));
        float _1692 = _1644.y;
        float _1695 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1680) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1680)) * step(0.001000000047497451305389404296875f, smoothstep(_1665, 0.0f, length(_1673)))) * step(_1224, _1692 - 0.100000001490116119384765625f);
        float _1698 = _1695 * _1395;
        float2 _1706 = (float4(((clamp(_1527 / _1519.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1511.x)) * _1549) * _1241, _1552, _1546).xy + float4(((clamp(_1600 / _1592.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1584.x)) * _1622) * _1318, _1625, _1619).xy) + float4(((clamp(_1673 / _1665.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1657.x)) * _1695) * _1395, _1698, _1692).xy;
        float4 _1711 = float4(_1706, max(_1698, max(_1552, _1625)), 0.0f);
        float _1713 = step(max(float2(_1277 * _1307, _416) * _1241, max(float2(_1354 * _1384, _416) * _1318, float2(_1431 * _1461, _416) * _1395)).x, 0.00999999977648258209228515625f);
        float2 _1717 = _1482.xy + (_1711.xy * _1713);
        float3 _1726 = float3((_1191.xy * 2.0f) - 1.0f.xx, 0.0f) + float3(_1717.x, _1717.y, 0.0f.xxx.z);
        float2 _1730 = float2(0.0f, (_19_m10.x * _19_m92.z) * 0.75f);
        float3 _1733 = float3(_1160.x, 0.0f, _1160.z);
        float3 _1739 = abs(_1733 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1733, _1733)))) - 0.20000000298023223876953125f.xxx;
        float3 _1742 = max((_1739 * _1739) * _1739, 6.103515625e-05f.xxx);
        float3 _1745 = _1742 / dot(_1742, 1.0f.xxx).xxx;
        float _1764 = _1745.z;
        float _1766 = _1745.x;
        float4 _1768 = (_54.SampleBias(_25, _1176, _19_m16) * _1764) + (_54.SampleBias(_25, _1181, _19_m16) * _1766);
        float2 _1780 = _1726.xy + ((((_1768.xy * 2.0f) - 1.0f.xx) * ((_54.SampleBias(_25, _1176 + _1730, _19_m16).w * _1764) + (_54.SampleBias(_25, _1181 + _1730, _19_m16).w * _1766))) * _1215);
        float3 _1781 = float3(_1780.x, _1780.y, _1726.z);
        float _1782 = _1768.z;
        float _1787 = max(max(max(_1482.zw * step(0.00999999977648258209228515625f, _1479), _1711.zw * _1713).x, step(1.0099999904632568359375f - _1215, _1191.z)), smoothstep(1.0f - _1782, 1.10000002384185791015625f - _1782, _1215) * _1215);
        float2 _1788 = _1780.xy;
        _1781.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1788, _1788), 0.0f, 1.0f)));
        float3 _1795 = normalize(_1781);
        float3 _1796 = cross(_562, float3(0.0f, 1.0f, 0.0f));
        bool3 _1799 = (dot(_1796, _1796) > 6.103515625e-05f).xxx;
        float3 _1800 = normalize(_1796);
        float3 _1801 = float3(_1799.x ? _1800.x : float3(1.0f, 0.0f, 0.0f).x, _1799.y ? _1800.y : float3(1.0f, 0.0f, 0.0f).y, _1799.z ? _1800.z : float3(1.0f, 0.0f, 0.0f).z);
        float _1812 = min(_494, 0.0500000007450580596923828125f);
        float _1813 = lerp(_494, _1812, _1787);
        float _1830 = lerp(1.0f, 0.5f, (_1203 * (1.0f - _1149)) * (1.0f - _1212));
        _1838 = normalize(lerp(_562, normalize(((_1801 * _1795.x) + (cross(_1801, _562) * _1795.y)) + (_562 * _1795.z)), _1787.xxx));
        _1839 = _1787;
        _1840 = _1812;
        _1841 = _1787;
        _1842 = max(_1813 - ((0.20000000298023223876953125f * _1149) * _1203), min(0.20000000298023223876953125f, _1813));
        _1843 = _551 * _1830;
        _1844 = lerp(_485, _485 * ((smoothstep(0.699999988079071044921875f, 0.300000011920928955078125f, dot(_485, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f))) * 0.5f) + 1.0f).xxx, (_1787 * _1210).xxx) * _1830;
    }
    else
    {
        _1838 = _562;
        _1839 = 0.0f;
        _1840 = 0.00999999977648258209228515625f;
        _1841 = 0.0f;
        _1842 = _494;
        _1843 = _551;
        _1844 = _485;
    }
    float3 _1974;
    float _1975;
    float3 _1976;
    float3 _1977;
    float _1978;
    [branch]
    if ((_601 - _50_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _1849 = _460.xxx;
        float3 _1851 = _10.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1852 = float3(_1849.x ? _1851.x : _10.x, _1849.y ? _1851.y : _10.y, _1849.z ? _1851.z : _10.z);
        float3 _1855 = _1852 * _19_m92.z;
        float3 _1857 = float3(_1849.x ? _9.xzy.x : _9.x, _1849.y ? _9.xzy.y : _9.y, _1849.z ? _9.xzy.z : _9.z);
        float3 _1859 = abs(_1857) - 0.20000000298023223876953125f.xxx;
        float3 _1862 = max((_1859 * _1859) * _1859, 6.103515625e-05f.xxx);
        float3 _1865 = _1862 / dot(_1862, 1.0f.xxx).xxx;
        float4 _1888 = ((_55.SampleBias(_25, _1855.xz, _19_m16) * _1865.y) + (_55.SampleBias(_25, _1855.xy, _19_m16) * _1865.z)) + (_55.SampleBias(_25, _1855.zy, _19_m16) * _1865.x);
        float _1889 = _1857.y;
        float _1896 = clamp(_601 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _1852.y) * clamp(_601 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _1902 = _1896 * (2.0f - _1896);
        float _1909 = smoothstep(2.0f - _1902, 2.349999904632568359375f - _1902, ((_1889 * 0.64999997615814208984375f) + 0.3499999940395355224609375f) + _1888.z) * ((_492 * _492) * float(gl_FrontFacing));
        float _1921 = lerp(1.0f, 0.5f, ((_1896 * (1.0f - smoothstep(0.3499999940395355224609375f, 0.100000001490116119384765625f, dot(_1844 * (1.0f - _490), float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f))))) * _1888.w) * ((_1889 * 0.25f) + 0.75f));
        float3 _1923 = _1909.xxx;
        float2 _1929 = (_1888.xy * 2.0f) - 1.0f.xx;
        float3 _1930 = float3(_1929.x, _1929.y, _414.z);
        float2 _1931 = _1929.xy;
        _1930.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1931, _1931), 0.0f, 1.0f)));
        float2 _1939 = _1930.xy * 2.0f;
        float3 _1941 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_1939.x, _1939.y, _1930.z), _1923);
        float3 _1945 = _1941 * rsqrt(max(6.103515625e-05f, dot(_1941, _1941)));
        float _1946 = _562.y;
        float _1949 = step(0.00999999977648258209228515625f, 1.0f - (_1946 * _1946));
        float _1953 = lerp(_562.z, _1946, _1949);
        float3 _1960 = (float3(0.0f, _1949, 1.0f - _1949) - (_562 * _1953)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_1953 * _1953)));
        _1974 = ((cross(_1960, _562) * _1945.x) + (_1960 * _1945.y)) + (_562 * _1945.z);
        _1975 = lerp(_1842, 0.89999997615814208984375f, clamp(_1909 * 4.0f, 0.0f, 1.0f));
        _1976 = lerp(_1843 * _1921, 0.3079999983310699462890625f.xxx, _1923);
        _1977 = lerp(_1844 * _1921, 0.87999999523162841796875f.xxx, _1923);
        _1978 = lerp(_490, 0.0f, _1909);
    }
    else
    {
        _1974 = _562;
        _1975 = _1842;
        _1976 = _1843;
        _1977 = _1844;
        _1978 = _490;
    }
    float _1980 = 0.959999978542327880859375f - (_1978 * 0.959999978542327880859375f);
    float3 _1981 = _1977 * _1980;
    float3 _1984 = lerp(0.039999999105930328369140625f.xxx * _489.y, _1977, _1978.xxx);
    float3 _1985 = _1976 * _1980;
    float _1987 = max(_1975 * _1975, 0.0078125f);
    float _1988 = _1987 * _1987;
    float2 _2001 = (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx) - (_8.xy / max(_8.z, 9.9999999392252902907785028219223e-09f).xx);
    _2001.y = -_2001.y;
    float2 _2014 = ((sqrt(sqrt(abs(_2001 * 0.5f))) * float2(int2(sign(_2001)))) * 0.5f) + 0.5f.xx;
    float4 _2017 = float4(_2014.x, _2014.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _2017.z = 1.0f;
    _2017.w = (_1841 > 0.100000001490116119384765625f) ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _2030 = lerp(-_33_m0.xyz, _19_m93.xyz, _19_m83.w.xxx);
    float3 _2034 = normalize(float3(_2030.x, 6.103515625e-05f, _2030.z));
    float3 _2044 = lerp(_33_m3.xyz, _19_m87.xyz, _19_m94.y.xxx);
    float3 _2050 = _2044 * lerp(_33_m3.w, _19_m87.w, _19_m94.w);
    int _2054 = int(_565.x);
    int _2055 = int(_565.y);
    float4 _2059 = _41.Load(int3(int3(_2054, _2055, 0).xy, 0));
    float _2064 = _2059.y;
    float _2067 = lerp(lerp(1.0f, _2059.x, _37_m6.x), 1.0f, _19_m83.z);
    float _2068 = dot(_1974, _2030);
    float3 _2075 = _1985 * _19_m82.z;
    float3 _2076 = _2075 * 0.64999997615814208984375f;
    float _2080 = dot(_1981, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2093 = clamp(-dot(_2034.xz, normalize(_575.xz)), 0.0f, 1.0f);
    float _2097 = 1.0f - _19_m94.x;
    float4 _2111 = _51.SampleLevel(_24, float2((clamp(lerp(_2068, ((-_2068) * ((_2068 * 0.5f) - 1.0f)) + 0.5f, (_2093 * smoothstep(0.25f, 0.75f, 1.0f - abs(_575.y))) * _2097) + (_19_m93.w * _19_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2112 = _2111.w;
    float _2114 = _2111.x;
    float _2115 = _2111.y;
    float _2116 = _2111.z;
    float _2121 = max(max(_2114, _2115), _2116) - min(min(_2114, _2115), _2116);
    float4 _2129 = _51.SampleLevel(_24, float2((dot(_1974, _575) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2130 = _2129.w;
    float _2131 = _492 * _2064;
    float _2138 = min(min(_2064, _492), _2112);
    float _2139 = _2130 * _2131;
    float3 _2143 = ((clamp(dot(_562, _19_m88.xyz) + _19_m89.x, 0.0f, 1.0f) * _19_m89.y) + _19_m89.z).xxx * lerp(_1117, 1.0f.xxx, (_19_m83.y * _2138).xxx);
    float3 _2145 = _2138.xxx;
    float3 _2168 = _2067.xxx;
    float3 _2169 = lerp((_2143 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1118), 1.5f), clamp(_1118, 1.25f, 1.75f), _19_m83.x)) * _19_m82.w, (lerp(dot(_2050, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2050, _2145) + ((_2143 * clamp(_1118, 0.0f, 1.5f)) * ((1.0f - _19_m94.y).xxx + (_2044 * _19_m94.y)))) * _19_m82.y, _2168);
    float3 _2170 = lerp(lerp(lerp(dot(_2076, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2076, 1.2000000476837158203125f.xxx), _2075, clamp((_2131 * _2130) + _2112, 0.0f, 1.0f).xxx), _1981, _2145);
    float3 _2176 = _2170 * ((1.0f - _2121).xxx + (_2111.xyz * _2121));
    float3 _2185 = lerp(lerp(_2075, lerp(_2080.xxx, _1981, 1.2000000476837158203125f.xxx), _2139.xxx), _2176 * clamp(dot(_2170, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_2176, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _2168);
    float4 _2189 = float4(_2185, _2067);
    float _2191 = lerp(_2139, _2138, _2067);
    float _2194 = lerp(_19_m82.z, 1.0f, _2191);
    float3 _2202 = float3(_575.x, lerp(0.5f, _2030.y, _2067), _575.z);
    float _2215 = clamp(dot(_1838, _451), 0.0f, 1.0f);
    float _2216 = dot(_1838, normalize(((_2030 * _2067) + ((_2202 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2202, _2202)))) * 2.0f)) + (_451 * (2.0f + _2067))));
    float _2220 = (((_2216 * _1988) - _2216) * _2216) + 1.0f;
    float _2221 = _2220 * _2220;
    float _2224 = (_1988 != _2221) ? (_1988 / _2221) : 1.0f;
    float _2225 = 2.0f * _2215;
    float _2227 = (1.0f + _2215) - _2215;
    float _2236 = _2215 * _2215;
    float3 _2248 = _1984 * _52.SampleLevel(_24, float2(lerp(_2224 / min(1.0f / (_1988 + 9.9999997473787516355514526367188e-05f), 65504.0f), _2236, _50_m4), _1975 * (1.0f - _1978)), 0.0f).xyz;
    float3 _2250 = lerp(_1984, _2248, _50_m4.xxx);
    float _2263 = (1.0f - _50_m6) + (_498 * _50_m6);
    float3 _2265 = ((_2169 * _2185) * _2263) + (((_2248 * clamp((_2224 * (0.5f / ((_2225 + (_1987 * _2227)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * ((_2169 * (((_2191 * 0.5f) + 0.5f) * _2194)) * 1.0f)) * _19_m95.w);
    float _2266 = dot(_2265, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2269 = clamp(_2266 - 0.5f, 0.0f, 0.5f);
    float3 _2305 = normalize(cross(_575, lerp(float3(_19_m91.xy, 0.0f), (float3(_17_m0[0].x, _17_m0[0].y, _17_m0[0].z) * _19_m91.x) + (float3(_17_m0[1].x, _17_m0[1].y, _17_m0[1].z) * _19_m91.y), _19_m97.w.xxx)));
    float _2311 = dot(_451, _1974);
    float _2313 = 1.0f - abs(_2311);
    float _2335 = dot(_2034, _1974);
    float _2347 = 1.0f - _2067;
    float _2374 = lerp(_1975, _1840, _1839);
    float _2375 = _2374 * _2374;
    float _2376 = _2236 * _2215;
    float2 _2377 = float2(1.0f, _2215);
    float2 _2380 = float2(1.0f, _2375);
    float3 _2383 = float3(1.0f, _2375, (_2375 * _2375) * _2375);
    float _2388 = dot(mul(_2377, float2x2(float2(0.0365463010966777801513671875f, 9.0631999969482421875f), float2(3.3270699977874755859375f, -9.0475597381591796875f))), _2380) / dot(mul(float3(1.0f, _2236, _2376), float3x3(float3(1.0f, 9.044010162353515625f, 5.565889835357666015625f), float3(3.596849918365478515625f, -16.3173999786376953125f, 19.788600921630859375f), float3(-1.36772000789642333984375f, 9.2294902801513671875f, -20.212299346923828125f))), _2383);
    float _2393 = dot(mul(_2377, float2x2(float2(0.99044001102447509765625f, 1.29677999019622802734375f), float2(-1.28514003753662109375f, -0.755906999111175537109375f))), _2380) / dot(mul(float3(1.0f, _2215, _2376), float3x3(float3(1.0f, 20.3225002288818359375f, 121.5630035400390625f), float3(2.9233798980712890625f, -27.0301990509033203125f, 626.1300048828125f), float3(59.41880035400390625f, 222.5919952392578125f, 316.62701416015625f))), _2383);
    float3 _2396 = (_2250 * _2388) + _2393.xxx;
    float _2397 = _2388 + _2393;
    float3 _2403 = -_451;
    float3 _2404 = reflect(_2403, _1838);
    float _2409 = _2404.x;
    float _2411 = _2404.z;
    float3 _2414 = _2404;
    _2414.x = (_2409 * _19_m98.y) + (_2411 * _19_m98.x);
    _2414.z = (_2411 * _19_m98.y) - (_2409 * _19_m98.x);
    float3 _2435 = lerp(_2266.xxx, _2265, ((_2269 * _2269) + 1.0f).xxx) + (((((_19_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _19_m91.w), lerp(0.89999997615814208984375f, 0.5f, _19_m91.w), _2313)) * _19_m90.w) * min(min(clamp(dot(_509, _2305) + 1.0f, 0.0f, 1.0f), _492), _2064)) * (lerp(0.25f.xxx, _1981, _19_m91.z.xxx) * clamp(dot(_2305, _1974), 0.0f, 1.0f))) + ((((((lerp(_1116 * (1.0f / max(max(max(_1116.x, _1116.y), _1116.z) * 0.5f, 1.0f)), _2050, _2168) * clamp(lerp(dot(_1115.xyz, _1974) * _1115.w, ((-_2335) * ((_2335 * 0.5f) - 1.0f)) + 0.5f, _2067), 0.0f, 1.0f)) * ((_2347 + (_2093 * _2067)) * _2097)) * smoothstep(0.60000002384185791015625f, 0.800000011920928955078125f, _2313)) * min(_492, _2064)) * (_2347 + (smoothstep(0.100000001490116119384765625f, 0.039999999105930328369140625f, _2080) * _2067))) * max(0.1500000059604644775390625f.xxx, _1981)));
    float2 _2437 = float2(_565);
    float2 _2439 = floor(_2437 * 0.03125f);
    int _2447 = int((_2439.x + (_2439.y * _35_m9)) * 8.0f);
    float _2454 = floor(_432 - (_19_m3.y * _35_m15));
    float _2458 = clamp(_2454, 0.0f, _35_m11 - 1.0f);
    int _2460 = int(_2458 * 8.0f);
    float3 _2462;
    _2462 = _2435 + (((_60.SampleLevel(_24, _2414, (1.2000000476837158203125f * log2(max(_2374, 0.001000000047497451305389404296875f))) + 5.0f).xyz * ((_2396 + ((_2250 * ((1.0f - _2397) / _2397)) * _2396)) * 1.0f)) * ((clamp(_1118, 0.5f, 1.5f) * _19_m82.w) * _2194)) * _1117);
    float3 _2463;
    [loop]
    for (int _2465 = 0; _2465 < int(SourceLightWordCount()); _2462 = _2463, _2465++)
    {
        uint _2486 = SourceLightMask(uint(_2465));
        uint _2487 = uint(_2465);
        _2463 = _2462;
        uint _2492;
        float3 _2489;
        [loop]
        for (uint _2491 = _2486; _2491 != 0u; _2463 = _2489, _2491 = _2492)
        {
            uint _2496 = firstbitlow(_2491);
            _2492 = _2491 ^ (1u << (_2496 & 31u));
            int _2502 = int((32u * _2487) + _2496) * 8;
            int _2505 = _2502 + 1;
            int _2508 = _2502 + 2;
            int _2511 = _2502 + 3;
            int _2514 = _2502 + 4;
            int _2517 = _2502 + 5;
            int _2520 = _2502 + 6;
            int _2523 = _2502 + 7;
            uint _2527 = uint(SourceLightRecord(_2517).w);
            float _2602;
            if ((_2527 & 1u) == 1u)
            {
                uint _2533 = asuint(SourceLightRecord(_2517).x);
                uint _2540 = asuint(SourceLightRecord(_2517).y);
                uint _2547 = asuint(SourceLightRecord(_2517).z);
                uint _2554 = asuint(SourceLightRecord(_2520).x);
                uint _2561 = asuint(SourceLightRecord(_2520).y);
                uint _2568 = asuint(SourceLightRecord(_2520).z);
                float3 _2587 = abs(mul(float4(_502 - SourceLightRecord(_2505).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_2533).x, spvUnpackHalf2x16(_2547).x, spvUnpackHalf2x16(_2561).x, 0.0f), float4(spvUnpackHalf2x16(_2533 >> 16u).x, spvUnpackHalf2x16(_2547 >> 16u).x, spvUnpackHalf2x16(_2561 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_2540).x, spvUnpackHalf2x16(_2554).x, spvUnpackHalf2x16(_2568).x, 0.0f), float4(spvUnpackHalf2x16(_2540 >> 16u).x, spvUnpackHalf2x16(_2554 >> 16u).x, spvUnpackHalf2x16(_2568 >> 16u).x, 0.0f))).xyz);
                float _2594 = SourceLightRecord(_2523).x * 0.5f;
                float _2600 = 1.0f - clamp((max(max(_2587.x, _2587.y), _2587.z) - (_2594 + 0.5f)) / (0.5f - _2594), 0.0f, 1.0f);
                _2602 = _2600 * _2600;
            }
            else
            {
                _2602 = 1.0f;
            }
            if (false || (_2602 < 0.001000000047497451305389404296875f))
            {
                _2489 = _2463;
                continue;
            }
            float3 _3397;
            do
            {
                uint _2610 = uint(SourceLightRecord(_2502).w);
                [branch]
                if (_2610 >= 4u)
                {
                    _3397 = _2463;
                    break;
                }
                float3 _3396;
                if (SourceLightRecord(_2502).w < 1.5f)
                {
                    float3 _3395;
                    do
                    {
                        uint _2621 = asuint(SourceLightRecord(_2511).w);
                        if ((_2621 == 16u) || ((SourceLightRecord(_2511).z + _19_m94.z) < 0.5f))
                        {
                            _3395 = _2463;
                            break;
                        }
                        bool _2632 = (_2610 & 1u) == 0u;
                        bool _2636 = (!_2632) && (SourceLightRecord(_2508).z > 0.0f);
                        bool _2637 = _2621 == 4u;
                        float _2638 = float(_2632);
                        float _2646 = (0.5f + (0.5f * SourceLightRecord(_2508).y)) - abs(SourceLightRecord(_2508).x);
                        float _2647 = SourceLightRecord(_2508).y - _2646;
                        float _2654 = abs(max((1.0f - abs(_2646)) - abs(_2647), 0.00048828125f));
                        float3 _2658 = normalize(float3(_2646, _2647, (SourceLightRecord(_2508).x >= 0.0f) ? _2654 : (-_2654)));
                        float _2664 = lerp(SourceLightRecord(_2520).w, max(2.0f * SourceLightRecord(_2514).y, 0.100000001490116119384765625f), float(_2637));
                        float3 _2669 = SourceLightRecord(_2505).xyz - _502;
                        float3 _2670 = -_2658;
                        float3 _2675 = lerp(_2669, _2670 * dot(_2669, _2670), (float(_2637 && (SourceLightRecord(_2514).z > 0.5f)) * _2638).xxx);
                        float _2676 = dot(_2675, _2675);
                        float _2677 = rsqrt(_2676);
                        float3 _2678 = _2675 * _2677;
                        float3 _2711;
                        float _2712;
                        if (_2636)
                        {
                            float3 _2682 = (_2658 * SourceLightRecord(_2508).z) * 0.5f;
                            float3 _2683 = _2675 - _2682;
                            float3 _2684 = _2675 + _2682;
                            float _2685 = length(_2683);
                            float _2686 = length(_2684);
                            float3 _2695 = normalize(cross(cross(_2658, _2678), _2658));
                            _2711 = _2695;
                            _2712 = ((1.0f / ((((_2685 * _2686) + dot(_2683, _2684)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_2695, _2683) / _2685) + (dot(_2695, _2684) / _2686)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_2508).z * _2677, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _2711 = _2678;
                            _2712 = 1.0f;
                        }
                        float _2734;
                        if (_2664 < 0.0f)
                        {
                            float _2722 = _2676 * (SourceLightRecord(_2505).w * SourceLightRecord(_2505).w);
                            float _2725 = clamp(1.0f - (_2722 * _2722), 0.0f, 1.0f);
                            _2734 = lerp(1.0f / (_2676 + 1.0f), _2712, float(_2636)) * (_2725 * _2725);
                        }
                        else
                        {
                            float3 _2728 = _2675 * SourceLightRecord(_2505).w;
                            _2734 = _2712 * pow(1.0f - clamp(dot(_2728, _2728), 0.0f, 1.0f), _2664);
                        }
                        float _2739 = clamp((dot(_2711, _2670) - SourceLightRecord(_2508).z) * SourceLightRecord(_2508).w, 0.0f, 1.0f);
                        float _2742 = _2734 * lerp(1.0f, _2739 * _2739, _2638);
                        int _2744 = int(SourceLightRecord(_2523).w);
                        float _2848;
                        if ((!_2636) && (_2744 >= 0))
                        {
                            uint _2750 = uint(_2744);
                            float2 _2841;
                            [branch]
                            if (_2638 != 0.0f)
                            {
                                float4 _2762 = mul(_63_m1[_2750], float4(_502.x, _607, _502.z, 1.0f));
                                _2841 = _63_m0[_2750].xy + (clamp(_2762.xy / _2762.w.xx, 0.0f.xx, 1.0f.xx) * _63_m0[_2750].zw);
                            }
                            else
                            {
                                float3 _2782 = mul(float4(-_2675, 0.0f), _63_m1[_2750]).xyz;
                                float3 _421 = _2782;
                                float3 _420 = _2782;
                                float3 _419 = abs(_2782);
                                uint _2791 = uint(int(_419.y > _419.x));
                                uint _2797 = (_419.z > _419[_2791]) ? 2u : _2791;
                                uint _2803 = (_2797 * 2u) + uint(_420[_2797] < 0.0f);
                                float _2807 = abs(_421[_2803 / 2u]);
                                float _2827 = 0.5f - (0.000244140625f / _63_m0[_2750].w);
                                _2841 = _63_m0[_2750].xy + (clamp(float2((float(_2803) + ((((_421[uint(_370[_2803].x)] * _371[_2803].x) / _2807) * _2827) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_421[uint(_370[_2803].y)] * _371[_2803].y) / _2807) * _2827)), 0.0f.xx, 1.0f.xx) * _63_m0[_2750].zw);
                            }
                            _2848 = _2742 * _61.SampleLevel(_24, _2841, 0.0f).x;
                        }
                        else
                        {
                            _2848 = _2742;
                        }
                        float _2849 = _2848 * _2602;
                        float3 _3394;
                        do
                        {
                            float3 _3393;
                            [branch]
                            if (_2849 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_2637)
                                {
                                    _3394 = lerp(_2463, SourceLightRecord(_2502).xyz, (_2849 * (SourceLightRecord(_2514).x * ((1.0f - SourceLightRecord(_2514).w) + (smoothstep(-0.5f, 0.5f, dot(_563, _2711)) * SourceLightRecord(_2514).w)))).xxx);
                                    break;
                                }
                                float _2869 = dot(_1974, _2711);
                                float _2870 = clamp(_2869, 0.0f, 1.0f);
                                float _3269;
                                if (_2621 != 0u)
                                {
                                    bool _2876 = _2632 || ((_2527 & 2u) != 0u);
                                    int _2926;
                                    if (_2876)
                                    {
                                        _2926 = int(SourceLightRecord(_2511).x);
                                    }
                                    else
                                    {
                                        uint _2883 = asuint(SourceLightRecord(_2508).w);
                                        uint _2884 = asuint(SourceLightRecord(_2511).x);
                                        float3 _2885 = _502 - SourceLightRecord(_2505).xyz;
                                        float3 _2886 = abs(_2885);
                                        float _2887 = _2886.x;
                                        float _2888 = _2886.y;
                                        float _2890 = _2886.z;
                                        int _2923;
                                        if ((_2887 > _2888) && (_2887 > _2890))
                                        {
                                            _2923 = int((_2885.x > 0.0f) ? (_2883 & 1023u) : ((_2883 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _2922;
                                            if (_2888 > _2890)
                                            {
                                                _2922 = int((_2885.y > 0.0f) ? ((_2883 >> 20u) & 1023u) : (_2884 & 1023u));
                                            }
                                            else
                                            {
                                                _2922 = int((_2885.z > 0.0f) ? ((_2884 >> 10u) & 1023u) : ((_2884 >> 20u) & 1023u));
                                            }
                                            _2923 = _2922;
                                        }
                                        _2926 = (_2923 == 1023) ? (-1) : _2923;
                                    }
                                    bool _2927 = _2926 >= 0;
                                    float _3268;
                                    if (_2927)
                                    {
                                        float3 _2931 = _502 - SourceLightRecord(_2505).xyz;
                                        uint _2941 = asuint(_37_m11.x) + (uint(_2926) * 96u);
                                        uint _2943 = (_2941 + 64u) >> 2u;
                                        uint _2946 = _2943 + 1u;
                                        uint _2949 = _2943 + 2u;
                                        uint _2952 = _2943 + 3u;
                                        float4 _2956 = asfloat(uint4(_40.Load<uint>(_2943 * 4 + 0), _40.Load<uint>(_2946 * 4 + 0), _40.Load<uint>(_2949 * 4 + 0), _40.Load<uint>(_2952 * 4 + 0)));
                                        uint _2964 = _2941 >> 2u;
                                        uint _2979 = (_2941 + 16u) >> 2u;
                                        uint _2994 = (_2941 + 32u) >> 2u;
                                        uint _3009 = (_2941 + 48u) >> 2u;
                                        float4 _3029 = mul(transpose(float4x4(asfloat(uint4(_40.Load<uint>(_2964 * 4 + 0), _40.Load<uint>((_2964 + 1u) * 4 + 0), _40.Load<uint>((_2964 + 2u) * 4 + 0), _40.Load<uint>((_2964 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_2979 * 4 + 0), _40.Load<uint>((_2979 + 1u) * 4 + 0), _40.Load<uint>((_2979 + 2u) * 4 + 0), _40.Load<uint>((_2979 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_2994 * 4 + 0), _40.Load<uint>((_2994 + 1u) * 4 + 0), _40.Load<uint>((_2994 + 2u) * 4 + 0), _40.Load<uint>((_2994 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_3009 * 4 + 0), _40.Load<uint>((_3009 + 1u) * 4 + 0), _40.Load<uint>((_3009 + 2u) * 4 + 0), _40.Load<uint>((_3009 + 3u) * 4 + 0))))), float4((_502 - ((_2931 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2931, _2931)))) * _2956.x)) + (_563 * (_2956.y * 5.0f)), 1.0f));
                                        float3 _3033 = _3029.xyz / _3029.w.xxx;
                                        uint _3035 = (_2941 + 80u) >> 2u;
                                        float4 _3048 = asfloat(uint4(_40.Load<uint>(_3035 * 4 + 0), _40.Load<uint>((_3035 + 1u) * 4 + 0), _40.Load<uint>((_3035 + 2u) * 4 + 0), _40.Load<uint>((_3035 + 3u) * 4 + 0)));
                                        float2 _3049 = _3033.xy;
                                        float2 _3051 = _3048.xy;
                                        float3 _3055 = _3033.xyz;
                                        bool3 _3056 = bool3(_3055.x <= 0.0f.xxx.x, _3055.y <= 0.0f.xxx.y, _3055.z <= 0.0f.xxx.z);
                                        bool3 _3057 = bool3(_3055.x >= 1.0f.xxx.x, _3055.y >= 1.0f.xxx.y, _3055.z >= 1.0f.xxx.z);
                                        float _3060 = _3033.z;
                                        float2 _3071 = ((_3049 * (_3048.zw - _3051)) + _3051).xy * _37_m10.zw;
                                        float2 _3073 = floor(_3071 + 0.5f.xx);
                                        float2 _3074 = _3071 - _3073;
                                        float _3075 = _3074.x;
                                        float _3076 = _3075 + 0.5f;
                                        float _3077 = _3076 * _3076;
                                        float _3080 = 1.0f - _3075;
                                        float _3081 = min(_3075, 0.0f);
                                        float _3084 = _3075 + 1.0f;
                                        float _3085 = max(_3075, 0.0f);
                                        float _3096 = _3074.y;
                                        float _3097 = _3096 + 0.5f;
                                        float _3098 = _3097 * _3097;
                                        float _3101 = 1.0f - _3096;
                                        float _3102 = min(_3096, 0.0f);
                                        float _3105 = _3096 + 1.0f;
                                        float _3106 = max(_3096, 0.0f);
                                        float3 _3118 = float3(0.1599999964237213134765625f * _3080, 0.1599999964237213134765625f * ((_3084 - (_3085 * _3085)) + 1.0f), _3077 * 0.07999999821186065673828125f);
                                        float3 _3119 = float3(0.1599999964237213134765625f * ((_3077 * 0.5f) - _3075), 0.1599999964237213134765625f * ((_3080 - (_3081 * _3081)) + 1.0f), 0.1599999964237213134765625f * _3084) + _3118;
                                        float3 _3121 = float3(0.1599999964237213134765625f * _3101, 0.1599999964237213134765625f * ((_3105 - (_3106 * _3106)) + 1.0f), _3098 * 0.07999999821186065673828125f);
                                        float3 _3122 = float3(0.1599999964237213134765625f * ((_3098 * 0.5f) - _3096), 0.1599999964237213134765625f * ((_3101 - (_3102 * _3102)) + 1.0f), 0.1599999964237213134765625f * _3105) + _3121;
                                        float3 _3128 = ((_3118 / _3119) + float3(-2.5f, -0.5f, 1.5f)) * _37_m10.xxx;
                                        float3 _3130 = ((_3121 / _3122) + float3(-2.5f, -0.5f, 1.5f)) * _37_m10.yyy;
                                        float2 _3132 = _3073 * _37_m10.xy;
                                        float _3133 = _3128.x;
                                        float _3134 = _3130.x;
                                        float _3137 = _3128.y;
                                        float _3140 = _3128.z;
                                        float _3143 = _3130.y;
                                        float _3150 = _3130.z;
                                        float _3157 = _3119.x;
                                        float _3158 = _3122.x;
                                        float _3160 = _3119.y;
                                        float _3162 = _3119.z;
                                        float _3164 = _3122.y;
                                        float _3168 = _3122.z;
                                        float _3226 = (((((((_3157 * _3158) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3133, _3134), _413).xy, _3060)) + ((_3160 * _3158) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3137, _3134), _413).xy, _3060))) + ((_3162 * _3158) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3140, _3134), _413).xy, _3060))) + ((_3157 * _3164) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3133, _3143), _413).xy, _3060))) + ((_3160 * _3164) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3137, _3143), _413).xy, _3060))) + ((_3162 * _3164) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3140, _3143), _413).xy, _3060))) + ((_3157 * _3168) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3133, _3150), _413).xy, _3060));
                                        float4 _3249 = asfloat(uint4(_40.Load<uint>(_2943 * 4 + 0), _40.Load<uint>(_2946 * 4 + 0), _40.Load<uint>(_2949 * 4 + 0), _40.Load<uint>(_2952 * 4 + 0)));
                                        float _3250 = _3249.w;
                                        float2 _3252 = min(_3049, 1.0f.xx - _3049);
                                        _3268 = _2927 ? lerp(1.0f, (any(bool3(_3056.x || _3057.x, _3056.y || _3057.y, _3056.z || _3057.z)) || ((asuint(_3060) & 2147483647u) > 2139095040u)) ? 1.0f : ((_3226 + ((_3160 * _3168) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3137, _3150), _413).xy, _3060))) + ((_3162 * _3168) * _38.SampleCmpLevelZero(_26, float3(_3132 + float2(_3140, _3150), _413).xy, _3060))), _2876 ? min(_3250, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_3249.z - _3029.w) * 0.25f, min(_3252.x, _3252.y)))) : _3250) : 1.0f;
                                    }
                                    else
                                    {
                                        _3268 = clamp(dot(_509, _2711) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _3269 = _3268;
                                }
                                else
                                {
                                    _3269 = 1.0f;
                                }
                                float _3349;
                                float3 _3350;
                                float _3351;
                                float3 _3352;
                                float3 _3353;
                                float _3354;
                                float _3355;
                                [branch]
                                if (_2621 == 0u)
                                {
                                    float3 _3275 = SourceLightRecord(_2502).xyz * _2849;
                                    float3 _3288 = _2189.xyz;
                                    _3349 = _2849;
                                    _3350 = (SourceLightRecord(_2502).xyz * ((1.0f - SourceLightRecord(_2514).y) + ((1.0f / max(1.0f, max(max(_3275.x, _3275.y), _3275.z) * lerp(0.75f, 0.5f, _2347))) * SourceLightRecord(_2514).y))) * lerp(0.25f * SourceLightRecord(_2514).x, 1.0f, clamp(_2869 + 0.5f, 0.0f, 1.0f));
                                    _3351 = _2870;
                                    _3352 = _3288;
                                    _3353 = _3288;
                                    _3354 = 1.0f;
                                    _3355 = 0.0f;
                                }
                                else
                                {
                                    float _3343;
                                    float _3344;
                                    float3 _3345;
                                    float3 _3346;
                                    float _3347;
                                    float _3348;
                                    if (_2621 == 3u)
                                    {
                                        _3343 = _2849 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_2514).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_2514).x), _2313) * _3269);
                                        _3344 = clamp(dot(_1974, -normalize(cross(_575, cross(_575, _2711)))), 0.0f, 1.0f);
                                        _3345 = lerp(0.5f.xxx, _1981, SourceLightRecord(_2514).y.xxx);
                                        _3346 = 0.0f.xxx;
                                        _3347 = 1.0f;
                                        _3348 = 0.0f;
                                    }
                                    else
                                    {
                                        bool _3313 = _2621 == 1u;
                                        float _3337;
                                        float3 _3338;
                                        float _3339;
                                        float _3340;
                                        if (_3313)
                                        {
                                            _3337 = clamp(clamp(_2869 + SourceLightRecord(_2514).x, -1.0f, 1.0f), 0.0f, 1.0f) * _3269;
                                            _3338 = _1985 * SourceLightRecord(_2514).y;
                                            _3339 = 1.0f;
                                            _3340 = 0.0f;
                                        }
                                        else
                                        {
                                            bool _3323 = _2621 == 2u;
                                            float _3335;
                                            if (_3323)
                                            {
                                                _3335 = smoothstep(SourceLightRecord(_2514).x + 0.0500000007450580596923828125f, SourceLightRecord(_2514).x - 0.0500000007450580596923828125f, _1975) * ((1.0f - SourceLightRecord(_2514).z) + (step(0.5f, _1978) * SourceLightRecord(_2514).z));
                                            }
                                            else
                                            {
                                                _3335 = 1.0f;
                                            }
                                            _3337 = _2870;
                                            _3338 = 0.0f.xxx;
                                            _3339 = _3335;
                                            _3340 = _3323 ? SourceLightRecord(_2514).y : 0.0f;
                                        }
                                        bool3 _3341 = _3313.xxx;
                                        _3343 = _2849;
                                        _3344 = _3337;
                                        _3345 = float3(_3341.x ? _1981.x : 0.0f.xxx.x, _3341.y ? _1981.y : 0.0f.xxx.y, _3341.z ? _1981.z : 0.0f.xxx.z);
                                        _3346 = _3338;
                                        _3347 = _3339;
                                        _3348 = _3340;
                                    }
                                    _3349 = _3343;
                                    _3350 = SourceLightRecord(_2502).xyz;
                                    _3351 = _3344;
                                    _3352 = _3345;
                                    _3353 = _3346;
                                    _3354 = _3347;
                                    _3355 = _3348;
                                }
                                float3 _3383;
                                [branch]
                                if (_2621 != 3u)
                                {
                                    float _3360 = lerp(_1987, 0.00999999977648258209228515625f, _3355);
                                    float _3363 = dot(_1838, normalize(_2711 + _451));
                                    float _3364 = _3360 * _3360;
                                    float _3368 = (((_3363 * _3364) - _3363) * _3363) + 1.0f;
                                    float _3369 = _3368 * _3368;
                                    _3383 = ((_2248 * clamp((((_3364 != _3369) ? (_3364 / _3369) : 1.0f) * (0.5f / ((_2225 + (_3360 * _2227)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * _3354) * SourceLightRecord(_2523).z;
                                }
                                else
                                {
                                    _3383 = 0.0f.xxx;
                                }
                                float3 _3386 = _3350 * _3349;
                                _3393 = _2463 + (((_3386 * lerp(_3353, _3352, _3351.xxx)) * _2263) + ((_3386 * _3383) * _3351));
                            }
                            else
                            {
                                _3393 = _2463;
                            }
                            _3394 = _3393;
                            break;
                        } while(false);
                        _3395 = _3394;
                        break;
                    } while(false);
                    _3396 = _3395;
                }
                else
                {
                    _3396 = _2463;
                }
                _3397 = _3396;
                break;
            } while(false);
            _2489 = _3397;
        }
    }
    float3 _3437;
    [branch]
    if (_50_m12 > 0.5f)
    {
        _3437 = lerp(lerp(0.5f.xxx, lerp(dot(_2462, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2462, _50_m14.xxx), _50_m15.xxx) * _50_m13, _50_m26.xyz, _50_m26.w.xxx) + ((_50_m27.xyz * smoothstep(1.0f - _50_m16, 1.0f, 1.0f - clamp(_2311, 0.0f, 1.0f))) * _50_m17);
    }
    else
    {
        _3437 = _2462;
    }
    float4 _3444 = float4(_3437 * _19_m20.y, _498);
    _3444.w = (_50_m8 == 1.0f) ? _498 : 1.0f;
    float4 _3831;
    [branch]
    if (_19_m94.w < 0.5f)
    {
        float _3468 = _607 * _19_m46.w;
        float _3473 = max(0.00999999977648258209228515625f, _3468 + _19_m47.w);
        float3 _3487 = exp(_19_m45.xyz * ((-max(0.0f, (_452 * _19_m44.w) - _19_m43.w)) * (((1.0f - exp(-_3473)) / _3473) * exp(_3468 + _19_m48.w))));
        float _3490 = dot(_2403, _19_m44.xyz);
        float _3496 = _19_m45.w * _19_m45.w;
        float _3500 = (1.0f + _3496) - ((2.0f * _19_m45.w) * _3490);
        float3 _3823;
        float _3824;
        if (_19_m55.z > 0.0f)
        {
            uint3 _3545 = (uint3(int3(_2054, _2055, int(_19_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _3546 = _3545.y;
            uint _3547 = _3545.z;
            uint _3550 = _3545.x + (_3546 * _3547);
            uint _3552 = _3546 + (_3547 * _3550);
            uint _3554 = _3547 + (_3550 * _3552);
            uint _3556 = _3550 + (_3552 * _3554);
            float _3581 = dot(_2403, -_17_m0[2].xyz);
            float3 _3588 = _502 - _17_m11.xyz;
            float _3590 = (_19_m55.w * ((_3581 > 5.9604644775390625e-08f) ? (1.0f / _3581) : 0.0f)) * (1.0f / _452);
            float _3591 = _3588.y;
            float _3592 = _3590 * _3591;
            float _3594 = _17_m11.y + _3592;
            float _3595 = _3591 - _3592;
            float _3597 = (1.0f - _3590) * _452;
            float _3611 = max(-127.0f, _19_m49.z * _3595);
            float _3635 = max(-127.0f, _19_m52.x * _3595);
            float _3646 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_3594 - _19_m49.x)))) * ((abs(_3611) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3611)) / _3611) : (0.693147182464599609375f - (0.2402265071868896484375f * _3611)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_3594 - _19_m52.z)))) * ((abs(_3635) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3635)) / _3635) : (0.693147182464599609375f - (0.2402265071868896484375f * _3635))));
            float _3668 = clamp((_452 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _3671 = clamp((max(clamp(exp2(-(_3646 * _3597)), 0.0f, 1.0f), _19_m51.w) + clamp((_452 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _3668, 0.0f, 1.0f);
            float4 _3711 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _66.SampleLevel(_24, float3((_2437 + ((((float3(uint3(_3556, _3552 + (_3554 * _3556), _417) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _19_m59.w).xy) * _19_m57.xy, (log2((_432 * _19_m56.x) + _19_m56.y) * _19_m56.z) / _19_m55.z), 0.0f), clamp((_432 - _19_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _3823 = _3711.xyz + (((_19_m51.xyz * (1.0f - _3671)) + (((_19_m54.xyz * pow(clamp(dot(_451, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_3646 * max(_3597 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3668))) * _3711.w);
            _3824 = _3711.w * _3671;
        }
        else
        {
            float3 _3717 = _502 - _17_m11.xyz;
            float _3719 = _3717.y;
            float _3733 = max(-127.0f, _19_m49.z * _3719);
            float _3757 = max(-127.0f, _19_m52.x * _3719);
            float _3768 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_17_m11.y - _19_m49.x)))) * ((abs(_3733) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3733)) / _3733) : (0.693147182464599609375f - (0.2402265071868896484375f * _3733)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_17_m11.y - _19_m52.z)))) * ((abs(_3757) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3757)) / _3757) : (0.693147182464599609375f - (0.2402265071868896484375f * _3757))));
            float _3790 = clamp((_452 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _3793 = clamp((max(clamp(exp2(-(_3768 * _452)), 0.0f, 1.0f), _19_m51.w) + clamp((_452 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _3790, 0.0f, 1.0f);
            _3823 = (_19_m51.xyz * (1.0f - _3793)) + (((_19_m54.xyz * pow(clamp(dot(_451, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_3768 * max(_452 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3790));
            _3824 = _3793;
        }
        float3 _3829 = (_3444.xyz * (_3487 * _3824)) + ((((clamp(((_19_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_3490 * _3490)))) + _19_m48.xyz) + (_19_m47.xyz * ((1.0f - _3496) / max((12.56637096405029296875f * _3500) * sqrt(_3500), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _3487)) * _3824) + _3823);
        _3831 = float4(_3829.x, _3829.y, _3829.z, _3444.w);
    }
    else
    {
        _3831 = _3444;
    }
    _14 = _3831;
    _15 = _2017;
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
