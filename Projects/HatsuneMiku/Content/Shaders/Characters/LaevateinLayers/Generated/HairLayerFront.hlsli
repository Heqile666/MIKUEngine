#define _27 DataBinding0_17
#define _37 DataBinding0_52
#define _35 SourceSceneTexture(8u)
#define _38 SourceSceneTexture(3u)
#define _50 TextureBinding1_2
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
static float _315;
static uint _316;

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
static const float4x4 _33_m0[5] = {
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
static const float4 _33_m1_Element0 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _33_m1_Element1 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _33_m1_Element2 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _33_m1_Element3 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _33_m3[4] = {
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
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
#define _33_m24 (SourceShadowAtlasSize())
static const float4 _33_m25[128] = {
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};


// Captured constant buffer _48_49 (352 bytes).
static const float _49_m0 = asfloat(0x00000000u);
static const float _49_m1 = asfloat(0x00000000u);
static const float _49_m2 = asfloat(0x00000000u);
static const float _49_m3 = asfloat(0x00000000u);
static const float _49_m4 = asfloat(0x00000000u);
static const float _49_m5 = asfloat(0x00000000u);
static const float _49_m6 = asfloat(0x00000000u);
static const float _49_m7 = asfloat(0x00000000u);
static const float _49_m8 = asfloat(0x3f800000u);
static const float _49_m9 = asfloat(0x00000000u);
static const float _49_m10 = asfloat(0x00000000u);
static const float _49_m11 = asfloat(0x00000000u);
static const float _49_m12 = asfloat(0x00000000u);
static const float _49_m13 = asfloat(0x3f800000u);
static const float _49_m14 = asfloat(0x3f800000u);
static const float _49_m15 = asfloat(0x3f800000u);
static const float _49_m16 = asfloat(0x3eb33333u);
static const float _49_m17 = asfloat(0x40800000u);
static const float _49_m18 = asfloat(0x3f0ccccdu);
static const float _49_m19 = asfloat(0x3f8ccccdu);
static const float _49_m20 = asfloat(0x00000000u);
static const float _49_m21 = asfloat(0x00000000u);
static const float _49_m22 = asfloat(0x00000000u);
static const float _49_m23 = asfloat(0x00000000u);
static const float4 _49_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _49_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m26 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _49_m27 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _49_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _49_m30 = asfloat(0x00000000u);
static const float _49_m31 = asfloat(0x00000000u);
static const float _49_m32 = asfloat(0x00000000u);
static const float _49_m33 = asfloat(0x00000000u);
static const float _49_m34 = asfloat(0x3f000000u);
static const float _49_m35 = asfloat(0x00000000u);
static const float _49_m36 = asfloat(0x3f000000u);
static const float _49_m37 = asfloat(0x3f99999au);
static const float _49_m38 = asfloat(0x3f800000u);
static const float _49_m39 = asfloat(0x00000000u);
static const float _49_m40 = asfloat(0x00000000u);
static const float _49_m41 = asfloat(0x00000000u);
static const float4 _49_m42 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m43 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m45 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _49_m46 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _49_m47 = asfloat(0x00000000u);
static const float _49_m48 = asfloat(0x00000000u);
static const float _49_m49 = asfloat(0x00000000u);
static const float _49_m50 = asfloat(0x00000000u);
static const float _49_m51 = asfloat(0x00000000u);
static const float _49_m52 = asfloat(0x00000000u);
static const float _49_m53 = asfloat(0x00000000u);
static const float _49_m54 = asfloat(0x00000000u);




Texture2D<float4> _34 : register(t8, space0);


Texture2D<float4> _39 : register(t7, space0);
Texture2D<float4> _40 : register(t10, space0);
Texture3D<float4> _42 : register(t36, space0);
Texture3D<float4> _43 : register(t33, space0);
Texture3D<float4> _44 : register(t35, space0);
Texture3D<float4> _45 : register(t32, space0);
Texture3D<float4> _46 : register(t34, space0);
Texture3D<float4> _47 : register(t31, space0);


Texture3D<float4> _52 : register(t37, space0);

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
    float _325 = 1.0f / gl_FragCoord.w;
    float3 _339 = lerp(-_4, float3(_13_m0[2u].x, _13_m0[2u].y, _13_m0[2u].z), _15_m4.w.xxx);
    float _340 = dot(_339, _339);
    float _342 = rsqrt(max(_340, 9.9999999392252902907785028219223e-09f));
    float3 _343 = _339 * _342;
    float _344 = _340 * _342;
    uint _347 = asuint(_18_m0_Element0._m2.x);
    float4 _365;
    float4 _366;
    if ((asuint(_18_m0_Element0._m1.w) & 16u) != 0u)
    {
        _365 = _27.Load<float4>((_347 + 2u) * 16 + 0);
        _366 = _27.Load<float4>(_347 * 16 + 0);
    }
    else
    {
        _365 = _18_m0_Element0._m0[2];
        _366 = _18_m0_Element0._m0[0];
    }
    float4 _372 = _51.SampleBias(_21, _3, _15_m16);
    float3 _385 = _4 + _13_m11.xyz;
    float3 _389 = _385 - float3(_366.w, _315, _365.w);
    _389.y = 6.103515625e-05f;
    float3 _391 = normalize(_5);
    float3 _392 = normalize(_389);
    bool3 _396 = (_49_m41 != 0.0f).xxx;
    float3 _402 = float3(_49_m42.xyz);
    float3 _407 = (_372.xyz * _49_m24.xyz) * _49_m36;
    float3 _411 = lerp(dot(_407, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _407, _49_m37.xxx);
    float3 _412 = float3(_396.x ? _402.x : _411.x, _396.y ? _402.y : _411.y, _396.z ? _402.z : _411.z);
    float _414 = clamp((_372.w * _49_m24.w) * 2.0f, 0.0f, 1.0f);
    float3 _419 = _412 * _49_m18;
    uint2 _425 = uint2(gl_FragCoord.xy);
    float3 _435 = mul(float3x3(_13_m1[0].xyz, _13_m1[1].xyz, _13_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float _443 = lerp(_15_m22.x, 1.0f, _15_m94.w) * _15_m20.x;
    float3 _899;
    float _900;
    if (_15_m83.y < 0.5f)
    {
        float3 _458 = _385 - (_15_m108.xyz + (_435 * (-_15_m110.w)));
        float _473 = max(min(max((max(abs(_458.x), abs(_458.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_458.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _775;
        float4 _776;
        float4 _777;
        float _778;
        float _779;
        if ((_15_m108.w != 0.0f) && (_473 < 1.0f))
        {
            float3 _486 = _385 - (_15_m108.xyz + (_435 * (-_15_m110.y)));
            float _500 = max(clamp((max(abs(_486.x), abs(_486.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_486.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _576;
            float4 _577;
            float4 _578;
            float4 _579;
            if (_500 < 1.0f)
            {
                float3 _509 = ((_385 * 2.0f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _511 = _509 - floor(_509);
                float4 _515 = _42.SampleLevel(_21, _511, 0.0f);
                float _516 = 1.0f - _500;
                float _520 = _15_m109.y * 0.5f;
                float _525 = _511.x;
                float _526 = clamp(_511.y, _520, 1.0f - _520) * 0.3333333432674407958984375f;
                float _527 = _511.z;
                float4 _530 = _43.SampleLevel(_20, float3(_525, _526, _527), 0.0f);
                float _546 = _515.x;
                float _556 = _515.y;
                float _566 = _515.z;
                _576 = _473 + (_530.w * _516);
                _577 = float4(((_43.SampleLevel(_20, float3(_525, _526 + 0.666666686534881591796875f, _527), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _566, _566) * _516;
                _578 = float4(((_43.SampleLevel(_20, float3(_525, _526 + 0.3333333432674407958984375f, _527), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _556, _556) * _516;
                _579 = float4(((_530.xyz * 4.0f) - 2.0f.xxx) * _546, _546) * _516;
            }
            else
            {
                _576 = _473;
                _577 = 0.0f.xxxx;
                _578 = 0.0f.xxxx;
                _579 = 0.0f.xxxx;
            }
            float3 _585 = _385 - (_15_m108.xyz + (_435 * (-_15_m110.z)));
            float _599 = max(clamp((max(abs(_585.x), abs(_585.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_585.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _679;
            float4 _680;
            float4 _681;
            float4 _682;
            if (_599 < 1.0f)
            {
                float3 _608 = ((_385 * 0.5f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _610 = _608 - floor(_608);
                float4 _614 = _44.SampleLevel(_21, _610, 0.0f);
                float _616 = _500 * (1.0f - _599);
                float _620 = _15_m109.y * 0.5f;
                float _625 = _610.x;
                float _626 = clamp(_610.y, _620, 1.0f - _620) * 0.3333333432674407958984375f;
                float _627 = _610.z;
                float4 _630 = _45.SampleLevel(_20, float3(_625, _626, _627), 0.0f);
                float _646 = _614.x;
                float _657 = _614.y;
                float _668 = _614.z;
                _679 = _576 + (_630.w * _616);
                _680 = _577 + (float4(((_45.SampleLevel(_20, float3(_625, _626 + 0.666666686534881591796875f, _627), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _668, _668) * _616);
                _681 = _578 + (float4(((_45.SampleLevel(_20, float3(_625, _626 + 0.3333333432674407958984375f, _627), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _657, _657) * _616);
                _682 = _579 + (float4(((_630.xyz * 4.0f) - 2.0f.xxx) * _646, _646) * _616);
            }
            else
            {
                _679 = _576;
                _680 = _577;
                _681 = _578;
                _682 = _579;
            }
            float4 _765;
            float4 _766;
            float4 _767;
            float _768;
            if (_599 > 0.0f)
            {
                float3 _691 = ((_385 * 0.125f) + 0.5f.xxx) * _15_m109.xyz;
                float3 _694 = _15_m109.xyz * 0.5f;
                float3 _696 = clamp(_691 - floor(_691), _694, 1.0f.xxx - _694);
                float4 _700 = _46.SampleLevel(_21, _696, 0.0f);
                float _702 = _599 * (1.0f - _473);
                float _706 = _15_m109.y * 0.5f;
                float _711 = _696.x;
                float _712 = clamp(_696.y, _706, 1.0f - _706) * 0.3333333432674407958984375f;
                float _713 = _696.z;
                float4 _716 = _47.SampleLevel(_20, float3(_711, _712, _713), 0.0f);
                float _732 = _700.x;
                float _743 = _700.y;
                float _754 = _700.z;
                _765 = _680 + (float4(((_47.SampleLevel(_20, float3(_711, _712 + 0.666666686534881591796875f, _713), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _754, _754) * _702);
                _766 = _681 + (float4(((_47.SampleLevel(_20, float3(_711, _712 + 0.3333333432674407958984375f, _713), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _743, _743) * _702);
                _767 = _682 + (float4(((_716.xyz * 4.0f) - 2.0f.xxx) * _732, _732) * _702);
                _768 = _679 + (_716.w * _702);
            }
            else
            {
                _765 = _680;
                _766 = _681;
                _767 = _682;
                _768 = _679;
            }
            float _771 = clamp((_768 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _775 = _765;
            _776 = _766;
            _777 = _767;
            _778 = _771 - _473;
            _779 = (_771 + _473) * 0.5f;
        }
        else
        {
            _775 = 0.0f.xxxx;
            _776 = 0.0f.xxxx;
            _777 = 0.0f.xxxx;
            _778 = 0.0f;
            _779 = 1.0f;
        }
        float4 _799 = _777 + float4(_15_m111.x * _779, (_15_m111.y * _779) + ((_15_m111.w * _778) * 0.5f), _15_m111.z * _779, (_15_m111.w * _779) + ((_15_m111.y * _778) * 0.375f));
        float4 _819 = _776 + float4(_15_m112.x * _779, (_15_m112.y * _779) + ((_15_m112.w * _778) * 0.5f), _15_m112.z * _779, (_15_m112.w * _779) + ((_15_m112.y * _778) * 0.375f));
        float4 _839 = _775 + float4(_15_m113.x * _779, (_15_m113.y * _779) + ((_15_m113.w * _778) * 0.5f), _15_m113.z * _779, (_15_m113.w * _779) + ((_15_m113.y * _778) * 0.375f));
        float4 _843 = float4(_392, 1.0f);
        float3 _849 = max(float3(dot(_799, _843), dot(_819, _843), dot(_839, _843)), 0.0f.xxx) * _443;
        float3 _857 = ((_799.xyz * 0.2125999927520751953125f) + (_819.xyz * 0.715200006961822509765625f)) + (_839.xyz * 0.072200000286102294921875f);
        float3 _861 = _857 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_857, _857)));
        float4 _866 = float4(_861.x, abs(_861.y), _861.z, 1.0f);
        float3 _871 = max(float3(dot(_799, _866), dot(_819, _866), dot(_839, _866)), 0.0f.xxx);
        float _879 = dot(_849, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
        float3 _886 = lerp(_879.xxx, _849, (clamp((_879 * 10.0f) - 0.100000001490116119384765625f, 0.0f, 1.0f) * 0.5f).xxx);
        _899 = max(_886, 0.001000000047497451305389404296875f.xxx) / max(max(max(_886.x, _886.y), _886.z), 0.001000000047497451305389404296875f).xxx;
        _900 = max(max(max(_871.x, _871.y), _871.z), 0.0f) * _443;
    }
    else
    {
        _899 = _15_m84.xyz;
        _900 = _443;
    }
    float3 _916 = _412 * 0.959999978542327880859375f;
    float3 _917 = lerp(dot(_419, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _419, _49_m19.xxx) * 0.959999978542327880859375f;
    bool _924 = (1.0f - max(_18_m0_Element0._m1.y, _18_m0_Element0._m1.z)) < 0.9900000095367431640625f;
    float2 _937 = (_6.xy / max(_6.z, 9.9999999392252902907785028219223e-09f).xx) - (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx);
    _937.y = -_937.y;
    float2 _953 = lerp(((sqrt(sqrt(abs(_937 * 0.5f))) * float2(int2(sign(_937)))) * 0.5f) + 0.5f.xx, 0.5f.xx, float(_924).xx);
    float4 _955 = float4(_953.x, _953.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _955.z = 1.0f;
    _955.w = _924 ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _968 = lerp(-_29_m0.xyz, _15_m93.xyz, _15_m83.w.xxx);
    float3 _982 = lerp(_29_m3.xyz, _15_m87.xyz, _15_m94.y.xxx);
    float3 _988 = _982 * lerp(_29_m3.w, _15_m87.w, _15_m94.w);
    float _1094;
    do
    {
        float _997 = log2(float(asuint(_18_m0_Element0._m2.z))) - 8.0f;
        float _1093;
        if ((_997 >= 0.0f) && (_997 < _33_m18.z))
        {
            int _1005 = int(_997);
            float _1011 = 1.0f - clamp(dot(_391, SourcePrimaryShadowDirection(_1005).xyz), 0.0f, 0.89999997615814208984375f);
            float4 _1028 = mul(SourcePrimaryShadowTransform(_1005), float4((_385 - (SourcePrimaryShadowDirection(_1005).xyz * (_1011 * SourcePrimaryShadowBias(_1005).x))) + (_391 * (_1011 * SourcePrimaryShadowBias(_1005).y)), 1.0f));
            float _1030 = max(_1028.z, 0.00999999977648258209228515625f);
            float4 _1031 = _1028;
            _1031.z = _1030;
            bool3 _1033 = bool3(_1031.xyz.x <= 0.0f.xxx.x, _1031.xyz.y <= 0.0f.xxx.y, _1031.xyz.z <= 0.0f.xxx.z);
            bool3 _1034 = bool3(_1031.xyz.x >= 1.0f.xxx.x, _1031.xyz.y >= 1.0f.xxx.y, _1031.xyz.z >= 1.0f.xxx.z);
            if (any(bool3(_1033.x || _1034.x, _1033.y || _1034.y, _1033.z || _1034.z)) || ((asuint(_1030) & 2147483647u) > 2139095040u))
            {
                _1094 = 1.0f;
                break;
            }
            float2 _1054 = (SourcePrimaryShadowRect(_1005).xy + (_1031.xy * SourcePrimaryShadowRect(_1005).zw)).xy;
            _1093 = min(1.0f, 0.25f * (((_38.SampleCmpLevelZero(_22, float3(_1054 + (_33_m17.xy * float2(-0.7070000171661376953125f, 0.0f)), _313).xy, _1030) + _38.SampleCmpLevelZero(_22, float3(_1054 + (_33_m17.xy * float2(0.7070000171661376953125f, 0.0f)), _313).xy, _1030)) + _38.SampleCmpLevelZero(_22, float3(_1054 + (_33_m17.xy * float2(0.0f, -0.7070000171661376953125f)), _313).xy, _1030)) + _38.SampleCmpLevelZero(_22, float3(_1054 + (_33_m17.xy * float2(0.0f, 0.7070000171661376953125f)), _313).xy, _1030)));
        }
        else
        {
            _1093 = 1.0f;
        }
        _1094 = _1093;
        break;
    } while(false);
    float2 _1529;
    do
    {
        if (_33_m7.w >= 0.9900000095367431640625f)
        {
            _1529 = float2(_33_m7.z, 1.0f);
            break;
        }
        int _1107 = int(_33_m7.x);
        bool3 _1109 = (_1107 == 2).xxx;
        float3 _1114 = _385 - float3(_1109.x ? _33_m1_Element0.xyz.x : _13_m11.xyz.x, _1109.y ? _33_m1_Element0.xyz.y : _13_m11.xyz.y, _1109.z ? _33_m1_Element0.xyz.z : _13_m11.xyz.z);
        float _1125 = max(clamp((_33_m6.w - dot(_1114, _1114)) * _33_m6.z, 0.0f, 1.0f), _33_m8.x);
        float _1249;
        bool _1250;
        if (_1125 > 0.0f)
        {
            float _1247;
            bool _1248;
            if (_1107 > 0)
            {
                float3 _1132 = _385 - _33_m1_Element0.xyz;
                float3 _1136 = _385 - _33_m1_Element1.xyz;
                float3 _1140 = _385 - _33_m1_Element2.xyz;
                float3 _1144 = _385 - _33_m1_Element3.xyz;
                float4 _1149 = float4(dot(_1132, _1132), dot(_1136, _1136), dot(_1140, _1140), dot(_1144, _1144));
                float4 _1158 = float4(_33_m1_Element0.w, _33_m1_Element1.w, _33_m1_Element2.w, _33_m1_Element3.w);
                float4 _1160 = float4(bool4(_1149.x < _1158.x, _1149.y < _1158.y, _1149.z < _1158.z, _1149.w < _1158.w));
                float3 _1164 = clamp(_1160.yzw - _1160.xyz, 0.0f.xxx, 1.0f.xxx);
                float _1171 = max(clamp(4.0f - dot(float4(_1160.x, _1164.x, _1164.y, _1164.z), float4(4.0f, 3.0f, 2.0f, 1.0f)), 0.0f, 3.0f), _33_m6.y);
                float4 _1179 = mul(_33_m0[uint(_1171)], float4(_385, 1.0f));
                float _1182 = _1179.z;
                float4 _1183 = float4(_1179.xy, _1182, _1171);
                float3 _1184 = _1183.xyz;
                bool3 _1185 = bool3(_1184.x <= 0.0f.xxx.x, _1184.y <= 0.0f.xxx.y, _1184.z <= 0.0f.xxx.z);
                bool3 _1186 = bool3(_1184.x >= 1.0f.xxx.x, _1184.y >= 1.0f.xxx.y, _1184.z >= 1.0f.xxx.z);
                bool _1192 = any(bool3(_1185.x || _1186.x, _1185.y || _1186.y, _1185.z || _1186.z)) || ((asuint(_1182) & 2147483647u) > 2139095040u);
                int _1193 = int(_1171);
                float2 _1208 = float4(_33_m3[_1193].xy + (_1183.xy * _33_m3[_1193].zw), _1182, _1171).xy;
                float2 _1211 = _1208 + (_33_m4.xy * float2(-0.7070000171661376953125f, 0.0f));
                float2 _1219 = _1208 + (_33_m4.xy * float2(0.7070000171661376953125f, 0.0f));
                float2 _1228 = _1208 + (_33_m4.xy * float2(0.0f, -0.7070000171661376953125f));
                float2 _1237 = _1208 + (_33_m4.xy * float2(0.0f, 0.7070000171661376953125f));
                _1247 = _1192 ? 1.0f : (0.25f * (((_34.SampleCmpLevelZero(_22, float3(_1211, _313).xy, _1182) + _34.SampleCmpLevelZero(_22, float3(_1219, _313).xy, _1182)) + _34.SampleCmpLevelZero(_22, float3(_1228, _313).xy, _1182)) + _34.SampleCmpLevelZero(_22, float3(_1237, _313).xy, _1182)));
                _1248 = _1192;
            }
            else
            {
                _1247 = 1.0f;
                _1248 = false;
            }
            _1249 = _1247;
            _1250 = _1248;
        }
        else
        {
            _1249 = 1.0f;
            _1250 = false;
        }
        float _1447;
        float _1448;
        if ((_1125 < 1.0f) || (_33_m8.x > 0.5f))
        {
            float _1258 = 1.0f - clamp(dot(_391, _29_m0.xyz), 0.0f, 0.89999997615814208984375f);
            float4 _1275 = float4((_385 - (_29_m0.xyz * (_1258 * _33_m22.x))) + (_391 * (_1258 * _33_m22.y)), 1.0f);
            float4 _1276 = mul(_33_m21, _1275);
            float2 _1277 = _1276.xy;
            float _1445;
            if (all(bool2(_1277.x > 0.0f.xx.x, _1277.y > 0.0f.xx.y)) && all(bool2(_1277.x < 1.0f.xx.x, _1277.y < 1.0f.xx.y)))
            {
                uint _1296 = clamp(uint((floor(_1276.y * _33_m23.z) + _1276.x) * _33_m23.y), 0u, 127u);
                uint _1300 = asuint(_33_m25[_1296].x);
                float2 _1301 = spvUnpackHalf2x16(_1300);
                float _1302 = _1301.x;
                float _1444;
                if (_1302 >= 0.0f)
                {
                    float4x4 _1311 = _33_m20;
                    _1311[0].w = _33_m25[_1296].y;
                    _1311[1].w = _33_m25[_1296].z;
                    _1311[2].w = _33_m25[_1296].w;
                    float4 _1318 = mul(_1311, _1275);
                    float3 _1319 = _1318.xyz;
                    float _1443;
                    if (all(bool3(_1319.x > 0.0f.xxx.x, _1319.y > 0.0f.xxx.y, _1319.z > 0.0f.xxx.z)) && all(bool3(_1319.x < 1.0f.xxx.x, _1319.y < 1.0f.xxx.y, _1319.z < 1.0f.xxx.z)))
                    {
                        float _1336 = _1318.z;
                        float2 _1342 = float4((_1318.xy * _33_m22.zw) + float2(_1302, spvUnpackHalf2x16(_1300 >> 16u).x), _1336, 1.0f).xy * _33_m24.zw;
                        float2 _1344 = floor(_1342 + 0.5f.xx);
                        float2 _1345 = _1342 - _1344;
                        float _1346 = _1345.x;
                        float _1347 = _1346 + 0.5f;
                        float _1349 = (_1347 * _1347) * 0.5f;
                        float _1352 = min(_1346, 0.0f);
                        float _1356 = max(_1346, 0.0f);
                        float4 _1360 = float4(_1349 - _1346, (1.0f - _1346) - (_1352 * _1352), (_1346 + 1.0f) - (_1356 * _1356), _1349) * 0.44444000720977783203125f;
                        float _1361 = _1345.y;
                        float _1362 = _1361 + 0.5f;
                        float _1364 = (_1362 * _1362) * 0.5f;
                        float _1367 = min(_1361, 0.0f);
                        float _1371 = max(_1361, 0.0f);
                        float4 _1375 = float4(_1364 - _1361, (1.0f - _1361) - (_1367 * _1367), (_1361 + 1.0f) - (_1371 * _1371), _1364) * 0.44444000720977783203125f;
                        float2 _1377 = _1360.yw;
                        float2 _1378 = _1360.xz + _1377;
                        float2 _1380 = _1375.yw;
                        float2 _1381 = _1375.xz + _1380;
                        float2 _1387 = ((_1377 / _1378) + float2(-1.5f, 0.5f)) * _33_m24.xx;
                        float2 _1389 = ((_1380 / _1381) + float2(-1.5f, 0.5f)) * _33_m24.yy;
                        float2 _1391 = _1344 * _33_m24.xy;
                        float _1392 = _1387.x;
                        float _1393 = _1389.x;
                        float _1396 = _1387.y;
                        float _1399 = _1389.y;
                        float _1404 = _1378.x;
                        float _1405 = _1381.x;
                        float _1407 = _1378.y;
                        float _1409 = _1381.y;
                        _1443 = ((((_1404 * _1405) * _40.SampleCmpLevelZero(_22, float3(_1391 + float2(_1392, _1393), _313).xy, _1336)) + ((_1407 * _1405) * _40.SampleCmpLevelZero(_22, float3(_1391 + float2(_1396, _1393), _313).xy, _1336))) + ((_1404 * _1409) * _40.SampleCmpLevelZero(_22, float3(_1391 + float2(_1392, _1399), _313).xy, _1336))) + ((_1407 * _1409) * _40.SampleCmpLevelZero(_22, float3(_1391 + float2(_1396, _1399), _313).xy, _1336));
                    }
                    else
                    {
                        _1443 = 1.0f;
                    }
                    _1444 = _1443;
                }
                else
                {
                    _1444 = 1.0f;
                }
                _1445 = _1444;
            }
            else
            {
                _1445 = 1.0f;
            }
            _1447 = _1250 ? _1445 : _1249;
            _1448 = _1445;
        }
        else
        {
            _1447 = _1249;
            _1448 = 1.0f;
        }
        float _1451 = lerp(lerp(_1448, _1447, _1125), min(_1448, _1447), _33_m8.x);
        float _1524;
        if (_1451 > 0.001000000047497451305389404296875f)
        {
            float3 _1486 = _385 - _15_m65.xyz;
            float2 _1491 = (_1486 + (_15_m68.xyz * _1486.y)).xz * _15_m66.z;
            float2 _1492 = _15_m67.xy * _15_m77.w;
            float3 _1499 = _385 - _15_m69.xyz;
            float2 _1507 = _15_m69.w.xx;
            float4 _1514 = _39.SampleLevel(_21, lerp(_1491 * _15_m67.w, (_1499 + (_15_m68.xyz * _1499.y)).xz * _15_m70.x, _1507) + lerp(_1492, _15_m70.yz * _15_m77.w, _1507), 0.0f);
            _1524 = _1451 * lerp(1.0f, lerp(_39.SampleLevel(_21, _1491 + _1492, 0.0f).x, lerp(_1514.x, _1514.y, _15_m69.w), smoothstep(_15_m66.x, _15_m66.y, length(_1486.xz))), _15_m67.z);
        }
        else
        {
            _1524 = _1451;
        }
        _1529 = float2(lerp(_1524, _33_m7.z, _33_m7.w), _1524);
        break;
    } while(false);
    float _1533 = lerp(1.0f, _1094, _33_m6.x);
    float _1537 = lerp(lerp(1.0f, _1529.x, _33_m6.x), 1.0f, _15_m83.z);
    float _1538 = dot(_392, _968);
    float3 _1545 = _917 * _15_m82.z;
    float3 _1546 = _1545 * 0.64999997615814208984375f;
    float4 _1581 = _50.SampleLevel(_20, float2((clamp(lerp(_1538, ((-_1538) * ((_1538 * 0.5f) - 1.0f)) + 0.5f, (clamp(-dot(normalize(float3(_968.x, 6.103515625e-05f, _968.z)).xz, normalize(_435.xz)), 0.0f, 1.0f) * smoothstep(0.25f, 0.75f, 1.0f - abs(_435.y))) * (1.0f - _15_m94.x)) + (_15_m93.w * _15_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1582 = _1581.w;
    float _1584 = _1581.x;
    float _1585 = _1581.y;
    float _1586 = _1581.z;
    float _1591 = max(max(_1584, _1585), _1586) - min(min(_1584, _1585), _1586);
    float _1593 = smoothstep(0.25f, 1.0f, dot(_392, _435));
    float _1600 = min(min(_1533, 1.0f), _1582);
    float3 _1605 = ((clamp(dot(_392, _15_m88.xyz) + _15_m89.x, 0.0f, 1.0f) * _15_m89.y) + _15_m89.z).xxx * lerp(_899, 1.0f.xxx, (_15_m83.y * _1600).xxx);
    float3 _1607 = _1600.xxx;
    float3 _1630 = _1537.xxx;
    float3 _1632 = lerp(lerp(lerp(dot(_1546, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1546, 1.2000000476837158203125f.xxx), _1545, clamp((_1533 * _1593) + _1582, 0.0f, 1.0f).xxx), _916, _1607);
    float3 _1638 = _1632 * ((1.0f - _1591).xxx + (_1581.xyz * _1591));
    float3 _1647 = lerp(lerp(_1545, lerp(dot(_916, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _916, 1.2000000476837158203125f.xxx), (_1593 * _1533).xxx), _1638 * clamp(dot(_1632, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1638, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1630);
    float4 _1651 = float4(_1647, _1537);
    float _1657 = (1.0f - _49_m6) + (_414 * _49_m6);
    float3 _1658 = (lerp((_1605 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _900), 1.5f), clamp(_900, 1.25f, 1.75f), _15_m83.x)) * _15_m82.w, (lerp(dot(_988, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _988, _1607) + ((_1605 * clamp(_900, 0.0f, 1.5f)) * ((1.0f - _15_m94.y).xxx + (_982 * _15_m94.y)))) * _15_m82.y, _1630) * _1647) * _1657;
    float _1659 = dot(_1658, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1662 = clamp(_1659 - 0.5f, 0.0f, 0.5f);
    float3 _1698 = normalize(cross(_435, lerp(float3(_15_m91.xy, 0.0f), (float3(_13_m0[0].x, _13_m0[0].y, _13_m0[0].z) * _15_m91.x) + (float3(_13_m0[1].x, _13_m0[1].y, _13_m0[1].z) * _15_m91.y), _15_m97.w.xxx)));
    float _1704 = dot(_343, _392);
    float _1706 = 1.0f - abs(_1704);
    float2 _1729 = float2(_425);
    float2 _1731 = floor(_1729 * 0.03125f);
    int _1739 = int((_1731.x + (_1731.y * _31_m9)) * 8.0f);
    float _1746 = floor(_325 - (_15_m3.y * _31_m15));
    float _1750 = clamp(_1746, 0.0f, _31_m11 - 1.0f);
    int _1752 = int(_1750 * 8.0f);
    float3 _1754;
    _1754 = lerp(_1659.xxx, _1658, ((_1662 * _1662) + 1.0f).xxx) + ((((_15_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _15_m91.w), lerp(0.89999997615814208984375f, 0.5f, _15_m91.w), _1706)) * _15_m90.w) * min(min(clamp(dot(_392, _1698) + 1.0f, 0.0f, 1.0f), 1.0f), _1533)) * (lerp(0.25f.xxx, _916, _15_m91.z.xxx) * clamp(dot(_1698, _392), 0.0f, 1.0f)));
    float3 _1755;
    [loop]
    for (int _1757 = 0; _1757 < int(SourceLightWordCount()); _1754 = _1755, _1757++)
    {
        uint _1778 = SourceLightMask(uint(_1757));
        uint _1779 = uint(_1757);
        _1755 = _1754;
        uint _1784;
        float3 _1781;
        [loop]
        for (uint _1783 = _1778; _1783 != 0u; _1755 = _1781, _1783 = _1784)
        {
            uint _1788 = firstbitlow(_1783);
            _1784 = _1783 ^ (1u << (_1788 & 31u));
            int _1794 = int((32u * _1779) + _1788) * 8;
            int _1797 = _1794 + 1;
            int _1800 = _1794 + 2;
            int _1803 = _1794 + 3;
            int _1806 = _1794 + 4;
            int _1809 = _1794 + 5;
            int _1812 = _1794 + 6;
            uint _1819 = uint(SourceLightRecord(_1809).w);
            float _1894;
            if ((_1819 & 1u) == 1u)
            {
                uint _1825 = asuint(SourceLightRecord(_1809).x);
                uint _1832 = asuint(SourceLightRecord(_1809).y);
                uint _1839 = asuint(SourceLightRecord(_1809).z);
                uint _1846 = asuint(SourceLightRecord(_1812).x);
                uint _1853 = asuint(SourceLightRecord(_1812).y);
                uint _1860 = asuint(SourceLightRecord(_1812).z);
                float3 _1879 = abs(mul(float4(_385 - SourceLightRecord(_1797).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1825).x, spvUnpackHalf2x16(_1839).x, spvUnpackHalf2x16(_1853).x, 0.0f), float4(spvUnpackHalf2x16(_1825 >> 16u).x, spvUnpackHalf2x16(_1839 >> 16u).x, spvUnpackHalf2x16(_1853 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1832).x, spvUnpackHalf2x16(_1846).x, spvUnpackHalf2x16(_1860).x, 0.0f), float4(spvUnpackHalf2x16(_1832 >> 16u).x, spvUnpackHalf2x16(_1846 >> 16u).x, spvUnpackHalf2x16(_1860 >> 16u).x, 0.0f))).xyz);
                float _1886 = SourceLightRecord(_1794 + 7).x * 0.5f;
                float _1892 = 1.0f - clamp((max(max(_1879.x, _1879.y), _1879.z) - (_1886 + 0.5f)) / (0.5f - _1886), 0.0f, 1.0f);
                _1894 = _1892 * _1892;
            }
            else
            {
                _1894 = 1.0f;
            }
            if (false || (_1894 < 0.001000000047497451305389404296875f))
            {
                _1781 = _1755;
                continue;
            }
            float3 _2524;
            do
            {
                uint _1902 = uint(SourceLightRecord(_1794).w);
                [branch]
                if (_1902 >= 4u)
                {
                    _2524 = _1755;
                    break;
                }
                float3 _2523;
                if (SourceLightRecord(_1794).w < 1.5f)
                {
                    float3 _2522;
                    do
                    {
                        uint _1913 = asuint(SourceLightRecord(_1803).w);
                        if ((_1913 == 16u) || ((SourceLightRecord(_1803).z + _15_m94.z) < 0.5f))
                        {
                            _2522 = _1755;
                            break;
                        }
                        bool _1924 = (_1902 & 1u) == 0u;
                        bool _1928 = (!_1924) && (SourceLightRecord(_1800).z > 0.0f);
                        bool _1929 = _1913 == 4u;
                        float _1930 = float(_1924);
                        float _1938 = (0.5f + (0.5f * SourceLightRecord(_1800).y)) - abs(SourceLightRecord(_1800).x);
                        float _1939 = SourceLightRecord(_1800).y - _1938;
                        float _1946 = abs(max((1.0f - abs(_1938)) - abs(_1939), 0.00048828125f));
                        float3 _1950 = normalize(float3(_1938, _1939, (SourceLightRecord(_1800).x >= 0.0f) ? _1946 : (-_1946)));
                        float _1956 = lerp(SourceLightRecord(_1812).w, max(2.0f * SourceLightRecord(_1806).y, 0.100000001490116119384765625f), float(_1929));
                        float3 _1961 = SourceLightRecord(_1797).xyz - _385;
                        float3 _1962 = -_1950;
                        float3 _1967 = lerp(_1961, _1962 * dot(_1961, _1962), (float(_1929 && (SourceLightRecord(_1806).z > 0.5f)) * _1930).xxx);
                        float _1968 = dot(_1967, _1967);
                        float _1969 = rsqrt(_1968);
                        float3 _1970 = _1967 * _1969;
                        float3 _2003;
                        float _2004;
                        if (_1928)
                        {
                            float3 _1974 = (_1950 * SourceLightRecord(_1800).z) * 0.5f;
                            float3 _1975 = _1967 - _1974;
                            float3 _1976 = _1967 + _1974;
                            float _1977 = length(_1975);
                            float _1978 = length(_1976);
                            float3 _1987 = normalize(cross(cross(_1950, _1970), _1950));
                            _2003 = _1987;
                            _2004 = ((1.0f / ((((_1977 * _1978) + dot(_1975, _1976)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_1987, _1975) / _1977) + (dot(_1987, _1976) / _1978)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1800).z * _1969, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _2003 = _1970;
                            _2004 = 1.0f;
                        }
                        float _2026;
                        if (_1956 < 0.0f)
                        {
                            float _2014 = _1968 * (SourceLightRecord(_1797).w * SourceLightRecord(_1797).w);
                            float _2017 = clamp(1.0f - (_2014 * _2014), 0.0f, 1.0f);
                            _2026 = lerp(1.0f / (_1968 + 1.0f), _2004, float(_1928)) * (_2017 * _2017);
                        }
                        else
                        {
                            float3 _2020 = _1967 * SourceLightRecord(_1797).w;
                            _2026 = _2004 * pow(1.0f - clamp(dot(_2020, _2020), 0.0f, 1.0f), _1956);
                        }
                        float _2031 = clamp((dot(_2003, _1962) - SourceLightRecord(_1800).z) * SourceLightRecord(_1800).w, 0.0f, 1.0f);
                        float _2035 = (_2026 * lerp(1.0f, _2031 * _2031, _1930)) * _1894;
                        float3 _2521;
                        do
                        {
                            float3 _2520;
                            [branch]
                            if (_2035 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_1929)
                                {
                                    _2521 = lerp(_1755, SourceLightRecord(_1794).xyz, (_2035 * SourceLightRecord(_1806).x).xxx);
                                    break;
                                }
                                float _2048 = dot(_392, _2003);
                                float _2049 = clamp(_2048, 0.0f, 1.0f);
                                float _2447;
                                if (_1913 != 0u)
                                {
                                    bool _2055 = _1924 || ((_1819 & 2u) != 0u);
                                    int _2105;
                                    if (_2055)
                                    {
                                        _2105 = int(SourceLightRecord(_1803).x);
                                    }
                                    else
                                    {
                                        uint _2062 = asuint(SourceLightRecord(_1800).w);
                                        uint _2063 = asuint(SourceLightRecord(_1803).x);
                                        float3 _2064 = _385 - SourceLightRecord(_1797).xyz;
                                        float3 _2065 = abs(_2064);
                                        float _2066 = _2065.x;
                                        float _2067 = _2065.y;
                                        float _2069 = _2065.z;
                                        int _2102;
                                        if ((_2066 > _2067) && (_2066 > _2069))
                                        {
                                            _2102 = int((_2064.x > 0.0f) ? (_2062 & 1023u) : ((_2062 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _2101;
                                            if (_2067 > _2069)
                                            {
                                                _2101 = int((_2064.y > 0.0f) ? ((_2062 >> 20u) & 1023u) : (_2063 & 1023u));
                                            }
                                            else
                                            {
                                                _2101 = int((_2064.z > 0.0f) ? ((_2063 >> 10u) & 1023u) : ((_2063 >> 20u) & 1023u));
                                            }
                                            _2102 = _2101;
                                        }
                                        _2105 = (_2102 == 1023) ? (-1) : _2102;
                                    }
                                    bool _2106 = _2105 >= 0;
                                    float _2446;
                                    if (_2106)
                                    {
                                        float3 _2110 = _385 - SourceLightRecord(_1797).xyz;
                                        uint _2120 = asuint(_33_m11.x) + (uint(_2105) * 96u);
                                        uint _2122 = (_2120 + 64u) >> 2u;
                                        uint _2125 = _2122 + 1u;
                                        uint _2128 = _2122 + 2u;
                                        uint _2131 = _2122 + 3u;
                                        float4 _2135 = asfloat(uint4(_37.Load<uint>(_2122 * 4 + 0), _37.Load<uint>(_2125 * 4 + 0), _37.Load<uint>(_2128 * 4 + 0), _37.Load<uint>(_2131 * 4 + 0)));
                                        uint _2143 = _2120 >> 2u;
                                        uint _2158 = (_2120 + 16u) >> 2u;
                                        uint _2173 = (_2120 + 32u) >> 2u;
                                        uint _2188 = (_2120 + 48u) >> 2u;
                                        float4 _2208 = mul(transpose(float4x4(asfloat(uint4(_37.Load<uint>(_2143 * 4 + 0), _37.Load<uint>((_2143 + 1u) * 4 + 0), _37.Load<uint>((_2143 + 2u) * 4 + 0), _37.Load<uint>((_2143 + 3u) * 4 + 0))), asfloat(uint4(_37.Load<uint>(_2158 * 4 + 0), _37.Load<uint>((_2158 + 1u) * 4 + 0), _37.Load<uint>((_2158 + 2u) * 4 + 0), _37.Load<uint>((_2158 + 3u) * 4 + 0))), asfloat(uint4(_37.Load<uint>(_2173 * 4 + 0), _37.Load<uint>((_2173 + 1u) * 4 + 0), _37.Load<uint>((_2173 + 2u) * 4 + 0), _37.Load<uint>((_2173 + 3u) * 4 + 0))), asfloat(uint4(_37.Load<uint>(_2188 * 4 + 0), _37.Load<uint>((_2188 + 1u) * 4 + 0), _37.Load<uint>((_2188 + 2u) * 4 + 0), _37.Load<uint>((_2188 + 3u) * 4 + 0))))), float4((_385 - ((_2110 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2110, _2110)))) * _2135.x)) + (_391 * (_2135.y * 5.0f)), 1.0f));
                                        float3 _2212 = _2208.xyz / _2208.w.xxx;
                                        uint _2214 = (_2120 + 80u) >> 2u;
                                        float4 _2227 = asfloat(uint4(_37.Load<uint>(_2214 * 4 + 0), _37.Load<uint>((_2214 + 1u) * 4 + 0), _37.Load<uint>((_2214 + 2u) * 4 + 0), _37.Load<uint>((_2214 + 3u) * 4 + 0)));
                                        float2 _2228 = _2212.xy;
                                        float2 _2230 = _2227.xy;
                                        float3 _2234 = _2212.xyz;
                                        bool3 _2235 = bool3(_2234.x <= 0.0f.xxx.x, _2234.y <= 0.0f.xxx.y, _2234.z <= 0.0f.xxx.z);
                                        bool3 _2236 = bool3(_2234.x >= 1.0f.xxx.x, _2234.y >= 1.0f.xxx.y, _2234.z >= 1.0f.xxx.z);
                                        float _2239 = _2212.z;
                                        float2 _2250 = ((_2228 * (_2227.zw - _2230)) + _2230).xy * _33_m10.zw;
                                        float2 _2252 = floor(_2250 + 0.5f.xx);
                                        float2 _2253 = _2250 - _2252;
                                        float _2254 = _2253.x;
                                        float _2255 = _2254 + 0.5f;
                                        float _2256 = _2255 * _2255;
                                        float _2259 = 1.0f - _2254;
                                        float _2260 = min(_2254, 0.0f);
                                        float _2263 = _2254 + 1.0f;
                                        float _2264 = max(_2254, 0.0f);
                                        float _2275 = _2253.y;
                                        float _2276 = _2275 + 0.5f;
                                        float _2277 = _2276 * _2276;
                                        float _2280 = 1.0f - _2275;
                                        float _2281 = min(_2275, 0.0f);
                                        float _2284 = _2275 + 1.0f;
                                        float _2285 = max(_2275, 0.0f);
                                        float3 _2297 = float3(0.1599999964237213134765625f * _2259, 0.1599999964237213134765625f * ((_2263 - (_2264 * _2264)) + 1.0f), _2256 * 0.07999999821186065673828125f);
                                        float3 _2298 = float3(0.1599999964237213134765625f * ((_2256 * 0.5f) - _2254), 0.1599999964237213134765625f * ((_2259 - (_2260 * _2260)) + 1.0f), 0.1599999964237213134765625f * _2263) + _2297;
                                        float3 _2300 = float3(0.1599999964237213134765625f * _2280, 0.1599999964237213134765625f * ((_2284 - (_2285 * _2285)) + 1.0f), _2277 * 0.07999999821186065673828125f);
                                        float3 _2301 = float3(0.1599999964237213134765625f * ((_2277 * 0.5f) - _2275), 0.1599999964237213134765625f * ((_2280 - (_2281 * _2281)) + 1.0f), 0.1599999964237213134765625f * _2284) + _2300;
                                        float3 _2307 = ((_2297 / _2298) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.xxx;
                                        float3 _2309 = ((_2300 / _2301) + float3(-2.5f, -0.5f, 1.5f)) * _33_m10.yyy;
                                        float2 _2311 = _2252 * _33_m10.xy;
                                        float _2312 = _2307.x;
                                        float _2313 = _2309.x;
                                        float _2316 = _2307.y;
                                        float _2319 = _2307.z;
                                        float _2322 = _2309.y;
                                        float _2329 = _2309.z;
                                        float _2336 = _2298.x;
                                        float _2337 = _2301.x;
                                        float _2339 = _2298.y;
                                        float _2341 = _2298.z;
                                        float _2343 = _2301.y;
                                        float _2347 = _2301.z;
                                        float _2405 = (((((((_2336 * _2337) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2312, _2313), _313).xy, _2239)) + ((_2339 * _2337) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2316, _2313), _313).xy, _2239))) + ((_2341 * _2337) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2319, _2313), _313).xy, _2239))) + ((_2336 * _2343) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2312, _2322), _313).xy, _2239))) + ((_2339 * _2343) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2316, _2322), _313).xy, _2239))) + ((_2341 * _2343) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2319, _2322), _313).xy, _2239))) + ((_2336 * _2347) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2312, _2329), _313).xy, _2239));
                                        float4 _2428 = asfloat(uint4(_37.Load<uint>(_2122 * 4 + 0), _37.Load<uint>(_2125 * 4 + 0), _37.Load<uint>(_2128 * 4 + 0), _37.Load<uint>(_2131 * 4 + 0)));
                                        float _2429 = _2428.w;
                                        float2 _2431 = min(_2228, 1.0f.xx - _2228);
                                        _2446 = _2106 ? lerp(1.0f, (any(bool3(_2235.x || _2236.x, _2235.y || _2236.y, _2235.z || _2236.z)) || ((asuint(_2239) & 2147483647u) > 2139095040u)) ? 1.0f : ((_2405 + ((_2339 * _2347) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2316, _2329), _313).xy, _2239))) + ((_2341 * _2347) * _35.SampleCmpLevelZero(_22, float3(_2311 + float2(_2319, _2329), _313).xy, _2239))), _2055 ? min(_2429, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_2428.z - _2208.w) * 0.25f, min(_2431.x, _2431.y)))) : _2429) : 1.0f;
                                    }
                                    else
                                    {
                                        _2446 = clamp(_2048 + 1.0f, 0.0f, 1.0f);
                                    }
                                    _2447 = _2446;
                                }
                                else
                                {
                                    _2447 = 1.0f;
                                }
                                float _2509;
                                float3 _2510;
                                float _2511;
                                float3 _2512;
                                float3 _2513;
                                [branch]
                                if (_1913 == 0u)
                                {
                                    float3 _2454 = SourceLightRecord(_1794).xyz * _2035;
                                    float3 _2467 = _1651.xyz;
                                    _2509 = _2035;
                                    _2510 = (SourceLightRecord(_1794).xyz * ((1.0f - SourceLightRecord(_1806).y) + ((1.0f / max(1.0f, max(max(_2454.x, _2454.y), _2454.z) * lerp(0.75f, 0.5f, 1.0f - _1537))) * SourceLightRecord(_1806).y))) * lerp(0.25f * SourceLightRecord(_1806).x, 1.0f, clamp(_2048 + 0.5f, 0.0f, 1.0f));
                                    _2511 = _2049;
                                    _2512 = _2467;
                                    _2513 = _2467;
                                }
                                else
                                {
                                    float _2505;
                                    float _2506;
                                    float3 _2507;
                                    float3 _2508;
                                    if (_1913 == 3u)
                                    {
                                        _2505 = _2035 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_1806).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_1806).x), _1706) * _2447);
                                        _2506 = clamp(dot(_392, -normalize(cross(_435, cross(_435, _2003)))), 0.0f, 1.0f);
                                        _2507 = lerp(0.5f.xxx, _916, SourceLightRecord(_1806).y.xxx);
                                        _2508 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _2492 = _1913 == 1u;
                                        float _2501;
                                        float3 _2502;
                                        if (_2492)
                                        {
                                            _2501 = clamp(clamp(_2048 + SourceLightRecord(_1806).x, -1.0f, 1.0f), 0.0f, 1.0f) * _2447;
                                            _2502 = _917 * SourceLightRecord(_1806).y;
                                        }
                                        else
                                        {
                                            _2501 = _2049;
                                            _2502 = 0.0f.xxx;
                                        }
                                        bool3 _2503 = _2492.xxx;
                                        _2505 = _2035;
                                        _2506 = _2501;
                                        _2507 = float3(_2503.x ? _916.x : 0.0f.xxx.x, _2503.y ? _916.y : 0.0f.xxx.y, _2503.z ? _916.z : 0.0f.xxx.z);
                                        _2508 = _2502;
                                    }
                                    _2509 = _2505;
                                    _2510 = SourceLightRecord(_1794).xyz;
                                    _2511 = _2506;
                                    _2512 = _2507;
                                    _2513 = _2508;
                                }
                                _2520 = _1755 + (((_2510 * _2509) * lerp(_2513, _2512, _2511.xxx)) * _1657);
                            }
                            else
                            {
                                _2520 = _1755;
                            }
                            _2521 = _2520;
                            break;
                        } while(false);
                        _2522 = _2521;
                        break;
                    } while(false);
                    _2523 = _2522;
                }
                else
                {
                    _2523 = _1755;
                }
                _2524 = _2523;
                break;
            } while(false);
            _1781 = _2524;
        }
    }
    float3 _2564;
    [branch]
    if (_49_m12 > 0.5f)
    {
        _2564 = lerp(lerp(0.5f.xxx, lerp(dot(_1754, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1754, _49_m14.xxx), _49_m15.xxx) * _49_m13, _49_m26.xyz, _49_m26.w.xxx) + ((_49_m27.xyz * smoothstep(1.0f - _49_m16, 1.0f, 1.0f - clamp(_1704, 0.0f, 1.0f))) * _49_m17);
    }
    else
    {
        _2564 = _1754;
    }
    float4 _2571 = float4(_2564 * _15_m20.y, _414);
    _2571.w = (_49_m8 == 1.0f) ? _414 : 1.0f;
    float4 _2964;
    [branch]
    if (_15_m94.w < 0.5f)
    {
        float3 _2580 = -_343;
        float _2597 = _385.y * _15_m46.w;
        float _2602 = max(0.00999999977648258209228515625f, _2597 + _15_m47.w);
        float3 _2616 = exp(_15_m45.xyz * ((-max(0.0f, (_344 * _15_m44.w) - _15_m43.w)) * (((1.0f - exp(-_2602)) / _2602) * exp(_2597 + _15_m48.w))));
        float _2619 = dot(_2580, _15_m44.xyz);
        float _2625 = _15_m45.w * _15_m45.w;
        float _2629 = (1.0f + _2625) - ((2.0f * _15_m45.w) * _2619);
        float3 _2956;
        float _2957;
        if (_15_m55.z > 0.0f)
        {
            uint3 _2678 = (uint3(int3(int(_425.x), int(_425.y), int(_15_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _2679 = _2678.y;
            uint _2680 = _2678.z;
            uint _2683 = _2678.x + (_2679 * _2680);
            uint _2685 = _2679 + (_2680 * _2683);
            uint _2687 = _2680 + (_2683 * _2685);
            uint _2689 = _2683 + (_2685 * _2687);
            float _2714 = dot(_2580, -_13_m0[2].xyz);
            float3 _2721 = _385 - _13_m11.xyz;
            float _2723 = (_15_m55.w * ((_2714 > 5.9604644775390625e-08f) ? (1.0f / _2714) : 0.0f)) * (1.0f / _344);
            float _2724 = _2721.y;
            float _2725 = _2723 * _2724;
            float _2727 = _13_m11.y + _2725;
            float _2728 = _2724 - _2725;
            float _2730 = (1.0f - _2723) * _344;
            float _2744 = max(-127.0f, _15_m49.z * _2728);
            float _2768 = max(-127.0f, _15_m52.x * _2728);
            float _2779 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_2727 - _15_m49.x)))) * ((abs(_2744) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2744)) / _2744) : (0.693147182464599609375f - (0.2402265071868896484375f * _2744)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_2727 - _15_m52.z)))) * ((abs(_2768) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2768)) / _2768) : (0.693147182464599609375f - (0.2402265071868896484375f * _2768))));
            float _2801 = clamp((_344 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2804 = clamp((max(clamp(exp2(-(_2779 * _2730)), 0.0f, 1.0f), _15_m51.w) + clamp((_344 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2801, 0.0f, 1.0f);
            float4 _2844 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _52.SampleLevel(_20, float3((_1729 + ((((float3(uint3(_2689, _2685 + (_2687 * _2689), _316) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _15_m59.w).xy) * _15_m57.xy, (log2((_325 * _15_m56.x) + _15_m56.y) * _15_m56.z) / _15_m55.z), 0.0f), clamp((_325 - _15_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _2956 = _2844.xyz + (((_15_m51.xyz * (1.0f - _2804)) + (((_15_m54.xyz * pow(clamp(dot(_343, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2779 * max(_2730 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2801))) * _2844.w);
            _2957 = _2844.w * _2804;
        }
        else
        {
            float3 _2850 = _385 - _13_m11.xyz;
            float _2852 = _2850.y;
            float _2866 = max(-127.0f, _15_m49.z * _2852);
            float _2890 = max(-127.0f, _15_m52.x * _2852);
            float _2901 = ((_15_m49.y * exp2(-max(-127.0f, _15_m49.z * (_13_m11.y - _15_m49.x)))) * ((abs(_2866) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2866)) / _2866) : (0.693147182464599609375f - (0.2402265071868896484375f * _2866)))) + ((_15_m52.y * exp2(-max(-127.0f, _15_m52.x * (_13_m11.y - _15_m52.z)))) * ((abs(_2890) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2890)) / _2890) : (0.693147182464599609375f - (0.2402265071868896484375f * _2890))));
            float _2923 = clamp((_344 * _15_m50.w) + _15_m50.z, 0.0f, 1.0f);
            float _2926 = clamp((max(clamp(exp2(-(_2901 * _344)), 0.0f, 1.0f), _15_m51.w) + clamp((_344 * _15_m50.y) + _15_m50.x, 0.0f, 1.0f)) + _2923, 0.0f, 1.0f);
            _2956 = (_15_m51.xyz * (1.0f - _2926)) + (((_15_m54.xyz * pow(clamp(dot(_343, _15_m53.xyz), 0.0f, 1.0f), _15_m54.w)) * (1.0f - clamp(exp2(-(_2901 * max(_344 - _15_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2923));
            _2957 = _2926;
        }
        float3 _2962 = (_2571.xyz * (_2616 * _2957)) + ((((clamp(((_15_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2619 * _2619)))) + _15_m48.xyz) + (_15_m47.xyz * ((1.0f - _2625) / max((12.56637096405029296875f * _2629) * sqrt(_2629), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2616)) * _2957) + _2956);
        _2964 = float4(_2962.x, _2962.y, _2962.z, _2571.w);
    }
    else
    {
        _2964 = _2571;
    }
    _10 = _2964;
    _11 = _955;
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
