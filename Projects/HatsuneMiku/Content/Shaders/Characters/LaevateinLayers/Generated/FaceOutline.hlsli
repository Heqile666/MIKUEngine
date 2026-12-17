#define _27 DataBinding0_17
#define _36 DataBinding0_53
#define _34 SourceSceneTexture(8u)
#define _37 SourceSceneTexture(1u)
#define _47 TextureBinding1_4
#define _48 TextureBinding1_2
#define _49 SourceSceneTexture(2u)
#define _50 TextureBinding1_5
#define _51 TextureBinding1_3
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

static float _313;
static float _316;
static uint _317;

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
static const _17 _18_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fb7fu), asfloat(0x0007f5e8u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000008u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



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
static const float _46_m31 = asfloat(0x3f800000u);
static const float _46_m32 = asfloat(0x00000000u);
static const float _46_m33 = asfloat(0x00000000u);
static const float4 _46_m34 = float4(asfloat(0x3ec33d2du), asfloat(0x3dff8861u), asfloat(0x3e0dc105u), asfloat(0x3f800000u));
static const float _46_m35 = asfloat(0x3f000000u);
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





Texture3D<float4> _52 : register(t38, space0);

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
    float _326 = 1.0f / gl_FragCoord.w;
    float3 _340 = lerp(-_4, float3(_13_m0[2u].x, _13_m0[2u].y, _13_m0[2u].z), _15_m4.w.xxx);
    float _341 = dot(_340, _340);
    float _343 = rsqrt(max(_341, 9.9999999392252902907785028219223e-09f));
    float3 _344 = _340 * _343;
    float _345 = _341 * _343;
    uint _348 = asuint(_18_m0_Element0._m2.x);
    float4 _370;
    float4 _371;
    float4 _372;
    if ((asuint(_18_m0_Element0._m1.w) & 16u) != 0u)
    {
        _370 = _27.Load<float4>((_348 + 2u) * 16 + 0);
        _371 = _27.Load<float4>((_348 + 1u) * 16 + 0);
        _372 = _27.Load<float4>(_348 * 16 + 0);
    }
    else
    {
        _370 = _18_m0_Element0._m0[2];
        _371 = _18_m0_Element0._m0[1];
        _372 = _18_m0_Element0._m0[0];
    }
    float4 _378 = _50.SampleBias(_21, _3, _15_m16);
    float3 _387 = _4 + _13_m11.xyz;
    float3 _391 = _387 - float3(_372.w, _316, _370.w);
    _391.y = 6.103515625e-05f;
    float3 _393 = normalize(_5);
    float3 _394 = normalize(_391);
    bool3 _398 = (_46_m42 != 0.0f).xxx;
    float3 _404 = float3(_46_m43.xyz);
    float3 _409 = (_378.xyz * _46_m24.xyz) * _46_m37;
    float3 _413 = lerp(dot(_409, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _409, _46_m38.xxx);
    float3 _414 = float3(_398.x ? _404.x : _413.x, _398.y ? _404.y : _413.y, _398.z ? _404.z : _413.z);
    float3 _415 = _414 * 12.9200000762939453125f;
    float3 _419 = (pow(abs(_414), 0.4166666567325592041015625f.xxx) * 1.05499994754791259765625f) - 0.054999999701976776123046875f.xxx;
    bool3 _420 = bool3(_414.x <= 0.003130800090730190277099609375f.xxx.x, _414.y <= 0.003130800090730190277099609375f.xxx.y, _414.z <= 0.003130800090730190277099609375f.xxx.z);
    float3 _422 = clamp(float3(_420.x ? _415.x : _419.x, _420.y ? _415.y : _419.y, _420.z ? _415.z : _419.z), 0.0f.xxx, 1.0f.xxx);
    float _426 = _422.z * 31.0f;
    float _427 = floor(_426);
    float2 _431 = ((_422.xy * 31.0f) * float2(0.0009765625f, 0.03125f)) + float2(0.00048828125f, 0.015625f);
    float3 _432 = float3(_431.x, _431.y, _422.z);
    _432.x = _431.x + (_427 * 0.03125f);
    float4 _451 = _51.SampleBias(_20, _3, _15_m16);
    float _453 = _451.y;
    float _455 = _451.w;
    float3 _465 = mul(float3x3(_13_m1[0].xyz, _13_m1[1].xyz, _13_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float3 _470 = mul(_465, float3x3(_372.xyz, _371.xyz, _370.xyz));
    float2 _476 = normalize((_470 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_470, _470)))).xz);
    float _477 = _476.y;
    float4 _484 = mul(_13_m8, float4(_4, 1.0f));
    float _489 = _484.w;
    float2 _492 = _484.xy - ((_15_m9.zw * float2(2.0f, -2.0f)) * _489);
    float3 _496 = float4(_492.x, _492.y, _484.z, _484.w).xyz / _489.xxx;
    float2 _499 = (_496.xy * 0.5f) + 0.5f.xx;
    float3 _500 = float3(_499.x, _499.y, _496.z);
    _500.y = 1.0f - _499.y;
    uint2 _509 = uint2(_500.xy * _15_m0.xy);
    int _512 = int(_509.x);
    int _513 = int(_509.y);
    int2 _515 = int3(_512, _513, 0).xy;
    float2 _520 = (_49.Load(int3(_515, 0)).xy * 2.0f) - 1.0f.xx;
    float _524 = 1.0f - dot(1.0f.xx, abs(_520));
    float3 _526 = float3(_520.x, _524, _520.y);
    float3 _538;
    if (_524 < 0.0f)
    {
        float2 _533 = _526.xz;
        bool2 _534 = bool2(_533.x >= 0.0f.xx.x, _533.y >= 0.0f.xx.y);
        float2 _536 = (1.0f.xx - abs(_526.zx)) * float2(_534.x ? 1.0f.xx.x : (-1.0f).xx.x, _534.y ? 1.0f.xx.y : (-1.0f).xx.y);
        _538 = float3(_536.x, _526.y, _536.y);
    }
    else
    {
        _538 = _526;
    }
    float3 _539 = normalize(_538);
    float _547 = lerp(_15_m22.x, 1.0f, _15_m94.w) * _15_m20.x;
    float3 _1003;
    float _1004;
    if (_15_m83.y < 0.5f)
    {
        float3 _562 = _387 - (_15_m108.xyz + (_465 * (-_15_m110.w)));
        float _577 = max(min(max((max(abs(_562.x), abs(_562.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_562.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _879;
        float4 _880;
        float4 _881;
        float _882;
        float _883;
        if ((_15_m108.w != 0.0f) && (_577 < 1.0f))
        {
            float3 _590 = _387 - (_15_m108.xyz + (_465 * (-_15_m110.y)));
            float _604 = max(clamp((max(abs(_590.x), abs(_590.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_590.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _680;
            float4 _681;
            float4 _682;
            float4 _683;
            if (_604 < 1.0f)
            {
                float3 _613 = ((_387 * 2.0f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _615 = _613 - floor(_613);
                float4 _619 = _39.SampleLevel(_21, _615, 0.0f);
                float _620 = 1.0f - _604;
                float _624 = _15_m109.y * 0.5f;
                float _629 = _615.x;
                float _630 = clamp(_615.y, _624, 1.0f - _624) * 0.3333333432674407958984375f;
                float _631 = _615.z;
                float4 _634 = _40.SampleLevel(_20, float3(_629, _630, _631), 0.0f);
                float _650 = _619.x;
                float _660 = _619.y;
                float _670 = _619.z;
                _680 = _577 + (_634.w * _620);
                _681 = float4(((_40.SampleLevel(_20, float3(_629, _630 + 0.666666686534881591796875f, _631), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _670, _670) * _620;
                _682 = float4(((_40.SampleLevel(_20, float3(_629, _630 + 0.3333333432674407958984375f, _631), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _660, _660) * _620;
                _683 = float4(((_634.xyz * 4.0f) - 2.0f.xxx) * _650, _650) * _620;
            }
            else
            {
                _680 = _577;
                _681 = 0.0f.xxxx;
                _682 = 0.0f.xxxx;
                _683 = 0.0f.xxxx;
            }
            float3 _689 = _387 - (_15_m108.xyz + (_465 * (-_15_m110.z)));
            float _703 = max(clamp((max(abs(_689.x), abs(_689.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_689.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _783;
            float4 _784;
            float4 _785;
            float4 _786;
            if (_703 < 1.0f)
            {
                float3 _712 = ((_387 * 0.5f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _714 = _712 - floor(_712);
                float4 _718 = _41.SampleLevel(_21, _714, 0.0f);
                float _720 = _604 * (1.0f - _703);
                float _724 = _15_m109.y * 0.5f;
                float _729 = _714.x;
                float _730 = clamp(_714.y, _724, 1.0f - _724) * 0.3333333432674407958984375f;
                float _731 = _714.z;
                float4 _734 = _42.SampleLevel(_20, float3(_729, _730, _731), 0.0f);
                float _750 = _718.x;
                float _761 = _718.y;
                float _772 = _718.z;
                _783 = _680 + (_734.w * _720);
                _784 = _681 + (float4(((_42.SampleLevel(_20, float3(_729, _730 + 0.666666686534881591796875f, _731), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _772, _772) * _720);
                _785 = _682 + (float4(((_42.SampleLevel(_20, float3(_729, _730 + 0.3333333432674407958984375f, _731), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _761, _761) * _720);
                _786 = _683 + (float4(((_734.xyz * 4.0f) - 2.0f.xxx) * _750, _750) * _720);
            }
            else
            {
                _783 = _680;
                _784 = _681;
                _785 = _682;
                _786 = _683;
            }
            float4 _869;
            float4 _870;
            float4 _871;
            float _872;
            if (_703 > 0.0f)
            {
                float3 _795 = ((_387 * 0.125f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _798 = _15_m109.xyz * 0.5f;
                float3 _800 = clamp(_795 - floor(_795), _798, 1.0f.xxx - _798);
                float4 _804 = _43.SampleLevel(_21, _800, 0.0f);
                float _806 = _703 * (1.0f - _577);
                float _810 = _15_m109.y * 0.5f;
                float _815 = _800.x;
                float _816 = clamp(_800.y, _810, 1.0f - _810) * 0.3333333432674407958984375f;
                float _817 = _800.z;
                float4 _820 = _44.SampleLevel(_20, float3(_815, _816, _817), 0.0f);
                float _836 = _804.x;
                float _847 = _804.y;
                float _858 = _804.z;
                _869 = _784 + (float4(((_44.SampleLevel(_20, float3(_815, _816 + 0.666666686534881591796875f, _817), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _858, _858) * _806);
                _870 = _785 + (float4(((_44.SampleLevel(_20, float3(_815, _816 + 0.3333333432674407958984375f, _817), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _847, _847) * _806);
                _871 = _786 + (float4(((_820.xyz * 4.0f) - 2.0f.xxx) * _836, _836) * _806);
                _872 = _783 + (_820.w * _806);
            }
            else
            {
                _869 = _784;
                _870 = _785;
                _871 = _786;
                _872 = _783;
            }
            float _875 = clamp((_872 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _879 = _869;
            _880 = _870;
            _881 = _871;
            _882 = _875 - _577;
            _883 = (_875 + _577) * 0.5f;
        }
        else
        {
            _879 = 0.0f.xxxx;
            _880 = 0.0f.xxxx;
            _881 = 0.0f.xxxx;
            _882 = 0.0f;
            _883 = 1.0f;
        }
        float4 _903 = _881 + float4(_15_m111.x * _883, (_15_m111.y * _883) + ((_15_m111.w * _882) * 0.5f), _15_m111.z * _883, (_15_m111.w * _883) + ((_15_m111.y * _882) * 0.375f));
        float4 _923 = _880 + float4(_15_m112.x * _883, (_15_m112.y * _883) + ((_15_m112.w * _882) * 0.5f), _15_m112.z * _883, (_15_m112.w * _883) + ((_15_m112.y * _882) * 0.375f));
        float4 _943 = _879 + float4(_15_m113.x * _883, (_15_m113.y * _883) + ((_15_m113.w * _882) * 0.5f), _15_m113.z * _883, (_15_m113.w * _883) + ((_15_m113.y * _882) * 0.375f));
        float4 _947 = float4(_539, 1.0f);
        float3 _953 = max(float3(dot(_903, _947), dot(_923, _947), dot(_943, _947)), 0.0f.xxx) * _547;
        float3 _961 = ((_903.xyz * 0.2125999927520751953125f) + (_923.xyz * 0.715200006961822509765625f)) + (_943.xyz * 0.072200000286102294921875f);
        float3 _965 = _961 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_961, _961)));
        float4 _970 = float4(_965.x, abs(_965.y), _965.z, 1.0f);
        float3 _975 = max(float3(dot(_903, _970), dot(_923, _970), dot(_943, _970)), 0.0f.xxx);
        float _983 = dot(_953, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
        float3 _990 = lerp(_983.xxx, _953, (clamp((_983 * 10.0f) - 0.100000001490116119384765625f, 0.0f, 1.0f) * 0.5f).xxx);
        _1003 = max(_990, 0.001000000047497451305389404296875f.xxx) / max(max(max(_990.x, _990.y), _990.z), 0.001000000047497451305389404296875f).xxx;
        _1004 = max(max(max(_975.x, _975.y), _975.z), 0.0f) * _547;
    }
    else
    {
        _1003 = _15_m85.xyz;
        _1004 = _547;
    }
    float _1023 = _451.x * lerp(clamp(_477 + 0.5f, 0.0f, 1.0f), 1.0f, _453);
    float _1037 = clamp((1.0f - clamp((clamp(dot(_539, _344), 0.0f, 1.0f) * 0.85000002384185791015625f) + 0.1500000059604644775390625f, 0.0f, 1.0f)) * (_1023 * lerp(_46_m31, _46_m30, _451.z)), 0.0f, 1.0f);
    float3 _1046 = (_414 * ((1.0f - _1037).xxx + (_46_m34.xyz * _1037))) * 0.959999978542327880859375f;
    float3 _1047 = lerp(_48.SampleLevel(_20, _432.xy, 0.0f).xyz, _48.SampleLevel(_20, _432.xy + float2(0.03125f, 0.0f), 0.0f).xyz, (_426 - _427).xxx) * 0.959999978542327880859375f;
    bool _1054 = (1.0f - max(_18_m0_Element0._m1.y, _18_m0_Element0._m1.z)) < 0.9900000095367431640625f;
    float2 _1067 = (_6.xy / max(_6.z, 9.9999999392252902907785028219223e-09f).xx) - (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx);
    _1067.y = -_1067.y;
    float2 _1083 = lerp(((sqrt(sqrt(abs(_1067 * 0.5f))) * float2(int2(sign(_1067)))) * 0.5f) + 0.5f.xx, 0.5f.xx, float(_1054).xx);
    float4 _1085 = float4(_1083.x, _1083.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _1085.z = 1.0f;
    _1085.w = _1054 ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _1108 = lerp(_29_m3.xyz, _15_m86.xyz, _15_m94.y.xxx);
    float3 _1114 = _1108 * lerp(_29_m3.w, _15_m87.w, _15_m94.w);
    float4 _1117 = _37.Load(int3(_515, 0));
    float _1122 = _1117.y;
    float _1125 = lerp(lerp(1.0f, _1117.x, _33_m6.x), 1.0f, _15_m83.z);
    float3 _1129 = _1047 * _15_m82.z;
    float3 _1130 = _1129 * 0.64999997615814208984375f;
    float4 _1150 = _47.SampleLevel(_20, float2((clamp(dot(_539, lerp(-_29_m0.xyz, _15_m93.xyz, _15_m83.w.xxx)) + (_15_m93.w * _15_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1151 = _1150.w;
    float _1153 = _1150.x;
    float _1154 = _1150.y;
    float _1155 = _1150.z;
    float _1160 = max(max(_1153, _1154), _1155) - min(min(_1153, _1154), _1155);
    float _1161 = 1.0f - _453;
    float _1169 = min(min(_1122, 1.0f), _1151);
    float3 _1173 = ((clamp(dot(_539, _15_m88.xyz) + _15_m89.x, 0.0f, 1.0f) * _15_m89.y) + _15_m89.z).xxx * lerp(_1003, 1.0f.xxx, (_15_m83.y * _1169).xxx);
    float3 _1175 = _1169.xxx;
    float3 _1198 = _1125.xxx;
    float3 _1200 = lerp(lerp(lerp(dot(_1130, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1130, 1.2000000476837158203125f.xxx), _1129, clamp((_1161 + (_1122 * _453)) + _1151, 0.0f, 1.0f).xxx), _1046, _1175);
    float3 _1206 = _1200 * ((1.0f - _1160).xxx + (_1150.xyz * _1160));
    float3 _1215 = lerp(lerp(_1129, lerp(dot(_1046, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1046, 1.2000000476837158203125f.xxx), _1122.xxx), _1206 * clamp(dot(_1200, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1206, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1198);
    float4 _1219 = float4(_1215, _1125);
    float3 _1221 = (lerp((_1173 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1004), 1.5f), clamp(_1004, 1.25f, 1.75f), _15_m83.x)) * _15_m82.w, (lerp(dot(_1114, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1114, _1175) + ((_1173 * clamp(_1004, 0.0f, 1.5f)) * ((1.0f - _15_m94.y).xxx + (_1108 * _15_m94.y)))) * _15_m82.y, _1198) * _1215) * 1.0f;
    float _1222 = dot(_1221, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1225 = clamp(_1222 - 0.5f, 0.0f, 0.5f);
    float3 _1261 = normalize(cross(_465, lerp(float3(_15_m91.xy, 0.0f), (float3(_13_m0[0].x, _13_m0[0].y, _13_m0[0].z) * _15_m91.x) + (float3(_13_m0[1].x, _13_m0[1].y, _13_m0[1].z) * _15_m91.y), _15_m97.w.xxx)));
    float _1267 = dot(_344, _539);
    float _1269 = 1.0f - abs(_1267);
    float _1274 = smoothstep(0.89999997615814208984375f, 1.0f, abs(_477));
    float2 _1309 = float2(_509);
    float2 _1311 = floor(_1309 * 0.03125f);
    int _1319 = int((_1311.x + (_1311.y * _31_m9)) * 8.0f);
    float _1326 = floor(_326 - (_15_m3.y * _31_m15));
    float _1330 = clamp(_1326, 0.0f, _31_m11 - 1.0f);
    int _1332 = int(_1330 * 8.0f);
    float3 _1334;
    _1334 = lerp(_1222.xxx, _1221, ((_1225 * _1225) + 1.0f).xxx) + (((((_15_m90.xyz * lerp(smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _15_m91.w), lerp(0.89999997615814208984375f, 0.5f, _15_m91.w), _1269) * _1274, max(_1274, float(dot(_465, _1261) < (-0.00999999977648258209228515625f))) * _455, clamp((_15_m91.w * 10.0f) - 3.0f, 0.0f, 1.0f))) * _15_m90.w) * min(min(clamp(dot(_394, _1261) + 1.0f, 0.0f, 1.0f), 1.0f), _1122)) * (lerp(0.25f.xxx, _1046, _15_m91.z.xxx) * clamp(dot(_1261, _539), 0.0f, 1.0f))) * (1.0f - (_15_m98.z * _1161)));
    float3 _1335;
    [loop]
    for (int _1337 = 0; _1337 < int(SourceLightWordCount()); _1334 = _1335, _1337++)
    {
        uint _1358 = SourceLightMask(uint(_1337));
        uint _1359 = uint(_1337);
        _1335 = _1334;
        uint _1364;
        float3 _1361;
        [loop]
        for (uint _1363 = _1358; _1363 != 0u; _1335 = _1361, _1363 = _1364)
        {
            uint _1368 = firstbitlow(_1363);
            _1364 = _1363 ^ (1u << (_1368 & 31u));
            int _1374 = int((32u * _1359) + _1368) * 8;
            int _1377 = _1374 + 1;
            int _1380 = _1374 + 2;
            int _1383 = _1374 + 3;
            int _1386 = _1374 + 4;
            int _1389 = _1374 + 5;
            int _1392 = _1374 + 6;
            uint _1399 = uint(SourceLightRecord(_1389).w);
            float _1474;
            if ((_1399 & 1u) == 1u)
            {
                uint _1405 = asuint(SourceLightRecord(_1389).x);
                uint _1412 = asuint(SourceLightRecord(_1389).y);
                uint _1419 = asuint(SourceLightRecord(_1389).z);
                uint _1426 = asuint(SourceLightRecord(_1392).x);
                uint _1433 = asuint(SourceLightRecord(_1392).y);
                uint _1440 = asuint(SourceLightRecord(_1392).z);
                float3 _1459 = abs(mul(float4(_387 - SourceLightRecord(_1377).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1405).x, spvUnpackHalf2x16(_1419).x, spvUnpackHalf2x16(_1433).x, 0.0f), float4(spvUnpackHalf2x16(_1405 >> 16u).x, spvUnpackHalf2x16(_1419 >> 16u).x, spvUnpackHalf2x16(_1433 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1412).x, spvUnpackHalf2x16(_1426).x, spvUnpackHalf2x16(_1440).x, 0.0f), float4(spvUnpackHalf2x16(_1412 >> 16u).x, spvUnpackHalf2x16(_1426 >> 16u).x, spvUnpackHalf2x16(_1440 >> 16u).x, 0.0f))).xyz);
                float _1466 = SourceLightRecord(_1374 + 7).x * 0.5f;
                float _1472 = 1.0f - clamp((max(max(_1459.x, _1459.y), _1459.z) - (_1466 + 0.5f)) / (0.5f - _1466), 0.0f, 1.0f);
                _1474 = _1472 * _1472;
            }
            else
            {
                _1474 = 1.0f;
            }
            if (false || (_1474 < 0.001000000047497451305389404296875f))
            {
                _1361 = _1335;
                continue;
            }
            float3 _2125;
            do
            {
                uint _1482 = uint(SourceLightRecord(_1374).w);
                [branch]
                if (_1482 >= 4u)
                {
                    _2125 = _1335;
                    break;
                }
                float3 _2124;
                if (SourceLightRecord(_1374).w < 1.5f)
                {
                    float3 _2123;
                    do
                    {
                        uint _1493 = asuint(SourceLightRecord(_1383).w);
                        if ((_1493 == 16u) || ((SourceLightRecord(_1383).z + _15_m94.z) < 0.5f))
                        {
                            _2123 = _1335;
                            break;
                        }
                        bool _1504 = (_1482 & 1u) == 0u;
                        bool _1508 = (!_1504) && (SourceLightRecord(_1380).z > 0.0f);
                        bool _1509 = _1493 == 4u;
                        float _1510 = float(_1504);
                        float _1518 = (0.5f + (0.5f * SourceLightRecord(_1380).y)) - abs(SourceLightRecord(_1380).x);
                        float _1519 = SourceLightRecord(_1380).y - _1518;
                        float _1526 = abs(max((1.0f - abs(_1518)) - abs(_1519), 0.00048828125f));
                        float3 _1530 = normalize(float3(_1518, _1519, (SourceLightRecord(_1380).x >= 0.0f) ? _1526 : (-_1526)));
                        float _1536 = lerp(SourceLightRecord(_1392).w, max(2.0f * SourceLightRecord(_1386).y, 0.100000001490116119384765625f), float(_1509));
                        float3 _1541 = SourceLightRecord(_1377).xyz - _387;
                        float3 _1542 = -_1530;
                        float3 _1547 = lerp(_1541, _1542 * dot(_1541, _1542), (float(_1509 && (SourceLightRecord(_1386).z > 0.5f)) * _1510).xxx);
                        float _1548 = dot(_1547, _1547);
                        float _1549 = rsqrt(_1548);
                        float3 _1550 = _1547 * _1549;
                        float3 _1583;
                        float _1584;
                        if (_1508)
                        {
                            float3 _1554 = (_1530 * SourceLightRecord(_1380).z) * 0.5f;
                            float3 _1555 = _1547 - _1554;
                            float3 _1556 = _1547 + _1554;
                            float _1557 = length(_1555);
                            float _1558 = length(_1556);
                            float3 _1567 = normalize(cross(cross(_1530, _1550), _1530));
                            _1583 = _1567;
                            _1584 = ((1.0f / ((((_1557 * _1558) + dot(_1555, _1556)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_1567, _1555) / _1557) + (dot(_1567, _1556) / _1558)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1380).z * _1549, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _1583 = _1550;
                            _1584 = 1.0f;
                        }
                        float _1606;
                        if (_1536 < 0.0f)
                        {
                            float _1594 = _1548 * (SourceLightRecord(_1377).w * SourceLightRecord(_1377).w);
                            float _1597 = clamp(1.0f - (_1594 * _1594), 0.0f, 1.0f);
                            _1606 = lerp(1.0f / (_1548 + 1.0f), _1584, float(_1508)) * (_1597 * _1597);
                        }
                        else
                        {
                            float3 _1600 = _1547 * SourceLightRecord(_1377).w;
                            _1606 = _1584 * pow(1.0f - clamp(dot(_1600, _1600), 0.0f, 1.0f), _1536);
                        }
                        float _1611 = clamp((dot(_1583, _1542) - SourceLightRecord(_1380).z) * SourceLightRecord(_1380).w, 0.0f, 1.0f);
                        float _1615 = (_1606 * lerp(1.0f, _1611 * _1611, _1510)) * _1474;
                        float3 _2122;
                        do
                        {
                            float3 _2121;
                            [branch]
                            if (_1615 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_1509)
                                {
                                    _2122 = lerp(_1335, SourceLightRecord(_1374).xyz, (_1615 * SourceLightRecord(_1386).x).xxx);
                                    break;
                                }
                                float _1628 = dot(_539, _1583);
                                float _1629 = clamp(_1628, 0.0f, 1.0f);
                                float _2028;
                                if (_1493 != 0u)
                                {
                                    bool _1635 = _1504 || ((_1399 & 2u) != 0u);
                                    int _1685;
                                    if (_1635)
                                    {
                                        _1685 = int(SourceLightRecord(_1383).x);
                                    }
                                    else
                                    {
                                        uint _1642 = asuint(SourceLightRecord(_1380).w);
                                        uint _1643 = asuint(SourceLightRecord(_1383).x);
                                        float3 _1644 = _387 - SourceLightRecord(_1377).xyz;
                                        float3 _1645 = abs(_1644);
                                        float _1646 = _1645.x;
                                        float _1647 = _1645.y;
                                        float _1649 = _1645.z;
                                        int _1682;
                                        if ((_1646 > _1647) && (_1646 > _1649))
                                        {
                                            _1682 = int((_1644.x > 0.0f) ? (_1642 & 1023u) : ((_1642 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _1681;
                                            if (_1647 > _1649)
                                            {
                                                _1681 = int((_1644.y > 0.0f) ? ((_1642 >> 20u) & 1023u) : (_1643 & 1023u));
                                            }
                                            else
                                            {
                                                _1681 = int((_1644.z > 0.0f) ? ((_1643 >> 10u) & 1023u) : ((_1643 >> 20u) & 1023u));
                                            }
                                            _1682 = _1681;
                                        }
                                        _1685 = (_1682 == 1023) ? (-1) : _1682;
                                    }
                                    bool _1686 = _1685 >= 0;
                                    float _2027;
                                    if (_1686)
                                    {
                                        float3 _1690 = _387 - SourceLightRecord(_1377).xyz;
                                        uint _1700 = asuint(_33_m11.x) + (uint(_1685) * 96u);
                                        uint _1702 = (_1700 + 64u) >> 2u;
                                        uint _1705 = _1702 + 1u;
                                        uint _1708 = _1702 + 2u;
                                        uint _1711 = _1702 + 3u;
                                        float4 _1715 = asfloat(uint4(_36.Load<uint>(_1702 * 4 + 0), _36.Load<uint>(_1705 * 4 + 0), _36.Load<uint>(_1708 * 4 + 0), _36.Load<uint>(_1711 * 4 + 0)));
                                        uint _1723 = _1700 >> 2u;
                                        uint _1738 = (_1700 + 16u) >> 2u;
                                        uint _1753 = (_1700 + 32u) >> 2u;
                                        uint _1768 = (_1700 + 48u) >> 2u;
                                        float4 _1788 = mul(transpose(float4x4(asfloat(uint4(_36.Load<uint>(_1723 * 4 + 0), _36.Load<uint>((_1723 + 1u) * 4 + 0), _36.Load<uint>((_1723 + 2u) * 4 + 0), _36.Load<uint>((_1723 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1738 * 4 + 0), _36.Load<uint>((_1738 + 1u) * 4 + 0), _36.Load<uint>((_1738 + 2u) * 4 + 0), _36.Load<uint>((_1738 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1753 * 4 + 0), _36.Load<uint>((_1753 + 1u) * 4 + 0), _36.Load<uint>((_1753 + 2u) * 4 + 0), _36.Load<uint>((_1753 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1768 * 4 + 0), _36.Load<uint>((_1768 + 1u) * 4 + 0), _36.Load<uint>((_1768 + 2u) * 4 + 0), _36.Load<uint>((_1768 + 3u) * 4 + 0))))), float4((_387 - ((_1690 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1690, _1690)))) * _1715.x)) + (_393 * (_1715.y * 5.0f)), 1.0f));
                                        float3 _1792 = _1788.xyz / _1788.w.xxx;
                                        uint _1794 = (_1700 + 80u) >> 2u;
                                        float4 _1807 = asfloat(uint4(_36.Load<uint>(_1794 * 4 + 0), _36.Load<uint>((_1794 + 1u) * 4 + 0), _36.Load<uint>((_1794 + 2u) * 4 + 0), _36.Load<uint>((_1794 + 3u) * 4 + 0)));
                                        float2 _1808 = _1792.xy;
                                        float2 _1810 = _1807.xy;
                                        float3 _1814 = _1792.xyz;
                                        bool3 _1815 = bool3(_1814.x <= 0.0f.xxx.x, _1814.y <= 0.0f.xxx.y, _1814.z <= 0.0f.xxx.z);
                                        bool3 _1816 = bool3(_1814.x >= 1.0f.xxx.x, _1814.y >= 1.0f.xxx.y, _1814.z >= 1.0f.xxx.z);
                                        float _1819 = _1792.z;
                                        float2 _1830 = ((_1808 * (_1807.zw - _1810)) + _1810).xy * _33_m10.zw;
                                        float2 _1832 = floor(_1830 + 0.5f.xx);
                                        float2 _1833 = _1830 - _1832;
                                        float _1834 = _1833.x;
                                        float _1835 = _1834 + 0.5f;
                                        float _1836 = _1835 * _1835;
                                        float _1839 = 1.0f - _1834;
                                        float _1840 = min(_1834, 0.0f);
                                        float _1843 = _1834 + 1.0f;
                                        float _1844 = max(_1834, 0.0f);
                                        float _1855 = _1833.y;
                                        float _1856 = _1855 + 0.5f;
                                        float _1857 = _1856 * _1856;
                                        float _1860 = 1.0f - _1855;
                                        float _1861 = min(_1855, 0.0f);
                                        float _1864 = _1855 + 1.0f;
                                        float _1865 = max(_1855, 0.0f);
                                        float3 _1877 = float3(0.1599999964237213134765625f * _1839, 0.1599999964237213134765625f * ((_1843 - (_1844 * _1844)) + 1.0f), _1836 * 0.07999999821186065673828125f);
                                        float3 _1878 = float3(0.1599999964237213134765625f * ((_1836 * 0.5f) - _1834), 0.1599999964237213134765625f * ((_1839 - (_1840 * _1840)) + 1.0f), 0.1599999964237213134765625f * _1843) + _1877;
                                        float3 _1880 = float3(0.1599999964237213134765625f * _1860, 0.1599999964237213134765625f * ((_1864 - (_1865 * _1865)) + 1.0f), _1857 * 0.07999999821186065673828125f);
                                        float3 _1881 = float3(0.1599999964237213134765625f * ((_1857 * 0.5f) - _1855), 0.1599999964237213134765625f * ((_1860 - (_1861 * _1861)) + 1.0f), 0.1599999964237213134765625f * _1864) + _1880;
                                        float3 _1887 = ((_1877 / _1878) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.xxx;
                                        float3 _1889 = ((_1880 / _1881) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.yyy;
                                        float2 _1891 = _1832 * _33_m10.xy;
                                        float _1892 = _1887.x;
                                        float _1893 = _1889.x;
                                        float _1896 = _1887.y;
                                        float _1899 = _1887.z;
                                        float _1902 = _1889.y;
                                        float _1909 = _1889.z;
                                        float _1916 = _1878.x;
                                        float _1917 = _1881.x;
                                        float _1919 = _1878.y;
                                        float _1921 = _1878.z;
                                        float _1923 = _1881.y;
                                        float _1927 = _1881.z;
                                        float _1985 = (((((((_1916 * _1917) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1892, _1893), _313).xy, _1819)) + ((_1919 * _1917) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1896, _1893), _313).xy, _1819))) + ((_1921 * _1917) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1899, _1893), _313).xy, _1819))) + ((_1916 * _1923) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1892, _1902), _313).xy, _1819))) + ((_1919 * _1923) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1896, _1902), _313).xy, _1819))) + ((_1921 * _1923) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1899, _1902), _313).xy, _1819))) + ((_1916 * _1927) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1892, _1909), _313).xy, _1819));
                                        float4 _2008 = asfloat(uint4(_36.Load<uint>(_1702 * 4 + 0), _36.Load<uint>(_1705 * 4 + 0), _36.Load<uint>(_1708 * 4 + 0), _36.Load<uint>(_1711 * 4 + 0)));
                                        float _2009 = _2008.w;
                                        float2 _2011 = min(_1808, 1.0f.xx - _1808);
                                        _2027 = _1686 ? lerp(1.0f, (any(bool3(_1815.x || _1816.x, _1815.y || _1816.y, _1815.z || _1816.z)) || ((asuint(_1819) & 2147483647u) > 2139095040u)) ? 1.0f : ((_1985 + ((_1919 * _1927) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1896, _1909), _313).xy, _1819))) + ((_1921 * _1927) * _34.SampleCmpLevelZero(_22, float3(_1891 + float2(_1899, _1909), _313).xy, _1819))), _1635 ? min(_2009, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_2008.z - _1788.w) * 0.25f, min(_2011.x, _2011.y)))) : _2009) : 1.0f;
                                    }
                                    else
                                    {
                                        _2027 = clamp(dot(_394, _1583) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _2028 = _2027;
                                }
                                else
                                {
                                    _2028 = 1.0f;
                                }
                                float _2110;
                                float3 _2111;
                                float _2112;
                                float3 _2113;
                                float3 _2114;
                                [branch]
                                if (_1493 == 0u)
                                {
                                    float3 _2035 = SourceLightRecord(_1374).xyz * _1615;
                                    float3 _2048 = _1219.xyz;
                                    _2110 = _1615;
                                    _2111 = (SourceLightRecord(_1374).xyz * ((1.0f - SourceLightRecord(_1386).y) + ((1.0f / max(1.0f, max(max(_2035.x, _2035.y), _2035.z) * lerp(0.75f, 0.5f, 1.0f - _1125))) * SourceLightRecord(_1386).y))) * lerp(0.5f * SourceLightRecord(_1386).x, 1.0f, clamp(dot(normalize(lerp(float3(_394.x, 6.103515625e-05f, _394.z), _539, _453.xxx)), _1583) + 0.5f, 0.0f, 1.0f));
                                    _2112 = _1629;
                                    _2113 = _2048;
                                    _2114 = _2048;
                                }
                                else
                                {
                                    float _2106;
                                    float _2107;
                                    float3 _2108;
                                    float3 _2109;
                                    if (_1493 == 3u)
                                    {
                                        float3 _2070 = -normalize(cross(_465, cross(_465, _1583)));
                                        _2106 = _1615 * (lerp(smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_1386).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_1386).x), _1269) * _1274, max(_1274, float(dot(_465, _2070) < (-0.00999999977648258209228515625f))) * _455, clamp((SourceLightRecord(_1386).x * 10.0f) - 3.0f, 0.0f, 1.0f)) * _2028);
                                        _2107 = clamp(dot(_539, _2070), 0.0f, 1.0f);
                                        _2108 = lerp(0.5f.xxx, _1046, SourceLightRecord(_1386).y.xxx);
                                        _2109 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _2090 = _1493 == 1u;
                                        float _2102;
                                        float3 _2103;
                                        if (_2090)
                                        {
                                            _2102 = smoothstep(0.0f, lerp(0.100000001490116119384765625f, 1.0f, _453), clamp(_1628 + SourceLightRecord(_1386).x, -1.0f, 1.0f) + (SourceLightRecord(_1386).z * _1161)) * _2028;
                                            _2103 = _1047 * SourceLightRecord(_1386).y;
                                        }
                                        else
                                        {
                                            _2102 = _1629;
                                            _2103 = 0.0f.xxx;
                                        }
                                        bool3 _2104 = _2090.xxx;
                                        _2106 = _1615;
                                        _2107 = _2102;
                                        _2108 = float3(_2104.x ? _1046.x : 0.0f.xxx.x, _2104.y ? _1046.y : 0.0f.xxx.y, _2104.z ? _1046.z : 0.0f.xxx.z);
                                        _2109 = _2103;
                                    }
                                    _2110 = _2106;
                                    _2111 = SourceLightRecord(_1374).xyz;
                                    _2112 = _2107;
                                    _2113 = _2108;
                                    _2114 = _2109;
                                }
                                _2121 = _1335 + (((_2111 * _2110) * lerp(_2114, _2113, _2112.xxx)) * 1.0f);
                            }
                            else
                            {
                                _2121 = _1335;
                            }
                            _2122 = _2121;
                            break;
                        } while(false);
                        _2123 = _2122;
                        break;
                    } while(false);
                    _2124 = _2123;
                }
                else
                {
                    _2124 = _1335;
                }
                _2125 = _2124;
                break;
            } while(false);
            _1361 = _2125;
        }
    }
    float3 _2166;
    [branch]
    if (_46_m12 > 0.5f)
    {
        _2166 = lerp(lerp(0.5f.xxx, lerp(dot(_1334, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1334, _46_m14.xxx), _46_m15.xxx) * _46_m13, _46_m26.xyz, _46_m26.w.xxx) + ((_46_m27.xyz * (smoothstep(1.0f - _46_m16, 1.0f, 1.0f - clamp(_1267, 0.0f, 1.0f)) * _1023)) * _46_m17);
    }
    else
    {
        _2166 = _1334;
    }
    float4 _2173 = float4(_2166 * _15_m20.y, 1.0f);
    _2173.w = 1.0f;
    float4 _2558;
    [branch]
    if (_15_m94.w < 0.5f)
    {
        float3 _2178 = -_344;
        float _2195 = _387.y * _15_m46.w;
        float _2200 = max(0.00999999977648258209228515625f, _2195 + _15_m47.w);
        float3 _2214 = exp(_15_m45.xyz * ((-max(0.0f, (_345 * _15_m44.w) - _15_m43.w)) * (((1.0f - exp(-_2200)) / _2200) * exp(_2195 + _15_m48.w))));
        float _2217 = dot(_2178, _15_m44.xyz);
        float _2223 = _15_m45.w * _15_m45.w;
        float _2227 = (1.0f + _2223) - ((2.0f * _15_m45.w) * _2217);
        float3 _2550;
        float _2551;
        if (_15_m55.z > 0.0f)
        {
            uint3 _2272 = (uint3(int3(_512, _513, int(_15_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _2273 = _2272.y;
            uint _2274 = _2272.z;
            uint _2277 = _2272.x + (_2273 * _2274);
            uint _2279 = _2273 + (_2274 * _2277);
            uint _2281 = _2274 + (_2277 * _2279);
            uint _2283 = _2277 + (_2279 * _2281);
            float _2308 = dot(_2178, -_13_m0[2].xyz);
            float3 _2315 = _387 - _13_m11.xyz;
            float _2317 = (_15_m55.w * ((_2308 > 5.9604644775390625e-08f) ? (1.0f / _2308) : 0.0f)) * (1.0f / _345);
            float _2318 = _2315.y;
            float _2319 = _2317 * _2318;
            float _2321 = _13_m11.y + _2319;
            float _2322 = _2318 - _2319;
            float _2324 = (1.0f - _2317) * _345;
            float _2338 = max(-127.0f, _15_m49.z * _2322);
            float _2362 = max(-127.0f, _15_m52.x * _2322);
            float _2373 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_2321 - _15_m49.x)))) * ((abs(_2338) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2338)) / _2338) : (0.693147182464599609375f - (0.2402265071868896484375f * _2338)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_2321 - _15_m52.z)))) * ((abs(_2362) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2362)) / _2362) : (0.693147182464599609375f - (0.2402265071868896484375f * _2362))));
            float _2395 = clamp((_345 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2398 = clamp((max(clamp(exp2(-(_2373 * _2324)), 0.0f, 1.0f), _15_m51.w) + clamp((_345 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2395, 0.0f, 1.0f);
            float4 _2438 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _52.SampleLevel(_20, float3((_1309 + ((((float3(uint3(_2283, _2279 + (_2281 * _2283), _317) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _15_m59.w).xy) * _15_m57.xy, (log2((_326 * _15_m56.x) + _15_m56.y) * _15_m56.z) / _15_m55.z), 0.0f), clamp((_326 - _15_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            float _2440 = _2438.w;
            _2550 = _2438.xyz + (((_15_m51.xyz * (1.0f - _2398)) + (((_15_m54.xyz * pow(clamp(dot(_344, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2373 * max(_2324 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2395))) * _2440);
            _2551 = _2440 * _2398;
        }
        else
        {
            float3 _2444 = _387 - _13_m11.xyz;
            float _2446 = _2444.y;
            float _2460 = max(-127.0f, _15_m49.z * _2446);
            float _2484 = max(-127.0f, _15_m52.x * _2446);
            float _2495 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_13_m11.y - _15_m49.x)))) * ((abs(_2460) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2460)) / _2460) : (0.693147182464599609375f - (0.2402265071868896484375f * _2460)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_13_m11.y - _15_m52.z)))) * ((abs(_2484) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2484)) / _2484) : (0.693147182464599609375f - (0.2402265071868896484375f * _2484))));
            float _2517 = clamp((_345 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2520 = clamp((max(clamp(exp2(-(_2495 * _345)), 0.0f, 1.0f), _15_m51.w) + clamp((_345 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2517, 0.0f, 1.0f);
            _2550 = (_15_m51.xyz * (1.0f - _2520)) + (((_15_m54.xyz * pow(clamp(dot(_344, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2495 * max(_345 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2517));
            _2551 = _2520;
        }
        float3 _2556 = (_2173.xyz * (_2214 * _2551)) + ((((clamp(((_15_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2217 * _2217)))) + _15_m48.xyz) + (_15_m47.xyz * ((1.0f - _2223) / max((12.56637096405029296875f * _2227) * sqrt(_2227), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2214)) * _2551) + _2550);
        _2558 = float4(_2556.x, _2556.y, _2556.z, _2173.w);
    }
    else
    {
        _2558 = _2173;
    }
    _10 = _2558;
    _11 = _1085;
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
