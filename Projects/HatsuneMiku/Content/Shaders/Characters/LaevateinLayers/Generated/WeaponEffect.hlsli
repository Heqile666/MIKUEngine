#define _24 SourceSceneTexture(3u)
#define _29 TextureBinding0_48
#define _30 SourceSceneTexture(7u)
#define _15 linearMipPointClamp
#define _16 linearMipPointWrap
#define _17 shadowGreaterClamp
struct _12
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

static float _170;

// Captured constant buffer _7_8 (1312 bytes).
#define _8_m0 (SourceWorldToView())
#define _8_m1 (SourceViewToWorld())
#define _8_m2 (SourceViewToClip())
#define _8_m3 (SourceClipToView())
#define _8_m4 (SourceWorldToClip(true))
#define _8_m5 (SourceRelativeToClip(true))
#define _8_m6 (SourceClipToWorld(true))
#define _8_m7 (SourceWorldToClip(false))
#define _8_m8 (SourceRelativeToClip(false))
#define _8_m9 (SourceClipToWorld(false))
static const float4x4 _8_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define _8_m11 (float4(SourceCameraPosition(), 0))
#define _8_m12 (SourceWorldToClip(false))
static const float4x4 _8_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _8_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 _8_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _8_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 _8_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 _8_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 _8_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 _8_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 _8_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer _9_10 (3328 bytes).
#define _10_m0 (GetViewUniforms().viewportSize)
#define _10_m1 (GetViewUniforms().viewportSize)
#define _10_m2 (SourceLinearDepthParameters())
#define _10_m3 (SourceNearFarParameters())
#define _10_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define _10_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 _10_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define _10_m8 (_10_m8_Value())
#define _10_m9 (GetViewUniforms().temporalJitter)
static const float4 _10_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 _10_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 _10_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 _10_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 _10_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 _10_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float _10_m16 = asfloat(0xbf800000u);
static const float _10_m17 = asfloat(0x3f000000u);
static const float _10_m18 = asfloat(0x00000000u);
static const uint _10_m19 = 0x00001592u;
float4 _10_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define _10_m20 (_10_m20_Value())
static const int4 _10_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 _10_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _10_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _10_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 _10_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 _10_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 _10_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 _10_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 _10_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 _10_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 _10_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 _10_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _10_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _10_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 _10_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 _10_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 _10_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 _10_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _10_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _10_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 _10_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 _10_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 _10_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _10_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _10_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _10_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _10_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _10_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _10_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 _10_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _10_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 _10_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _10_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 _10_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 _10_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define _10_m87 SourceMainLightRadiance()
static const float4 _10_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _10_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _10_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _10_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 _10_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define _10_m93 SourceMainLightDirection()
static const float4 _10_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _10_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _10_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _10_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 _10_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 _10_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 _10_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float _10_m104 = asfloat(0x00000000u);
static const float _10_m105 = asfloat(0x00000000u);
static const float _10_m106 = asfloat(0x00000000u);
static const float _10_m107 = asfloat(0x00000000u);
static const float4 _10_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 _10_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 _10_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 _10_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _10_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _10_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _10_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 _10_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 _10_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _10_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _10_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 _10_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _10_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 _10_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 _10_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 _10_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _10_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 _10_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 _10_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 _10_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 _10_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 _10_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer _11_13 (65536 bytes).
static const _12 _13_m0_Element0 = {float4x4(asfloat(0x3f7bb854u), asfloat(0x00000000u), asfloat(0xbe3a7675u), asfloat(0xc395f76au), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x43960419u), asfloat(0x3e3a7675u), asfloat(0x00000000u), asfloat(0x3f7bb854u), asfloat(0xc3960660u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xffffffffu), asfloat(0x3f800000u)), float4x4(asfloat(0x3f7bb854u), asfloat(0x00000000u), asfloat(0xbe3a7675u), asfloat(0xc395f76au), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x43960419u), asfloat(0x3e3a7675u), asfloat(0x00000000u), asfloat(0x3f7bb854u), asfloat(0xc3960660u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};

// Captured constant buffer _19_20 (32864 bytes).
#define _20_m0 (-SourcePhysicalMainLightDirection())
#define _20_m1 (SourcePhysicalMainLightColor())
#define _20_m2 (SourcePhysicalMainLightRadiance())
#define _20_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _20_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _20_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _21_22 (6320 bytes).
static const float4x4 _22_m0[5] = {
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
static const float4 _22_m1_Element0 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _22_m1_Element1 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _22_m1_Element2 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _22_m1_Element3 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _22_m3[4] = {
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
static const float4 _22_m4 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));
static const float4 _22_m5 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _22_m6 = float4(asfloat(0x3f800000u), asfloat(0x40000000u), asfloat(0x39e38e39u), asfloat(0x45c80000u));
static const float4 _22_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _22_m8 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _22_m10 = float4(asfloat(0x392aaaabu), asfloat(0x39800000u), asfloat(0x45c00000u), asfloat(0x45800000u));
static const float4 _22_m11 = float4(asfloat(0x000d27b0u), asfloat(0x000e8fb0u), asfloat(0x00000000u), asfloat(0x00000000u));





static const float4 _22_m17 = float4(asfloat(0x39800000u), asfloat(0x3a000000u), asfloat(0x45800000u), asfloat(0x45000000u));
static const float4 _22_m18 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40a00000u), asfloat(0x00000000u));

static const float4x4 _22_m20 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4x4 _22_m21 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _22_m22 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _22_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
#define _22_m24 (SourceShadowAtlasSize())
static const float4 _22_m25[128] = {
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

// Captured constant buffer _27_28 (128 bytes).
static const float4 _28_m0 = float4(asfloat(0x409d41ddu), asfloat(0x40956445u), asfloat(0xc09d41ddu), asfloat(0xc0956445u));
static const float4 _28_m1 = float4(asfloat(0x418b5d98u), asfloat(0x4118e06bu), asfloat(0xc18b5d98u), asfloat(0xc118e06bu));
static const float4 _28_m2 = float4(asfloat(0x3f800000u), asfloat(0x3ea16095u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _28_m3 = float4(asfloat(0x3e5b57c6u), asfloat(0x00000000u), asfloat(0x44f00000u), asfloat(0x44870000u));
static const float4 _28_m4 = float4(asfloat(0x3f4ccccdu), asfloat(0x40a00000u), asfloat(0x3a088889u), asfloat(0x3a72b9d6u));
static const uint4 _28_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);
static const float4 _28_m6 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _28_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

// Captured constant buffer _31_32 (64 bytes).
static const float _32_m0 = asfloat(0x3f800000u);
static const float _32_m1 = asfloat(0x3fa0e560u);
static const float _32_m2 = asfloat(0x40090625u);
static const float _32_m3 = asfloat(0x00000000u);
static const float _32_m4 = asfloat(0x3f800000u);
static const float _32_m5 = asfloat(0x00000000u);
static const float _32_m6 = asfloat(0x00000000u);
static const float _32_m7 = asfloat(0x00000000u);
static const float4 _32_m8 = float4(asfloat(0x3ee3ff2cu), asfloat(0x3ee3ff2cu), asfloat(0x3ee3ff2cu), asfloat(0x3f800000u));
static const float4 _32_m9 = float4(asfloat(0x3d50636fu), asfloat(0x3d50636fu), asfloat(0x3d50636fu), asfloat(0x3f800000u));




Texture2D<float4> _23 : register(t8, space0);

Texture2D<float4> _25 : register(t7, space0);
Texture2D<float4> _26 : register(t10, space0);



static float4 gl_FragCoord;
static float3 _3;
static float3 _4;
static float4 _6;

struct SPIRV_Cross_Input
{
    float3 _3 : TEXCOORD0;
    float3 _4 : TEXCOORD1;
    float4 gl_FragCoord : SV_Position;
};

struct SPIRV_Cross_Output
{
    float4 _6 : SV_Target0;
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
    uint _183 = asuint(_13_m0_Element0._m2.z);
    float _185;
    _185 = 1.0f;
    float _186;
    for (int _188 = 0; float(_188) < min(_22_m18.z, 15.0f); _185 = _186, _188++)
    {
        float _427;
        if ((_183 & asuint(SourcePrimaryShadowBias(_188).w)) != 0u)
        {
            float _209 = 1.0f - clamp(dot(_4, SourcePrimaryShadowDirection(_188).xyz), 0.0f, 0.89999997615814208984375f);
            float4 _226 = mul(SourcePrimaryShadowTransform(_188), float4((_3 - (SourcePrimaryShadowDirection(_188).xyz * (_209 * SourcePrimaryShadowBias(_188).x))) + (_4 * (_209 * SourcePrimaryShadowBias(_188).y)), 1.0f));
            float _228 = max(_226.z, 0.00999999977648258209228515625f);
            float4 _229 = _226;
            _229.z = _228;
            bool3 _231 = bool3(_229.xyz.x <= 0.0f.xxx.x, _229.xyz.y <= 0.0f.xxx.y, _229.xyz.z <= 0.0f.xxx.z);
            bool3 _232 = bool3(_229.xyz.x >= 1.0f.xxx.x, _229.xyz.y >= 1.0f.xxx.y, _229.xyz.z >= 1.0f.xxx.z);
            if (any(bool3(_231.x || _232.x, _231.y || _232.y, _231.z || _232.z)) || ((asuint(_228) & 2147483647u) > 2139095040u))
            {
                _186 = _185;
                continue;
            }
            float2 _254 = (SourcePrimaryShadowRect(_188).xy + (_229.xy * SourcePrimaryShadowRect(_188).zw)).xy * _22_m17.zw;
            float2 _256 = floor(_254 + 0.5f.xx);
            float2 _257 = _254 - _256;
            float _258 = _257.x;
            float _259 = _258 + 0.5f;
            float _260 = _259 * _259;
            float _263 = 1.0f - _258;
            float _264 = min(_258, 0.0f);
            float _267 = _258 + 1.0f;
            float _268 = max(_258, 0.0f);
            float _279 = _257.y;
            float _280 = _279 + 0.5f;
            float _281 = _280 * _280;
            float _284 = 1.0f - _279;
            float _285 = min(_279, 0.0f);
            float _288 = _279 + 1.0f;
            float _289 = max(_279, 0.0f);
            float3 _301 = float3(0.1599999964237213134765625f * _263, 0.1599999964237213134765625f * ((_267 - (_268 * _268)) + 1.0f), _260 * 0.07999999821186065673828125f);
            float3 _302 = float3(0.1599999964237213134765625f * ((_260 * 0.5f) - _258), 0.1599999964237213134765625f * ((_263 - (_264 * _264)) + 1.0f), 0.1599999964237213134765625f * _267) + _301;
            float3 _304 = float3(0.1599999964237213134765625f * _284, 0.1599999964237213134765625f * ((_288 - (_289 * _289)) + 1.0f), _281 * 0.07999999821186065673828125f);
            float3 _305 = float3(0.1599999964237213134765625f * ((_281 * 0.5f) - _279), 0.1599999964237213134765625f * ((_284 - (_285 * _285)) + 1.0f), 0.1599999964237213134765625f * _288) + _304;
            float3 _311 = ((_301 / _302) + float3(-2.5f, -0.5f, 1.5f)) * _22_m17.xxx;
            float3 _313 = ((_304 / _305) + float3(-2.5f, -0.5f, 1.5f)) * _22_m17.yyy;
            float2 _315 = _256 * _22_m17.xy;
            float _316 = _311.x;
            float _317 = _313.x;
            float _320 = _311.y;
            float _323 = _311.z;
            float _326 = _313.y;
            float _333 = _313.z;
            float _340 = _302.x;
            float _341 = _305.x;
            float _343 = _302.y;
            float _345 = _302.z;
            float _347 = _305.y;
            float _351 = _305.z;
            float _409 = (((((((_340 * _341) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_316, _317), _170).xy, _228)) + ((_343 * _341) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_320, _317), _170).xy, _228))) + ((_345 * _341) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_323, _317), _170).xy, _228))) + ((_340 * _347) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_316, _326), _170).xy, _228))) + ((_343 * _347) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_320, _326), _170).xy, _228))) + ((_345 * _347) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_323, _326), _170).xy, _228))) + ((_340 * _351) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_316, _333), _170).xy, _228));
            _427 = min(_185, (_409 + ((_343 * _351) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_320, _333), _170).xy, _228))) + ((_345 * _351) * _24.SampleCmpLevelZero(_17, float3(_315 + float2(_323, _333), _170).xy, _228)));
        }
        else
        {
            _427 = _185;
        }
        _186 = _427;
    }
    float2 _933;
    do
    {
        if (_22_m7.w >= 0.9900000095367431640625f)
        {
            _933 = float2(_22_m7.z, 1.0f);
            break;
        }
        int _440 = int(_22_m7.x);
        bool3 _442 = (_440 == 2).xxx;
        float3 _450 = _3 - float3(_442.x ? _22_m1_Element0.xyz.x : _8_m11.xyz.x, _442.y ? _22_m1_Element0.xyz.y : _8_m11.xyz.y, _442.z ? _22_m1_Element0.xyz.z : _8_m11.xyz.z);
        float _461 = max(clamp((_22_m6.w - dot(_450, _450)) * _22_m6.z, 0.0f, 1.0f), _22_m8.x);
        float _650;
        bool _651;
        if (_461 > 0.0f)
        {
            float _648;
            bool _649;
            if (_440 > 0)
            {
                float3 _468 = _3 - _22_m1_Element0.xyz;
                float3 _472 = _3 - _22_m1_Element1.xyz;
                float3 _476 = _3 - _22_m1_Element2.xyz;
                float3 _480 = _3 - _22_m1_Element3.xyz;
                float4 _485 = float4(dot(_468, _468), dot(_472, _472), dot(_476, _476), dot(_480, _480));
                float4 _494 = float4(_22_m1_Element0.w, _22_m1_Element1.w, _22_m1_Element2.w, _22_m1_Element3.w);
                float4 _496 = float4(bool4(_485.x < _494.x, _485.y < _494.y, _485.z < _494.z, _485.w < _494.w));
                float3 _500 = clamp(_496.yzw - _496.xyz, 0.0f.xxx, 1.0f.xxx);
                float _507 = max(clamp(4.0f - dot(float4(_496.x, _500.x, _500.y, _500.z), float4(4.0f, 3.0f, 2.0f, 1.0f)), 0.0f, 3.0f), _22_m6.y);
                float4 _515 = mul(_22_m0[uint(_507)], float4(_3, 1.0f));
                float _518 = _515.z;
                float4 _519 = float4(_515.xy, _518, _507);
                float3 _520 = _519.xyz;
                bool3 _521 = bool3(_520.x <= 0.0f.xxx.x, _520.y <= 0.0f.xxx.y, _520.z <= 0.0f.xxx.z);
                bool3 _522 = bool3(_520.x >= 1.0f.xxx.x, _520.y >= 1.0f.xxx.y, _520.z >= 1.0f.xxx.z);
                bool _528 = any(bool3(_521.x || _522.x, _521.y || _522.y, _521.z || _522.z)) || ((asuint(_518) & 2147483647u) > 2139095040u);
                int _529 = int(_507);
                float2 _546 = float4(_22_m3[_529].xy + (_519.xy * _22_m3[_529].zw), _518, _507).xy * _22_m4.zw;
                float2 _548 = floor(_546 + 0.5f.xx);
                float2 _549 = _546 - _548;
                float _550 = _549.x;
                float _551 = _550 + 0.5f;
                float _553 = (_551 * _551) * 0.5f;
                float _556 = min(_550, 0.0f);
                float _560 = max(_550, 0.0f);
                float4 _564 = float4(_553 - _550, (1.0f - _550) - (_556 * _556), (_550 + 1.0f) - (_560 * _560), _553) * 0.44444000720977783203125f;
                float _565 = _549.y;
                float _566 = _565 + 0.5f;
                float _568 = (_566 * _566) * 0.5f;
                float _571 = min(_565, 0.0f);
                float _575 = max(_565, 0.0f);
                float4 _579 = float4(_568 - _565, (1.0f - _565) - (_571 * _571), (_565 + 1.0f) - (_575 * _575), _568) * 0.44444000720977783203125f;
                float2 _581 = _564.yw;
                float2 _582 = _564.xz + _581;
                float2 _584 = _579.yw;
                float2 _585 = _579.xz + _584;
                float2 _591 = ((_581 / _582) + float2(-1.5f, 0.5f)) * _22_m4.xx;
                float2 _593 = ((_584 / _585) + float2(-1.5f, 0.5f)) * _22_m4.yy;
                float2 _595 = _548 * _22_m4.xy;
                float _596 = _591.x;
                float _597 = _593.x;
                float _600 = _591.y;
                float _603 = _593.y;
                float _608 = _582.x;
                float _609 = _585.x;
                float _611 = _582.y;
                float _613 = _585.y;
                _648 = _528 ? 1.0f : (((((_608 * _609) * _23.SampleCmpLevelZero(_17, float3(_595 + float2(_596, _597), _170).xy, _518)) + ((_611 * _609) * _23.SampleCmpLevelZero(_17, float3(_595 + float2(_600, _597), _170).xy, _518))) + ((_608 * _613) * _23.SampleCmpLevelZero(_17, float3(_595 + float2(_596, _603), _170).xy, _518))) + ((_611 * _613) * _23.SampleCmpLevelZero(_17, float3(_595 + float2(_600, _603), _170).xy, _518)));
                _649 = _528;
            }
            else
            {
                _648 = 1.0f;
                _649 = false;
            }
            _650 = _648;
            _651 = _649;
        }
        else
        {
            _650 = 1.0f;
            _651 = false;
        }
        float _851;
        float _852;
        if ((_461 < 1.0f) || (_22_m8.x > 0.5f))
        {
            float _662 = 1.0f - clamp(dot(_4, _20_m0.xyz), 0.0f, 0.89999997615814208984375f);
            float4 _679 = float4((_3 - (_20_m0.xyz * (_662 * _22_m22.x))) + (_4 * (_662 * _22_m22.y)), 1.0f);
            float4 _680 = mul(_22_m21, _679);
            float2 _681 = _680.xy;
            float _849;
            if (all(bool2(_681.x > 0.0f.xx.x, _681.y > 0.0f.xx.y)) && all(bool2(_681.x < 1.0f.xx.x, _681.y < 1.0f.xx.y)))
            {
                uint _700 = clamp(uint((floor(_680.y * _22_m23.z) + _680.x) * _22_m23.y), 0u, 127u);
                uint _704 = asuint(_22_m25[_700].x);
                float2 _705 = spvUnpackHalf2x16(_704);
                float _706 = _705.x;
                float _848;
                if (_706 >= 0.0f)
                {
                    float4x4 _715 = _22_m20;
                    _715[0].w = _22_m25[_700].y;
                    _715[1].w = _22_m25[_700].z;
                    _715[2].w = _22_m25[_700].w;
                    float4 _722 = mul(_715, _679);
                    float3 _723 = _722.xyz;
                    float _847;
                    if (all(bool3(_723.x > 0.0f.xxx.x, _723.y > 0.0f.xxx.y, _723.z > 0.0f.xxx.z)) && all(bool3(_723.x < 1.0f.xxx.x, _723.y < 1.0f.xxx.y, _723.z < 1.0f.xxx.z)))
                    {
                        float _740 = _722.z;
                        float2 _746 = float4((_722.xy * _22_m22.zw) + float2(_706, spvUnpackHalf2x16(_704 >> 16u).x), _740, 1.0f).xy * _22_m24.zw;
                        float2 _748 = floor(_746 + 0.5f.xx);
                        float2 _749 = _746 - _748;
                        float _751 = _749.x + 0.5f;
                        float _753 = (_751 * _751) * 0.5f;
                        float _756 = min(_749.x, 0.0f);
                        float _760 = max(_749.x, 0.0f);
                        float4 _764 = float4(_753 - _749.x, (1.0f - _749.x) - (_756 * _756), (_749.x + 1.0f) - (_760 * _760), _753) * 0.44444000720977783203125f;
                        float _766 = _749.y + 0.5f;
                        float _768 = (_766 * _766) * 0.5f;
                        float _771 = min(_749.y, 0.0f);
                        float _775 = max(_749.y, 0.0f);
                        float4 _779 = float4(_768 - _749.y, (1.0f - _749.y) - (_771 * _771), (_749.y + 1.0f) - (_775 * _775), _768) * 0.44444000720977783203125f;
                        float2 _781 = _764.yw;
                        float2 _782 = _764.xz + _781;
                        float2 _784 = _779.yw;
                        float2 _785 = _779.xz + _784;
                        float2 _791 = ((_781 / _782) + float2(-1.5f, 0.5f)) * _22_m24.xx;
                        float2 _793 = ((_784 / _785) + float2(-1.5f, 0.5f)) * _22_m24.yy;
                        float2 _795 = _748 * _22_m24.xy;
                        float _796 = _791.x;
                        float _797 = _793.x;
                        float _800 = _791.y;
                        float _803 = _793.y;
                        float _808 = _782.x;
                        float _809 = _785.x;
                        float _811 = _782.y;
                        float _813 = _785.y;
                        _847 = ((((_808 * _809) * _26.SampleCmpLevelZero(_17, float3(_795 + float2(_796, _797), _170).xy, _740)) + ((_811 * _809) * _26.SampleCmpLevelZero(_17, float3(_795 + float2(_800, _797), _170).xy, _740))) + ((_808 * _813) * _26.SampleCmpLevelZero(_17, float3(_795 + float2(_796, _803), _170).xy, _740))) + ((_811 * _813) * _26.SampleCmpLevelZero(_17, float3(_795 + float2(_800, _803), _170).xy, _740));
                    }
                    else
                    {
                        _847 = 1.0f;
                    }
                    _848 = _847;
                }
                else
                {
                    _848 = 1.0f;
                }
                _849 = _848;
            }
            else
            {
                _849 = 1.0f;
            }
            _851 = _651 ? _849 : _650;
            _852 = _849;
        }
        else
        {
            _851 = _650;
            _852 = 1.0f;
        }
        float _855 = lerp(lerp(_852, _851, _461), min(_852, _851), _22_m8.x);
        float _928;
        if (_855 > 0.001000000047497451305389404296875f)
        {
            float3 _890 = _3 - _10_m65.xyz;
            float2 _895 = (_890 + (_10_m68.xyz * _890.y)).xz * _10_m66.z;
            float2 _896 = _10_m67.xy * _10_m77.w;
            float3 _903 = _3 - _10_m69.xyz;
            float2 _911 = _10_m69.w.xx;
            float4 _918 = _25.SampleLevel(_16, lerp(_895 * _10_m67.w, (_903 + (_10_m68.xyz * _903.y)).xz * _10_m70.x, _911) + lerp(_896, _10_m70.yz * _10_m77.w, _911), 0.0f);
            _928 = _855 * lerp(1.0f, lerp(_25.SampleLevel(_16, _895 + _896, 0.0f).x, lerp(_918.x, _918.y, _10_m69.w), smoothstep(_10_m66.x, _10_m66.y, length(_890.xz))), _10_m67.z);
        }
        else
        {
            _928 = _855;
        }
        _933 = float2(lerp(_928, _22_m7.z, _22_m7.w), _928);
        break;
    } while(false);
    float _951 = clamp(0.949999988079071044921875f - min(lerp(lerp(1.0f, _185, _22_m6.x), 1.0f, _32_m3), lerp(lerp(1.0f, _933.x, _22_m6.x), 1.0f, _32_m4)), 0.0f, 1.0f) * _32_m8.w;
    float _971;
    if (_32_m0 > 0.5f)
    {
        _971 = _951 * smoothstep(_32_m1 + _32_m2, _32_m1, distance(_3, float3(_13_m0_Element0._m0[0].w, _13_m0_Element0._m0[1].w, _13_m0_Element0._m0[2].w)));
    }
    else
    {
        _971 = _951;
    }
    float4 _984 = _30.SampleLevel(_15, gl_FragCoord.xy * _10_m0.zw, 0.0f);
    float4 _985 = abs(_984);
    float4 _1080;
    [branch]
    if (any(bool4(_985.x > 9.9999997473787516355514526367188e-05f.xxxx.x, _985.y > 9.9999997473787516355514526367188e-05f.xxxx.y, _985.z > 9.9999997473787516355514526367188e-05f.xxxx.z, _985.w > 9.9999997473787516355514526367188e-05f.xxxx.w)))
    {
        float _991 = length(_984.yzw);
        uint _993;
        float _996;
        _993 = 0u;
        _996 = 1.0f;
        for (float _998 = _991; _998 > 4.599999904632568359375f; )
        {
            _993++;
            _996 *= 0.5f;
            _998 *= 0.5f;
            continue;
        }
        float4 _1002 = _984 * _996;
        float4 _1007 = float4(0.0f, _1002.yzw);
        float2 _1029 = (_29.SampleLevel(_15, float2(((((length(_1007) * _28_m3.x) + _28_m3.y) * 255.0f) + 0.5f) * 0.00390625f, 0.5f), 0.0f).xy * _28_m2.xy) + _28_m2.zw;
        float4 _1043;
        _1043 = float4(_1029.x * 3.5449078083038330078125f, _1007.yzw * _1029.y) * exp(_1002.x * 0.282094776630401611328125f);
        for (uint _1046 = 0u; _1046 < _993; )
        {
            _1043 = mul(float4x4(_1043, float4(_1043.yx, 0.0f, 0.0f), float4(_1043.z, 0.0f, _1043.x, 0.0f), float4(_1043.w, 0.0f, 0.0f, _1043.x)) * 0.282094776630401611328125f, _1043);
            _1046++;
            continue;
        }
        float4 _1068 = mul(float4x4(_1043, float4(_1043.yx, 0.0f, 0.0f), float4(_1043.z, 0.0f, _1043.x, 0.0f), float4(_1043.w, 0.0f, 0.0f, _1043.x)) * 0.282094776630401611328125f, float4(1.1283791065216064453125f, -0.0f, 0.0f, -0.0f));
        _1080 = float4(_1068.x * 0.886226952075958251953125f, _1068.w * (-1.02332675457000732421875f), _1068.y * (-1.02332675457000732421875f), _1068.z * 1.02332675457000732421875f).yzwx * 1.0f;
    }
    else
    {
        _1080 = float4(0.0f, 0.0f, 0.0f, 1.0f);
    }
    float3 _1092 = lerp(lerp(1.0f.xxx, _32_m8.xyz, _971.xxx).xyz, _32_m9.xyz, 1.0f.xxx - clamp(dot(max(0.0f, dot(_1080, float4(0.0f, 1.0f, 0.0f, 1.0f))).xxx, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.0f, 1.0f).xxx);
    _6 = float4(_1092.x, _1092.y, _1092.z, 1.0f.xxxx.w);
}


float4 EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);

    gl_FragCoord = input.position;
    gl_FragCoord.y = GetViewUniforms().viewportSize.y * 1 - gl_FragCoord.y;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    _3 = input.custom[0].xyz;
    _4 = input.custom[1].xyz;
    frag_main();
    return _6;
}
