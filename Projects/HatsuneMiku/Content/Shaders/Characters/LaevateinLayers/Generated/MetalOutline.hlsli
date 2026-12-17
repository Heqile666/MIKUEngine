#define _27 DataBinding0_17
#define _36 DataBinding0_53
#define _34 SourceSceneTexture(8u)
#define _37 SourceSceneTexture(1u)
#define _47 TextureBinding1_1
#define _48 SourceSceneTexture(2u)
#define _49 TextureBinding1_2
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

static float _290;
static float _292;
static uint _293;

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
static const _17 _18_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000031u)), float4(asfloat(0x0007ff8au), asfloat(0x0007f9f3u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000005u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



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
static const float _46_m18 = asfloat(0x3f000000u);
static const float _46_m19 = asfloat(0x3f800000u);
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



Texture3D<float4> _50 : register(t38, space0);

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
    float _302 = 1.0f / gl_FragCoord.w;
    float3 _316 = lerp(-_4, float3(_13_m0[2u].x, _13_m0[2u].y, _13_m0[2u].z), _15_m4.w.xxx);
    float _317 = dot(_316, _316);
    float _319 = rsqrt(max(_317, 9.9999999392252902907785028219223e-09f));
    float3 _320 = _316 * _319;
    float _321 = _317 * _319;
    uint _324 = asuint(_18_m0_Element0._m2.x);
    float4 _342;
    float4 _343;
    if ((asuint(_18_m0_Element0._m1.w) & 16u) != 0u)
    {
        _342 = _27.Load<float4>((_324 + 2u) * 16 + 0);
        _343 = _27.Load<float4>(_324 * 16 + 0);
    }
    else
    {
        _342 = _18_m0_Element0._m0[2];
        _343 = _18_m0_Element0._m0[0];
    }
    float4 _349 = _49.SampleBias(_21, _3, _15_m16);
    float3 _362 = _4 + _13_m11.xyz;
    float3 _366 = _362 - float3(_343.w, _292, _342.w);
    _366.y = 6.103515625e-05f;
    float3 _368 = normalize(_5);
    float3 _369 = normalize(_366);
    bool3 _373 = (_46_m37 != 0.0f).xxx;
    float3 _379 = float3(_46_m38.xyz);
    float3 _384 = (_349.xyz * _46_m24.xyz) * _46_m32;
    float3 _388 = lerp(dot(_384, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _384, _46_m33.xxx);
    float3 _389 = float3(_373.x ? _379.x : _388.x, _373.y ? _379.y : _388.y, _373.z ? _379.z : _388.z);
    float _391 = clamp((_349.w * _46_m24.w) * 2.0f, 0.0f, 1.0f);
    float3 _396 = _389 * _46_m18;
    float3 _410 = mul(float3x3(_13_m1[0].xyz, _13_m1[1].xyz, _13_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float4 _417 = mul(_13_m8, float4(_4, 1.0f));
    float _422 = _417.w;
    float2 _425 = _417.xy - ((_15_m9.zw * float2(2.0f, -2.0f)) * _422);
    float3 _429 = float4(_425.x, _425.y, _417.z, _417.w).xyz / _422.xxx;
    float2 _432 = (_429.xy * 0.5f) + 0.5f.xx;
    float3 _433 = float3(_432.x, _432.y, _429.z);
    _433.y = 1.0f - _432.y;
    uint2 _442 = uint2(_433.xy * _15_m0.xy);
    int _445 = int(_442.x);
    int _446 = int(_442.y);
    int2 _448 = int3(_445, _446, 0).xy;
    float2 _453 = (_48.Load(int3(_448, 0)).xy * 2.0f) - 1.0f.xx;
    float _457 = 1.0f - dot(1.0f.xx, abs(_453));
    float3 _459 = float3(_453.x, _457, _453.y);
    float3 _471;
    if (_457 < 0.0f)
    {
        float2 _466 = _459.xz;
        bool2 _467 = bool2(_466.x >= 0.0f.xx.x, _466.y >= 0.0f.xx.y);
        float2 _469 = (1.0f.xx - abs(_459.zx)) * float2(_467.x ? 1.0f.xx.x : (-1.0f).xx.x, _467.y ? 1.0f.xx.y : (-1.0f).xx.y);
        _471 = float3(_469.x, _459.y, _469.y);
    }
    else
    {
        _471 = _459;
    }
    float3 _472 = normalize(_471);
    float _480 = lerp(_15_m22.x, 1.0f, _15_m94.w) * _15_m20.x;
    float3 _936;
    float _937;
    if (_15_m83.y < 0.5f)
    {
        float3 _495 = _362 - (_15_m108.xyz + (_410 * (-_15_m110.w)));
        float _510 = max(min(max((max(abs(_495.x), abs(_495.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_495.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _812;
        float4 _813;
        float4 _814;
        float _815;
        float _816;
        if ((_15_m108.w != 0.0f) && (_510 < 1.0f))
        {
            float3 _523 = _362 - (_15_m108.xyz + (_410 * (-_15_m110.y)));
            float _537 = max(clamp((max(abs(_523.x), abs(_523.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_523.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _613;
            float4 _614;
            float4 _615;
            float4 _616;
            if (_537 < 1.0f)
            {
                float3 _546 = ((_362 * 2.0f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _548 = _546 - floor(_546);
                float4 _552 = _39.SampleLevel(_21, _548, 0.0f);
                float _553 = 1.0f - _537;
                float _557 = _15_m109.y * 0.5f;
                float _562 = _548.x;
                float _563 = clamp(_548.y, _557, 1.0f - _557) * 0.3333333432674407958984375f;
                float _564 = _548.z;
                float4 _567 = _40.SampleLevel(_20, float3(_562, _563, _564), 0.0f);
                float _583 = _552.x;
                float _593 = _552.y;
                float _603 = _552.z;
                _613 = _510 + (_567.w * _553);
                _614 = float4(((_40.SampleLevel(_20, float3(_562, _563 + 0.666666686534881591796875f, _564), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _603, _603) * _553;
                _615 = float4(((_40.SampleLevel(_20, float3(_562, _563 + 0.3333333432674407958984375f, _564), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _593, _593) * _553;
                _616 = float4(((_567.xyz * 4.0f) - 2.0f.xxx) * _583, _583) * _553;
            }
            else
            {
                _613 = _510;
                _614 = 0.0f.xxxx;
                _615 = 0.0f.xxxx;
                _616 = 0.0f.xxxx;
            }
            float3 _622 = _362 - (_15_m108.xyz + (_410 * (-_15_m110.z)));
            float _636 = max(clamp((max(abs(_622.x), abs(_622.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_622.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _716;
            float4 _717;
            float4 _718;
            float4 _719;
            if (_636 < 1.0f)
            {
                float3 _645 = ((_362 * 0.5f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _647 = _645 - floor(_645);
                float4 _651 = _41.SampleLevel(_21, _647, 0.0f);
                float _653 = _537 * (1.0f - _636);
                float _657 = _15_m109.y * 0.5f;
                float _662 = _647.x;
                float _663 = clamp(_647.y, _657, 1.0f - _657) * 0.3333333432674407958984375f;
                float _664 = _647.z;
                float4 _667 = _42.SampleLevel(_20, float3(_662, _663, _664), 0.0f);
                float _683 = _651.x;
                float _694 = _651.y;
                float _705 = _651.z;
                _716 = _613 + (_667.w * _653);
                _717 = _614 + (float4(((_42.SampleLevel(_20, float3(_662, _663 + 0.666666686534881591796875f, _664), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _705, _705) * _653);
                _718 = _615 + (float4(((_42.SampleLevel(_20, float3(_662, _663 + 0.3333333432674407958984375f, _664), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _694, _694) * _653);
                _719 = _616 + (float4(((_667.xyz * 4.0f) - 2.0f.xxx) * _683, _683) * _653);
            }
            else
            {
                _716 = _613;
                _717 = _614;
                _718 = _615;
                _719 = _616;
            }
            float4 _802;
            float4 _803;
            float4 _804;
            float _805;
            if (_636 > 0.0f)
            {
                float3 _728 = ((_362 * 0.125f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _731 = _15_m109.xyz * 0.5f;
                float3 _733 = clamp(_728 - floor(_728), _731, 1.0f.xxx - _731);
                float4 _737 = _43.SampleLevel(_21, _733, 0.0f);
                float _739 = _636 * (1.0f - _510);
                float _743 = _15_m109.y * 0.5f;
                float _748 = _733.x;
                float _749 = clamp(_733.y, _743, 1.0f - _743) * 0.3333333432674407958984375f;
                float _750 = _733.z;
                float4 _753 = _44.SampleLevel(_20, float3(_748, _749, _750), 0.0f);
                float _769 = _737.x;
                float _780 = _737.y;
                float _791 = _737.z;
                _802 = _717 + (float4(((_44.SampleLevel(_20, float3(_748, _749 + 0.666666686534881591796875f, _750), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _791, _791) * _739);
                _803 = _718 + (float4(((_44.SampleLevel(_20, float3(_748, _749 + 0.3333333432674407958984375f, _750), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _780, _780) * _739);
                _804 = _719 + (float4(((_753.xyz * 4.0f) - 2.0f.xxx) * _769, _769) * _739);
                _805 = _716 + (_753.w * _739);
            }
            else
            {
                _802 = _717;
                _803 = _718;
                _804 = _719;
                _805 = _716;
            }
            float _808 = clamp((_805 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _812 = _802;
            _813 = _803;
            _814 = _804;
            _815 = _808 - _510;
            _816 = (_808 + _510) * 0.5f;
        }
        else
        {
            _812 = 0.0f.xxxx;
            _813 = 0.0f.xxxx;
            _814 = 0.0f.xxxx;
            _815 = 0.0f;
            _816 = 1.0f;
        }
        float4 _836 = _814 + float4(_15_m111.x * _816, (_15_m111.y * _816) + ((_15_m111.w * _815) * 0.5f), _15_m111.z * _816, (_15_m111.w * _816) + ((_15_m111.y * _815) * 0.375f));
        float4 _856 = _813 + float4(_15_m112.x * _816, (_15_m112.y * _816) + ((_15_m112.w * _815) * 0.5f), _15_m112.z * _816, (_15_m112.w * _816) + ((_15_m112.y * _815) * 0.375f));
        float4 _876 = _812 + float4(_15_m113.x * _816, (_15_m113.y * _816) + ((_15_m113.w * _815) * 0.5f), _15_m113.z * _816, (_15_m113.w * _816) + ((_15_m113.y * _815) * 0.375f));
        float4 _880 = float4(_472, 1.0f);
        float3 _886 = max(float3(dot(_836, _880), dot(_856, _880), dot(_876, _880)), 0.0f.xxx) * _480;
        float3 _894 = ((_836.xyz * 0.2125999927520751953125f) + (_856.xyz * 0.715200006961822509765625f)) + (_876.xyz * 0.072200000286102294921875f);
        float3 _898 = _894 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_894, _894)));
        float4 _903 = float4(_898.x, abs(_898.y), _898.z, 1.0f);
        float3 _908 = max(float3(dot(_836, _903), dot(_856, _903), dot(_876, _903)), 0.0f.xxx);
        float _916 = dot(_886, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
        float3 _923 = lerp(_916.xxx, _886, (clamp((_916 * 10.0f) - 0.100000001490116119384765625f, 0.0f, 1.0f) * 0.5f).xxx);
        _936 = max(_923, 0.001000000047497451305389404296875f.xxx) / max(max(max(_923.x, _923.y), _923.z), 0.001000000047497451305389404296875f).xxx;
        _937 = max(max(max(_908.x, _908.y), _908.z), 0.0f) * _480;
    }
    else
    {
        _936 = _15_m84.xyz;
        _937 = _480;
    }
    float3 _953 = _389 * 0.959999978542327880859375f;
    float3 _954 = lerp(dot(_396, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _396, _46_m19.xxx) * 0.959999978542327880859375f;
    bool _961 = (1.0f - max(_18_m0_Element0._m1.y, _18_m0_Element0._m1.z)) < 0.9900000095367431640625f;
    float2 _974 = (_6.xy / max(_6.z, 9.9999999392252902907785028219223e-09f).xx) - (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx);
    _974.y = -_974.y;
    float2 _990 = lerp(((sqrt(sqrt(abs(_974 * 0.5f))) * float2(int2(sign(_974)))) * 0.5f) + 0.5f.xx, 0.5f.xx, float(_961).xx);
    float4 _992 = float4(_990.x, _990.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _992.z = 1.0f;
    _992.w = _961 ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _1005 = lerp(-_29_m0.xyz, _15_m93.xyz, _15_m83.w.xxx);
    float3 _1019 = lerp(_29_m3.xyz, _15_m87.xyz, _15_m94.y.xxx);
    float3 _1025 = _1019 * lerp(_29_m3.w, _15_m87.w, _15_m94.w);
    float4 _1028 = _37.Load(int3(_448, 0));
    float _1033 = _1028.y;
    float _1036 = lerp(lerp(1.0f, _1028.x, _33_m6.x), 1.0f, _15_m83.z);
    float _1037 = dot(_472, _1005);
    float3 _1044 = _954 * _15_m82.z;
    float3 _1045 = _1044 * 0.64999997615814208984375f;
    float4 _1080 = _47.SampleLevel(_20, float2((clamp(lerp(_1037, ((-_1037) * ((_1037 * 0.5f) - 1.0f)) + 0.5f, (clamp(-dot(normalize(float3(_1005.x, 6.103515625e-05f, _1005.z)).xz, normalize(_410.xz)), 0.0f, 1.0f) * smoothstep(0.25f, 0.75f, 1.0f - abs(_410.y))) * (1.0f - _15_m94.x)) + (_15_m93.w * _15_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1081 = _1080.w;
    float _1083 = _1080.x;
    float _1084 = _1080.y;
    float _1085 = _1080.z;
    float _1090 = max(max(_1083, _1084), _1085) - min(min(_1083, _1084), _1085);
    float _1092 = smoothstep(0.25f, 1.0f, dot(_472, _410));
    float _1099 = min(min(_1033, 1.0f), _1081);
    float3 _1104 = ((clamp(dot(_472, _15_m88.xyz) + _15_m89.x, 0.0f, 1.0f) * _15_m89.y) + _15_m89.z).xxx * lerp(_936, 1.0f.xxx, (_15_m83.y * _1099).xxx);
    float3 _1106 = _1099.xxx;
    float3 _1129 = _1036.xxx;
    float3 _1131 = lerp(lerp(lerp(dot(_1045, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1045, 1.2000000476837158203125f.xxx), _1044, clamp((_1033 * _1092) + _1081, 0.0f, 1.0f).xxx), _953, _1106);
    float3 _1137 = _1131 * ((1.0f - _1090).xxx + (_1080.xyz * _1090));
    float3 _1146 = lerp(lerp(_1044, lerp(dot(_953, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _953, 1.2000000476837158203125f.xxx), (_1092 * _1033).xxx), _1137 * clamp(dot(_1131, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1137, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1129);
    float4 _1150 = float4(_1146, _1036);
    float _1156 = (1.0f - _46_m6) + (_391 * _46_m6);
    float3 _1157 = (lerp((_1104 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _937), 1.5f), clamp(_937, 1.25f, 1.75f), _15_m83.x)) * _15_m82.w, (lerp(dot(_1025, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1025, _1106) + ((_1104 * clamp(_937, 0.0f, 1.5f)) * ((1.0f - _15_m94.y).xxx + (_1019 * _15_m94.y)))) * _15_m82.y, _1129) * _1146) * _1156;
    float _1158 = dot(_1157, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1161 = clamp(_1158 - 0.5f, 0.0f, 0.5f);
    float3 _1197 = normalize(cross(_410, lerp(float3(_15_m91.xy, 0.0f), (float3(_13_m0[0].x, _13_m0[0].y, _13_m0[0].z) * _15_m91.x) + (float3(_13_m0[1].x, _13_m0[1].y, _13_m0[1].z) * _15_m91.y), _15_m97.w.xxx)));
    float _1203 = dot(_320, _472);
    float _1205 = 1.0f - abs(_1203);
    float2 _1228 = float2(_442);
    float2 _1230 = floor(_1228 * 0.03125f);
    int _1238 = int((_1230.x + (_1230.y * _31_m9)) * 8.0f);
    float _1245 = floor(_302 - (_15_m3.y * _31_m15));
    float _1249 = clamp(_1245, 0.0f, _31_m11 - 1.0f);
    int _1251 = int(_1249 * 8.0f);
    float3 _1253;
    _1253 = lerp(_1158.xxx, _1157, ((_1161 * _1161) + 1.0f).xxx) + ((((_15_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _15_m91.w), lerp(0.89999997615814208984375f, 0.5f, _15_m91.w), _1205)) * _15_m90.w) * min(min(clamp(dot(_369, _1197) + 1.0f, 0.0f, 1.0f), 1.0f), _1033)) * (lerp(0.25f.xxx, _953, _15_m91.z.xxx) * clamp(dot(_1197, _472), 0.0f, 1.0f)));
    float3 _1254;
    [loop]
    for (int _1256 = 0; _1256 < int(SourceLightWordCount()); _1253 = _1254, _1256++)
    {
        uint _1277 = SourceLightMask(uint(_1256));
        uint _1278 = uint(_1256);
        _1254 = _1253;
        uint _1283;
        float3 _1280;
        [loop]
        for (uint _1282 = _1277; _1282 != 0u; _1254 = _1280, _1282 = _1283)
        {
            uint _1287 = firstbitlow(_1282);
            _1283 = _1282 ^ (1u << (_1287 & 31u));
            int _1293 = int((32u * _1278) + _1287) * 8;
            int _1296 = _1293 + 1;
            int _1299 = _1293 + 2;
            int _1302 = _1293 + 3;
            int _1305 = _1293 + 4;
            int _1308 = _1293 + 5;
            int _1311 = _1293 + 6;
            uint _1318 = uint(SourceLightRecord(_1308).w);
            float _1393;
            if ((_1318 & 1u) == 1u)
            {
                uint _1324 = asuint(SourceLightRecord(_1308).x);
                uint _1331 = asuint(SourceLightRecord(_1308).y);
                uint _1338 = asuint(SourceLightRecord(_1308).z);
                uint _1345 = asuint(SourceLightRecord(_1311).x);
                uint _1352 = asuint(SourceLightRecord(_1311).y);
                uint _1359 = asuint(SourceLightRecord(_1311).z);
                float3 _1378 = abs(mul(float4(_362 - SourceLightRecord(_1296).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1324).x, spvUnpackHalf2x16(_1338).x, spvUnpackHalf2x16(_1352).x, 0.0f), float4(spvUnpackHalf2x16(_1324 >> 16u).x, spvUnpackHalf2x16(_1338 >> 16u).x, spvUnpackHalf2x16(_1352 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1331).x, spvUnpackHalf2x16(_1345).x, spvUnpackHalf2x16(_1359).x, 0.0f), float4(spvUnpackHalf2x16(_1331 >> 16u).x, spvUnpackHalf2x16(_1345 >> 16u).x, spvUnpackHalf2x16(_1359 >> 16u).x, 0.0f))).xyz);
                float _1385 = SourceLightRecord(_1293 + 7).x * 0.5f;
                float _1391 = 1.0f - clamp((max(max(_1378.x, _1378.y), _1378.z) - (_1385 + 0.5f)) / (0.5f - _1385), 0.0f, 1.0f);
                _1393 = _1391 * _1391;
            }
            else
            {
                _1393 = 1.0f;
            }
            if (false || (_1393 < 0.001000000047497451305389404296875f))
            {
                _1280 = _1254;
                continue;
            }
            float3 _2024;
            do
            {
                uint _1401 = uint(SourceLightRecord(_1293).w);
                [branch]
                if (_1401 >= 4u)
                {
                    _2024 = _1254;
                    break;
                }
                float3 _2023;
                if (SourceLightRecord(_1293).w < 1.5f)
                {
                    float3 _2022;
                    do
                    {
                        uint _1412 = asuint(SourceLightRecord(_1302).w);
                        if ((_1412 == 16u) || ((SourceLightRecord(_1302).z + _15_m94.z) < 0.5f))
                        {
                            _2022 = _1254;
                            break;
                        }
                        bool _1423 = (_1401 & 1u) == 0u;
                        bool _1427 = (!_1423) && (SourceLightRecord(_1299).z > 0.0f);
                        bool _1428 = _1412 == 4u;
                        float _1429 = float(_1423);
                        float _1437 = (0.5f + (0.5f * SourceLightRecord(_1299).y)) - abs(SourceLightRecord(_1299).x);
                        float _1438 = SourceLightRecord(_1299).y - _1437;
                        float _1445 = abs(max((1.0f - abs(_1437)) - abs(_1438), 0.00048828125f));
                        float3 _1449 = normalize(float3(_1437, _1438, (SourceLightRecord(_1299).x >= 0.0f) ? _1445 : (-_1445)));
                        float _1455 = lerp(SourceLightRecord(_1311).w, max(2.0f * SourceLightRecord(_1305).y, 0.100000001490116119384765625f), float(_1428));
                        float3 _1460 = SourceLightRecord(_1296).xyz - _362;
                        float3 _1461 = -_1449;
                        float3 _1466 = lerp(_1460, _1461 * dot(_1460, _1461), (float(_1428 && (SourceLightRecord(_1305).z > 0.5f)) * _1429).xxx);
                        float _1467 = dot(_1466, _1466);
                        float _1468 = rsqrt(_1467);
                        float3 _1469 = _1466 * _1468;
                        float3 _1502;
                        float _1503;
                        if (_1427)
                        {
                            float3 _1473 = (_1449 * SourceLightRecord(_1299).z) * 0.5f;
                            float3 _1474 = _1466 - _1473;
                            float3 _1475 = _1466 + _1473;
                            float _1476 = length(_1474);
                            float _1477 = length(_1475);
                            float3 _1486 = normalize(cross(cross(_1449, _1469), _1449));
                            _1502 = _1486;
                            _1503 = ((1.0f / ((((_1476 * _1477) + dot(_1474, _1475)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_1486, _1474) / _1476) + (dot(_1486, _1475) / _1477)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1299).z * _1468, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _1502 = _1469;
                            _1503 = 1.0f;
                        }
                        float _1525;
                        if (_1455 < 0.0f)
                        {
                            float _1513 = _1467 * (SourceLightRecord(_1296).w * SourceLightRecord(_1296).w);
                            float _1516 = clamp(1.0f - (_1513 * _1513), 0.0f, 1.0f);
                            _1525 = lerp(1.0f / (_1467 + 1.0f), _1503, float(_1427)) * (_1516 * _1516);
                        }
                        else
                        {
                            float3 _1519 = _1466 * SourceLightRecord(_1296).w;
                            _1525 = _1503 * pow(1.0f - clamp(dot(_1519, _1519), 0.0f, 1.0f), _1455);
                        }
                        float _1530 = clamp((dot(_1502, _1461) - SourceLightRecord(_1299).z) * SourceLightRecord(_1299).w, 0.0f, 1.0f);
                        float _1534 = (_1525 * lerp(1.0f, _1530 * _1530, _1429)) * _1393;
                        float3 _2021;
                        do
                        {
                            float3 _2020;
                            [branch]
                            if (_1534 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_1428)
                                {
                                    _2021 = lerp(_1254, SourceLightRecord(_1293).xyz, (_1534 * SourceLightRecord(_1305).x).xxx);
                                    break;
                                }
                                float _1547 = dot(_472, _1502);
                                float _1548 = clamp(_1547, 0.0f, 1.0f);
                                float _1947;
                                if (_1412 != 0u)
                                {
                                    bool _1554 = _1423 || ((_1318 & 2u) != 0u);
                                    int _1604;
                                    if (_1554)
                                    {
                                        _1604 = int(SourceLightRecord(_1302).x);
                                    }
                                    else
                                    {
                                        uint _1561 = asuint(SourceLightRecord(_1299).w);
                                        uint _1562 = asuint(SourceLightRecord(_1302).x);
                                        float3 _1563 = _362 - SourceLightRecord(_1296).xyz;
                                        float3 _1564 = abs(_1563);
                                        float _1565 = _1564.x;
                                        float _1566 = _1564.y;
                                        float _1568 = _1564.z;
                                        int _1601;
                                        if ((_1565 > _1566) && (_1565 > _1568))
                                        {
                                            _1601 = int((_1563.x > 0.0f) ? (_1561 & 1023u) : ((_1561 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _1600;
                                            if (_1566 > _1568)
                                            {
                                                _1600 = int((_1563.y > 0.0f) ? ((_1561 >> 20u) & 1023u) : (_1562 & 1023u));
                                            }
                                            else
                                            {
                                                _1600 = int((_1563.z > 0.0f) ? ((_1562 >> 10u) & 1023u) : ((_1562 >> 20u) & 1023u));
                                            }
                                            _1601 = _1600;
                                        }
                                        _1604 = (_1601 == 1023) ? (-1) : _1601;
                                    }
                                    bool _1605 = _1604 >= 0;
                                    float _1946;
                                    if (_1605)
                                    {
                                        float3 _1609 = _362 - SourceLightRecord(_1296).xyz;
                                        uint _1619 = asuint(_33_m11.x) + (uint(_1604) * 96u);
                                        uint _1621 = (_1619 + 64u) >> 2u;
                                        uint _1624 = _1621 + 1u;
                                        uint _1627 = _1621 + 2u;
                                        uint _1630 = _1621 + 3u;
                                        float4 _1634 = asfloat(uint4(_36.Load<uint>(_1621 * 4 + 0), _36.Load<uint>(_1624 * 4 + 0), _36.Load<uint>(_1627 * 4 + 0), _36.Load<uint>(_1630 * 4 + 0)));
                                        uint _1642 = _1619 >> 2u;
                                        uint _1657 = (_1619 + 16u) >> 2u;
                                        uint _1672 = (_1619 + 32u) >> 2u;
                                        uint _1687 = (_1619 + 48u) >> 2u;
                                        float4 _1707 = mul(transpose(float4x4(asfloat(uint4(_36.Load<uint>(_1642 * 4 + 0), _36.Load<uint>((_1642 + 1u) * 4 + 0), _36.Load<uint>((_1642 + 2u) * 4 + 0), _36.Load<uint>((_1642 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1657 * 4 + 0), _36.Load<uint>((_1657 + 1u) * 4 + 0), _36.Load<uint>((_1657 + 2u) * 4 + 0), _36.Load<uint>((_1657 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1672 * 4 + 0), _36.Load<uint>((_1672 + 1u) * 4 + 0), _36.Load<uint>((_1672 + 2u) * 4 + 0), _36.Load<uint>((_1672 + 3u) * 4 + 0))), asfloat(uint4(_36.Load<uint>(_1687 * 4 + 0), _36.Load<uint>((_1687 + 1u) * 4 + 0), _36.Load<uint>((_1687 + 2u) * 4 + 0), _36.Load<uint>((_1687 + 3u) * 4 + 0))))), float4((_362 - ((_1609 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1609, _1609)))) * _1634.x)) + (_368 * (_1634.y * 5.0f)), 1.0f));
                                        float3 _1711 = _1707.xyz / _1707.w.xxx;
                                        uint _1713 = (_1619 + 80u) >> 2u;
                                        float4 _1726 = asfloat(uint4(_36.Load<uint>(_1713 * 4 + 0), _36.Load<uint>((_1713 + 1u) * 4 + 0), _36.Load<uint>((_1713 + 2u) * 4 + 0), _36.Load<uint>((_1713 + 3u) * 4 + 0)));
                                        float2 _1727 = _1711.xy;
                                        float2 _1729 = _1726.xy;
                                        float3 _1733 = _1711.xyz;
                                        bool3 _1734 = bool3(_1733.x <= 0.0f.xxx.x, _1733.y <= 0.0f.xxx.y, _1733.z <= 0.0f.xxx.z);
                                        bool3 _1735 = bool3(_1733.x >= 1.0f.xxx.x, _1733.y >= 1.0f.xxx.y, _1733.z >= 1.0f.xxx.z);
                                        float _1738 = _1711.z;
                                        float2 _1749 = ((_1727 * (_1726.zw - _1729)) + _1729).xy * _33_m10.zw;
                                        float2 _1751 = floor(_1749 + 0.5f.xx);
                                        float2 _1752 = _1749 - _1751;
                                        float _1753 = _1752.x;
                                        float _1754 = _1753 + 0.5f;
                                        float _1755 = _1754 * _1754;
                                        float _1758 = 1.0f - _1753;
                                        float _1759 = min(_1753, 0.0f);
                                        float _1762 = _1753 + 1.0f;
                                        float _1763 = max(_1753, 0.0f);
                                        float _1774 = _1752.y;
                                        float _1775 = _1774 + 0.5f;
                                        float _1776 = _1775 * _1775;
                                        float _1779 = 1.0f - _1774;
                                        float _1780 = min(_1774, 0.0f);
                                        float _1783 = _1774 + 1.0f;
                                        float _1784 = max(_1774, 0.0f);
                                        float3 _1796 = float3(0.1599999964237213134765625f * _1758, 0.1599999964237213134765625f * ((_1762 - (_1763 * _1763)) + 1.0f), _1755 * 0.07999999821186065673828125f);
                                        float3 _1797 = float3(0.1599999964237213134765625f * ((_1755 * 0.5f) - _1753), 0.1599999964237213134765625f * ((_1758 - (_1759 * _1759)) + 1.0f), 0.1599999964237213134765625f * _1762) + _1796;
                                        float3 _1799 = float3(0.1599999964237213134765625f * _1779, 0.1599999964237213134765625f * ((_1783 - (_1784 * _1784)) + 1.0f), _1776 * 0.07999999821186065673828125f);
                                        float3 _1800 = float3(0.1599999964237213134765625f * ((_1776 * 0.5f) - _1774), 0.1599999964237213134765625f * ((_1779 - (_1780 * _1780)) + 1.0f), 0.1599999964237213134765625f * _1783) + _1799;
                                        float3 _1806 = ((_1796 / _1797) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.xxx;
                                        float3 _1808 = ((_1799 / _1800) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.yyy;
                                        float2 _1810 = _1751 * _33_m10.xy;
                                        float _1811 = _1806.x;
                                        float _1812 = _1808.x;
                                        float _1815 = _1806.y;
                                        float _1818 = _1806.z;
                                        float _1821 = _1808.y;
                                        float _1828 = _1808.z;
                                        float _1835 = _1797.x;
                                        float _1836 = _1800.x;
                                        float _1838 = _1797.y;
                                        float _1840 = _1797.z;
                                        float _1842 = _1800.y;
                                        float _1846 = _1800.z;
                                        float _1904 = (((((((_1835 * _1836) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1811, _1812), _290).xy, _1738)) + ((_1838 * _1836) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1815, _1812), _290).xy, _1738))) + ((_1840 * _1836) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1818, _1812), _290).xy, _1738))) + ((_1835 * _1842) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1811, _1821), _290).xy, _1738))) + ((_1838 * _1842) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1815, _1821), _290).xy, _1738))) + ((_1840 * _1842) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1818, _1821), _290).xy, _1738))) + ((_1835 * _1846) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1811, _1828), _290).xy, _1738));
                                        float4 _1927 = asfloat(uint4(_36.Load<uint>(_1621 * 4 + 0), _36.Load<uint>(_1624 * 4 + 0), _36.Load<uint>(_1627 * 4 + 0), _36.Load<uint>(_1630 * 4 + 0)));
                                        float _1928 = _1927.w;
                                        float2 _1930 = min(_1727, 1.0f.xx - _1727);
                                        _1946 = _1605 ? lerp(1.0f, (any(bool3(_1734.x || _1735.x, _1734.y || _1735.y, _1734.z || _1735.z)) || ((asuint(_1738) & 2147483647u) > 2139095040u)) ? 1.0f : ((_1904 + ((_1838 * _1846) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1815, _1828), _290).xy, _1738))) + ((_1840 * _1846) * _34.SampleCmpLevelZero(_22, float3(_1810 + float2(_1818, _1828), _290).xy, _1738))), _1554 ? min(_1928, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_1927.z - _1707.w) * 0.25f, min(_1930.x, _1930.y)))) : _1928) : 1.0f;
                                    }
                                    else
                                    {
                                        _1946 = clamp(dot(_369, _1502) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _1947 = _1946;
                                }
                                else
                                {
                                    _1947 = 1.0f;
                                }
                                float _2009;
                                float3 _2010;
                                float _2011;
                                float3 _2012;
                                float3 _2013;
                                [branch]
                                if (_1412 == 0u)
                                {
                                    float3 _1954 = SourceLightRecord(_1293).xyz * _1534;
                                    float3 _1967 = _1150.xyz;
                                    _2009 = _1534;
                                    _2010 = (SourceLightRecord(_1293).xyz * ((1.0f - SourceLightRecord(_1305).y) + ((1.0f / max(1.0f, max(max(_1954.x, _1954.y), _1954.z) * lerp(0.75f, 0.5f, 1.0f - _1036))) * SourceLightRecord(_1305).y))) * lerp(0.25f * SourceLightRecord(_1305).x, 1.0f, clamp(_1547 + 0.5f, 0.0f, 1.0f));
                                    _2011 = _1548;
                                    _2012 = _1967;
                                    _2013 = _1967;
                                }
                                else
                                {
                                    float _2005;
                                    float _2006;
                                    float3 _2007;
                                    float3 _2008;
                                    if (_1412 == 3u)
                                    {
                                        _2005 = _1534 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_1305).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_1305).x), _1205) * _1947);
                                        _2006 = clamp(dot(_472, -normalize(cross(_410, cross(_410, _1502)))), 0.0f, 1.0f);
                                        _2007 = lerp(0.5f.xxx, _953, SourceLightRecord(_1305).y.xxx);
                                        _2008 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _1992 = _1412 == 1u;
                                        float _2001;
                                        float3 _2002;
                                        if (_1992)
                                        {
                                            _2001 = clamp(clamp(_1547 + SourceLightRecord(_1305).x, -1.0f, 1.0f), 0.0f, 1.0f) * _1947;
                                            _2002 = _954 * SourceLightRecord(_1305).y;
                                        }
                                        else
                                        {
                                            _2001 = _1548;
                                            _2002 = 0.0f.xxx;
                                        }
                                        bool3 _2003 = _1992.xxx;
                                        _2005 = _1534;
                                        _2006 = _2001;
                                        _2007 = float3(_2003.x ? _953.x : 0.0f.xxx.x, _2003.y ? _953.y : 0.0f.xxx.y, _2003.z ? _953.z : 0.0f.xxx.z);
                                        _2008 = _2002;
                                    }
                                    _2009 = _2005;
                                    _2010 = SourceLightRecord(_1293).xyz;
                                    _2011 = _2006;
                                    _2012 = _2007;
                                    _2013 = _2008;
                                }
                                _2020 = _1254 + (((_2010 * _2009) * lerp(_2013, _2012, _2011.xxx)) * _1156);
                            }
                            else
                            {
                                _2020 = _1254;
                            }
                            _2021 = _2020;
                            break;
                        } while(false);
                        _2022 = _2021;
                        break;
                    } while(false);
                    _2023 = _2022;
                }
                else
                {
                    _2023 = _1254;
                }
                _2024 = _2023;
                break;
            } while(false);
            _1280 = _2024;
        }
    }
    float3 _2064;
    [branch]
    if (_46_m12 > 0.5f)
    {
        _2064 = lerp(lerp(0.5f.xxx, lerp(dot(_1253, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1253, _46_m14.xxx), _46_m15.xxx) * _46_m13, _46_m26.xyz, _46_m26.w.xxx) + ((_46_m27.xyz * smoothstep(1.0f - _46_m16, 1.0f, 1.0f - clamp(_1203, 0.0f, 1.0f))) * _46_m17);
    }
    else
    {
        _2064 = _1253;
    }
    float4 _2071 = float4(_2064 * _15_m20.y, _391);
    _2071.w = (_46_m8 == 1.0f) ? _391 : 1.0f;
    float4 _2460;
    [branch]
    if (_15_m94.w < 0.5f)
    {
        float3 _2080 = -_320;
        float _2097 = _362.y * _15_m46.w;
        float _2102 = max(0.00999999977648258209228515625f, _2097 + _15_m47.w);
        float3 _2116 = exp(_15_m45.xyz * ((-max(0.0f, (_321 * _15_m44.w) - _15_m43.w)) * (((1.0f - exp(-_2102)) / _2102) * exp(_2097 + _15_m48.w))));
        float _2119 = dot(_2080, _15_m44.xyz);
        float _2125 = _15_m45.w * _15_m45.w;
        float _2129 = (1.0f + _2125) - ((2.0f * _15_m45.w) * _2119);
        float3 _2452;
        float _2453;
        if (_15_m55.z > 0.0f)
        {
            uint3 _2174 = (uint3(int3(_445, _446, int(_15_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _2175 = _2174.y;
            uint _2176 = _2174.z;
            uint _2179 = _2174.x + (_2175 * _2176);
            uint _2181 = _2175 + (_2176 * _2179);
            uint _2183 = _2176 + (_2179 * _2181);
            uint _2185 = _2179 + (_2181 * _2183);
            float _2210 = dot(_2080, -_13_m0[2].xyz);
            float3 _2217 = _362 - _13_m11.xyz;
            float _2219 = (_15_m55.w * ((_2210 > 5.9604644775390625e-08f) ? (1.0f / _2210) : 0.0f)) * (1.0f / _321);
            float _2220 = _2217.y;
            float _2221 = _2219 * _2220;
            float _2223 = _13_m11.y + _2221;
            float _2224 = _2220 - _2221;
            float _2226 = (1.0f - _2219) * _321;
            float _2240 = max(-127.0f, _15_m49.z * _2224);
            float _2264 = max(-127.0f, _15_m52.x * _2224);
            float _2275 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_2223 - _15_m49.x)))) * ((abs(_2240) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2240)) / _2240) : (0.693147182464599609375f - (0.2402265071868896484375f * _2240)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_2223 - _15_m52.z)))) * ((abs(_2264) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2264)) / _2264) : (0.693147182464599609375f - (0.2402265071868896484375f * _2264))));
            float _2297 = clamp((_321 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2300 = clamp((max(clamp(exp2(-(_2275 * _2226)), 0.0f, 1.0f), _15_m51.w) + clamp((_321 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2297, 0.0f, 1.0f);
            float4 _2340 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _50.SampleLevel(_20, float3((_1228 + ((((float3(uint3(_2185, _2181 + (_2183 * _2185), _293) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _15_m59.w).xy) * _15_m57.xy, (log2((_302 * _15_m56.x) + _15_m56.y) * _15_m56.z) / _15_m55.z), 0.0f), clamp((_302 - _15_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            float _2342 = _2340.w;
            _2452 = _2340.xyz + (((_15_m51.xyz * (1.0f - _2300)) + (((_15_m54.xyz * pow(clamp(dot(_320, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2275 * max(_2226 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2297))) * _2342);
            _2453 = _2342 * _2300;
        }
        else
        {
            float3 _2346 = _362 - _13_m11.xyz;
            float _2348 = _2346.y;
            float _2362 = max(-127.0f, _15_m49.z * _2348);
            float _2386 = max(-127.0f, _15_m52.x * _2348);
            float _2397 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_13_m11.y - _15_m49.x)))) * ((abs(_2362) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2362)) / _2362) : (0.693147182464599609375f - (0.2402265071868896484375f * _2362)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_13_m11.y - _15_m52.z)))) * ((abs(_2386) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2386)) / _2386) : (0.693147182464599609375f - (0.2402265071868896484375f * _2386))));
            float _2419 = clamp((_321 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2422 = clamp((max(clamp(exp2(-(_2397 * _321)), 0.0f, 1.0f), _15_m51.w) + clamp((_321 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2419, 0.0f, 1.0f);
            _2452 = (_15_m51.xyz * (1.0f - _2422)) + (((_15_m54.xyz * pow(clamp(dot(_320, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2397 * max(_321 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2419));
            _2453 = _2422;
        }
        float3 _2458 = (_2071.xyz * (_2116 * _2453)) + ((((clamp(((_15_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2119 * _2119)))) + _15_m48.xyz) + (_15_m47.xyz * ((1.0f - _2125) / max((12.56637096405029296875f * _2129) * sqrt(_2129), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2116)) * _2453) + _2452);
        _2460 = float4(_2458.x, _2458.y, _2458.z, _2071.w);
    }
    else
    {
        _2460 = _2071;
    }
    _10 = _2460;
    _11 = _992;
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
