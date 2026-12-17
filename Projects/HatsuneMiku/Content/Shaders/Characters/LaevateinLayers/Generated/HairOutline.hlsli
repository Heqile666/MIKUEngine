#define _29 DataBinding0_17
#define _38 DataBinding0_53
#define _25 SourceSceneTexture(0u)
#define _36 SourceSceneTexture(8u)
#define _39 SourceSceneTexture(1u)
#define _49 TextureBinding1_3
#define _50 SourceSceneTexture(2u)
#define _51 TextureBinding1_4
#define _52 TextureBinding1_2
#define _20 pointClamp
#define _21 linearMipPointClamp
#define _22 linearMipPointWrap
#define _23 shadowGreaterClamp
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

static float _294;
static float _296;
static uint _297;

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
static const _17 _18_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007faf8u), asfloat(0x0007f537u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x0000000cu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



// Captured constant buffer _30_31 (32864 bytes).
#define _31_m0 (-SourcePhysicalMainLightDirection())
#define _31_m1 (SourcePhysicalMainLightColor())
#define _31_m2 (SourcePhysicalMainLightRadiance())
#define _31_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _31_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _31_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _32_33 (64 bytes).
static const int _33_m0 = asint(0x0000000au);
static const int _33_m1 = asint(0x00001fe0u);
static const int _33_m2 = asint(0x00000000u);
static const int _33_m3 = asint(0x0000ff00u);
static const int _33_m4 = asint(0x00000001u);
static const int _33_m5 = asint(0x00000f00u);
static const int _33_m6 = asint(0x00000870u);
static const int _33_m7 = asint(0x00000000u);
static const float _33_m8 = asfloat(0x42000000u);
static const float _33_m9 = asfloat(0x42f00000u);
static const float _33_m10 = asfloat(0x42880000u);
static const float _33_m11 = asfloat(0x45000000u);
static const float _33_m12 = asfloat(0x3dcccccdu);
static const float _33_m13 = asfloat(0x42480000u);
static const float _33_m14 = asfloat(0x3f800000u);
static const float _33_m15 = asfloat(0x3f800000u);

// Captured constant buffer _34_35 (6320 bytes).




static const float4 _35_m4 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));
static const float4 _35_m5 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _35_m6 = float4(asfloat(0x3f800000u), asfloat(0x40000000u), asfloat(0x39e38e39u), asfloat(0x45c80000u));
static const float4 _35_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _35_m8 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _35_m10 = float4(asfloat(0x392aaaabu), asfloat(0x39800000u), asfloat(0x45c00000u), asfloat(0x45800000u));
static const float4 _35_m11 = float4(asfloat(0x000d27b0u), asfloat(0x000e8fb0u), asfloat(0x00000000u), asfloat(0x00000000u));





static const float4 _35_m17 = float4(asfloat(0x39800000u), asfloat(0x3a000000u), asfloat(0x45800000u), asfloat(0x45000000u));
static const float4 _35_m18 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40a00000u), asfloat(0x00000000u));

static const float4x4 _35_m20 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4x4 _35_m21 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _35_m22 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _35_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _35_m24 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));



// Captured constant buffer _47_48 (352 bytes).
static const float _48_m0 = asfloat(0x00000000u);
static const float _48_m1 = asfloat(0x00000000u);
static const float _48_m2 = asfloat(0x00000000u);
static const float _48_m3 = asfloat(0x00000000u);
static const float _48_m4 = asfloat(0x00000000u);
static const float _48_m5 = asfloat(0x00000000u);
static const float _48_m6 = asfloat(0x00000000u);
static const float _48_m7 = asfloat(0x00000000u);
static const float _48_m8 = asfloat(0x00000000u);
static const float _48_m9 = asfloat(0x00000000u);
static const float _48_m10 = asfloat(0x00000000u);
static const float _48_m11 = asfloat(0x00000000u);
static const float _48_m12 = asfloat(0x00000000u);
static const float _48_m13 = asfloat(0x3f800000u);
static const float _48_m14 = asfloat(0x3f800000u);
static const float _48_m15 = asfloat(0x3f800000u);
static const float _48_m16 = asfloat(0x3eb33333u);
static const float _48_m17 = asfloat(0x40800000u);
static const float _48_m18 = asfloat(0x3f0ccccdu);
static const float _48_m19 = asfloat(0x3f8ccccdu);
static const float _48_m20 = asfloat(0x00000000u);
static const float _48_m21 = asfloat(0x00000000u);
static const float _48_m22 = asfloat(0x00000000u);
static const float _48_m23 = asfloat(0x00000000u);
static const float4 _48_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _48_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _48_m26 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _48_m27 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _48_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _48_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _48_m30 = asfloat(0x3f000000u);
static const float _48_m31 = asfloat(0x00000000u);
static const float _48_m32 = asfloat(0x00000000u);
static const float _48_m33 = asfloat(0x00000000u);
static const float _48_m34 = asfloat(0x3f000000u);
static const float _48_m35 = asfloat(0x00000000u);
static const float _48_m36 = asfloat(0x3f000000u);
static const float _48_m37 = asfloat(0x3f99999au);
static const float _48_m38 = asfloat(0x3f800000u);
static const float _48_m39 = asfloat(0x00000000u);
static const float _48_m40 = asfloat(0x00000000u);
static const float _48_m41 = asfloat(0x00000000u);
static const float4 _48_m42 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _48_m43 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _48_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _48_m45 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _48_m46 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _48_m47 = asfloat(0x00000000u);
static const float _48_m48 = asfloat(0x00000000u);
static const float _48_m49 = asfloat(0x00000000u);
static const float _48_m50 = asfloat(0x00000000u);
static const float _48_m51 = asfloat(0x00000000u);
static const float _48_m52 = asfloat(0x00000000u);
static const float _48_m53 = asfloat(0x00000000u);
static const float _48_m54 = asfloat(0x00000000u);








Texture3D<float4> _41 : register(t37, space0);
Texture3D<float4> _42 : register(t34, space0);
Texture3D<float4> _43 : register(t36, space0);
Texture3D<float4> _44 : register(t33, space0);
Texture3D<float4> _45 : register(t35, space0);
Texture3D<float4> _46 : register(t32, space0);




Texture3D<float4> _53 : register(t38, space0);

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
    float _306 = 1.0f / gl_FragCoord.w;
    float3 _320 = lerp(-_4, float3(_13_m0[2u].x, _13_m0[2u].y, _13_m0[2u].z), _15_m4.w.xxx);
    float _321 = dot(_320, _320);
    float _323 = rsqrt(max(_321, 9.9999999392252902907785028219223e-09f));
    float3 _324 = _320 * _323;
    float _325 = _321 * _323;
    uint _328 = asuint(_18_m0_Element0._m2.x);
    float4 _346;
    float4 _347;
    if ((asuint(_18_m0_Element0._m1.w) & 16u) != 0u)
    {
        _346 = _29.Load<float4>((_328 + 2u) * 16 + 0);
        _347 = _29.Load<float4>(_328 * 16 + 0);
    }
    else
    {
        _346 = _18_m0_Element0._m0[2];
        _347 = _18_m0_Element0._m0[0];
    }
    float4 _353 = _51.SampleBias(_22, _3, _15_m16);
    if ((_52.SampleBias(_22, _3, _15_m16).x - _48_m30) < 0.0f)
    {
        discard;
    }
    float3 _377 = _4 + _13_m11.xyz;
    float3 _381 = _377 - float3(_347.w, _296, _346.w);
    _381.y = 6.103515625e-05f;
    float3 _383 = normalize(_5);
    float3 _384 = normalize(_381);
    bool3 _388 = (_48_m41 != 0.0f).xxx;
    float3 _394 = float3(_48_m42.xyz);
    float3 _399 = (_353.xyz * _48_m24.xyz) * _48_m36;
    float3 _403 = lerp(dot(_399, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _399, _48_m37.xxx);
    float3 _404 = float3(_388.x ? _394.x : _403.x, _388.y ? _394.y : _403.y, _388.z ? _394.z : _403.z);
    float _406 = clamp((_353.w * _48_m24.w) * 2.0f, 0.0f, 1.0f);
    float3 _411 = _404 * _48_m18;
    float2 _420 = gl_FragCoord.xy * _15_m0.zw;
    float3 _430 = mul(float3x3(_13_m1[0].xyz, _13_m1[1].xyz, _13_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float4 _437 = mul(_13_m8, float4(_4, 1.0f));
    float _442 = _437.w;
    float2 _445 = _437.xy - ((_15_m9.zw * float2(2.0f, -2.0f)) * _442);
    float3 _449 = float4(_445.x, _445.y, _437.z, _437.w).xyz / _442.xxx;
    float2 _452 = (_449.xy * 0.5f) + 0.5f.xx;
    float3 _453 = float3(_452.x, _452.y, _449.z);
    _453.y = 1.0f - _452.y;
    uint2 _460 = uint2(_453.xy * _15_m0.xy);
    int _463 = int(_460.x);
    int _464 = int(_460.y);
    int2 _466 = int3(_463, _464, 0).xy;
    float2 _471 = (_50.Load(int3(_466, 0)).xy * 2.0f) - 1.0f.xx;
    float _475 = 1.0f - dot(1.0f.xx, abs(_471));
    float3 _477 = float3(_471.x, _475, _471.y);
    float3 _489;
    if (_475 < 0.0f)
    {
        float2 _484 = _477.xz;
        bool2 _485 = bool2(_484.x >= 0.0f.xx.x, _484.y >= 0.0f.xx.y);
        float2 _487 = (1.0f.xx - abs(_477.zx)) * float2(_485.x ? 1.0f.xx.x : (-1.0f).xx.x, _485.y ? 1.0f.xx.y : (-1.0f).xx.y);
        _489 = float3(_487.x, _477.y, _487.y);
    }
    else
    {
        _489 = _477;
    }
    float3 _490 = normalize(_489);
    float _498 = lerp(_15_m22.x, 1.0f, _15_m94.w) * _15_m20.x;
    float3 _954;
    float _955;
    if (_15_m83.y < 0.5f)
    {
        float3 _516 = _377 - (_15_m108.xyz + (_430 * (-_15_m110.w)));
        float _531 = max(min(max((max(abs(_516.x), abs(_516.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_516.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _833;
        float4 _834;
        float4 _835;
        float _836;
        float _837;
        if ((_15_m108.w != 0.0f) && (_531 < 1.0f))
        {
            float3 _544 = _377 - (_15_m108.xyz + (_430 * (-_15_m110.y)));
            float _558 = max(clamp((max(abs(_544.x), abs(_544.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_544.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _634;
            float4 _635;
            float4 _636;
            float4 _637;
            if (_558 < 1.0f)
            {
                float3 _567 = ((_377 * 2.0f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _569 = _567 - floor(_567);
                float4 _573 = _41.SampleLevel(_22, _569, 0.0f);
                float _574 = 1.0f - _558;
                float _578 = _15_m109.y * 0.5f;
                float _583 = _569.x;
                float _584 = clamp(_569.y, _578, 1.0f - _578) * 0.3333333432674407958984375f;
                float _585 = _569.z;
                float4 _588 = _42.SampleLevel(_21, float3(_583, _584, _585), 0.0f);
                float _604 = _573.x;
                float _614 = _573.y;
                float _624 = _573.z;
                _634 = _531 + (_588.w * _574);
                _635 = float4(((_42.SampleLevel(_21, float3(_583, _584 + 0.666666686534881591796875f, _585), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _624, _624) * _574;
                _636 = float4(((_42.SampleLevel(_21, float3(_583, _584 + 0.3333333432674407958984375f, _585), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _614, _614) * _574;
                _637 = float4(((_588.xyz * 4.0f) - 2.0f.xxx) * _604, _604) * _574;
            }
            else
            {
                _634 = _531;
                _635 = 0.0f.xxxx;
                _636 = 0.0f.xxxx;
                _637 = 0.0f.xxxx;
            }
            float3 _643 = _377 - (_15_m108.xyz + (_430 * (-_15_m110.z)));
            float _657 = max(clamp((max(abs(_643.x), abs(_643.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_643.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _737;
            float4 _738;
            float4 _739;
            float4 _740;
            if (_657 < 1.0f)
            {
                float3 _666 = ((_377 * 0.5f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _668 = _666 - floor(_666);
                float4 _672 = _43.SampleLevel(_22, _668, 0.0f);
                float _674 = _558 * (1.0f - _657);
                float _678 = _15_m109.y * 0.5f;
                float _683 = _668.x;
                float _684 = clamp(_668.y, _678, 1.0f - _678) * 0.3333333432674407958984375f;
                float _685 = _668.z;
                float4 _688 = _44.SampleLevel(_21, float3(_683, _684, _685), 0.0f);
                float _704 = _672.x;
                float _715 = _672.y;
                float _726 = _672.z;
                _737 = _634 + (_688.w * _674);
                _738 = _635 + (float4(((_44.SampleLevel(_21, float3(_683, _684 + 0.666666686534881591796875f, _685), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _726, _726) * _674);
                _739 = _636 + (float4(((_44.SampleLevel(_21, float3(_683, _684 + 0.3333333432674407958984375f, _685), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _715, _715) * _674);
                _740 = _637 + (float4(((_688.xyz * 4.0f) - 2.0f.xxx) * _704, _704) * _674);
            }
            else
            {
                _737 = _634;
                _738 = _635;
                _739 = _636;
                _740 = _637;
            }
            float4 _823;
            float4 _824;
            float4 _825;
            float _826;
            if (_657 > 0.0f)
            {
                float3 _749 = ((_377 * 0.125f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _752 = _15_m109.xyz * 0.5f;
                float3 _754 = clamp(_749 - floor(_749), _752, 1.0f.xxx - _752);
                float4 _758 = _45.SampleLevel(_22, _754, 0.0f);
                float _760 = _657 * (1.0f - _531);
                float _764 = _15_m109.y * 0.5f;
                float _769 = _754.x;
                float _770 = clamp(_754.y, _764, 1.0f - _764) * 0.3333333432674407958984375f;
                float _771 = _754.z;
                float4 _774 = _46.SampleLevel(_21, float3(_769, _770, _771), 0.0f);
                float _790 = _758.x;
                float _801 = _758.y;
                float _812 = _758.z;
                _823 = _738 + (float4(((_46.SampleLevel(_21, float3(_769, _770 + 0.666666686534881591796875f, _771), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _812, _812) * _760);
                _824 = _739 + (float4(((_46.SampleLevel(_21, float3(_769, _770 + 0.3333333432674407958984375f, _771), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _801, _801) * _760);
                _825 = _740 + (float4(((_774.xyz * 4.0f) - 2.0f.xxx) * _790, _790) * _760);
                _826 = _737 + (_774.w * _760);
            }
            else
            {
                _823 = _738;
                _824 = _739;
                _825 = _740;
                _826 = _737;
            }
            float _829 = clamp((_826 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _833 = _823;
            _834 = _824;
            _835 = _825;
            _836 = _829 - _531;
            _837 = (_829 + _531) * 0.5f;
        }
        else
        {
            _833 = 0.0f.xxxx;
            _834 = 0.0f.xxxx;
            _835 = 0.0f.xxxx;
            _836 = 0.0f;
            _837 = 1.0f;
        }
        float4 _857 = _835 + float4(_15_m111.x * _837, (_15_m111.y * _837) + ((_15_m111.w * _836) * 0.5f), _15_m111.z * _837, (_15_m111.w * _837) + ((_15_m111.y * _836) * 0.375f));
        float4 _877 = _834 + float4(_15_m112.x * _837, (_15_m112.y * _837) + ((_15_m112.w * _836) * 0.5f), _15_m112.z * _837, (_15_m112.w * _837) + ((_15_m112.y * _836) * 0.375f));
        float4 _897 = _833 + float4(_15_m113.x * _837, (_15_m113.y * _837) + ((_15_m113.w * _836) * 0.5f), _15_m113.z * _837, (_15_m113.w * _837) + ((_15_m113.y * _836) * 0.375f));
        float4 _901 = float4(_490, 1.0f);
        float3 _907 = max(float3(dot(_857, _901), dot(_877, _901), dot(_897, _901)), 0.0f.xxx) * _498;
        float3 _915 = ((_857.xyz * 0.2125999927520751953125f) + (_877.xyz * 0.715200006961822509765625f)) + (_897.xyz * 0.072200000286102294921875f);
        float3 _919 = _915 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_915, _915)));
        float4 _924 = float4(_919.x, abs(_919.y), _919.z, 1.0f);
        float3 _929 = max(float3(dot(_857, _924), dot(_877, _924), dot(_897, _924)), 0.0f.xxx);
        float _937 = dot(_907, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
        float3 _944 = lerp(_937.xxx, _907, (clamp((_937 * 10.0f) - 0.100000001490116119384765625f, 0.0f, 1.0f) * 0.5f).xxx);
        _954 = max(_944, 0.001000000047497451305389404296875f.xxx) / max(max(max(_944.x, _944.y), _944.z), 0.001000000047497451305389404296875f).xxx;
        _955 = max(max(max(_929.x, _929.y), _929.z), 0.0f) * _498;
    }
    else
    {
        _954 = _15_m84.xyz;
        _955 = _498;
    }
    float3 _971 = _404 * 0.959999978542327880859375f;
    float3 _972 = lerp(dot(_411, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _411, _48_m19.xxx) * 0.959999978542327880859375f;
    bool _979 = (1.0f - max(_18_m0_Element0._m1.y, _18_m0_Element0._m1.z)) < 0.9900000095367431640625f;
    float2 _992 = (_6.xy / max(_6.z, 9.9999999392252902907785028219223e-09f).xx) - (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx);
    _992.y = -_992.y;
    float2 _1008 = lerp(((sqrt(sqrt(abs(_992 * 0.5f))) * float2(int2(sign(_992)))) * 0.5f) + 0.5f.xx, 0.5f.xx, float(_979).xx);
    float4 _1010 = float4(_1008.x, _1008.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _1010.z = 1.0f;
    _1010.w = _979 ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _1023 = lerp(-_31_m0.xyz, _15_m93.xyz, _15_m83.w.xxx);
    float3 _1037 = lerp(_31_m3.xyz, _15_m87.xyz, _15_m94.y.xxx);
    float3 _1043 = _1037 * lerp(_31_m3.w, _15_m87.w, _15_m94.w);
    float4 _1046 = _39.Load(int3(_466, 0));
    float _1051 = _1046.y;
    float _1054 = lerp(lerp(1.0f, _1046.x, _35_m6.x), 1.0f, _15_m83.z);
    float _1055 = dot(_490, _1023);
    float3 _1062 = _972 * _15_m82.z;
    float3 _1063 = _1062 * 0.64999997615814208984375f;
    float4 _1098 = _49.SampleLevel(_21, float2((clamp(lerp(_1055, ((-_1055) * ((_1055 * 0.5f) - 1.0f)) + 0.5f, (clamp(-dot(normalize(float3(_1023.x, 6.103515625e-05f, _1023.z)).xz, normalize(_430.xz)), 0.0f, 1.0f) * smoothstep(0.25f, 0.75f, 1.0f - abs(_430.y))) * (1.0f - _15_m94.x)) + (_15_m93.w * _15_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1099 = _1098.w;
    float _1101 = _1098.x;
    float _1102 = _1098.y;
    float _1103 = _1098.z;
    float _1108 = max(max(_1101, _1102), _1103) - min(min(_1101, _1102), _1103);
    float _1110 = smoothstep(0.25f, 1.0f, dot(_490, _430));
    float _1117 = min(min(_1051, 1.0f), _1099);
    float3 _1122 = ((clamp(dot(_490, _15_m88.xyz) + _15_m89.x, 0.0f, 1.0f) * _15_m89.y) + _15_m89.z).xxx * lerp(_954, 1.0f.xxx, (_15_m83.y * _1117).xxx);
    float3 _1124 = _1117.xxx;
    float3 _1147 = _1054.xxx;
    float3 _1149 = lerp(lerp(lerp(dot(_1063, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1063, 1.2000000476837158203125f.xxx), _1062, clamp((_1051 * _1110) + _1099, 0.0f, 1.0f).xxx), _971, _1124);
    float3 _1155 = _1149 * ((1.0f - _1108).xxx + (_1098.xyz * _1108));
    float3 _1164 = lerp(lerp(_1062, lerp(dot(_971, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _971, 1.2000000476837158203125f.xxx), (_1110 * _1051).xxx), _1155 * clamp(dot(_1149, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1155, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1147);
    float4 _1168 = float4(_1164, _1054);
    float _1174 = (1.0f - _48_m6) + (_406 * _48_m6);
    float3 _1175 = (lerp((_1122 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _955), 1.5f), clamp(_955, 1.25f, 1.75f), _15_m83.x)) * _15_m82.w, (lerp(dot(_1043, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1043, _1124) + ((_1122 * clamp(_955, 0.0f, 1.5f)) * ((1.0f - _15_m94.y).xxx + (_1037 * _15_m94.y)))) * _15_m82.y, _1147) * _1164) * _1174;
    float _1176 = dot(_1175, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1179 = clamp(_1176 - 0.5f, 0.0f, 0.5f);
    float3 _1215 = normalize(cross(_430, lerp(float3(_15_m91.xy, 0.0f), (float3(_13_m0[0].x, _13_m0[0].y, _13_m0[0].z) * _15_m91.x) + (float3(_13_m0[1].x, _13_m0[1].y, _13_m0[1].z) * _15_m91.y), _15_m97.w.xxx)));
    float2 _1239 = normalize(mul(float3x3(_13_m0[0].xyz, _13_m0[1].xyz, _13_m0[2].xyz), _490).xy) * float2(_15_m5.y / _15_m5.x, 1.0f);
    float2 _1245 = _15_m5.zw - 1.0f.xx;
    float2 _1246 = 2.0f.xx - _15_m5.zw;
    float2 _1281 = float2(_460);
    float2 _1283 = floor(_1281 * 0.03125f);
    int _1291 = int((_1283.x + (_1283.y * _33_m9)) * 8.0f);
    float _1298 = floor(_306 - (_15_m3.y * _33_m15));
    float _1302 = clamp(_1298, 0.0f, _33_m11 - 1.0f);
    int _1304 = int(_1302 * 8.0f);
    float3 _1306;
    _1306 = lerp(_1176.xxx, _1175, ((_1179 * _1179) + 1.0f).xxx) + ((((_15_m90.xyz * smoothstep(0.100000001490116119384765625f, 0.20000000298023223876953125f, (1.0f / ((_15_m2.z * _25.SampleLevel(_20, clamp(_420 + ((_1239 * _15_m91.w) * 0.006000000052154064178466796875f), _1245, _1246), 0.0f).x) + _15_m2.w)) - _306)) * _15_m90.w) * min(min(clamp(dot(_384, _1215) + 1.0f, 0.0f, 1.0f), 1.0f), _1051)) * (lerp(0.25f.xxx, _971, _15_m91.z.xxx) * clamp(dot(_1215, _490), 0.0f, 1.0f)));
    float3 _1307;
    [loop]
    for (int _1309 = 0; _1309 < int(SourceLightWordCount()); _1306 = _1307, _1309++)
    {
        uint _1330 = SourceLightMask(uint(_1309));
        uint _1331 = uint(_1309);
        _1307 = _1306;
        uint _1336;
        float3 _1333;
        [loop]
        for (uint _1335 = _1330; _1335 != 0u; _1307 = _1333, _1335 = _1336)
        {
            uint _1340 = firstbitlow(_1335);
            _1336 = _1335 ^ (1u << (_1340 & 31u));
            int _1346 = int((32u * _1331) + _1340) * 8;
            int _1349 = _1346 + 1;
            int _1352 = _1346 + 2;
            int _1355 = _1346 + 3;
            int _1358 = _1346 + 4;
            int _1361 = _1346 + 5;
            int _1364 = _1346 + 6;
            uint _1371 = uint(SourceLightRecord(_1361).w);
            float _1446;
            if ((_1371 & 1u) == 1u)
            {
                uint _1377 = asuint(SourceLightRecord(_1361).x);
                uint _1384 = asuint(SourceLightRecord(_1361).y);
                uint _1391 = asuint(SourceLightRecord(_1361).z);
                uint _1398 = asuint(SourceLightRecord(_1364).x);
                uint _1405 = asuint(SourceLightRecord(_1364).y);
                uint _1412 = asuint(SourceLightRecord(_1364).z);
                float3 _1431 = abs(mul(float4(_377 - SourceLightRecord(_1349).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1377).x, spvUnpackHalf2x16(_1391).x, spvUnpackHalf2x16(_1405).x, 0.0f), float4(spvUnpackHalf2x16(_1377 >> 16u).x, spvUnpackHalf2x16(_1391 >> 16u).x, spvUnpackHalf2x16(_1405 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1384).x, spvUnpackHalf2x16(_1398).x, spvUnpackHalf2x16(_1412).x, 0.0f), float4(spvUnpackHalf2x16(_1384 >> 16u).x, spvUnpackHalf2x16(_1398 >> 16u).x, spvUnpackHalf2x16(_1412 >> 16u).x, 0.0f))).xyz);
                float _1438 = SourceLightRecord(_1346 + 7).x * 0.5f;
                float _1444 = 1.0f - clamp((max(max(_1431.x, _1431.y), _1431.z) - (_1438 + 0.5f)) / (0.5f - _1438), 0.0f, 1.0f);
                _1446 = _1444 * _1444;
            }
            else
            {
                _1446 = 1.0f;
            }
            if (false || (_1446 < 0.001000000047497451305389404296875f))
            {
                _1333 = _1307;
                continue;
            }
            float3 _2088;
            do
            {
                uint _1454 = uint(SourceLightRecord(_1346).w);
                [branch]
                if (_1454 >= 4u)
                {
                    _2088 = _1307;
                    break;
                }
                float3 _2087;
                if (SourceLightRecord(_1346).w < 1.5f)
                {
                    float3 _2086;
                    do
                    {
                        uint _1465 = asuint(SourceLightRecord(_1355).w);
                        if ((_1465 == 16u) || ((SourceLightRecord(_1355).z + _15_m94.z) < 0.5f))
                        {
                            _2086 = _1307;
                            break;
                        }
                        bool _1476 = (_1454 & 1u) == 0u;
                        bool _1480 = (!_1476) && (SourceLightRecord(_1352).z > 0.0f);
                        bool _1481 = _1465 == 4u;
                        float _1482 = float(_1476);
                        float _1490 = (0.5f + (0.5f * SourceLightRecord(_1352).y)) - abs(SourceLightRecord(_1352).x);
                        float _1491 = SourceLightRecord(_1352).y - _1490;
                        float _1498 = abs(max((1.0f - abs(_1490)) - abs(_1491), 0.00048828125f));
                        float3 _1502 = normalize(float3(_1490, _1491, (SourceLightRecord(_1352).x >= 0.0f) ? _1498 : (-_1498)));
                        float _1508 = lerp(SourceLightRecord(_1364).w, max(2.0f * SourceLightRecord(_1358).y, 0.100000001490116119384765625f), float(_1481));
                        float3 _1513 = SourceLightRecord(_1349).xyz - _377;
                        float3 _1514 = -_1502;
                        float3 _1519 = lerp(_1513, _1514 * dot(_1513, _1514), (float(_1481 && (SourceLightRecord(_1358).z > 0.5f)) * _1482).xxx);
                        float _1520 = dot(_1519, _1519);
                        float _1521 = rsqrt(_1520);
                        float3 _1522 = _1519 * _1521;
                        float3 _1555;
                        float _1556;
                        if (_1480)
                        {
                            float3 _1526 = (_1502 * SourceLightRecord(_1352).z) * 0.5f;
                            float3 _1527 = _1519 - _1526;
                            float3 _1528 = _1519 + _1526;
                            float _1529 = length(_1527);
                            float _1530 = length(_1528);
                            float3 _1539 = normalize(cross(cross(_1502, _1522), _1502));
                            _1555 = _1539;
                            _1556 = ((1.0f / ((((_1529 * _1530) + dot(_1527, _1528)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_1539, _1527) / _1529) + (dot(_1539, _1528) / _1530)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1352).z * _1521, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _1555 = _1522;
                            _1556 = 1.0f;
                        }
                        float _1578;
                        if (_1508 < 0.0f)
                        {
                            float _1572 = _1520 * (SourceLightRecord(_1349).w * SourceLightRecord(_1349).w);
                            float _1575 = clamp(1.0f - (_1572 * _1572), 0.0f, 1.0f);
                            _1578 = lerp(1.0f / (_1520 + 1.0f), _1556, float(_1480)) * (_1575 * _1575);
                        }
                        else
                        {
                            float3 _1561 = _1519 * SourceLightRecord(_1349).w;
                            _1578 = _1556 * pow(1.0f - clamp(dot(_1561, _1561), 0.0f, 1.0f), _1508);
                        }
                        float _1583 = clamp((dot(_1555, _1514) - SourceLightRecord(_1352).z) * SourceLightRecord(_1352).w, 0.0f, 1.0f);
                        float _1587 = (_1578 * lerp(1.0f, _1583 * _1583, _1482)) * _1446;
                        float3 _2085;
                        do
                        {
                            float3 _2084;
                            [branch]
                            if (_1587 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_1481)
                                {
                                    _2085 = lerp(_1307, SourceLightRecord(_1346).xyz, (_1587 * SourceLightRecord(_1358).x).xxx);
                                    break;
                                }
                                float _1600 = dot(_490, _1555);
                                float _1601 = clamp(_1600, 0.0f, 1.0f);
                                float _2000;
                                if (_1465 != 0u)
                                {
                                    bool _1607 = _1476 || ((_1371 & 2u) != 0u);
                                    int _1657;
                                    if (_1607)
                                    {
                                        _1657 = int(SourceLightRecord(_1355).x);
                                    }
                                    else
                                    {
                                        uint _1612 = asuint(SourceLightRecord(_1352).w);
                                        uint _1613 = asuint(SourceLightRecord(_1355).x);
                                        float3 _1614 = _377 - SourceLightRecord(_1349).xyz;
                                        float3 _1615 = abs(_1614);
                                        float _1616 = _1615.x;
                                        float _1617 = _1615.y;
                                        float _1619 = _1615.z;
                                        int _1652;
                                        if ((_1616 > _1617) && (_1616 > _1619))
                                        {
                                            _1652 = int((_1614.x > 0.0f) ? (_1612 & 1023u) : ((_1612 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _1644;
                                            if (_1617 > _1619)
                                            {
                                                _1644 = int((_1614.y > 0.0f) ? ((_1612 >> 20u) & 1023u) : (_1613 & 1023u));
                                            }
                                            else
                                            {
                                                _1644 = int((_1614.z > 0.0f) ? ((_1613 >> 10u) & 1023u) : ((_1613 >> 20u) & 1023u));
                                            }
                                            _1652 = _1644;
                                        }
                                        _1657 = (_1652 == 1023) ? (-1) : _1652;
                                    }
                                    bool _1658 = _1657 >= 0;
                                    float _1999;
                                    if (_1658)
                                    {
                                        float3 _1665 = _377 - SourceLightRecord(_1349).xyz;
                                        uint _1675 = asuint(_35_m11.x) + (uint(_1657) * 96u);
                                        uint _1677 = (_1675 + 64u) >> 2u;
                                        uint _1680 = _1677 + 1u;
                                        uint _1683 = _1677 + 2u;
                                        uint _1686 = _1677 + 3u;
                                        float4 _1690 = asfloat(uint4(_38.Load<uint>(_1677 * 4 + 0), _38.Load<uint>(_1680 * 4 + 0), _38.Load<uint>(_1683 * 4 + 0), _38.Load<uint>(_1686 * 4 + 0)));
                                        uint _1698 = _1675 >> 2u;
                                        uint _1713 = (_1675 + 16u) >> 2u;
                                        uint _1728 = (_1675 + 32u) >> 2u;
                                        uint _1743 = (_1675 + 48u) >> 2u;
                                        float4 _1763 = mul(transpose(float4x4(asfloat(uint4(_38.Load<uint>(_1698 * 4 + 0), _38.Load<uint>((_1698 + 1u) * 4 + 0), _38.Load<uint>((_1698 + 2u) * 4 + 0), _38.Load<uint>((_1698 + 3u) * 4 + 0))), asfloat(uint4(_38.Load<uint>(_1713 * 4 + 0), _38.Load<uint>((_1713 + 1u) * 4 + 0), _38.Load<uint>((_1713 + 2u) * 4 + 0), _38.Load<uint>((_1713 + 3u) * 4 + 0))), asfloat(uint4(_38.Load<uint>(_1728 * 4 + 0), _38.Load<uint>((_1728 + 1u) * 4 + 0), _38.Load<uint>((_1728 + 2u) * 4 + 0), _38.Load<uint>((_1728 + 3u) * 4 + 0))), asfloat(uint4(_38.Load<uint>(_1743 * 4 + 0), _38.Load<uint>((_1743 + 1u) * 4 + 0), _38.Load<uint>((_1743 + 2u) * 4 + 0), _38.Load<uint>((_1743 + 3u) * 4 + 0))))), float4((_377 - ((_1665 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1665, _1665)))) * _1690.x)) + (_383 * (_1690.y * 5.0f)), 1.0f));
                                        float3 _1767 = _1763.xyz / _1763.w.xxx;
                                        uint _1769 = (_1675 + 80u) >> 2u;
                                        float4 _1782 = asfloat(uint4(_38.Load<uint>(_1769 * 4 + 0), _38.Load<uint>((_1769 + 1u) * 4 + 0), _38.Load<uint>((_1769 + 2u) * 4 + 0), _38.Load<uint>((_1769 + 3u) * 4 + 0)));
                                        float2 _1783 = _1767.xy;
                                        float2 _1785 = _1782.xy;
                                        float3 _1789 = _1767.xyz;
                                        bool3 _1790 = bool3(_1789.x <= 0.0f.xxx.x, _1789.y <= 0.0f.xxx.y, _1789.z <= 0.0f.xxx.z);
                                        bool3 _1791 = bool3(_1789.x >= 1.0f.xxx.x, _1789.y >= 1.0f.xxx.y, _1789.z >= 1.0f.xxx.z);
                                        float _1794 = _1767.z;
                                        float2 _1805 = ((_1783 * (_1782.zw - _1785)) + _1785).xy * _35_m10.zw;
                                        float2 _1807 = floor(_1805 + 0.5f.xx);
                                        float2 _1808 = _1805 - _1807;
                                        float _1809 = _1808.x;
                                        float _1810 = _1809 + 0.5f;
                                        float _1811 = _1810 * _1810;
                                        float _1814 = 1.0f - _1809;
                                        float _1815 = min(_1809, 0.0f);
                                        float _1818 = _1809 + 1.0f;
                                        float _1819 = max(_1809, 0.0f);
                                        float _1830 = _1808.y;
                                        float _1831 = _1830 + 0.5f;
                                        float _1832 = _1831 * _1831;
                                        float _1835 = 1.0f - _1830;
                                        float _1836 = min(_1830, 0.0f);
                                        float _1839 = _1830 + 1.0f;
                                        float _1840 = max(_1830, 0.0f);
                                        float3 _1852 = float3(0.1599999964237213134765625f * _1814, 0.1599999964237213134765625f * ((_1818 - (_1819 * _1819)) + 1.0f), _1811 * 0.07999999821186065673828125f);
                                        float3 _1853 = float3(0.1599999964237213134765625f * ((_1811 * 0.5f) - _1809), 0.1599999964237213134765625f * ((_1814 - (_1815 * _1815)) + 1.0f), 0.1599999964237213134765625f * _1818) + _1852;
                                        float3 _1855 = float3(0.1599999964237213134765625f * _1835, 0.1599999964237213134765625f * ((_1839 - (_1840 * _1840)) + 1.0f), _1832 * 0.07999999821186065673828125f);
                                        float3 _1856 = float3(0.1599999964237213134765625f * ((_1832 * 0.5f) - _1830), 0.1599999964237213134765625f * ((_1835 - (_1836 * _1836)) + 1.0f), 0.1599999964237213134765625f * _1839) + _1855;
                                        float3 _1862 = ((_1852 / _1853) + float3(-2.5f, -0.5f, 1.5f)) * _35_m10.xxx;
                                        float3 _1864 = ((_1855 / _1856) + float3(-2.5f, -0.5f, 1.5f)) * _35_m10.yyy;
                                        float2 _1866 = _1807 * _35_m10.xy;
                                        float _1867 = _1862.x;
                                        float _1868 = _1864.x;
                                        float _1871 = _1862.y;
                                        float _1874 = _1862.z;
                                        float _1877 = _1864.y;
                                        float _1884 = _1864.z;
                                        float _1891 = _1853.x;
                                        float _1892 = _1856.x;
                                        float _1894 = _1853.y;
                                        float _1896 = _1853.z;
                                        float _1898 = _1856.y;
                                        float _1902 = _1856.z;
                                        float _1960 = (((((((_1891 * _1892) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1867, _1868), _294).xy, _1794)) + ((_1894 * _1892) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1871, _1868), _294).xy, _1794))) + ((_1896 * _1892) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1874, _1868), _294).xy, _1794))) + ((_1891 * _1898) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1867, _1877), _294).xy, _1794))) + ((_1894 * _1898) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1871, _1877), _294).xy, _1794))) + ((_1896 * _1898) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1874, _1877), _294).xy, _1794))) + ((_1891 * _1902) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1867, _1884), _294).xy, _1794));
                                        float4 _1983 = asfloat(uint4(_38.Load<uint>(_1677 * 4 + 0), _38.Load<uint>(_1680 * 4 + 0), _38.Load<uint>(_1683 * 4 + 0), _38.Load<uint>(_1686 * 4 + 0)));
                                        float _1984 = _1983.w;
                                        float2 _1986 = min(_1783, 1.0f.xx - _1783);
                                        _1999 = _1658 ? lerp(1.0f, (any(bool3(_1790.x || _1791.x, _1790.y || _1791.y, _1790.z || _1791.z)) || ((asuint(_1794) & 2147483647u) > 2139095040u)) ? 1.0f : ((_1960 + ((_1894 * _1902) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1871, _1884), _294).xy, _1794))) + ((_1896 * _1902) * _36.SampleCmpLevelZero(_23, float3(_1866 + float2(_1874, _1884), _294).xy, _1794))), _1607 ? min(_1984, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_1983.z - _1763.w) * 0.25f, min(_1986.x, _1986.y)))) : _1984) : 1.0f;
                                    }
                                    else
                                    {
                                        _1999 = clamp(dot(_384, _1555) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _2000 = _1999;
                                }
                                else
                                {
                                    _2000 = 1.0f;
                                }
                                float _2073;
                                float3 _2074;
                                float _2075;
                                float3 _2076;
                                float3 _2077;
                                [branch]
                                if (_1465 == 0u)
                                {
                                    float3 _2053 = SourceLightRecord(_1346).xyz * _1587;
                                    float3 _2066 = _1168.xyz;
                                    _2073 = _1587;
                                    _2074 = (SourceLightRecord(_1346).xyz * ((1.0f - SourceLightRecord(_1358).y) + ((1.0f / max(1.0f, max(max(_2053.x, _2053.y), _2053.z) * lerp(0.75f, 0.5f, 1.0f - _1054))) * SourceLightRecord(_1358).y))) * lerp(0.25f * SourceLightRecord(_1358).x, 1.0f, clamp(_1600 + 0.5f, 0.0f, 1.0f));
                                    _2075 = _1601;
                                    _2076 = _2066;
                                    _2077 = _2066;
                                }
                                else
                                {
                                    float _2047;
                                    float _2048;
                                    float3 _2049;
                                    float3 _2050;
                                    if (_1465 == 3u)
                                    {
                                        _2047 = _1587 * (smoothstep(0.100000001490116119384765625f, 0.20000000298023223876953125f, (1.0f / ((_15_m2.z * _25.SampleLevel(_20, clamp(_420 + ((_1239 * SourceLightRecord(_1358).x) * 0.006000000052154064178466796875f), _1245, _1246), 0.0f).x) + _15_m2.w)) - _306) * _2000);
                                        _2048 = clamp(dot(_490, -normalize(cross(_430, cross(_430, _1555)))), 0.0f, 1.0f);
                                        _2049 = lerp(0.5f.xxx, _971, SourceLightRecord(_1358).y.xxx);
                                        _2050 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _2009 = _1465 == 1u;
                                        float _2018;
                                        float3 _2019;
                                        if (_2009)
                                        {
                                            _2018 = clamp(clamp(_1600 + SourceLightRecord(_1358).x, -1.0f, 1.0f), 0.0f, 1.0f) * _2000;
                                            _2019 = _972 * SourceLightRecord(_1358).y;
                                        }
                                        else
                                        {
                                            _2018 = _1601;
                                            _2019 = 0.0f.xxx;
                                        }
                                        bool3 _2020 = _2009.xxx;
                                        _2047 = _1587;
                                        _2048 = _2018;
                                        _2049 = float3(_2020.x ? _971.x : 0.0f.xxx.x, _2020.y ? _971.y : 0.0f.xxx.y, _2020.z ? _971.z : 0.0f.xxx.z);
                                        _2050 = _2019;
                                    }
                                    _2073 = _2047;
                                    _2074 = SourceLightRecord(_1346).xyz;
                                    _2075 = _2048;
                                    _2076 = _2049;
                                    _2077 = _2050;
                                }
                                _2084 = _1307 + (((_2074 * _2073) * lerp(_2077, _2076, _2075.xxx)) * _1174);
                            }
                            else
                            {
                                _2084 = _1307;
                            }
                            _2085 = _2084;
                            break;
                        } while(false);
                        _2086 = _2085;
                        break;
                    } while(false);
                    _2087 = _2086;
                }
                else
                {
                    _2087 = _1307;
                }
                _2088 = _2087;
                break;
            } while(false);
            _1333 = _2088;
        }
    }
    float3 _2129;
    [branch]
    if (_48_m12 > 0.5f)
    {
        _2129 = lerp(lerp(0.5f.xxx, lerp(dot(_1306, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1306, _48_m14.xxx), _48_m15.xxx) * _48_m13, _48_m26.xyz, _48_m26.w.xxx) + ((_48_m27.xyz * smoothstep(1.0f - _48_m16, 1.0f, 1.0f - clamp(dot(_324, _490), 0.0f, 1.0f))) * _48_m17);
    }
    else
    {
        _2129 = _1306;
    }
    float4 _2136 = float4(_2129 * _15_m20.y, _406);
    _2136.w = (_48_m8 == 1.0f) ? _406 : 1.0f;
    float4 _2522;
    [branch]
    if (_15_m94.w < 0.5f)
    {
        float3 _2145 = -_324;
        float _2162 = _377.y * _15_m46.w;
        float _2167 = max(0.00999999977648258209228515625f, _2162 + _15_m47.w);
        float3 _2181 = exp(_15_m45.xyz * ((-max(0.0f, (_325 * _15_m44.w) - _15_m43.w)) * (((1.0f - exp(-_2167)) / _2167) * exp(_2162 + _15_m48.w))));
        float _2184 = dot(_2145, _15_m44.xyz);
        float _2190 = _15_m45.w * _15_m45.w;
        float _2194 = (1.0f + _2190) - ((2.0f * _15_m45.w) * _2184);
        float3 _2514;
        float _2515;
        if (_15_m55.z > 0.0f)
        {
            uint3 _2345 = (uint3(int3(_463, _464, int(_15_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _2346 = _2345.y;
            uint _2347 = _2345.z;
            uint _2350 = _2345.x + (_2346 * _2347);
            uint _2352 = _2346 + (_2347 * _2350);
            uint _2354 = _2347 + (_2350 * _2352);
            uint _2356 = _2350 + (_2352 * _2354);
            float _2378 = dot(_2145, -_13_m0[2].xyz);
            float3 _2385 = _377 - _13_m11.xyz;
            float _2387 = (_15_m55.w * ((_2378 > 5.9604644775390625e-08f) ? (1.0f / _2378) : 0.0f)) * (1.0f / _325);
            float _2388 = _2385.y;
            float _2389 = _2387 * _2388;
            float _2391 = _13_m11.y + _2389;
            float _2392 = _2388 - _2389;
            float _2394 = (1.0f - _2387) * _325;
            float _2408 = max(-127.0f, _15_m49.z * _2392);
            float _2432 = max(-127.0f, _15_m52.x * _2392);
            float _2443 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_2391 - _15_m49.x)))) * ((abs(_2408) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2408)) / _2408) : (0.693147182464599609375f - (0.2402265071868896484375f * _2408)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_2391 - _15_m52.z)))) * ((abs(_2432) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2432)) / _2432) : (0.693147182464599609375f - (0.2402265071868896484375f * _2432))));
            float _2465 = clamp((_325 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2468 = clamp((max(clamp(exp2(-(_2443 * _2394)), 0.0f, 1.0f), _15_m51.w) + clamp((_325 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2465, 0.0f, 1.0f);
            float4 _2508 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _53.SampleLevel(_21, float3((_1281 + ((((float3(uint3(_2356, _2352 + (_2354 * _2356), _297) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _15_m59.w).xy) * _15_m57.xy, (log2((_306 * _15_m56.x) + _15_m56.y) * _15_m56.z) / _15_m55.z), 0.0f), clamp((_306 - _15_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            float _2510 = _2508.w;
            _2514 = _2508.xyz + (((_15_m51.xyz * (1.0f - _2468)) + (((_15_m54.xyz * pow(clamp(dot(_324, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2443 * max(_2394 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2465))) * _2510);
            _2515 = _2510 * _2468;
        }
        else
        {
            float3 _2221 = _377 - _13_m11.xyz;
            float _2223 = _2221.y;
            float _2237 = max(-127.0f, _15_m49.z * _2223);
            float _2261 = max(-127.0f, _15_m52.x * _2223);
            float _2272 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_13_m11.y - _15_m49.x)))) * ((abs(_2237) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2237)) / _2237) : (0.693147182464599609375f - (0.2402265071868896484375f * _2237)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_13_m11.y - _15_m52.z)))) * ((abs(_2261) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2261)) / _2261) : (0.693147182464599609375f - (0.2402265071868896484375f * _2261))));
            float _2294 = clamp((_325 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2297 = clamp((max(clamp(exp2(-(_2272 * _325)), 0.0f, 1.0f), _15_m51.w) + clamp((_325 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2294, 0.0f, 1.0f);
            _2514 = (_15_m51.xyz * (1.0f - _2297)) + (((_15_m54.xyz * pow(clamp(dot(_324, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2272 * max(_325 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2294));
            _2515 = _2297;
        }
        float3 _2520 = (_2136.xyz * (_2181 * _2515)) + ((((clamp(((_15_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2184 * _2184)))) + _15_m48.xyz) + (_15_m47.xyz * ((1.0f - _2190) / max((12.56637096405029296875f * _2194) * sqrt(_2194), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2181)) * _2515) + _2514);
        _2522 = float4(_2520.x, _2520.y, _2520.z, _2136.w);
    }
    else
    {
        _2522 = _2136;
    }
    _10 = _2522;
    _11 = _1010;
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
