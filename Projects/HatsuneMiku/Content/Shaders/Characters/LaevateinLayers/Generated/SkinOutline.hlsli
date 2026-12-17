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

static float _307;
static float _310;
static uint _311;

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
static const _17 _18_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fc3cu), asfloat(0x0007f6a5u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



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



// Captured constant buffer _45_46 (368 bytes).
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
static const float _46_m30 = asfloat(0x3f333333u);
static const float _46_m31 = asfloat(0x00000000u);
static const float _46_m32 = asfloat(0x00000000u);
static const float _46_m33 = asfloat(0x00000000u);
static const float4 _46_m34 = float4(asfloat(0x3ec33d2du), asfloat(0x3dff8861u), asfloat(0x3e0dc105u), asfloat(0x3f800000u));
static const float _46_m35 = asfloat(0x3f19999au);
static const float _46_m36 = asfloat(0x3da3d70au);
static const float _46_m37 = asfloat(0x3f000000u);
static const float _46_m38 = asfloat(0x3fc00000u);
static const float _46_m39 = asfloat(0x3f800000u);
static const float _46_m40 = asfloat(0x00000000u);
static const float _46_m41 = asfloat(0x00000000u);
static const float _46_m42 = asfloat(0x00000000u);
static const float4 _46_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _46_m44 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _46_m45 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _46_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _46_m47 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _46_m48 = asfloat(0x00000000u);
static const float _46_m49 = asfloat(0x00000000u);
static const float _46_m50 = asfloat(0x00000000u);
static const float _46_m51 = asfloat(0x00000000u);
static const float _46_m52 = asfloat(0x00000000u);
static const float _46_m53 = asfloat(0x00000000u);
static const float _46_m54 = asfloat(0x00000000u);
static const float _46_m55 = asfloat(0x00000000u);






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
    float _320 = 1.0f / gl_FragCoord.w;
    float3 _334 = lerp(-_4, float3(_13_m0[2u].x, _13_m0[2u].y, _13_m0[2u].z), _15_m4.w.xxx);
    float _335 = dot(_334, _334);
    float _337 = rsqrt(max(_335, 9.9999999392252902907785028219223e-09f));
    float3 _338 = _334 * _337;
    float _339 = _335 * _337;
    uint _342 = asuint(_18_m0_Element0._m2.x);
    float4 _360;
    float4 _361;
    if ((asuint(_18_m0_Element0._m1.w) & 16u) != 0u)
    {
        _360 = _27.Load<float4>((_342 + 2u) * 16 + 0);
        _361 = _27.Load<float4>(_342 * 16 + 0);
    }
    else
    {
        _360 = _18_m0_Element0._m0[2];
        _361 = _18_m0_Element0._m0[0];
    }
    float4 _367 = _50.SampleBias(_21, _3, _15_m16);
    float3 _376 = _4 + _13_m11.xyz;
    float3 _380 = _376 - float3(_361.w, _310, _360.w);
    _380.y = 6.103515625e-05f;
    float3 _382 = normalize(_5);
    float3 _383 = normalize(_380);
    bool3 _387 = (_46_m42 != 0.0f).xxx;
    float3 _393 = float3(_46_m43.xyz);
    float3 _398 = (_367.xyz * _46_m24.xyz) * _46_m37;
    float3 _402 = lerp(dot(_398, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _398, _46_m38.xxx);
    float3 _403 = float3(_387.x ? _393.x : _402.x, _387.y ? _393.y : _402.y, _387.z ? _393.z : _402.z);
    float3 _404 = _403 * 12.9200000762939453125f;
    float3 _408 = (pow(abs(_403), 0.4166666567325592041015625f.xxx) * 1.05499994754791259765625f) - 0.054999999701976776123046875f.xxx;
    bool3 _409 = bool3(_403.x <= 0.003130800090730190277099609375f.xxx.x, _403.y <= 0.003130800090730190277099609375f.xxx.y, _403.z <= 0.003130800090730190277099609375f.xxx.z);
    float3 _411 = clamp(float3(_409.x ? _404.x : _408.x, _409.y ? _404.y : _408.y, _409.z ? _404.z : _408.z), 0.0f.xxx, 1.0f.xxx);
    float _415 = _411.z * 31.0f;
    float _416 = floor(_415);
    float2 _420 = ((_411.xy * 31.0f) * float2(0.0009765625f, 0.03125f)) + float2(0.00048828125f, 0.015625f);
    float3 _421 = float3(_420.x, _420.y, _411.z);
    _421.x = _420.x + (_416 * 0.03125f);
    float3 _446 = mul(float3x3(_13_m1[0].xyz, _13_m1[1].xyz, _13_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float4 _453 = mul(_13_m8, float4(_4, 1.0f));
    float _458 = _453.w;
    float2 _461 = _453.xy - ((_15_m9.zw * float2(2.0f, -2.0f)) * _458);
    float3 _465 = float4(_461.x, _461.y, _453.z, _453.w).xyz / _458.xxx;
    float2 _468 = (_465.xy * 0.5f) + 0.5f.xx;
    float3 _469 = float3(_468.x, _468.y, _465.z);
    _469.y = 1.0f - _468.y;
    uint2 _478 = uint2(_469.xy * _15_m0.xy);
    int _481 = int(_478.x);
    int _482 = int(_478.y);
    int2 _484 = int3(_481, _482, 0).xy;
    float2 _489 = (_49.Load(int3(_484, 0)).xy * 2.0f) - 1.0f.xx;
    float _493 = 1.0f - dot(1.0f.xx, abs(_489));
    float3 _495 = float3(_489.x, _493, _489.y);
    float3 _507;
    if (_493 < 0.0f)
    {
        float2 _502 = _495.xz;
        bool2 _503 = bool2(_502.x >= 0.0f.xx.x, _502.y >= 0.0f.xx.y);
        float2 _505 = (1.0f.xx - abs(_495.zx)) * float2(_503.x ? 1.0f.xx.x : (-1.0f).xx.x, _503.y ? 1.0f.xx.y : (-1.0f).xx.y);
        _507 = float3(_505.x, _495.y, _505.y);
    }
    else
    {
        _507 = _495;
    }
    float3 _508 = normalize(_507);
    float _516 = lerp(_15_m22.x, 1.0f, _15_m94.w) * _15_m20.x;
    float3 _972;
    float _973;
    if (_15_m83.y < 0.5f)
    {
        float3 _531 = _376 - (_15_m108.xyz + (_446 * (-_15_m110.w)));
        float _546 = max(min(max((max(abs(_531.x), abs(_531.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_531.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _848;
        float4 _849;
        float4 _850;
        float _851;
        float _852;
        if ((_15_m108.w != 0.0f) && (_546 < 1.0f))
        {
            float3 _559 = _376 - (_15_m108.xyz + (_446 * (-_15_m110.y)));
            float _573 = max(clamp((max(abs(_559.x), abs(_559.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_559.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _649;
            float4 _650;
            float4 _651;
            float4 _652;
            if (_573 < 1.0f)
            {
                float3 _582 = ((_376 * 2.0f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _584 = _582 - floor(_582);
                float4 _588 = _39.SampleLevel(_21, _584, 0.0f);
                float _589 = 1.0f - _573;
                float _593 = _15_m109.y * 0.5f;
                float _598 = _584.x;
                float _599 = clamp(_584.y, _593, 1.0f - _593) * 0.3333333432674407958984375f;
                float _600 = _584.z;
                float4 _603 = _40.SampleLevel(_20, float3(_598, _599, _600), 0.0f);
                float _619 = _588.x;
                float _629 = _588.y;
                float _639 = _588.z;
                _649 = _546 + (_603.w * _589);
                _650 = float4(((_40.SampleLevel(_20, float3(_598, _599 + 0.666666686534881591796875f, _600), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _639, _639) * _589;
                _651 = float4(((_40.SampleLevel(_20, float3(_598, _599 + 0.3333333432674407958984375f, _600), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _629, _629) * _589;
                _652 = float4(((_603.xyz * 4.0f) - 2.0f.xxx) * _619, _619) * _589;
            }
            else
            {
                _649 = _546;
                _650 = 0.0f.xxxx;
                _651 = 0.0f.xxxx;
                _652 = 0.0f.xxxx;
            }
            float3 _658 = _376 - (_15_m108.xyz + (_446 * (-_15_m110.z)));
            float _672 = max(clamp((max(abs(_658.x), abs(_658.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_658.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _752;
            float4 _753;
            float4 _754;
            float4 _755;
            if (_672 < 1.0f)
            {
                float3 _681 = ((_376 * 0.5f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _683 = _681 - floor(_681);
                float4 _687 = _41.SampleLevel(_21, _683, 0.0f);
                float _689 = _573 * (1.0f - _672);
                float _693 = _15_m109.y * 0.5f;
                float _698 = _683.x;
                float _699 = clamp(_683.y, _693, 1.0f - _693) * 0.3333333432674407958984375f;
                float _700 = _683.z;
                float4 _703 = _42.SampleLevel(_20, float3(_698, _699, _700), 0.0f);
                float _719 = _687.x;
                float _730 = _687.y;
                float _741 = _687.z;
                _752 = _649 + (_703.w * _689);
                _753 = _650 + (float4(((_42.SampleLevel(_20, float3(_698, _699 + 0.666666686534881591796875f, _700), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _741, _741) * _689);
                _754 = _651 + (float4(((_42.SampleLevel(_20, float3(_698, _699 + 0.3333333432674407958984375f, _700), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _730, _730) * _689);
                _755 = _652 + (float4(((_703.xyz * 4.0f) - 2.0f.xxx) * _719, _719) * _689);
            }
            else
            {
                _752 = _649;
                _753 = _650;
                _754 = _651;
                _755 = _652;
            }
            float4 _838;
            float4 _839;
            float4 _840;
            float _841;
            if (_672 > 0.0f)
            {
                float3 _764 = ((_376 * 0.125f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _767 = _15_m109.xyz * 0.5f;
                float3 _769 = clamp(_764 - floor(_764), _767, 1.0f.xxx - _767);
                float4 _773 = _43.SampleLevel(_21, _769, 0.0f);
                float _775 = _672 * (1.0f - _546);
                float _779 = _15_m109.y * 0.5f;
                float _784 = _769.x;
                float _785 = clamp(_769.y, _779, 1.0f - _779) * 0.3333333432674407958984375f;
                float _786 = _769.z;
                float4 _789 = _44.SampleLevel(_20, float3(_784, _785, _786), 0.0f);
                float _805 = _773.x;
                float _816 = _773.y;
                float _827 = _773.z;
                _838 = _753 + (float4(((_44.SampleLevel(_20, float3(_784, _785 + 0.666666686534881591796875f, _786), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _827, _827) * _775);
                _839 = _754 + (float4(((_44.SampleLevel(_20, float3(_784, _785 + 0.3333333432674407958984375f, _786), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _816, _816) * _775);
                _840 = _755 + (float4(((_789.xyz * 4.0f) - 2.0f.xxx) * _805, _805) * _775);
                _841 = _752 + (_789.w * _775);
            }
            else
            {
                _838 = _753;
                _839 = _754;
                _840 = _755;
                _841 = _752;
            }
            float _844 = clamp((_841 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _848 = _838;
            _849 = _839;
            _850 = _840;
            _851 = _844 - _546;
            _852 = (_844 + _546) * 0.5f;
        }
        else
        {
            _848 = 0.0f.xxxx;
            _849 = 0.0f.xxxx;
            _850 = 0.0f.xxxx;
            _851 = 0.0f;
            _852 = 1.0f;
        }
        float4 _872 = _850 + float4(_15_m111.x * _852, (_15_m111.y * _852) + ((_15_m111.w * _851) * 0.5f), _15_m111.z * _852, (_15_m111.w * _852) + ((_15_m111.y * _851) * 0.375f));
        float4 _892 = _849 + float4(_15_m112.x * _852, (_15_m112.y * _852) + ((_15_m112.w * _851) * 0.5f), _15_m112.z * _852, (_15_m112.w * _852) + ((_15_m112.y * _851) * 0.375f));
        float4 _912 = _848 + float4(_15_m113.x * _852, (_15_m113.y * _852) + ((_15_m113.w * _851) * 0.5f), _15_m113.z * _852, (_15_m113.w * _852) + ((_15_m113.y * _851) * 0.375f));
        float4 _916 = float4(_508, 1.0f);
        float3 _922 = max(float3(dot(_872, _916), dot(_892, _916), dot(_912, _916)), 0.0f.xxx) * _516;
        float3 _930 = ((_872.xyz * 0.2125999927520751953125f) + (_892.xyz * 0.715200006961822509765625f)) + (_912.xyz * 0.072200000286102294921875f);
        float3 _934 = _930 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_930, _930)));
        float4 _939 = float4(_934.x, abs(_934.y), _934.z, 1.0f);
        float3 _944 = max(float3(dot(_872, _939), dot(_892, _939), dot(_912, _939)), 0.0f.xxx);
        float _952 = dot(_922, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
        float3 _959 = lerp(_952.xxx, _922, (clamp((_952 * 10.0f) - 0.100000001490116119384765625f, 0.0f, 1.0f) * 0.5f).xxx);
        _972 = max(_959, 0.001000000047497451305389404296875f.xxx) / max(max(max(_959.x, _959.y), _959.z), 0.001000000047497451305389404296875f).xxx;
        _973 = max(max(max(_944.x, _944.y), _944.z), 0.0f) * _516;
    }
    else
    {
        _972 = _15_m85.xyz;
        _973 = _516;
    }
    float _998 = clamp((1.0f - clamp((clamp(dot(_508, _338), 0.0f, 1.0f) * 0.85000002384185791015625f) + 0.1500000059604644775390625f, 0.0f, 1.0f)) * _46_m30, 0.0f, 1.0f);
    float3 _1007 = (_403 * ((1.0f - _998).xxx + (_46_m34.xyz * _998))) * 0.959999978542327880859375f;
    float3 _1008 = lerp(_48.SampleLevel(_20, _421.xy, 0.0f).xyz, _48.SampleLevel(_20, _421.xy + float2(0.03125f, 0.0f), 0.0f).xyz, (_415 - _416).xxx) * 0.959999978542327880859375f;
    bool _1015 = (1.0f - max(_18_m0_Element0._m1.y, _18_m0_Element0._m1.z)) < 0.9900000095367431640625f;
    float2 _1028 = (_6.xy / max(_6.z, 9.9999999392252902907785028219223e-09f).xx) - (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx);
    _1028.y = -_1028.y;
    float2 _1044 = lerp(((sqrt(sqrt(abs(_1028 * 0.5f))) * float2(int2(sign(_1028)))) * 0.5f) + 0.5f.xx, 0.5f.xx, float(_1015).xx);
    float4 _1046 = float4(_1044.x, _1044.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _1046.z = 1.0f;
    _1046.w = _1015 ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _1069 = lerp(_29_m3.xyz, _15_m86.xyz, _15_m94.y.xxx);
    float3 _1075 = _1069 * lerp(_29_m3.w, _15_m87.w, _15_m94.w);
    float4 _1078 = _37.Load(int3(_484, 0));
    float _1083 = _1078.y;
    float _1086 = lerp(lerp(1.0f, _1078.x, _33_m6.x), 1.0f, _15_m83.z);
    float3 _1090 = _1008 * _15_m82.z;
    float3 _1091 = _1090 * 0.64999997615814208984375f;
    float4 _1111 = _47.SampleLevel(_20, float2((clamp(dot(_508, lerp(-_29_m0.xyz, _15_m93.xyz, _15_m83.w.xxx)) + (_15_m93.w * _15_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1112 = _1111.w;
    float _1114 = _1111.x;
    float _1115 = _1111.y;
    float _1116 = _1111.z;
    float _1121 = max(max(_1114, _1115), _1116) - min(min(_1114, _1115), _1116);
    float _1127 = min(min(_1083, 1.0f), _1112);
    float3 _1131 = ((clamp(dot(_508, _15_m88.xyz) + _15_m89.x, 0.0f, 1.0f) * _15_m89.y) + _15_m89.z).xxx * lerp(_972, 1.0f.xxx, (_15_m83.y * _1127).xxx);
    float3 _1133 = _1127.xxx;
    float3 _1156 = _1086.xxx;
    float3 _1158 = lerp(lerp(lerp(dot(_1091, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1091, 1.2000000476837158203125f.xxx), _1090, clamp(_1083 + _1112, 0.0f, 1.0f).xxx), _1007, _1133);
    float3 _1164 = _1158 * ((1.0f - _1121).xxx + (_1111.xyz * _1121));
    float3 _1173 = lerp(lerp(_1090, lerp(dot(_1007, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1007, 1.2000000476837158203125f.xxx), _1083.xxx), _1164 * clamp(dot(_1158, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1164, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1156);
    float4 _1177 = float4(_1173, _1086);
    float3 _1179 = (lerp((_1131 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _973), 1.5f), clamp(_973, 1.25f, 1.75f), _15_m83.x)) * _15_m82.w, (lerp(dot(_1075, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1075, _1133) + ((_1131 * clamp(_973, 0.0f, 1.5f)) * ((1.0f - _15_m94.y).xxx + (_1069 * _15_m94.y)))) * _15_m82.y, _1156) * _1173) * 1.0f;
    float _1180 = dot(_1179, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1183 = clamp(_1180 - 0.5f, 0.0f, 0.5f);
    float3 _1219 = normalize(cross(_446, lerp(float3(_15_m91.xy, 0.0f), (float3(_13_m0[0].x, _13_m0[0].y, _13_m0[0].z) * _15_m91.x) + (float3(_13_m0[1].x, _13_m0[1].y, _13_m0[1].z) * _15_m91.y), _15_m97.w.xxx)));
    float _1225 = dot(_338, _508);
    float _1227 = 1.0f - abs(_1225);
    float2 _1250 = float2(_478);
    float2 _1252 = floor(_1250 * 0.03125f);
    int _1260 = int((_1252.x + (_1252.y * _31_m9)) * 8.0f);
    float _1267 = floor(_320 - (_15_m3.y * _31_m15));
    float _1271 = clamp(_1267, 0.0f, _31_m11 - 1.0f);
    int _1273 = int(_1271 * 8.0f);
    float3 _1275;
    _1275 = lerp(_1180.xxx, _1179, ((_1183 * _1183) + 1.0f).xxx) + ((((_15_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _15_m91.w), lerp(0.89999997615814208984375f, 0.5f, _15_m91.w), _1227)) * _15_m90.w) * min(min(clamp(dot(_383, _1219) + 1.0f, 0.0f, 1.0f), 1.0f), _1083)) * (lerp(0.25f.xxx, _1007, _15_m91.z.xxx) * clamp(dot(_1219, _508), 0.0f, 1.0f)));
    float3 _1276;
    [loop]
    for (int _1278 = 0; _1278 < int(SourceLightWordCount()); _1275 = _1276, _1278++)
    {
        uint _1299 = SourceLightMask(uint(_1278));
        uint _1300 = uint(_1278);
        _1276 = _1275;
        uint _1305;
        float3 _1302;
        [loop]
        for (uint _1304 = _1299; _1304 != 0u; _1276 = _1302, _1304 = _1305)
        {
            uint _1309 = firstbitlow(_1304);
            _1305 = _1304 ^ (1u << (_1309 & 31u));
            int _1315 = int((32u * _1300) + _1309) * 8;
            int _1318 = _1315 + 1;
            int _1321 = _1315 + 2;
            int _1324 = _1315 + 3;
            int _1327 = _1315 + 4;
            int _1330 = _1315 + 5;
            int _1333 = _1315 + 6;
            uint _1340 = uint(SourceLightRecord(_1330).w);
            float _1415;
            if ((_1340 & 1u) == 1u)
            {
                uint _1346 = asuint(SourceLightRecord(_1330).x);
                uint _1353 = asuint(SourceLightRecord(_1330).y);
                uint _1360 = asuint(SourceLightRecord(_1330).z);
                uint _1367 = asuint(SourceLightRecord(_1333).x);
                uint _1374 = asuint(SourceLightRecord(_1333).y);
                uint _1381 = asuint(SourceLightRecord(_1333).z);
                float3 _1400 = abs(mul(float4(_376 - SourceLightRecord(_1318).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1346).x, spvUnpackHalf2x16(_1360).x, spvUnpackHalf2x16(_1374).x, 0.0f), float4(spvUnpackHalf2x16(_1346 >> 16u).x, spvUnpackHalf2x16(_1360 >> 16u).x, spvUnpackHalf2x16(_1374 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1353).x, spvUnpackHalf2x16(_1367).x, spvUnpackHalf2x16(_1381).x, 0.0f), float4(spvUnpackHalf2x16(_1353 >> 16u).x, spvUnpackHalf2x16(_1367 >> 16u).x, spvUnpackHalf2x16(_1381 >> 16u).x, 0.0f))).xyz);
                float _1407 = SourceLightRecord(_1315 + 7).x * 0.5f;
                float _1413 = 1.0f - clamp((max(max(_1400.x, _1400.y), _1400.z) - (_1407 + 0.5f)) / (0.5f - _1407), 0.0f, 1.0f);
                _1415 = _1413 * _1413;
            }
            else
            {
                _1415 = 1.0f;
            }
            if (false || (_1415 < 0.001000000047497451305389404296875f))
            {
                _1302 = _1276;
                continue;
            }
            float3 _2046;
            do
            {
                uint _1423 = uint(SourceLightRecord(_1315).w);
                [branch]
                if (_1423 >= 4u)
                {
                    _2046 = _1276;
                    break;
                }
                float3 _2045;
                if (SourceLightRecord(_1315).w < 1.5f)
                {
                    float3 _2044;
                    do
                    {
                        uint _1434 = asuint(SourceLightRecord(_1324).w);
                        if ((_1434 == 16u) || ((SourceLightRecord(_1324).z + _15_m94.z) < 0.5f))
                        {
                            _2044 = _1276;
                            break;
                        }
                        bool _1445 = (_1423 & 1u) == 0u;
                        bool _1449 = (!_1445) && (SourceLightRecord(_1321).z > 0.0f);
                        bool _1450 = _1434 == 4u;
                        float _1451 = float(_1445);
                        float _1459 = (0.5f + (0.5f * SourceLightRecord(_1321).y)) - abs(SourceLightRecord(_1321).x);
                        float _1460 = SourceLightRecord(_1321).y - _1459;
                        float _1467 = abs(max((1.0f - abs(_1459)) - abs(_1460), 0.00048828125f));
                        float3 _1471 = normalize(float3(_1459, _1460, (SourceLightRecord(_1321).x >= 0.0f) ? _1467 : (-_1467)));
                        float _1477 = lerp(SourceLightRecord(_1333).w, max(2.0f * SourceLightRecord(_1327).y, 0.100000001490116119384765625f), float(_1450));
                        float3 _1482 = SourceLightRecord(_1318).xyz - _376;
                        float3 _1483 = -_1471;
                        float3 _1488 = lerp(_1482, _1483 * dot(_1482, _1483), (float(_1450 && (SourceLightRecord(_1327).z > 0.5f)) * _1451).xxx);
                        float _1489 = dot(_1488, _1488);
                        float _1490 = rsqrt(_1489);
                        float3 _1491 = _1488 * _1490;
                        float3 _1524;
                        float _1525;
                        if (_1449)
                        {
                            float3 _1495 = (_1471 * SourceLightRecord(_1321).z) * 0.5f;
                            float3 _1496 = _1488 - _1495;
                            float3 _1497 = _1488 + _1495;
                            float _1498 = length(_1496);
                            float _1499 = length(_1497);
                            float3 _1508 = normalize(cross(cross(_1471, _1491), _1471));
                            _1524 = _1508;
                            _1525 = ((1.0f / ((((_1498 * _1499) + dot(_1496, _1497)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_1508, _1496) / _1498) + (dot(_1508, _1497) / _1499)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1321).z * _1490, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _1524 = _1491;
                            _1525 = 1.0f;
                        }
                        float _1547;
                        if (_1477 < 0.0f)
                        {
                            float _1535 = _1489 * (SourceLightRecord(_1318).w * SourceLightRecord(_1318).w);
                            float _1538 = clamp(1.0f - (_1535 * _1535), 0.0f, 1.0f);
                            _1547 = lerp(1.0f / (_1489 + 1.0f), _1525, float(_1449)) * (_1538 * _1538);
                        }
                        else
                        {
                            float3 _1541 = _1488 * SourceLightRecord(_1318).w;
                            _1547 = _1525 * pow(1.0f - clamp(dot(_1541, _1541), 0.0f, 1.0f), _1477);
                        }
                        float _1552 = clamp((dot(_1524, _1483) - SourceLightRecord(_1321).z) * SourceLightRecord(_1321).w, 0.0f, 1.0f);
                        float _1556 = (_1547 * lerp(1.0f, _1552 * _1552, _1451)) * _1415;
                        float3 _2043;
                        do
                        {
                            float3 _2042;
                            [branch]
                            if (_1556 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_1450)
                                {
                                    _2043 = lerp(_1276, SourceLightRecord(_1315).xyz, (_1556 * SourceLightRecord(_1327).x).xxx);
                                    break;
                                }
                                float _1569 = dot(_508, _1524);
                                float _1570 = clamp(_1569, 0.0f, 1.0f);
                                float _1969;
                                if (_1434 != 0u)
                                {
                                    bool _1576 = _1445 || ((_1340 & 2u) != 0u);
                                    int _1626;
                                    if (_1576)
                                    {
                                        _1626 = int(SourceLightRecord(_1324).x);
                                    }
                                    else
                                    {
                                        uint _1583 = asuint(SourceLightRecord(_1321).w);
                                        uint _1584 = asuint(SourceLightRecord(_1324).x);
                                        float3 _1585 = _376 - SourceLightRecord(_1318).xyz;
                                        float3 _1586 = abs(_1585);
                                        float _1587 = _1586.x;
                                        float _1588 = _1586.y;
                                        float _1590 = _1586.z;
                                        int _1623;
                                        if ((_1587 > _1588) && (_1587 > _1590))
                                        {
                                            _1623 = int((_1585.x > 0.0f) ? (_1583 & 1023u) : ((_1583 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _1622;
                                            if (_1588 > _1590)
                                            {
                                                _1622 = int((_1585.y > 0.0f) ? ((_1583 >> 20u) & 1023u) : (_1584 & 1023u));
                                            }
                                            else
                                            {
                                                _1622 = int((_1585.z > 0.0f) ? ((_1584 >> 10u) & 1023u) : ((_1584 >> 20u) & 1023u));
                                            }
                                            _1623 = _1622;
                                        }
                                        _1626 = (_1623 == 1023) ? (-1) : _1623;
                                    }
                                    bool _1627 = _1626 >= 0;
                                    float _1968;
                                    if (_1627)
                                    {
                                        float3 _1631 = _376 - SourceLightRecord(_1318).xyz;
                                        uint _1641 = asuint(_33_m11.x) + (uint(_1626) * 96u);
                                        uint _1643 = (_1641 + 64u) >> 2u;
                                        uint _1646 = _1643 + 1u;
                                        uint _1649 = _1643 + 2u;
                                        uint _1652 = _1643 + 3u;
                                        float4 _1656 = asfloat(uint4(_36.Load<uint>(_1643 * 4 + 0), _36.Load<uint>(_1646 * 4 + 0), _36.Load<uint>(_1649 * 4 + 0), _36.Load<uint>(_1652 * 4 + 0)));
                                        uint _1664 = _1641 >> 2u;
                                        uint _1679 = (_1641 + 16u) >> 2u;
                                        uint _1694 = (_1641 + 32u) >> 2u;
                                        uint _1709 = (_1641 + 48u) >> 2u;
                                        float4 _1729 = mul(transpose(float4x4(asfloat(uint4(_36.Load<uint>(_1664 * 4 + 0), _36.Load<uint>((_1664 + 1u) * 4 + 0), _36.Load<uint>((_1664 + 2u) * 4 + 0), _36.Load<uint>((_1664 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1679 * 4 + 0), _36.Load<uint>((_1679 + 1u) * 4 + 0), _36.Load<uint>((_1679 + 2u) * 4 + 0), _36.Load<uint>((_1679 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1694 * 4 + 0), _36.Load<uint>((_1694 + 1u) * 4 + 0), _36.Load<uint>((_1694 + 2u) * 4 + 0), _36.Load<uint>((_1694 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1709 * 4 + 0), _36.Load<uint>((_1709 + 1u) * 4 + 0), _36.Load<uint>((_1709 + 2u) * 4 + 0), _36.Load<uint>((_1709 + 3u) * 4 + 0))))), float4((_376 - ((_1631 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1631, _1631)))) * _1656.x)) + (_382 * (_1656.y * 5.0f)), 1.0f));
                                        float3 _1733 = _1729.xyz / _1729.w.xxx;
                                        uint _1735 = (_1641 + 80u) >> 2u;
                                        float4 _1748 = asfloat(uint4(_36.Load<uint>(_1735 * 4 + 0), _36.Load<uint>((_1735 + 1u) * 4 + 0), _36.Load<uint>((_1735 + 2u) * 4 + 0), _36.Load<uint>((_1735 + 3u) * 4 + 0)));
                                        float2 _1749 = _1733.xy;
                                        float2 _1751 = _1748.xy;
                                        float3 _1755 = _1733.xyz;
                                        bool3 _1756 = bool3(_1755.x <= 0.0f.xxx.x, _1755.y <= 0.0f.xxx.y, _1755.z <= 0.0f.xxx.z);
                                        bool3 _1757 = bool3(_1755.x >= 1.0f.xxx.x, _1755.y >= 1.0f.xxx.y, _1755.z >= 1.0f.xxx.z);
                                        float _1760 = _1733.z;
                                        float2 _1771 = ((_1749 * (_1748.zw - _1751)) + _1751).xy * _33_m10.zw;
                                        float2 _1773 = floor(_1771 + 0.5f.xx);
                                        float2 _1774 = _1771 - _1773;
                                        float _1775 = _1774.x;
                                        float _1776 = _1775 + 0.5f;
                                        float _1777 = _1776 * _1776;
                                        float _1780 = 1.0f - _1775;
                                        float _1781 = min(_1775, 0.0f);
                                        float _1784 = _1775 + 1.0f;
                                        float _1785 = max(_1775, 0.0f);
                                        float _1796 = _1774.y;
                                        float _1797 = _1796 + 0.5f;
                                        float _1798 = _1797 * _1797;
                                        float _1801 = 1.0f - _1796;
                                        float _1802 = min(_1796, 0.0f);
                                        float _1805 = _1796 + 1.0f;
                                        float _1806 = max(_1796, 0.0f);
                                        float3 _1818 = float3(0.1599999964237213134765625f * _1780, 0.1599999964237213134765625f * ((_1784 - (_1785 * _1785)) + 1.0f), _1777 * 0.07999999821186065673828125f);
                                        float3 _1819 = float3(0.1599999964237213134765625f * ((_1777 * 0.5f) - _1775), 0.1599999964237213134765625f * ((_1780 - (_1781 * _1781)) + 1.0f), 0.1599999964237213134765625f * _1784) + _1818;
                                        float3 _1821 = float3(0.1599999964237213134765625f * _1801, 0.1599999964237213134765625f * ((_1805 - (_1806 * _1806)) + 1.0f), _1798 * 0.07999999821186065673828125f);
                                        float3 _1822 = float3(0.1599999964237213134765625f * ((_1798 * 0.5f) - _1796), 0.1599999964237213134765625f * ((_1801 - (_1802 * _1802)) + 1.0f), 0.1599999964237213134765625f * _1805) + _1821;
                                        float3 _1828 = ((_1818 / _1819) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.xxx;
                                        float3 _1830 = ((_1821 / _1822) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.yyy;
                                        float2 _1832 = _1773 * _33_m10.xy;
                                        float _1833 = _1828.x;
                                        float _1834 = _1830.x;
                                        float _1837 = _1828.y;
                                        float _1840 = _1828.z;
                                        float _1843 = _1830.y;
                                        float _1850 = _1830.z;
                                        float _1857 = _1819.x;
                                        float _1858 = _1822.x;
                                        float _1860 = _1819.y;
                                        float _1862 = _1819.z;
                                        float _1864 = _1822.y;
                                        float _1868 = _1822.z;
                                        float _1926 = (((((((_1857 * _1858) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1833, _1834), _307).xy, _1760)) + ((_1860 * _1858) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1837, _1834), _307).xy, _1760))) + ((_1862 * _1858) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1840, _1834), _307).xy, _1760))) + ((_1857 * _1864) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1833, _1843), _307).xy, _1760))) + ((_1860 * _1864) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1837, _1843), _307).xy, _1760))) + ((_1862 * _1864) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1840, _1843), _307).xy, _1760))) + ((_1857 * _1868) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1833, _1850), _307).xy, _1760));
                                        float4 _1949 = asfloat(uint4(_36.Load<uint>(_1643 * 4 + 0), _36.Load<uint>(_1646 * 4 + 0), _36.Load<uint>(_1649 * 4 + 0), _36.Load<uint>(_1652 * 4 + 0)));
                                        float _1950 = _1949.w;
                                        float2 _1952 = min(_1749, 1.0f.xx - _1749);
                                        _1968 = _1627 ? lerp(1.0f, (any(bool3(_1756.x || _1757.x, _1756.y || _1757.y, _1756.z || _1757.z)) || ((asuint(_1760) & 2147483647u) > 2139095040u)) ? 1.0f : ((_1926 + ((_1860 * _1868) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1837, _1850), _307).xy, _1760))) + ((_1862 * _1868) * _34.SampleCmpLevelZero(_22, float3(_1832 + float2(_1840, _1850), _307).xy, _1760))), _1576 ? min(_1950, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_1949.z - _1729.w) * 0.25f, min(_1952.x, _1952.y)))) : _1950) : 1.0f;
                                    }
                                    else
                                    {
                                        _1968 = clamp(dot(_383, _1524) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _1969 = _1968;
                                }
                                else
                                {
                                    _1969 = 1.0f;
                                }
                                float _2031;
                                float3 _2032;
                                float _2033;
                                float3 _2034;
                                float3 _2035;
                                [branch]
                                if (_1434 == 0u)
                                {
                                    float3 _1976 = SourceLightRecord(_1315).xyz * _1556;
                                    float3 _1989 = _1177.xyz;
                                    _2031 = _1556;
                                    _2032 = (SourceLightRecord(_1315).xyz * ((1.0f - SourceLightRecord(_1327).y) + ((1.0f / max(1.0f, max(max(_1976.x, _1976.y), _1976.z) * lerp(0.75f, 0.5f, 1.0f - _1086))) * SourceLightRecord(_1327).y))) * lerp(0.5f * SourceLightRecord(_1327).x, 1.0f, clamp(_1569 + 0.5f, 0.0f, 1.0f));
                                    _2033 = _1570;
                                    _2034 = _1989;
                                    _2035 = _1989;
                                }
                                else
                                {
                                    float _2027;
                                    float _2028;
                                    float3 _2029;
                                    float3 _2030;
                                    if (_1434 == 3u)
                                    {
                                        _2027 = _1556 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_1327).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_1327).x), _1227) * _1969);
                                        _2028 = clamp(dot(_508, -normalize(cross(_446, cross(_446, _1524)))), 0.0f, 1.0f);
                                        _2029 = lerp(0.5f.xxx, _1007, SourceLightRecord(_1327).y.xxx);
                                        _2030 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _2014 = _1434 == 1u;
                                        float _2023;
                                        float3 _2024;
                                        if (_2014)
                                        {
                                            _2023 = clamp(clamp(_1569 + SourceLightRecord(_1327).x, -1.0f, 1.0f), 0.0f, 1.0f) * _1969;
                                            _2024 = _1008 * SourceLightRecord(_1327).y;
                                        }
                                        else
                                        {
                                            _2023 = _1570;
                                            _2024 = 0.0f.xxx;
                                        }
                                        bool3 _2025 = _2014.xxx;
                                        _2027 = _1556;
                                        _2028 = _2023;
                                        _2029 = float3(_2025.x ? _1007.x : 0.0f.xxx.x, _2025.y ? _1007.y : 0.0f.xxx.y, _2025.z ? _1007.z : 0.0f.xxx.z);
                                        _2030 = _2024;
                                    }
                                    _2031 = _2027;
                                    _2032 = SourceLightRecord(_1315).xyz;
                                    _2033 = _2028;
                                    _2034 = _2029;
                                    _2035 = _2030;
                                }
                                _2042 = _1276 + (((_2032 * _2031) * lerp(_2035, _2034, _2033.xxx)) * 1.0f);
                            }
                            else
                            {
                                _2042 = _1276;
                            }
                            _2043 = _2042;
                            break;
                        } while(false);
                        _2044 = _2043;
                        break;
                    } while(false);
                    _2045 = _2044;
                }
                else
                {
                    _2045 = _1276;
                }
                _2046 = _2045;
                break;
            } while(false);
            _1302 = _2046;
        }
    }
    float3 _2086;
    [branch]
    if (_46_m12 > 0.5f)
    {
        _2086 = lerp(lerp(0.5f.xxx, lerp(dot(_1275, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1275, _46_m14.xxx), _46_m15.xxx) * _46_m13, _46_m26.xyz, _46_m26.w.xxx) + ((_46_m27.xyz * smoothstep(1.0f - _46_m16, 1.0f, 1.0f - clamp(_1225, 0.0f, 1.0f))) * _46_m17);
    }
    else
    {
        _2086 = _1275;
    }
    float4 _2093 = float4(_2086 * _15_m20.y, 1.0f);
    _2093.w = 1.0f;
    float4 _2478;
    [branch]
    if (_15_m94.w < 0.5f)
    {
        float3 _2098 = -_338;
        float _2115 = _376.y * _15_m46.w;
        float _2120 = max(0.00999999977648258209228515625f, _2115 + _15_m47.w);
        float3 _2134 = exp(_15_m45.xyz * ((-max(0.0f, (_339 * _15_m44.w) - _15_m43.w)) * (((1.0f - exp(-_2120)) / _2120) * exp(_2115 + _15_m48.w))));
        float _2137 = dot(_2098, _15_m44.xyz);
        float _2143 = _15_m45.w * _15_m45.w;
        float _2147 = (1.0f + _2143) - ((2.0f * _15_m45.w) * _2137);
        float3 _2470;
        float _2471;
        if (_15_m55.z > 0.0f)
        {
            uint3 _2192 = (uint3(int3(_481, _482, int(_15_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _2193 = _2192.y;
            uint _2194 = _2192.z;
            uint _2197 = _2192.x + (_2193 * _2194);
            uint _2199 = _2193 + (_2194 * _2197);
            uint _2201 = _2194 + (_2197 * _2199);
            uint _2203 = _2197 + (_2199 * _2201);
            float _2228 = dot(_2098, -_13_m0[2].xyz);
            float3 _2235 = _376 - _13_m11.xyz;
            float _2237 = (_15_m55.w * ((_2228 > 5.9604644775390625e-08f) ? (1.0f / _2228) : 0.0f)) * (1.0f / _339);
            float _2238 = _2235.y;
            float _2239 = _2237 * _2238;
            float _2241 = _13_m11.y + _2239;
            float _2242 = _2238 - _2239;
            float _2244 = (1.0f - _2237) * _339;
            float _2258 = max(-127.0f, _15_m49.z * _2242);
            float _2282 = max(-127.0f, _15_m52.x * _2242);
            float _2293 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_2241 - _15_m49.x)))) * ((abs(_2258) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2258)) / _2258) : (0.693147182464599609375f - (0.2402265071868896484375f * _2258)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_2241 - _15_m52.z)))) * ((abs(_2282) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2282)) / _2282) : (0.693147182464599609375f - (0.2402265071868896484375f * _2282))));
            float _2315 = clamp((_339 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2318 = clamp((max(clamp(exp2(-(_2293 * _2244)), 0.0f, 1.0f), _15_m51.w) + clamp((_339 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2315, 0.0f, 1.0f);
            float4 _2358 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _51.SampleLevel(_20, float3((_1250 + ((((float3(uint3(_2203, _2199 + (_2201 * _2203), _311) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _15_m59.w).xy) * _15_m57.xy, (log2((_320 * _15_m56.x) + _15_m56.y) * _15_m56.z) / _15_m55.z), 0.0f), clamp((_320 - _15_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            float _2360 = _2358.w;
            _2470 = _2358.xyz + (((_15_m51.xyz * (1.0f - _2318)) + (((_15_m54.xyz * pow(clamp(dot(_338, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2293 * max(_2244 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2315))) * _2360);
            _2471 = _2360 * _2318;
        }
        else
        {
            float3 _2364 = _376 - _13_m11.xyz;
            float _2366 = _2364.y;
            float _2380 = max(-127.0f, _15_m49.z * _2366);
            float _2404 = max(-127.0f, _15_m52.x * _2366);
            float _2415 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_13_m11.y - _15_m49.x)))) * ((abs(_2380) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2380)) / _2380) : (0.693147182464599609375f - (0.2402265071868896484375f * _2380)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_13_m11.y - _15_m52.z)))) * ((abs(_2404) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2404)) / _2404) : (0.693147182464599609375f - (0.2402265071868896484375f * _2404))));
            float _2437 = clamp((_339 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2440 = clamp((max(clamp(exp2(-(_2415 * _339)), 0.0f, 1.0f), _15_m51.w) + clamp((_339 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2437, 0.0f, 1.0f);
            _2470 = (_15_m51.xyz * (1.0f - _2440)) + (((_15_m54.xyz * pow(clamp(dot(_338, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2415 * max(_339 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2437));
            _2471 = _2440;
        }
        float3 _2476 = (_2093.xyz * (_2134 * _2471)) + ((((clamp(((_15_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2137 * _2137)))) + _15_m48.xyz) + (_15_m47.xyz * ((1.0f - _2143) / max((12.56637096405029296875f * _2147) * sqrt(_2147), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2134)) * _2471) + _2470);
        _2478 = float4(_2476.x, _2476.y, _2476.z, _2093.w);
    }
    else
    {
        _2478 = _2093;
    }
    _10 = _2478;
    _11 = _1046;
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
