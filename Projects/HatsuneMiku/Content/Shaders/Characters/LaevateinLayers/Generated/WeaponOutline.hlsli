#define _27 DataBinding0_17
#define _36 DataBinding0_53
#define _34 SourceSceneTexture(8u)
#define _37 SourceSceneTexture(1u)
#define _47 TextureBinding1_2
#define _48 TextureBinding1_1
#define _49 SourceSceneTexture(2u)
#define _50 TextureBinding1_3
#define _20 linearMipPointClamp
#define _21 linearMipPointWrap
#define _22 shadowGreaterClamp
struct _17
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

static float _303;
static float _306;
static uint _307;

// Captured constant buffer _12_13 (1312 bytes).
#define _13_m0 (SourceWorldToView())
#define _13_m1 (SourceViewToWorld())
#define _13_m2 (SourceViewToClip())
#define _13_m3 (SourceClipToView())
#define _13_m4 (SourceWorldToClip(true))
#define _13_m5 (SourceRelativeToClip(true))
#define _13_m6 (SourceClipToWorld(true))
#define _13_m7 (SourceWorldToClip(false))
#define _13_m8 (SourceRelativeToClip(false))
#define _13_m9 (SourceClipToWorld(false))
static const float4x4 _13_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define _13_m11 (float4(SourceCameraPosition(), 0))
#define _13_m12 (SourceWorldToClip(false))
static const float4x4 _13_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _13_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 _13_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _13_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 _13_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 _13_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 _13_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 _13_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 _13_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer _14_15 (3328 bytes).
#define _15_m0 (GetViewUniforms().viewportSize)
#define _15_m1 (GetViewUniforms().viewportSize)
#define _15_m2 (SourceLinearDepthParameters())
#define _15_m3 (SourceNearFarParameters())
#define _15_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define _15_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 _15_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define _15_m8 (_15_m8_Value())
#define _15_m9 (GetViewUniforms().temporalJitter)
static const float4 _15_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 _15_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 _15_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 _15_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 _15_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 _15_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float _15_m16 = asfloat(0xbf800000u);
static const float _15_m17 = asfloat(0x3f000000u);
static const float _15_m18 = asfloat(0x00000000u);
static const uint _15_m19 = 0x00001592u;
float4 _15_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define _15_m20 (_15_m20_Value())
static const int4 _15_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 _15_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _15_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _15_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 _15_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 _15_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 _15_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 _15_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 _15_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 _15_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 _15_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 _15_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _15_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _15_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 _15_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 _15_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 _15_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 _15_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _15_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _15_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 _15_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 _15_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 _15_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _15_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _15_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _15_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _15_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _15_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _15_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 _15_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _15_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 _15_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _15_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 _15_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 _15_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define _15_m87 SourceMainLightRadiance()
static const float4 _15_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _15_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _15_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _15_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 _15_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define _15_m93 SourceMainLightDirection()
static const float4 _15_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _15_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _15_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _15_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 _15_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 _15_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 _15_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float _15_m104 = asfloat(0x00000000u);
static const float _15_m105 = asfloat(0x00000000u);
static const float _15_m106 = asfloat(0x00000000u);
static const float _15_m107 = asfloat(0x00000000u);
static const float4 _15_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 _15_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 _15_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 _15_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _15_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _15_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _15_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 _15_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 _15_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _15_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _15_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 _15_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _15_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 _15_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 _15_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 _15_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _15_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 _15_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 _15_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 _15_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 _15_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 _15_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer _16_18 (65536 bytes).
static const _17 _18_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fd1du), asfloat(0x0007f786u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000002u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



// Captured constant buffer _28_29 (32864 bytes).
#define _29_m0 (-SourcePhysicalMainLightDirection())
#define _29_m1 (SourcePhysicalMainLightColor())
#define _29_m2 (SourcePhysicalMainLightRadiance())
#define _29_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _29_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _29_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _30_31 (64 bytes).
static const int _31_m0 = asint(0x0000000au);
static const int _31_m1 = asint(0x00001fe0u);
static const int _31_m2 = asint(0x00000000u);
static const int _31_m3 = asint(0x0000ff00u);
static const int _31_m4 = asint(0x00000001u);
static const int _31_m5 = asint(0x00000f00u);
static const int _31_m6 = asint(0x00000870u);
static const int _31_m7 = asint(0x00000000u);
static const float _31_m8 = asfloat(0x42000000u);
static const float _31_m9 = asfloat(0x42f00000u);
static const float _31_m10 = asfloat(0x42880000u);
static const float _31_m11 = asfloat(0x45000000u);
static const float _31_m12 = asfloat(0x3dcccccdu);
static const float _31_m13 = asfloat(0x42480000u);
static const float _31_m14 = asfloat(0x3f800000u);
static const float _31_m15 = asfloat(0x3f800000u);

// Captured constant buffer _32_33 (6320 bytes).




static const float4 _33_m4 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));
static const float4 _33_m5 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _33_m6 = float4(asfloat(0x3f800000u), asfloat(0x40000000u), asfloat(0x39e38e39u), asfloat(0x45c80000u));
static const float4 _33_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _33_m8 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _33_m10 = float4(asfloat(0x392aaaabu), asfloat(0x39800000u), asfloat(0x45c00000u), asfloat(0x45800000u));
static const float4 _33_m11 = float4(asfloat(0x000d27b0u), asfloat(0x000e8fb0u), asfloat(0x00000000u), asfloat(0x00000000u));





static const float4 _33_m17 = float4(asfloat(0x39800000u), asfloat(0x3a000000u), asfloat(0x45800000u), asfloat(0x45000000u));
static const float4 _33_m18 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40a00000u), asfloat(0x00000000u));

static const float4x4 _33_m20 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4x4 _33_m21 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _33_m22 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _33_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _33_m24 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));



// Captured constant buffer _45_46 (336 bytes).
static const float _46_m0 = asfloat(0x00000000u);
static const float _46_m1 = asfloat(0x00000000u);
static const float _46_m2 = asfloat(0x00000000u);
static const float _46_m3 = asfloat(0x00000000u);
static const float _46_m4 = asfloat(0x00000000u);
static const float _46_m5 = asfloat(0x00000000u);
static const float _46_m6 = asfloat(0x00000000u);
static const float _46_m7 = asfloat(0x00000000u);
static const float _46_m8 = asfloat(0x00000000u);
static const float _46_m9 = asfloat(0x00000000u);
static const float _46_m10 = asfloat(0x00000000u);
static const float _46_m11 = asfloat(0x00000000u);
static const float _46_m12 = asfloat(0x00000000u);
static const float _46_m13 = asfloat(0x3f800000u);
static const float _46_m14 = asfloat(0x3f800000u);
static const float _46_m15 = asfloat(0x3f800000u);
static const float _46_m16 = asfloat(0x3eb33333u);
static const float _46_m17 = asfloat(0x40800000u);
static const float _46_m18 = asfloat(0x00000000u);
static const float _46_m19 = asfloat(0x00000000u);
static const float _46_m20 = asfloat(0x00000000u);
static const float _46_m21 = asfloat(0x00000000u);
static const float _46_m22 = asfloat(0x00000000u);
static const float _46_m23 = asfloat(0x00000000u);
static const float4 _46_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _46_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _46_m26 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _46_m27 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _46_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _46_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _46_m30 = asfloat(0x3f19999au);
static const float _46_m31 = asfloat(0x00000000u);
static const float _46_m32 = asfloat(0x3f000000u);
static const float _46_m33 = asfloat(0x3fc00000u);
static const float _46_m34 = asfloat(0x3f800000u);
static const float _46_m35 = asfloat(0x00000000u);
static const float _46_m36 = asfloat(0x00000000u);
static const float _46_m37 = asfloat(0x00000000u);
static const float4 _46_m38 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _46_m39 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _46_m40 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _46_m41 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _46_m42 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _46_m43 = asfloat(0x00000000u);
static const float _46_m44 = asfloat(0x00000000u);
static const float _46_m45 = asfloat(0x00000000u);
static const float _46_m46 = asfloat(0x00000000u);
static const float _46_m47 = asfloat(0x00000000u);
static const float _46_m48 = asfloat(0x00000000u);
static const float _46_m49 = asfloat(0x00000000u);
static const float _46_m50 = asfloat(0x00000000u);






Texture3D<float4> _39 : register(t37, space0);
Texture3D<float4> _40 : register(t34, space0);
Texture3D<float4> _41 : register(t36, space0);
Texture3D<float4> _42 : register(t33, space0);
Texture3D<float4> _43 : register(t35, space0);
Texture3D<float4> _44 : register(t32, space0);




Texture3D<float4> _51 : register(t38, space0);

static float4 gl_FragCoord;
static float2 _3;
static float3 _4;
static float3 _5;
static float3 _6;
static float3 _7;
static uint _9;
static float4 _10;
static float4 _11;

struct SPIRV_Cross_Input
{
    float2 _3 : TEXCOORD0;
    float3 _4 : TEXCOORD1;
    float3 _5 : TEXCOORD2;
    float3 _6 : TEXCOORD4;
    float3 _7 : TEXCOORD5;
    nointerpolation uint _9 : TEXCOORD6;
    float4 gl_FragCoord : SV_Position;
};

struct SPIRV_Cross_Output
{
    float4 _10 : SV_Target0;
    float4 _11 : SV_Target1;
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
    float _316 = 1.0f / gl_FragCoord.w;
    float3 _330 = lerp(-_4, float3(_13_m0[2u].x, _13_m0[2u].y, _13_m0[2u].z), _15_m4.w.xxx);
    float _331 = dot(_330, _330);
    float _333 = rsqrt(max(_331, 9.9999999392252902907785028219223e-09f));
    float3 _334 = _330 * _333;
    float _335 = _331 * _333;
    uint _338 = asuint(_18_m0_Element0._m2.x);
    float4 _356;
    float4 _357;
    if ((asuint(_18_m0_Element0._m1.w) & 16u) != 0u)
    {
        _356 = _27.Load<float4>((_338 + 2u) * 16 + 0);
        _357 = _27.Load<float4>(_338 * 16 + 0);
    }
    else
    {
        _356 = _18_m0_Element0._m0[2];
        _357 = _18_m0_Element0._m0[0];
    }
    float4 _363 = _50.SampleBias(_21, _3, _15_m16);
    float3 _376 = _4 + _13_m11.xyz;
    float3 _380 = _376 - float3(_357.w, _306, _356.w);
    _380.y = 6.103515625e-05f;
    float3 _382 = normalize(_5);
    float3 _383 = normalize(_380);
    bool3 _387 = (_46_m37 != 0.0f).xxx;
    float3 _393 = float3(_46_m38.xyz);
    float3 _398 = (_363.xyz * _46_m24.xyz) * _46_m32;
    float3 _402 = lerp(dot(_398, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _398, _46_m33.xxx);
    float3 _403 = float3(_387.x ? _393.x : _402.x, _387.y ? _393.y : _402.y, _387.z ? _393.z : _402.z);
    float _405 = clamp((_363.w * _46_m24.w) * 2.0f, 0.0f, 1.0f);
    float3 _406 = _403 * 12.9200000762939453125f;
    float3 _410 = (pow(abs(_403), 0.4166666567325592041015625f.xxx) * 1.05499994754791259765625f) - 0.054999999701976776123046875f.xxx;
    bool3 _411 = bool3(_403.x <= 0.003130800090730190277099609375f.xxx.x, _403.y <= 0.003130800090730190277099609375f.xxx.y, _403.z <= 0.003130800090730190277099609375f.xxx.z);
    float3 _413 = clamp(float3(_411.x ? _406.x : _410.x, _411.y ? _406.y : _410.y, _411.z ? _406.z : _410.z), 0.0f.xxx, 1.0f.xxx);
    float _417 = _413.z * 31.0f;
    float _418 = floor(_417);
    float2 _422 = ((_413.xy * 31.0f) * float2(0.0009765625f, 0.03125f)) + float2(0.00048828125f, 0.015625f);
    float3 _423 = float3(_422.x, _422.y, _413.z);
    _423.x = _422.x + (_418 * 0.03125f);
    float3 _448 = mul(float3x3(_13_m1[0].xyz, _13_m1[1].xyz, _13_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float4 _455 = mul(_13_m8, float4(_4, 1.0f));
    float _460 = _455.w;
    float2 _463 = _455.xy - ((_15_m9.zw * float2(2.0f, -2.0f)) * _460);
    float3 _467 = float4(_463.x, _463.y, _455.z, _455.w).xyz / _460.xxx;
    float2 _470 = (_467.xy * 0.5f) + 0.5f.xx;
    float3 _471 = float3(_470.x, _470.y, _467.z);
    _471.y = 1.0f - _470.y;
    uint2 _480 = uint2(_471.xy * _15_m0.xy);
    int _483 = int(_480.x);
    int _484 = int(_480.y);
    int2 _486 = int3(_483, _484, 0).xy;
    float2 _491 = (_49.Load(int3(_486, 0)).xy * 2.0f) - 1.0f.xx;
    float _495 = 1.0f - dot(1.0f.xx, abs(_491));
    float3 _497 = float3(_491.x, _495, _491.y);
    float3 _509;
    if (_495 < 0.0f)
    {
        float2 _504 = _497.xz;
        bool2 _505 = bool2(_504.x >= 0.0f.xx.x, _504.y >= 0.0f.xx.y);
        float2 _507 = (1.0f.xx - abs(_497.zx)) * float2(_505.x ? 1.0f.xx.x : (-1.0f).xx.x, _505.y ? 1.0f.xx.y : (-1.0f).xx.y);
        _509 = float3(_507.x, _497.y, _507.y);
    }
    else
    {
        _509 = _497;
    }
    float3 _510 = normalize(_509);
    float _518 = lerp(_15_m22.x, 1.0f, _15_m94.w) * _15_m20.x;
    float3 _974;
    float _975;
    if (_15_m83.y < 0.5f)
    {
        float3 _533 = _376 - (_15_m108.xyz + (_448 * (-_15_m110.w)));
        float _548 = max(min(max((max(abs(_533.x), abs(_533.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_533.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _850;
        float4 _851;
        float4 _852;
        float _853;
        float _854;
        if ((_15_m108.w != 0.0f) && (_548 < 1.0f))
        {
            float3 _561 = _376 - (_15_m108.xyz + (_448 * (-_15_m110.y)));
            float _575 = max(clamp((max(abs(_561.x), abs(_561.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_561.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _651;
            float4 _652;
            float4 _653;
            float4 _654;
            if (_575 < 1.0f)
            {
                float3 _584 = ((_376 * 2.0f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _586 = _584 - floor(_584);
                float4 _590 = _39.SampleLevel(_21, _586, 0.0f);
                float _591 = 1.0f - _575;
                float _595 = _15_m109.y * 0.5f;
                float _600 = _586.x;
                float _601 = clamp(_586.y, _595, 1.0f - _595) * 0.3333333432674407958984375f;
                float _602 = _586.z;
                float4 _605 = _40.SampleLevel(_20, float3(_600, _601, _602), 0.0f);
                float _621 = _590.x;
                float _631 = _590.y;
                float _641 = _590.z;
                _651 = _548 + (_605.w * _591);
                _652 = float4(((_40.SampleLevel(_20, float3(_600, _601 + 0.666666686534881591796875f, _602), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _641, _641) * _591;
                _653 = float4(((_40.SampleLevel(_20, float3(_600, _601 + 0.3333333432674407958984375f, _602), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _631, _631) * _591;
                _654 = float4(((_605.xyz * 4.0f) - 2.0f.xxx) * _621, _621) * _591;
            }
            else
            {
                _651 = _548;
                _652 = 0.0f.xxxx;
                _653 = 0.0f.xxxx;
                _654 = 0.0f.xxxx;
            }
            float3 _660 = _376 - (_15_m108.xyz + (_448 * (-_15_m110.z)));
            float _674 = max(clamp((max(abs(_660.x), abs(_660.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_660.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _754;
            float4 _755;
            float4 _756;
            float4 _757;
            if (_674 < 1.0f)
            {
                float3 _683 = ((_376 * 0.5f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _685 = _683 - floor(_683);
                float4 _689 = _41.SampleLevel(_21, _685, 0.0f);
                float _691 = _575 * (1.0f - _674);
                float _695 = _15_m109.y * 0.5f;
                float _700 = _685.x;
                float _701 = clamp(_685.y, _695, 1.0f - _695) * 0.3333333432674407958984375f;
                float _702 = _685.z;
                float4 _705 = _42.SampleLevel(_20, float3(_700, _701, _702), 0.0f);
                float _721 = _689.x;
                float _732 = _689.y;
                float _743 = _689.z;
                _754 = _651 + (_705.w * _691);
                _755 = _652 + (float4(((_42.SampleLevel(_20, float3(_700, _701 + 0.666666686534881591796875f, _702), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _743, _743) * _691);
                _756 = _653 + (float4(((_42.SampleLevel(_20, float3(_700, _701 + 0.3333333432674407958984375f, _702), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _732, _732) * _691);
                _757 = _654 + (float4(((_705.xyz * 4.0f) - 2.0f.xxx) * _721, _721) * _691);
            }
            else
            {
                _754 = _651;
                _755 = _652;
                _756 = _653;
                _757 = _654;
            }
            float4 _840;
            float4 _841;
            float4 _842;
            float _843;
            if (_674 > 0.0f)
            {
                float3 _766 = ((_376 * 0.125f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _769 = _15_m109.xyz * 0.5f;
                float3 _771 = clamp(_766 - floor(_766), _769, 1.0f.xxx - _769);
                float4 _775 = _43.SampleLevel(_21, _771, 0.0f);
                float _777 = _674 * (1.0f - _548);
                float _781 = _15_m109.y * 0.5f;
                float _786 = _771.x;
                float _787 = clamp(_771.y, _781, 1.0f - _781) * 0.3333333432674407958984375f;
                float _788 = _771.z;
                float4 _791 = _44.SampleLevel(_20, float3(_786, _787, _788), 0.0f);
                float _807 = _775.x;
                float _818 = _775.y;
                float _829 = _775.z;
                _840 = _755 + (float4(((_44.SampleLevel(_20, float3(_786, _787 + 0.666666686534881591796875f, _788), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _829, _829) * _777);
                _841 = _756 + (float4(((_44.SampleLevel(_20, float3(_786, _787 + 0.3333333432674407958984375f, _788), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _818, _818) * _777);
                _842 = _757 + (float4(((_791.xyz * 4.0f) - 2.0f.xxx) * _807, _807) * _777);
                _843 = _754 + (_791.w * _777);
            }
            else
            {
                _840 = _755;
                _841 = _756;
                _842 = _757;
                _843 = _754;
            }
            float _846 = clamp((_843 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _850 = _840;
            _851 = _841;
            _852 = _842;
            _853 = _846 - _548;
            _854 = (_846 + _548) * 0.5f;
        }
        else
        {
            _850 = 0.0f.xxxx;
            _851 = 0.0f.xxxx;
            _852 = 0.0f.xxxx;
            _853 = 0.0f;
            _854 = 1.0f;
        }
        float4 _874 = _852 + float4(_15_m111.x * _854, (_15_m111.y * _854) + ((_15_m111.w * _853) * 0.5f), _15_m111.z * _854, (_15_m111.w * _854) + ((_15_m111.y * _853) * 0.375f));
        float4 _894 = _851 + float4(_15_m112.x * _854, (_15_m112.y * _854) + ((_15_m112.w * _853) * 0.5f), _15_m112.z * _854, (_15_m112.w * _854) + ((_15_m112.y * _853) * 0.375f));
        float4 _914 = _850 + float4(_15_m113.x * _854, (_15_m113.y * _854) + ((_15_m113.w * _853) * 0.5f), _15_m113.z * _854, (_15_m113.w * _854) + ((_15_m113.y * _853) * 0.375f));
        float4 _918 = float4(_510, 1.0f);
        float3 _924 = max(float3(dot(_874, _918), dot(_894, _918), dot(_914, _918)), 0.0f.xxx) * _518;
        float3 _932 = ((_874.xyz * 0.2125999927520751953125f) + (_894.xyz * 0.715200006961822509765625f)) + (_914.xyz * 0.072200000286102294921875f);
        float3 _936 = _932 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_932, _932)));
        float4 _941 = float4(_936.x, abs(_936.y), _936.z, 1.0f);
        float3 _946 = max(float3(dot(_874, _941), dot(_894, _941), dot(_914, _941)), 0.0f.xxx);
        float _954 = dot(_924, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
        float3 _961 = lerp(_954.xxx, _924, (clamp((_954 * 10.0f) - 0.100000001490116119384765625f, 0.0f, 1.0f) * 0.5f).xxx);
        _974 = max(_961, 0.001000000047497451305389404296875f.xxx) / max(max(max(_961.x, _961.y), _961.z), 0.001000000047497451305389404296875f).xxx;
        _975 = max(max(max(_946.x, _946.y), _946.z), 0.0f) * _518;
    }
    else
    {
        _974 = _15_m84.xyz;
        _975 = _518;
    }
    float3 _991 = _403 * 0.959999978542327880859375f;
    float3 _992 = lerp(_48.SampleLevel(_20, _423.xy, 0.0f).xyz, _48.SampleLevel(_20, _423.xy + float2(0.03125f, 0.0f), 0.0f).xyz, (_417 - _418).xxx) * 0.959999978542327880859375f;
    bool _999 = (1.0f - max(_18_m0_Element0._m1.y, _18_m0_Element0._m1.z)) < 0.9900000095367431640625f;
    float2 _1012 = (_6.xy / max(_6.z, 9.9999999392252902907785028219223e-09f).xx) - (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx);
    _1012.y = -_1012.y;
    float2 _1028 = lerp(((sqrt(sqrt(abs(_1012 * 0.5f))) * float2(int2(sign(_1012)))) * 0.5f) + 0.5f.xx, 0.5f.xx, float(_999).xx);
    float4 _1030 = float4(_1028.x, _1028.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _1030.z = 1.0f;
    _1030.w = _999 ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _1043 = lerp(-_29_m0.xyz, _15_m93.xyz, _15_m83.w.xxx);
    float3 _1057 = lerp(_29_m3.xyz, _15_m87.xyz, _15_m94.y.xxx);
    float3 _1063 = _1057 * lerp(_29_m3.w, _15_m87.w, _15_m94.w);
    float4 _1066 = _37.Load(int3(_486, 0));
    float _1071 = _1066.y;
    float _1074 = lerp(lerp(1.0f, _1066.x, _33_m6.x), 1.0f, _15_m83.z);
    float _1075 = dot(_510, _1043);
    float3 _1082 = _992 * _15_m82.z;
    float3 _1083 = _1082 * 0.64999997615814208984375f;
    float4 _1118 = _47.SampleLevel(_20, float2((clamp(lerp(_1075, ((-_1075) * ((_1075 * 0.5f) - 1.0f)) + 0.5f, (clamp(-dot(normalize(float3(_1043.x, 6.103515625e-05f, _1043.z)).xz, normalize(_448.xz)), 0.0f, 1.0f) * smoothstep(0.25f, 0.75f, 1.0f - abs(_448.y))) * (1.0f - _15_m94.x)) + (_15_m93.w * _15_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1119 = _1118.w;
    float _1121 = _1118.x;
    float _1122 = _1118.y;
    float _1123 = _1118.z;
    float _1128 = max(max(_1121, _1122), _1123) - min(min(_1121, _1122), _1123);
    float _1130 = smoothstep(0.25f, 1.0f, dot(_510, _448));
    float _1137 = min(min(_1071, 1.0f), _1119);
    float3 _1142 = ((clamp(dot(_510, _15_m88.xyz) + _15_m89.x, 0.0f, 1.0f) * _15_m89.y) + _15_m89.z).xxx * lerp(_974, 1.0f.xxx, (_15_m83.y * _1137).xxx);
    float3 _1144 = _1137.xxx;
    float3 _1167 = _1074.xxx;
    float3 _1169 = lerp(lerp(lerp(dot(_1083, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1083, 1.2000000476837158203125f.xxx), _1082, clamp((_1071 * _1130) + _1119, 0.0f, 1.0f).xxx), _991, _1144);
    float3 _1175 = _1169 * ((1.0f - _1128).xxx + (_1118.xyz * _1128));
    float3 _1184 = lerp(lerp(_1082, lerp(dot(_991, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _991, 1.2000000476837158203125f.xxx), (_1130 * _1071).xxx), _1175 * clamp(dot(_1169, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1175, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1167);
    float4 _1188 = float4(_1184, _1074);
    float _1194 = (1.0f - _46_m6) + (_405 * _46_m6);
    float3 _1195 = (lerp((_1142 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _975), 1.5f), clamp(_975, 1.25f, 1.75f), _15_m83.x)) * _15_m82.w, (lerp(dot(_1063, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1063, _1144) + ((_1142 * clamp(_975, 0.0f, 1.5f)) * ((1.0f - _15_m94.y).xxx + (_1057 * _15_m94.y)))) * _15_m82.y, _1167) * _1184) * _1194;
    float _1196 = dot(_1195, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1199 = clamp(_1196 - 0.5f, 0.0f, 0.5f);
    float3 _1235 = normalize(cross(_448, lerp(float3(_15_m91.xy, 0.0f), (float3(_13_m0[0].x, _13_m0[0].y, _13_m0[0].z) * _15_m91.x) + (float3(_13_m0[1].x, _13_m0[1].y, _13_m0[1].z) * _15_m91.y), _15_m97.w.xxx)));
    float _1241 = dot(_334, _510);
    float _1243 = 1.0f - abs(_1241);
    float2 _1266 = float2(_480);
    float2 _1268 = floor(_1266 * 0.03125f);
    int _1276 = int((_1268.x + (_1268.y * _31_m9)) * 8.0f);
    float _1283 = floor(_316 - (_15_m3.y * _31_m15));
    float _1287 = clamp(_1283, 0.0f, _31_m11 - 1.0f);
    int _1289 = int(_1287 * 8.0f);
    float3 _1291;
    _1291 = lerp(_1196.xxx, _1195, ((_1199 * _1199) + 1.0f).xxx) + ((((_15_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _15_m91.w), lerp(0.89999997615814208984375f, 0.5f, _15_m91.w), _1243)) * _15_m90.w) * min(min(clamp(dot(_383, _1235) + 1.0f, 0.0f, 1.0f), 1.0f), _1071)) * (lerp(0.25f.xxx, _991, _15_m91.z.xxx) * clamp(dot(_1235, _510), 0.0f, 1.0f)));
    float3 _1292;
    [loop]
    for (int _1294 = 0; _1294 < int(SourceLightWordCount()); _1291 = _1292, _1294++)
    {
        uint _1315 = SourceLightMask(uint(_1294));
        uint _1316 = uint(_1294);
        _1292 = _1291;
        uint _1321;
        float3 _1318;
        [loop]
        for (uint _1320 = _1315; _1320 != 0u; _1292 = _1318, _1320 = _1321)
        {
            uint _1325 = firstbitlow(_1320);
            _1321 = _1320 ^ (1u << (_1325 & 31u));
            int _1331 = int((32u * _1316) + _1325) * 8;
            int _1334 = _1331 + 1;
            int _1337 = _1331 + 2;
            int _1340 = _1331 + 3;
            int _1343 = _1331 + 4;
            int _1346 = _1331 + 5;
            int _1349 = _1331 + 6;
            uint _1356 = uint(SourceLightRecord(_1346).w);
            float _1431;
            if ((_1356 & 1u) == 1u)
            {
                uint _1362 = asuint(SourceLightRecord(_1346).x);
                uint _1369 = asuint(SourceLightRecord(_1346).y);
                uint _1376 = asuint(SourceLightRecord(_1346).z);
                uint _1383 = asuint(SourceLightRecord(_1349).x);
                uint _1390 = asuint(SourceLightRecord(_1349).y);
                uint _1397 = asuint(SourceLightRecord(_1349).z);
                float3 _1416 = abs(mul(float4(_376 - SourceLightRecord(_1334).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1362).x, spvUnpackHalf2x16(_1376).x, spvUnpackHalf2x16(_1390).x, 0.0f), float4(spvUnpackHalf2x16(_1362 >> 16u).x, spvUnpackHalf2x16(_1376 >> 16u).x, spvUnpackHalf2x16(_1390 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1369).x, spvUnpackHalf2x16(_1383).x, spvUnpackHalf2x16(_1397).x, 0.0f), float4(spvUnpackHalf2x16(_1369 >> 16u).x, spvUnpackHalf2x16(_1383 >> 16u).x, spvUnpackHalf2x16(_1397 >> 16u).x, 0.0f))).xyz);
                float _1423 = SourceLightRecord(_1331 + 7).x * 0.5f;
                float _1429 = 1.0f - clamp((max(max(_1416.x, _1416.y), _1416.z) - (_1423 + 0.5f)) / (0.5f - _1423), 0.0f, 1.0f);
                _1431 = _1429 * _1429;
            }
            else
            {
                _1431 = 1.0f;
            }
            if (false || (_1431 < 0.001000000047497451305389404296875f))
            {
                _1318 = _1292;
                continue;
            }
            float3 _2062;
            do
            {
                uint _1439 = uint(SourceLightRecord(_1331).w);
                [branch]
                if (_1439 >= 4u)
                {
                    _2062 = _1292;
                    break;
                }
                float3 _2061;
                if (SourceLightRecord(_1331).w < 1.5f)
                {
                    float3 _2060;
                    do
                    {
                        uint _1450 = asuint(SourceLightRecord(_1340).w);
                        if ((_1450 == 16u) || ((SourceLightRecord(_1340).z + _15_m94.z) < 0.5f))
                        {
                            _2060 = _1292;
                            break;
                        }
                        bool _1461 = (_1439 & 1u) == 0u;
                        bool _1465 = (!_1461) && (SourceLightRecord(_1337).z > 0.0f);
                        bool _1466 = _1450 == 4u;
                        float _1467 = float(_1461);
                        float _1475 = (0.5f + (0.5f * SourceLightRecord(_1337).y)) - abs(SourceLightRecord(_1337).x);
                        float _1476 = SourceLightRecord(_1337).y - _1475;
                        float _1483 = abs(max((1.0f - abs(_1475)) - abs(_1476), 0.00048828125f));
                        float3 _1487 = normalize(float3(_1475, _1476, (SourceLightRecord(_1337).x >= 0.0f) ? _1483 : (-_1483)));
                        float _1493 = lerp(SourceLightRecord(_1349).w, max(2.0f * SourceLightRecord(_1343).y, 0.100000001490116119384765625f), float(_1466));
                        float3 _1498 = SourceLightRecord(_1334).xyz - _376;
                        float3 _1499 = -_1487;
                        float3 _1504 = lerp(_1498, _1499 * dot(_1498, _1499), (float(_1466 && (SourceLightRecord(_1343).z > 0.5f)) * _1467).xxx);
                        float _1505 = dot(_1504, _1504);
                        float _1506 = rsqrt(_1505);
                        float3 _1507 = _1504 * _1506;
                        float3 _1540;
                        float _1541;
                        if (_1465)
                        {
                            float3 _1511 = (_1487 * SourceLightRecord(_1337).z) * 0.5f;
                            float3 _1512 = _1504 - _1511;
                            float3 _1513 = _1504 + _1511;
                            float _1514 = length(_1512);
                            float _1515 = length(_1513);
                            float3 _1524 = normalize(cross(cross(_1487, _1507), _1487));
                            _1540 = _1524;
                            _1541 = ((1.0f / ((((_1514 * _1515) + dot(_1512, _1513)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_1524, _1512) / _1514) + (dot(_1524, _1513) / _1515)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1337).z * _1506, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _1540 = _1507;
                            _1541 = 1.0f;
                        }
                        float _1563;
                        if (_1493 < 0.0f)
                        {
                            float _1551 = _1505 * (SourceLightRecord(_1334).w * SourceLightRecord(_1334).w);
                            float _1554 = clamp(1.0f - (_1551 * _1551), 0.0f, 1.0f);
                            _1563 = lerp(1.0f / (_1505 + 1.0f), _1541, float(_1465)) * (_1554 * _1554);
                        }
                        else
                        {
                            float3 _1557 = _1504 * SourceLightRecord(_1334).w;
                            _1563 = _1541 * pow(1.0f - clamp(dot(_1557, _1557), 0.0f, 1.0f), _1493);
                        }
                        float _1568 = clamp((dot(_1540, _1499) - SourceLightRecord(_1337).z) * SourceLightRecord(_1337).w, 0.0f, 1.0f);
                        float _1572 = (_1563 * lerp(1.0f, _1568 * _1568, _1467)) * _1431;
                        float3 _2059;
                        do
                        {
                            float3 _2058;
                            [branch]
                            if (_1572 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_1466)
                                {
                                    _2059 = lerp(_1292, SourceLightRecord(_1331).xyz, (_1572 * SourceLightRecord(_1343).x).xxx);
                                    break;
                                }
                                float _1585 = dot(_510, _1540);
                                float _1586 = clamp(_1585, 0.0f, 1.0f);
                                float _1985;
                                if (_1450 != 0u)
                                {
                                    bool _1592 = _1461 || ((_1356 & 2u) != 0u);
                                    int _1642;
                                    if (_1592)
                                    {
                                        _1642 = int(SourceLightRecord(_1340).x);
                                    }
                                    else
                                    {
                                        uint _1599 = asuint(SourceLightRecord(_1337).w);
                                        uint _1600 = asuint(SourceLightRecord(_1340).x);
                                        float3 _1601 = _376 - SourceLightRecord(_1334).xyz;
                                        float3 _1602 = abs(_1601);
                                        float _1603 = _1602.x;
                                        float _1604 = _1602.y;
                                        float _1606 = _1602.z;
                                        int _1639;
                                        if ((_1603 > _1604) && (_1603 > _1606))
                                        {
                                            _1639 = int((_1601.x > 0.0f) ? (_1599 & 1023u) : ((_1599 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _1638;
                                            if (_1604 > _1606)
                                            {
                                                _1638 = int((_1601.y > 0.0f) ? ((_1599 >> 20u) & 1023u) : (_1600 & 1023u));
                                            }
                                            else
                                            {
                                                _1638 = int((_1601.z > 0.0f) ? ((_1600 >> 10u) & 1023u) : ((_1600 >> 20u) & 1023u));
                                            }
                                            _1639 = _1638;
                                        }
                                        _1642 = (_1639 == 1023) ? (-1) : _1639;
                                    }
                                    bool _1643 = _1642 >= 0;
                                    float _1984;
                                    if (_1643)
                                    {
                                        float3 _1647 = _376 - SourceLightRecord(_1334).xyz;
                                        uint _1657 = asuint(_33_m11.x) + (uint(_1642) * 96u);
                                        uint _1659 = (_1657 + 64u) >> 2u;
                                        uint _1662 = _1659 + 1u;
                                        uint _1665 = _1659 + 2u;
                                        uint _1668 = _1659 + 3u;
                                        float4 _1672 = asfloat(uint4(_36.Load<uint>(_1659 * 4 + 0), _36.Load<uint>(_1662 * 4 + 0), _36.Load<uint>(_1665 * 4 + 0), _36.Load<uint>(_1668 * 4 + 0)));
                                        uint _1680 = _1657 >> 2u;
                                        uint _1695 = (_1657 + 16u) >> 2u;
                                        uint _1710 = (_1657 + 32u) >> 2u;
                                        uint _1725 = (_1657 + 48u) >> 2u;
                                        float4 _1745 = mul(transpose(float4x4(asfloat(uint4(_36.Load<uint>(_1680 * 4 + 0), _36.Load<uint>((_1680 + 1u) * 4 + 0), _36.Load<uint>((_1680 + 2u) * 4 + 0), _36.Load<uint>((_1680 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1695 * 4 + 0), _36.Load<uint>((_1695 + 1u) * 4 + 0), _36.Load<uint>((_1695 + 2u) * 4 + 0), _36.Load<uint>((_1695 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1710 * 4 + 0), _36.Load<uint>((_1710 + 1u) * 4 + 0), _36.Load<uint>((_1710 + 2u) * 4 + 0), _36.Load<uint>((_1710 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1725 * 4 + 0), _36.Load<uint>((_1725 + 1u) * 4 + 0), _36.Load<uint>((_1725 + 2u) * 4 + 0), _36.Load<uint>((_1725 + 3u) * 4 + 0))))), float4((_376 - ((_1647 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1647, _1647)))) * _1672.x)) + (_382 * (_1672.y * 5.0f)), 1.0f));
                                        float3 _1749 = _1745.xyz / _1745.w.xxx;
                                        uint _1751 = (_1657 + 80u) >> 2u;
                                        float4 _1764 = asfloat(uint4(_36.Load<uint>(_1751 * 4 + 0), _36.Load<uint>((_1751 + 1u) * 4 + 0), _36.Load<uint>((_1751 + 2u) * 4 + 0), _36.Load<uint>((_1751 + 3u) * 4 + 0)));
                                        float2 _1765 = _1749.xy;
                                        float2 _1767 = _1764.xy;
                                        float3 _1771 = _1749.xyz;
                                        bool3 _1772 = bool3(_1771.x <= 0.0f.xxx.x, _1771.y <= 0.0f.xxx.y, _1771.z <= 0.0f.xxx.z);
                                        bool3 _1773 = bool3(_1771.x >= 1.0f.xxx.x, _1771.y >= 1.0f.xxx.y, _1771.z >= 1.0f.xxx.z);
                                        float _1776 = _1749.z;
                                        float2 _1787 = ((_1765 * (_1764.zw - _1767)) + _1767).xy * _33_m10.zw;
                                        float2 _1789 = floor(_1787 + 0.5f.xx);
                                        float2 _1790 = _1787 - _1789;
                                        float _1791 = _1790.x;
                                        float _1792 = _1791 + 0.5f;
                                        float _1793 = _1792 * _1792;
                                        float _1796 = 1.0f - _1791;
                                        float _1797 = min(_1791, 0.0f);
                                        float _1800 = _1791 + 1.0f;
                                        float _1801 = max(_1791, 0.0f);
                                        float _1812 = _1790.y;
                                        float _1813 = _1812 + 0.5f;
                                        float _1814 = _1813 * _1813;
                                        float _1817 = 1.0f - _1812;
                                        float _1818 = min(_1812, 0.0f);
                                        float _1821 = _1812 + 1.0f;
                                        float _1822 = max(_1812, 0.0f);
                                        float3 _1834 = float3(0.1599999964237213134765625f * _1796, 0.1599999964237213134765625f * ((_1800 - (_1801 * _1801)) + 1.0f), _1793 * 0.07999999821186065673828125f);
                                        float3 _1835 = float3(0.1599999964237213134765625f * ((_1793 * 0.5f) - _1791), 0.1599999964237213134765625f * ((_1796 - (_1797 * _1797)) + 1.0f), 0.1599999964237213134765625f * _1800) + _1834;
                                        float3 _1837 = float3(0.1599999964237213134765625f * _1817, 0.1599999964237213134765625f * ((_1821 - (_1822 * _1822)) + 1.0f), _1814 * 0.07999999821186065673828125f);
                                        float3 _1838 = float3(0.1599999964237213134765625f * ((_1814 * 0.5f) - _1812), 0.1599999964237213134765625f * ((_1817 - (_1818 * _1818)) + 1.0f), 0.1599999964237213134765625f * _1821) + _1837;
                                        float3 _1844 = ((_1834 / _1835) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.xxx;
                                        float3 _1846 = ((_1837 / _1838) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.yyy;
                                        float2 _1848 = _1789 * _33_m10.xy;
                                        float _1849 = _1844.x;
                                        float _1850 = _1846.x;
                                        float _1853 = _1844.y;
                                        float _1856 = _1844.z;
                                        float _1859 = _1846.y;
                                        float _1866 = _1846.z;
                                        float _1873 = _1835.x;
                                        float _1874 = _1838.x;
                                        float _1876 = _1835.y;
                                        float _1878 = _1835.z;
                                        float _1880 = _1838.y;
                                        float _1884 = _1838.z;
                                        float _1942 = (((((((_1873 * _1874) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1849, _1850), _303).xy, _1776)) + ((_1876 * _1874) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1853, _1850), _303).xy, _1776))) + ((_1878 * _1874) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1856, _1850), _303).xy, _1776))) + ((_1873 * _1880) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1849, _1859), _303).xy, _1776))) + ((_1876 * _1880) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1853, _1859), _303).xy, _1776))) + ((_1878 * _1880) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1856, _1859), _303).xy, _1776))) + ((_1873 * _1884) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1849, _1866), _303).xy, _1776));
                                        float4 _1965 = asfloat(uint4(_36.Load<uint>(_1659 * 4 + 0), _36.Load<uint>(_1662 * 4 + 0), _36.Load<uint>(_1665 * 4 + 0), _36.Load<uint>(_1668 * 4 + 0)));
                                        float _1966 = _1965.w;
                                        float2 _1968 = min(_1765, 1.0f.xx - _1765);
                                        _1984 = _1643 ? lerp(1.0f, (any(bool3(_1772.x || _1773.x, _1772.y || _1773.y, _1772.z || _1773.z)) || ((asuint(_1776) & 2147483647u) > 2139095040u)) ? 1.0f : ((_1942 + ((_1876 * _1884) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1853, _1866), _303).xy, _1776))) + ((_1878 * _1884) * _34.SampleCmpLevelZero(_22, float3(_1848 + float2(_1856, _1866), _303).xy, _1776))), _1592 ? min(_1966, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_1965.z - _1745.w) * 0.25f, min(_1968.x, _1968.y)))) : _1966) : 1.0f;
                                    }
                                    else
                                    {
                                        _1984 = clamp(dot(_383, _1540) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _1985 = _1984;
                                }
                                else
                                {
                                    _1985 = 1.0f;
                                }
                                float _2047;
                                float3 _2048;
                                float _2049;
                                float3 _2050;
                                float3 _2051;
                                [branch]
                                if (_1450 == 0u)
                                {
                                    float3 _1992 = SourceLightRecord(_1331).xyz * _1572;
                                    float3 _2005 = _1188.xyz;
                                    _2047 = _1572;
                                    _2048 = (SourceLightRecord(_1331).xyz * ((1.0f - SourceLightRecord(_1343).y) + ((1.0f / max(1.0f, max(max(_1992.x, _1992.y), _1992.z) * lerp(0.75f, 0.5f, 1.0f - _1074))) * SourceLightRecord(_1343).y))) * lerp(0.25f * SourceLightRecord(_1343).x, 1.0f, clamp(_1585 + 0.5f, 0.0f, 1.0f));
                                    _2049 = _1586;
                                    _2050 = _2005;
                                    _2051 = _2005;
                                }
                                else
                                {
                                    float _2043;
                                    float _2044;
                                    float3 _2045;
                                    float3 _2046;
                                    if (_1450 == 3u)
                                    {
                                        _2043 = _1572 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_1343).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_1343).x), _1243) * _1985);
                                        _2044 = clamp(dot(_510, -normalize(cross(_448, cross(_448, _1540)))), 0.0f, 1.0f);
                                        _2045 = lerp(0.5f.xxx, _991, SourceLightRecord(_1343).y.xxx);
                                        _2046 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _2030 = _1450 == 1u;
                                        float _2039;
                                        float3 _2040;
                                        if (_2030)
                                        {
                                            _2039 = clamp(clamp(_1585 + SourceLightRecord(_1343).x, -1.0f, 1.0f), 0.0f, 1.0f) * _1985;
                                            _2040 = _992 * SourceLightRecord(_1343).y;
                                        }
                                        else
                                        {
                                            _2039 = _1586;
                                            _2040 = 0.0f.xxx;
                                        }
                                        bool3 _2041 = _2030.xxx;
                                        _2043 = _1572;
                                        _2044 = _2039;
                                        _2045 = float3(_2041.x ? _991.x : 0.0f.xxx.x, _2041.y ? _991.y : 0.0f.xxx.y, _2041.z ? _991.z : 0.0f.xxx.z);
                                        _2046 = _2040;
                                    }
                                    _2047 = _2043;
                                    _2048 = SourceLightRecord(_1331).xyz;
                                    _2049 = _2044;
                                    _2050 = _2045;
                                    _2051 = _2046;
                                }
                                _2058 = _1292 + (((_2048 * _2047) * lerp(_2051, _2050, _2049.xxx)) * _1194);
                            }
                            else
                            {
                                _2058 = _1292;
                            }
                            _2059 = _2058;
                            break;
                        } while(false);
                        _2060 = _2059;
                        break;
                    } while(false);
                    _2061 = _2060;
                }
                else
                {
                    _2061 = _1292;
                }
                _2062 = _2061;
                break;
            } while(false);
            _1318 = _2062;
        }
    }
    float3 _2102;
    [branch]
    if (_46_m12 > 0.5f)
    {
        _2102 = lerp(lerp(0.5f.xxx, lerp(dot(_1291, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1291, _46_m14.xxx), _46_m15.xxx) * _46_m13, _46_m26.xyz, _46_m26.w.xxx) + ((_46_m27.xyz * smoothstep(1.0f - _46_m16, 1.0f, 1.0f - clamp(_1241, 0.0f, 1.0f))) * _46_m17);
    }
    else
    {
        _2102 = _1291;
    }
    float4 _2109 = float4(_2102 * _15_m20.y, _405);
    _2109.w = (_46_m8 == 1.0f) ? _405 : 1.0f;
    float4 _2498;
    [branch]
    if (_15_m94.w < 0.5f)
    {
        float3 _2118 = -_334;
        float _2135 = _376.y * _15_m46.w;
        float _2140 = max(0.00999999977648258209228515625f, _2135 + _15_m47.w);
        float3 _2154 = exp(_15_m45.xyz * ((-max(0.0f, (_335 * _15_m44.w) - _15_m43.w)) * (((1.0f - exp(-_2140)) / _2140) * exp(_2135 + _15_m48.w))));
        float _2157 = dot(_2118, _15_m44.xyz);
        float _2163 = _15_m45.w * _15_m45.w;
        float _2167 = (1.0f + _2163) - ((2.0f * _15_m45.w) * _2157);
        float3 _2490;
        float _2491;
        if (_15_m55.z > 0.0f)
        {
            uint3 _2212 = (uint3(int3(_483, _484, int(_15_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _2213 = _2212.y;
            uint _2214 = _2212.z;
            uint _2217 = _2212.x + (_2213 * _2214);
            uint _2219 = _2213 + (_2214 * _2217);
            uint _2221 = _2214 + (_2217 * _2219);
            uint _2223 = _2217 + (_2219 * _2221);
            float _2248 = dot(_2118, -_13_m0[2].xyz);
            float3 _2255 = _376 - _13_m11.xyz;
            float _2257 = (_15_m55.w * ((_2248 > 5.9604644775390625e-08f) ? (1.0f / _2248) : 0.0f)) * (1.0f / _335);
            float _2258 = _2255.y;
            float _2259 = _2257 * _2258;
            float _2261 = _13_m11.y + _2259;
            float _2262 = _2258 - _2259;
            float _2264 = (1.0f - _2257) * _335;
            float _2278 = max(-127.0f, _15_m49.z * _2262);
            float _2302 = max(-127.0f, _15_m52.x * _2262);
            float _2313 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_2261 - _15_m49.x)))) * ((abs(_2278) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2278)) / _2278) : (0.693147182464599609375f - (0.2402265071868896484375f * _2278)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_2261 - _15_m52.z)))) * ((abs(_2302) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2302)) / _2302) : (0.693147182464599609375f - (0.2402265071868896484375f * _2302))));
            float _2335 = clamp((_335 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2338 = clamp((max(clamp(exp2(-(_2313 * _2264)), 0.0f, 1.0f), _15_m51.w) + clamp((_335 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2335, 0.0f, 1.0f);
            float4 _2378 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _51.SampleLevel(_20, float3((_1266 + ((((float3(uint3(_2223, _2219 + (_2221 * _2223), _307) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _15_m59.w).xy) * _15_m57.xy, (log2((_316 * _15_m56.x) + _15_m56.y) * _15_m56.z) / _15_m55.z), 0.0f), clamp((_316 - _15_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            float _2380 = _2378.w;
            _2490 = _2378.xyz + (((_15_m51.xyz * (1.0f - _2338)) + (((_15_m54.xyz * pow(clamp(dot(_334, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2313 * max(_2264 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2335))) * _2380);
            _2491 = _2380 * _2338;
        }
        else
        {
            float3 _2384 = _376 - _13_m11.xyz;
            float _2386 = _2384.y;
            float _2400 = max(-127.0f, _15_m49.z * _2386);
            float _2424 = max(-127.0f, _15_m52.x * _2386);
            float _2435 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_13_m11.y - _15_m49.x)))) * ((abs(_2400) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2400)) / _2400) : (0.693147182464599609375f - (0.2402265071868896484375f * _2400)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_13_m11.y - _15_m52.z)))) * ((abs(_2424) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2424)) / _2424) : (0.693147182464599609375f - (0.2402265071868896484375f * _2424))));
            float _2457 = clamp((_335 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2460 = clamp((max(clamp(exp2(-(_2435 * _335)), 0.0f, 1.0f), _15_m51.w) + clamp((_335 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2457, 0.0f, 1.0f);
            _2490 = (_15_m51.xyz * (1.0f - _2460)) + (((_15_m54.xyz * pow(clamp(dot(_334, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2435 * max(_335 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2457));
            _2491 = _2460;
        }
        float3 _2496 = (_2109.xyz * (_2154 * _2491)) + ((((clamp(((_15_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2157 * _2157)))) + _15_m48.xyz) + (_15_m47.xyz * ((1.0f - _2163) / max((12.56637096405029296875f * _2167) * sqrt(_2167), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2154)) * _2491) + _2490);
        _2498 = float4(_2496.x, _2496.y, _2496.z, _2109.w);
    }
    else
    {
        _2498 = _2109;
    }
    _10 = _2498;
    _11 = _1030;
}


float4 EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);

    gl_FragCoord = input.position;
    gl_FragCoord.y = GetViewUniforms().viewportSize.y * 1 - gl_FragCoord.y;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    _3 = input.uv;
    _4 = SourceRelativeReferencePosition(input, input.custom0.xyz);
    _5 = input.custom1.xyz;
    _6 = mul(SourceRelativeToClip(false), float4(_4, 1)).xyw;
    _7 = mul(SourceRelativeToClip(false), float4(_4, 1)).xyw;
    _9 = 0u;
    frag_main();
    return _10;
}
