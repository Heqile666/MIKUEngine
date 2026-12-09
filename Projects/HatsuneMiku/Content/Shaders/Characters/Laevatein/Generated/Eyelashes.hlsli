#define _30 DataBinding0_17
#define _39 DataBinding0_53
#define _37 SourceSceneTexture(8u)
#define _50 TextureBinding1_2
#define _51 TextureBinding1_1
#define _52 TextureBinding0_41
#define _53 TextureBinding1_3
#define _54 TextureBinding0_29
#define _23 linearMipPointClamp
#define _24 linearMipPointWrap
#define _25 shadowGreaterClamp
struct _20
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

static float _341;
static float3 _342;
static float _345;
static uint _346;

static const int2 _318[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _319[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

// Captured constant buffer _15_16 (1312 bytes).
#define _16_m0 (SourceWorldToView())
#define _16_m1 (SourceViewToWorld())
#define _16_m2 (SourceViewToClip())
#define _16_m3 (SourceClipToView())
#define _16_m4 (SourceWorldToClip(true))
#define _16_m5 (SourceRelativeToClip(true))
#define _16_m6 (SourceClipToWorld(true))
#define _16_m7 (SourceWorldToClip(false))
#define _16_m8 (SourceRelativeToClip(false))
#define _16_m9 (SourceClipToWorld(false))
static const float4x4 _16_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define _16_m11 (float4(SourceCameraPosition(), 0))
#define _16_m12 (SourceWorldToClip(false))
static const float4x4 _16_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _16_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 _16_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _16_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 _16_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 _16_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 _16_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 _16_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 _16_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer _17_18 (3328 bytes).
#define _18_m0 (GetViewUniforms().viewportSize)
#define _18_m1 (GetViewUniforms().viewportSize)
#define _18_m2 (SourceLinearDepthParameters())
#define _18_m3 (SourceNearFarParameters())
#define _18_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define _18_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 _18_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define _18_m8 (_18_m8_Value())
#define _18_m9 (GetViewUniforms().temporalJitter)
static const float4 _18_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 _18_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 _18_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 _18_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 _18_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 _18_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float _18_m16 = asfloat(0xbf800000u);
static const float _18_m17 = asfloat(0x3f000000u);
static const float _18_m18 = asfloat(0x00000000u);
static const uint _18_m19 = 0x00001592u;
float4 _18_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define _18_m20 (_18_m20_Value())
static const int4 _18_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 _18_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _18_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _18_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 _18_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 _18_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 _18_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 _18_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 _18_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 _18_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 _18_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 _18_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _18_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _18_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 _18_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 _18_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 _18_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 _18_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _18_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _18_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 _18_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 _18_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 _18_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _18_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _18_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _18_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _18_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _18_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _18_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 _18_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _18_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 _18_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _18_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 _18_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 _18_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define _18_m87 SourceMainLightRadiance()
static const float4 _18_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _18_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _18_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _18_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 _18_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define _18_m93 SourceMainLightDirection()
static const float4 _18_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _18_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _18_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _18_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 _18_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 _18_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 _18_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float _18_m104 = asfloat(0x00000000u);
static const float _18_m105 = asfloat(0x00000000u);
static const float _18_m106 = asfloat(0x00000000u);
static const float _18_m107 = asfloat(0x00000000u);
static const float4 _18_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 _18_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 _18_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 _18_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _18_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _18_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _18_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 _18_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 _18_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _18_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _18_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 _18_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _18_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 _18_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 _18_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 _18_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _18_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 _18_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 _18_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 _18_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 _18_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 _18_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer _19_21 (65536 bytes).
static const _20 _21_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000010u)), float4(asfloat(0x0007fa23u), asfloat(0x0007f477u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000007u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



// Captured constant buffer _31_32 (32864 bytes).
#define _32_m0 (-SourcePhysicalMainLightDirection())
#define _32_m1 (SourcePhysicalMainLightColor())
#define _32_m2 (SourcePhysicalMainLightRadiance())
#define _32_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _32_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _32_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _33_34 (64 bytes).
static const int _34_m0 = asint(0x0000000au);
static const int _34_m1 = asint(0x00001fe0u);
static const int _34_m2 = asint(0x00000000u);
static const int _34_m3 = asint(0x0000ff00u);
static const int _34_m4 = asint(0x00000001u);
static const int _34_m5 = asint(0x00000f00u);
static const int _34_m6 = asint(0x00000870u);
static const int _34_m7 = asint(0x00000000u);
static const float _34_m8 = asfloat(0x42000000u);
static const float _34_m9 = asfloat(0x42f00000u);
static const float _34_m10 = asfloat(0x42880000u);
static const float _34_m11 = asfloat(0x45000000u);
static const float _34_m12 = asfloat(0x3dcccccdu);
static const float _34_m13 = asfloat(0x42480000u);
static const float _34_m14 = asfloat(0x3f800000u);
static const float _34_m15 = asfloat(0x3f800000u);

// Captured constant buffer _35_36 (6320 bytes).




static const float4 _36_m4 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));
static const float4 _36_m5 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _36_m6 = float4(asfloat(0x3f800000u), asfloat(0x40000000u), asfloat(0x39e38e39u), asfloat(0x45c80000u));
static const float4 _36_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _36_m8 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _36_m10 = float4(asfloat(0x392aaaabu), asfloat(0x39800000u), asfloat(0x45c00000u), asfloat(0x45800000u));
static const float4 _36_m11 = float4(asfloat(0x000d27b0u), asfloat(0x000e8fb0u), asfloat(0x00000000u), asfloat(0x00000000u));





static const float4 _36_m17 = float4(asfloat(0x39800000u), asfloat(0x3a000000u), asfloat(0x45800000u), asfloat(0x45000000u));
static const float4 _36_m18 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40a00000u), asfloat(0x00000000u));

static const float4x4 _36_m20 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4x4 _36_m21 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _36_m22 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _36_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _36_m24 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));



// Captured constant buffer _48_49 (336 bytes).
static const float _49_m0 = asfloat(0x00000000u);
static const float _49_m1 = asfloat(0x00000000u);
static const float _49_m2 = asfloat(0x00000000u);
static const float _49_m3 = asfloat(0x00000000u);
static const float _49_m4 = asfloat(0x00000000u);
static const float _49_m5 = asfloat(0x00000000u);
static const float _49_m6 = asfloat(0x00000000u);
static const float _49_m7 = asfloat(0x00000000u);
static const float _49_m8 = asfloat(0x00000000u);
static const float _49_m9 = asfloat(0x00000000u);
static const float _49_m10 = asfloat(0x00000000u);
static const float _49_m11 = asfloat(0x00000000u);
static const float _49_m12 = asfloat(0x00000000u);
static const float _49_m13 = asfloat(0x3f800000u);
static const float _49_m14 = asfloat(0x3f800000u);
static const float _49_m15 = asfloat(0x3f800000u);
static const float _49_m16 = asfloat(0x3eb33333u);
static const float _49_m17 = asfloat(0x40800000u);
static const float _49_m18 = asfloat(0x00000000u);
static const float _49_m19 = asfloat(0x00000000u);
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
static const float4 _49_m34 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m35 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m36 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m37 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _49_m38 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _49_m39 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _49_m40 = asfloat(0x00000000u);
static const float _49_m41 = asfloat(0x00000000u);
static const float _49_m42 = asfloat(0x00000000u);
static const float _49_m43 = asfloat(0x00000000u);
static const float _49_m44 = asfloat(0x00000000u);
static const float _49_m45 = asfloat(0x00000000u);
static const float _49_m46 = asfloat(0x00000000u);
static const float _49_m47 = asfloat(0x00000000u);

// Captured constant buffer _55_56 (2560 bytes).
static const float4 _56_m0[32] = {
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
static const float4x4 _56_m1[32] = {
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





Texture2D<float4> _40 : register(t22, space0);
Texture3D<float4> _42 : register(t37, space0);
Texture3D<float4> _43 : register(t34, space0);
Texture3D<float4> _44 : register(t36, space0);
Texture3D<float4> _45 : register(t33, space0);
Texture3D<float4> _46 : register(t35, space0);
Texture3D<float4> _47 : register(t32, space0);





Texture3D<float4> _59 : register(t38, space0);

static float4 gl_FragCoord;
static bool gl_FrontFacing;
static float2 _3;
static float3 _4;
static float3 _5;
static float3 _6;
static float3 _7;
static float3 _8;
static float3 _9;
static uint _11;
static float4 _13;
static float4 _14;

struct SPIRV_Cross_Input
{
    float2 _3 : TEXCOORD0;
    float3 _4 : TEXCOORD1;
    float3 _5 : TEXCOORD2;
    float3 _6 : TEXCOORD4;
    float3 _7 : TEXCOORD5;
    float3 _8 : TEXCOORD6;
    float3 _9 : TEXCOORD7;
    nointerpolation uint _11 : TEXCOORD8;
    float4 gl_FragCoord : SV_Position;
    bool gl_FrontFacing : SV_IsFrontFace;
};

struct SPIRV_Cross_Output
{
    float4 _13 : SV_Target0;
    float4 _14 : SV_Target1;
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
    float _360 = 1.0f / gl_FragCoord.w;
    float3 _375 = lerp(-_4, float3(_16_m0[2u].x, _16_m0[2u].y, _16_m0[2u].z), _18_m4.w.xxx);
    float _376 = dot(_375, _375);
    float _378 = rsqrt(max(_376, 9.9999999392252902907785028219223e-09f));
    float3 _379 = _375 * _378;
    float _380 = _376 * _378;
    uint _383 = asuint(_21_m0_Element0._m2.x);
    bool _388 = (asuint(_21_m0_Element0._m1.w) & 16u) != 0u;
    float4 _405;
    float4 _406;
    float4 _407;
    if (_388)
    {
        _405 = _30.Load<float4>((_383 + 2u) * 16 + 0);
        _406 = _30.Load<float4>((_383 + 1u) * 16 + 0);
        _407 = _30.Load<float4>(_383 * 16 + 0);
    }
    else
    {
        _405 = _21_m0_Element0._m0[2];
        _406 = _21_m0_Element0._m0[1];
        _407 = _21_m0_Element0._m0[0];
    }
    float4 _413 = _53.SampleBias(_24, _3, _18_m16);
    float3 _418 = _413.xyz * _49_m24.xyz;
    float _424 = _413.w * _49_m24.w;
    float3 _428 = _4 + _16_m11.xyz;
    float3 _432 = _428 - float3(_407.w, _345, _405.w);
    _432.y = 6.103515625e-05f;
    float3 _435 = normalize(_432);
    float3 _436 = _418 * 12.9200000762939453125f;
    float3 _440 = (pow(abs(_418), 0.4166666567325592041015625f.xxx) * 1.05499994754791259765625f) - 0.054999999701976776123046875f.xxx;
    bool3 _441 = bool3(_418.x <= 0.003130800090730190277099609375f.xxx.x, _418.y <= 0.003130800090730190277099609375f.xxx.y, _418.z <= 0.003130800090730190277099609375f.xxx.z);
    float3 _443 = clamp(float3(_441.x ? _436.x : _440.x, _441.y ? _436.y : _440.y, _441.z ? _436.z : _440.z), 0.0f.xxx, 1.0f.xxx);
    float _447 = _443.z * 31.0f;
    float _448 = floor(_447);
    float2 _452 = ((_443.xy * 31.0f) * float2(0.0009765625f, 0.03125f)) + float2(0.00048828125f, 0.015625f);
    float3 _453 = float3(_452.x, _452.y, _443.z);
    _453.x = _452.x + (_448 * 0.03125f);
    float3 _468 = lerp(_51.SampleLevel(_23, _453.xy, 0.0f).xyz, _51.SampleLevel(_23, _453.xy + float2(0.03125f, 0.0f), 0.0f).xyz, (_447 - _448).xxx);
    float3 _474 = normalize(_5) * (gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _49_m5)));
    uint2 _476 = uint2(gl_FragCoord.xy);
    float3 _486 = mul(float3x3(_16_m1[0].xyz, _16_m1[1].xyz, _16_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float4 _500 = float4(_345, _345, _345, float((asuint((_18_m92.x > 0.5f) ? _18_m92.y : _21_m0_Element0._m7.x) >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _501 = _500.w;
    float _509 = lerp(_18_m22.x, 1.0f, _18_m94.w) * _18_m20.x;
    float _511 = _474.z;
    float3 _513 = normalize(float3(_474.x, 6.103515625e-05f, _511));
    float4 _1008;
    float3 _1009;
    float3 _1010;
    float _1011;
    if (_18_m83.y < 0.5f)
    {
        float3 _528 = _428 - (_18_m108.xyz + (_486 * (-_18_m110.w)));
        float _543 = max(min(max((max(abs(_528.x), abs(_528.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_528.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _845;
        float4 _846;
        float4 _847;
        float _848;
        float _849;
        if ((_18_m108.w != 0.0f) && (_543 < 1.0f))
        {
            float3 _556 = _428 - (_18_m108.xyz + (_486 * (-_18_m110.y)));
            float _570 = max(clamp((max(abs(_556.x), abs(_556.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_556.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _646;
            float4 _647;
            float4 _648;
            float4 _649;
            if (_570 < 1.0f)
            {
                float3 _579 = ((_428 * 2.0f) + 0.5f.xxx) * _18_m109.xyz;
                float3 _581 = _579 - floor(_579);
                float4 _585 = _42.SampleLevel(_24, _581, 0.0f);
                float _586 = 1.0f - _570;
                float _590 = _18_m109.y * 0.5f;
                float _595 = _581.x;
                float _596 = clamp(_581.y, _590, 1.0f - _590) * 0.3333333432674407958984375f;
                float _597 = _581.z;
                float4 _600 = _43.SampleLevel(_23, float3(_595, _596, _597), 0.0f);
                float _616 = _585.x;
                float _626 = _585.y;
                float _636 = _585.z;
                _646 = _543 + (_600.w * _586);
                _647 = float4(((_43.SampleLevel(_23, float3(_595, _596 + 0.666666686534881591796875f, _597), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _636, _636) * _586;
                _648 = float4(((_43.SampleLevel(_23, float3(_595, _596 + 0.3333333432674407958984375f, _597), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _626, _626) * _586;
                _649 = float4(((_600.xyz * 4.0f) - 2.0f.xxx) * _616, _616) * _586;
            }
            else
            {
                _646 = _543;
                _647 = 0.0f.xxxx;
                _648 = 0.0f.xxxx;
                _649 = 0.0f.xxxx;
            }
            float3 _655 = _428 - (_18_m108.xyz + (_486 * (-_18_m110.z)));
            float _669 = max(clamp((max(abs(_655.x), abs(_655.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_655.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _749;
            float4 _750;
            float4 _751;
            float4 _752;
            if (_669 < 1.0f)
            {
                float3 _678 = ((_428 * 0.5f) + 0.5f.xxx) * _18_m109.xyz;
                float3 _680 = _678 - floor(_678);
                float4 _684 = _44.SampleLevel(_24, _680, 0.0f);
                float _686 = _570 * (1.0f - _669);
                float _690 = _18_m109.y * 0.5f;
                float _695 = _680.x;
                float _696 = clamp(_680.y, _690, 1.0f - _690) * 0.3333333432674407958984375f;
                float _697 = _680.z;
                float4 _700 = _45.SampleLevel(_23, float3(_695, _696, _697), 0.0f);
                float _716 = _684.x;
                float _727 = _684.y;
                float _738 = _684.z;
                _749 = _646 + (_700.w * _686);
                _750 = _647 + (float4(((_45.SampleLevel(_23, float3(_695, _696 + 0.666666686534881591796875f, _697), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _738, _738) * _686);
                _751 = _648 + (float4(((_45.SampleLevel(_23, float3(_695, _696 + 0.3333333432674407958984375f, _697), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _727, _727) * _686);
                _752 = _649 + (float4(((_700.xyz * 4.0f) - 2.0f.xxx) * _716, _716) * _686);
            }
            else
            {
                _749 = _646;
                _750 = _647;
                _751 = _648;
                _752 = _649;
            }
            float4 _835;
            float4 _836;
            float4 _837;
            float _838;
            if (_669 > 0.0f)
            {
                float3 _761 = ((_428 * 0.125f) + 0.5f.xxx) * _18_m109.xyz;
                float3 _764 = _18_m109.xyz * 0.5f;
                float3 _766 = clamp(_761 - floor(_761), _764, 1.0f.xxx - _764);
                float4 _770 = _46.SampleLevel(_24, _766, 0.0f);
                float _772 = _669 * (1.0f - _543);
                float _776 = _18_m109.y * 0.5f;
                float _781 = _766.x;
                float _782 = clamp(_766.y, _776, 1.0f - _776) * 0.3333333432674407958984375f;
                float _783 = _766.z;
                float4 _786 = _47.SampleLevel(_23, float3(_781, _782, _783), 0.0f);
                float _802 = _770.x;
                float _813 = _770.y;
                float _824 = _770.z;
                _835 = _750 + (float4(((_47.SampleLevel(_23, float3(_781, _782 + 0.666666686534881591796875f, _783), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _824, _824) * _772);
                _836 = _751 + (float4(((_47.SampleLevel(_23, float3(_781, _782 + 0.3333333432674407958984375f, _783), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _813, _813) * _772);
                _837 = _752 + (float4(((_786.xyz * 4.0f) - 2.0f.xxx) * _802, _802) * _772);
                _838 = _749 + (_786.w * _772);
            }
            else
            {
                _835 = _750;
                _836 = _751;
                _837 = _752;
                _838 = _749;
            }
            float _841 = clamp((_838 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _845 = _835;
            _846 = _836;
            _847 = _837;
            _848 = _841 - _543;
            _849 = (_841 + _543) * 0.5f;
        }
        else
        {
            _845 = 0.0f.xxxx;
            _846 = 0.0f.xxxx;
            _847 = 0.0f.xxxx;
            _848 = 0.0f;
            _849 = 1.0f;
        }
        float4 _869 = _847 + float4(_18_m111.x * _849, (_18_m111.y * _849) + ((_18_m111.w * _848) * 0.5f), _18_m111.z * _849, (_18_m111.w * _849) + ((_18_m111.y * _848) * 0.375f));
        float4 _889 = _846 + float4(_18_m112.x * _849, (_18_m112.y * _849) + ((_18_m112.w * _848) * 0.5f), _18_m112.z * _849, (_18_m112.w * _849) + ((_18_m112.y * _848) * 0.375f));
        float4 _909 = _845 + float4(_18_m113.x * _849, (_18_m113.y * _849) + ((_18_m113.w * _848) * 0.5f), _18_m113.z * _849, (_18_m113.w * _849) + ((_18_m113.y * _848) * 0.375f));
        float4 _913 = float4(_513, 1.0f);
        float3 _919 = max(float3(dot(_869, _913), dot(_889, _913), dot(_909, _913)), 0.0f.xxx) * _509;
        float3 _927 = ((_869.xyz * 0.2125999927520751953125f) + (_889.xyz * 0.715200006961822509765625f)) + (_909.xyz * 0.072200000286102294921875f);
        float3 _931 = _927 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_927, _927)));
        float _933 = abs(_931.y);
        float3 _934 = _931;
        _934.y = _933;
        float4 _935 = float4(_934.x, _934.y, _934.z, 0.0f.xxxx.w);
        _935.w = 1.0f;
        float4 _939 = float4(_931.x, _933, _931.z, 1.0f);
        float3 _944 = max(float3(dot(_869, _939), dot(_889, _939), dot(_909, _939)), 0.0f.xxx);
        float _952 = _919.z;
        float _953 = _919.y;
        float4 _958 = lerp(float4(_952, _953, -1.0f, 0.666666686534881591796875f), float4(_953, _952, 0.0f, -0.3333333432674407958984375f), step(_952, _953).xxxx);
        float _959 = _919.x;
        float _960 = _958.x;
        float4 _968 = lerp(float4(_960, _958.yw, _959), float4(_959, _958.yz, _960), step(_960, _959).xxxx);
        float _969 = _968.x;
        float _970 = _968.w;
        float _971 = _968.y;
        float _973 = _969 - min(_970, _971);
        float _983 = frac(abs(_968.z + ((_970 - _971) / ((6.0f * _973) + 9.9999997473787516355514526367188e-05f))));
        float _990 = min(_973 / (_969 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_983 - 0.5f))) * clamp(_969, 0.0f, 1.0f));
        float _992 = 2.0f / (2.0f - _990);
        _1008 = _935;
        _1009 = _919;
        _1010 = lerp(1.0f.xxx, clamp(abs((frac(float3(_983, _990, _992).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _990.xxx) * _992;
        _1011 = max(max(max(_944.x, _944.y), _944.z), 0.0f) * _509;
    }
    else
    {
        _1008 = 0.0f.xxxx;
        _1009 = 1.0f.xxx;
        _1010 = _18_m84.xyz;
        _1011 = _509;
    }
    float3 _1135;
    float3 _1136;
    float3 _1137;
    float _1138;
    [branch]
    if ((_501 - _49_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _1033 = _388.xxx;
        float3 _1035 = _9.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1036 = float3(_1033.x ? _1035.x : _9.x, _1033.y ? _1035.y : _9.y, _1033.z ? _1035.z : _9.z);
        float3 _1039 = _1036 * _18_m92.z;
        float3 _1043 = abs(float3(_1033.x ? _8.xzy.x : _8.x, _1033.y ? _8.xzy.y : _8.y, _1033.z ? _8.xzy.z : _8.z)) - 0.20000000298023223876953125f.xxx;
        float3 _1046 = max((_1043 * _1043) * _1043, 6.103515625e-05f.xxx);
        float3 _1049 = _1046 / dot(_1046, 1.0f.xxx).xxx;
        float _1079 = clamp(_501 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _1036.y) * clamp(_501 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _1081 = _1079 * (2.0f - _1079);
        float _1086 = smoothstep(2.0f - _1081, 2.349999904632568359375f - _1081, 0.0f) * float(gl_FrontFacing);
        float3 _1088 = _1086.xxx;
        float2 _1094 = ((((_52.SampleBias(_24, _1039.xz, _18_m16) * _1049.y) + (_52.SampleBias(_24, _1039.xy, _18_m16) * _1049.z)) + (_52.SampleBias(_24, _1039.zy, _18_m16) * _1049.x)).xy * 2.0f) - 1.0f.xx;
        float3 _1095 = float3(_1094.x, _1094.y, _342.z);
        float2 _1096 = _1094.xy;
        _1095.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1096, _1096), 0.0f, 1.0f)));
        float2 _1104 = _1095.xy * 2.0f;
        float3 _1106 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_1104.x, _1104.y, _1095.z), _1088);
        float3 _1110 = _1106 * rsqrt(max(6.103515625e-05f, dot(_1106, _1106)));
        float _1111 = _474.y;
        float _1114 = step(0.00999999977648258209228515625f, 1.0f - (_1111 * _1111));
        float _1117 = lerp(_511, _1111, _1114);
        float3 _1124 = (float3(0.0f, _1114, 1.0f - _1114) - (_474 * _1117)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_1117 * _1117)));
        _1135 = ((cross(_1124, _474) * _1110.x) + (_1124 * _1110.y)) + (_474 * _1110.z);
        _1136 = lerp(_468 * 1.0f, 0.3079999983310699462890625f.xxx, _1088);
        _1137 = lerp(_418 * 1.0f, 0.87999999523162841796875f.xxx, _1088);
        _1138 = lerp(_49_m2, 0.0f, _1086);
    }
    else
    {
        _1135 = _474;
        _1136 = _468;
        _1137 = _418;
        _1138 = _49_m2;
    }
    float _1140 = 0.959999978542327880859375f - (_1138 * 0.959999978542327880859375f);
    float3 _1141 = _1137 * _1140;
    float3 _1142 = _1136 * _1140;
    float2 _1155 = (_6.xy / max(_6.z, 9.9999999392252902907785028219223e-09f).xx) - (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx);
    _1155.y = -_1155.y;
    float2 _1168 = ((sqrt(sqrt(abs(_1155 * 0.5f))) * float2(int2(sign(_1155)))) * 0.5f) + 0.5f.xx;
    float4 _1169 = float4(_1168.x, _1168.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _1169.z = 1.0f;
    _1169.w = 0.4000000059604644775390625f;
    float3 _1182 = lerp(-_32_m0.xyz, _18_m93.xyz, _18_m83.w.xxx);
    float3 _1186 = normalize(float3(_1182.x, 6.103515625e-05f, _1182.z));
    float3 _1196 = lerp(_32_m3.xyz, _18_m87.xyz, _18_m94.y.xxx);
    float3 _1202 = _1196 * lerp(_32_m3.w, _18_m87.w, _18_m94.w);
    float3x3 _1207 = float3x3(_407.xyz, _406.xyz, _405.xyz);
    float3 _1208 = mul(_1182, _1207);
    float3 _1213 = (_1208 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1208, _1208)))).xyz;
    _1213.y = 0.0f;
    float3 _1215 = mul(_1207, _1213);
    int _1223 = int(_476.x);
    int _1224 = int(_476.y);
    float _1235 = lerp(lerp(1.0f, _40.Load(int3(int3(_1223, _1224, 0).xy, 0)).x, _36_m6.x), 1.0f, _18_m83.z);
    float3 _1243 = _1142 * _18_m82.z;
    float3 _1244 = _1243 * 0.64999997615814208984375f;
    float _1248 = dot(_1141, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float4 _1264 = _50.SampleLevel(_23, float2((clamp(dot(_1135, (_1215 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1215, _1215)))).xyz) + (_18_m93.w * _18_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1265 = _1264.w;
    float _1267 = _1264.x;
    float _1268 = _1264.y;
    float _1269 = _1264.z;
    float _1274 = max(max(_1267, _1268), _1269) - min(min(_1267, _1268), _1269);
    float4 _1282 = _50.SampleLevel(_23, float2((dot(_1135, _486) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1283 = _1282.w;
    float _1288 = min(1.0f, 1.0f);
    float _1289 = min(_1288, _1265);
    float3 _1293 = ((clamp(dot(_513, _18_m88.xyz) + _18_m89.x, 0.0f, 1.0f) * _18_m89.y) + _18_m89.z).xxx * lerp(_1010, 1.0f.xxx, (_18_m83.y * _1289).xxx);
    float3 _1295 = _1289.xxx;
    float3 _1318 = _1235.xxx;
    float3 _1320 = lerp(lerp(lerp(dot(_1244, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1244, 1.2000000476837158203125f.xxx), _1243, clamp(_1283 + _1265, 0.0f, 1.0f).xxx), _1141, _1295);
    float3 _1326 = _1320 * ((1.0f - _1274).xxx + (_1264.xyz * _1274));
    float3 _1335 = lerp(lerp(_1243, lerp(_1248.xxx, _1141, 1.2000000476837158203125f.xxx), _1283.xxx), _1326 * clamp(dot(_1320, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1326, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1318);
    float4 _1339 = float4(_1335, _1235);
    float _1345 = (1.0f - _49_m6) + (_424 * _49_m6);
    float3 _1346 = (lerp((_1293 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1011), 1.5f), clamp(_1011, 1.25f, 1.75f), _18_m83.x)) * _18_m82.w, (lerp(dot(_1202, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1202, _1295) + ((_1293 * clamp(_1011, 0.0f, 1.5f)) * ((1.0f - _18_m94.y).xxx + (_1196 * _18_m94.y)))) * _18_m82.y, _1318) * _1335) * _1345;
    float _1347 = dot(_1346, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1350 = clamp(_1347 - 0.5f, 0.0f, 0.5f);
    float _1355 = dot(_1186, _1135);
    float _1366 = dot(_379, _1135);
    float _1372 = 1.0f - _1235;
    float2 _1399 = float2(_476);
    float2 _1401 = floor(_1399 * 0.03125f);
    int _1409 = int((_1401.x + (_1401.y * _34_m9)) * 8.0f);
    float _1416 = floor(_360 - (_18_m3.y * _34_m15));
    float _1420 = clamp(_1416, 0.0f, _34_m11 - 1.0f);
    int _1422 = int(_1420 * 8.0f);
    float3 _1424;
    _1424 = lerp(_1347.xxx, _1346, ((_1350 * _1350) + 1.0f).xxx) + ((((((lerp(_1009 * (1.0f / max(max(max(_1009.x, _1009.y), _1009.z) * 0.5f, 1.0f)), _1202, _1318) * clamp(lerp(dot(_1008.xyz, _1135) * _1008.w, ((-_1355) * ((_1355 * 0.5f) - 1.0f)) + 0.5f, _1235), 0.0f, 1.0f)) * ((_1372 + (clamp(-dot(_1186.xz, normalize(_486.xz)), 0.0f, 1.0f) * _1235)) * (1.0f - _18_m94.x))) * smoothstep(0.60000002384185791015625f, 0.800000011920928955078125f, 1.0f - abs(_1366))) * _1288) * (_1372 + (smoothstep(0.100000001490116119384765625f, 0.039999999105930328369140625f, _1248) * _1235))) * max(0.1500000059604644775390625f.xxx, _1141));
    float3 _1425;
    [loop]
    for (int _1427 = 0; _1427 < int(SourceLightWordCount()); _1424 = _1425, _1427++)
    {
        uint _1448 = SourceLightMask(uint(_1427));
        uint _1449 = uint(_1427);
        _1425 = _1424;
        uint _1454;
        float3 _1451;
        [loop]
        for (uint _1453 = _1448; _1453 != 0u; _1425 = _1451, _1453 = _1454)
        {
            uint _1458 = firstbitlow(_1453);
            _1454 = _1453 ^ (1u << (_1458 & 31u));
            int _1464 = int((32u * _1449) + _1458) * 8;
            int _1467 = _1464 + 1;
            int _1470 = _1464 + 2;
            int _1473 = _1464 + 3;
            int _1476 = _1464 + 4;
            int _1479 = _1464 + 5;
            int _1482 = _1464 + 6;
            int _1485 = _1464 + 7;
            uint _1489 = uint(SourceLightRecord(_1479).w);
            float _1564;
            if ((_1489 & 1u) == 1u)
            {
                uint _1495 = asuint(SourceLightRecord(_1479).x);
                uint _1502 = asuint(SourceLightRecord(_1479).y);
                uint _1509 = asuint(SourceLightRecord(_1479).z);
                uint _1516 = asuint(SourceLightRecord(_1482).x);
                uint _1523 = asuint(SourceLightRecord(_1482).y);
                uint _1530 = asuint(SourceLightRecord(_1482).z);
                float3 _1549 = abs(mul(float4(_428 - SourceLightRecord(_1467).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1495).x, spvUnpackHalf2x16(_1509).x, spvUnpackHalf2x16(_1523).x, 0.0f), float4(spvUnpackHalf2x16(_1495 >> 16u).x, spvUnpackHalf2x16(_1509 >> 16u).x, spvUnpackHalf2x16(_1523 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1502).x, spvUnpackHalf2x16(_1516).x, spvUnpackHalf2x16(_1530).x, 0.0f), float4(spvUnpackHalf2x16(_1502 >> 16u).x, spvUnpackHalf2x16(_1516 >> 16u).x, spvUnpackHalf2x16(_1530 >> 16u).x, 0.0f))).xyz);
                float _1556 = SourceLightRecord(_1485).x * 0.5f;
                float _1562 = 1.0f - clamp((max(max(_1549.x, _1549.y), _1549.z) - (_1556 + 0.5f)) / (0.5f - _1556), 0.0f, 1.0f);
                _1564 = _1562 * _1562;
            }
            else
            {
                _1564 = 1.0f;
            }
            if (false || (_1564 < 0.001000000047497451305389404296875f))
            {
                _1451 = _1425;
                continue;
            }
            float3 _2303;
            do
            {
                uint _1572 = uint(SourceLightRecord(_1464).w);
                [branch]
                if (_1572 >= 4u)
                {
                    _2303 = _1425;
                    break;
                }
                float3 _2302;
                if (SourceLightRecord(_1464).w < 1.5f)
                {
                    float3 _2301;
                    do
                    {
                        uint _1583 = asuint(SourceLightRecord(_1473).w);
                        if ((_1583 == 16u) || ((SourceLightRecord(_1473).z + _18_m94.z) < 0.5f))
                        {
                            _2301 = _1425;
                            break;
                        }
                        bool _1594 = (_1572 & 1u) == 0u;
                        bool _1598 = (!_1594) && (SourceLightRecord(_1470).z > 0.0f);
                        bool _1599 = _1583 == 4u;
                        float _1600 = float(_1594);
                        float _1608 = (0.5f + (0.5f * SourceLightRecord(_1470).y)) - abs(SourceLightRecord(_1470).x);
                        float _1609 = SourceLightRecord(_1470).y - _1608;
                        float _1616 = abs(max((1.0f - abs(_1608)) - abs(_1609), 0.00048828125f));
                        float3 _1620 = normalize(float3(_1608, _1609, (SourceLightRecord(_1470).x >= 0.0f) ? _1616 : (-_1616)));
                        float _1626 = lerp(SourceLightRecord(_1482).w, max(2.0f * SourceLightRecord(_1476).y, 0.100000001490116119384765625f), float(_1599));
                        float3 _1631 = SourceLightRecord(_1467).xyz - _428;
                        float3 _1632 = -_1620;
                        float3 _1637 = lerp(_1631, _1632 * dot(_1631, _1632), (float(_1599 && (SourceLightRecord(_1476).z > 0.5f)) * _1600).xxx);
                        float _1638 = dot(_1637, _1637);
                        float _1639 = rsqrt(_1638);
                        float3 _1640 = _1637 * _1639;
                        float3 _1673;
                        float _1674;
                        if (_1598)
                        {
                            float3 _1644 = (_1620 * SourceLightRecord(_1470).z) * 0.5f;
                            float3 _1645 = _1637 - _1644;
                            float3 _1646 = _1637 + _1644;
                            float _1647 = length(_1645);
                            float _1648 = length(_1646);
                            float3 _1657 = normalize(cross(cross(_1620, _1640), _1620));
                            _1673 = _1657;
                            _1674 = ((1.0f / ((((_1647 * _1648) + dot(_1645, _1646)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_1657, _1645) / _1647) + (dot(_1657, _1646) / _1648)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1470).z * _1639, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _1673 = _1640;
                            _1674 = 1.0f;
                        }
                        float _1696;
                        if (_1626 < 0.0f)
                        {
                            float _1684 = _1638 * (SourceLightRecord(_1467).w * SourceLightRecord(_1467).w);
                            float _1687 = clamp(1.0f - (_1684 * _1684), 0.0f, 1.0f);
                            _1696 = lerp(1.0f / (_1638 + 1.0f), _1674, float(_1598)) * (_1687 * _1687);
                        }
                        else
                        {
                            float3 _1690 = _1637 * SourceLightRecord(_1467).w;
                            _1696 = _1674 * pow(1.0f - clamp(dot(_1690, _1690), 0.0f, 1.0f), _1626);
                        }
                        float _1701 = clamp((dot(_1673, _1632) - SourceLightRecord(_1470).z) * SourceLightRecord(_1470).w, 0.0f, 1.0f);
                        float _1704 = _1696 * lerp(1.0f, _1701 * _1701, _1600);
                        int _1706 = int(SourceLightRecord(_1485).w);
                        float _1811;
                        if ((!_1598) && (_1706 >= 0))
                        {
                            uint _1712 = uint(_1706);
                            float2 _1804;
                            [branch]
                            if (_1600 != 0.0f)
                            {
                                float4 _1725 = mul(_56_m1[_1712], float4(_428, 1.0f));
                                _1804 = _56_m0[_1712].xy + (clamp(_1725.xy / _1725.w.xx, 0.0f.xx, 1.0f.xx) * _56_m0[_1712].zw);
                            }
                            else
                            {
                                float3 _1745 = mul(float4(-_1637, 0.0f), _56_m1[_1712]).xyz;
                                float3 _350 = _1745;
                                float3 _349 = _1745;
                                float3 _348 = abs(_1745);
                                uint _1754 = uint(int(_348.y > _348.x));
                                uint _1760 = (_348.z > _348[_1754]) ? 2u : _1754;
                                uint _1766 = (_1760 * 2u) + uint(_349[_1760] < 0.0f);
                                float _1770 = abs(_350[_1766 / 2u]);
                                float _1790 = 0.5f - (0.000244140625f / _56_m0[_1712].w);
                                _1804 = _56_m0[_1712].xy + (clamp(float2((float(_1766) + ((((_350[uint(_318[_1766].x)] * _319[_1766].x) / _1770) * _1790) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_350[uint(_318[_1766].y)] * _319[_1766].y) / _1770) * _1790)), 0.0f.xx, 1.0f.xx) * _56_m0[_1712].zw);
                            }
                            _1811 = _1704 * _54.SampleLevel(_23, _1804, 0.0f).x;
                        }
                        else
                        {
                            _1811 = _1704;
                        }
                        float _1812 = _1811 * _1564;
                        float3 _2300;
                        do
                        {
                            float3 _2299;
                            [branch]
                            if (_1812 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_1599)
                                {
                                    _2300 = lerp(_1425, SourceLightRecord(_1464).xyz, (_1812 * (SourceLightRecord(_1476).x * ((1.0f - SourceLightRecord(_1476).w) + (smoothstep(-0.5f, 0.5f, dot(_474, _1673)) * SourceLightRecord(_1476).w)))).xxx);
                                    break;
                                }
                                float _1832 = dot(_1135, _1673);
                                float _1833 = clamp(_1832, 0.0f, 1.0f);
                                float _2232;
                                if (_1583 != 0u)
                                {
                                    bool _1839 = _1594 || ((_1489 & 2u) != 0u);
                                    int _1889;
                                    if (_1839)
                                    {
                                        _1889 = int(SourceLightRecord(_1473).x);
                                    }
                                    else
                                    {
                                        uint _1846 = asuint(SourceLightRecord(_1470).w);
                                        uint _1847 = asuint(SourceLightRecord(_1473).x);
                                        float3 _1848 = _428 - SourceLightRecord(_1467).xyz;
                                        float3 _1849 = abs(_1848);
                                        float _1850 = _1849.x;
                                        float _1851 = _1849.y;
                                        float _1853 = _1849.z;
                                        int _1886;
                                        if ((_1850 > _1851) && (_1850 > _1853))
                                        {
                                            _1886 = int((_1848.x > 0.0f) ? (_1846 & 1023u) : ((_1846 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _1885;
                                            if (_1851 > _1853)
                                            {
                                                _1885 = int((_1848.y > 0.0f) ? ((_1846 >> 20u) & 1023u) : (_1847 & 1023u));
                                            }
                                            else
                                            {
                                                _1885 = int((_1848.z > 0.0f) ? ((_1847 >> 10u) & 1023u) : ((_1847 >> 20u) & 1023u));
                                            }
                                            _1886 = _1885;
                                        }
                                        _1889 = (_1886 == 1023) ? (-1) : _1886;
                                    }
                                    bool _1890 = _1889 >= 0;
                                    float _2231;
                                    if (_1890)
                                    {
                                        float3 _1894 = _428 - SourceLightRecord(_1467).xyz;
                                        uint _1904 = asuint(_36_m11.x) + (uint(_1889) * 96u);
                                        uint _1906 = (_1904 + 64u) >> 2u;
                                        uint _1909 = _1906 + 1u;
                                        uint _1912 = _1906 + 2u;
                                        uint _1915 = _1906 + 3u;
                                        float4 _1919 = asfloat(uint4(_39.Load<uint>(_1906 * 4 + 0), _39.Load<uint>(_1909 * 4 + 0), _39.Load<uint>(_1912 * 4 + 0), _39.Load<uint>(_1915 * 4 + 0)));
                                        uint _1927 = _1904 >> 2u;
                                        uint _1942 = (_1904 + 16u) >> 2u;
                                        uint _1957 = (_1904 + 32u) >> 2u;
                                        uint _1972 = (_1904 + 48u) >> 2u;
                                        float4 _1992 = mul(transpose(float4x4(asfloat(uint4(_39.Load<uint>(_1927 * 4 + 0), _39.Load<uint>((_1927 + 1u) * 4 + 0), _39.Load<uint>((_1927 + 2u) * 4 + 0), _39.Load<uint>((_1927 + 3u) * 4 + 0))), asfloat(uint4(_39.Load<uint>(_1942 * 4 + 0), _39.Load<uint>((_1942 + 1u) * 4 + 0), _39.Load<uint>((_1942 + 2u) * 4 + 0), _39.Load<uint>((_1942 + 3u) * 4 + 0))), asfloat(uint4(_39.Load<uint>(_1957 * 4 + 0), _39.Load<uint>((_1957 + 1u) * 4 + 0), _39.Load<uint>((_1957 + 2u) * 4 + 0), _39.Load<uint>((_1957 + 3u) * 4 + 0))), asfloat(uint4(_39.Load<uint>(_1972 * 4 + 0), _39.Load<uint>((_1972 + 1u) * 4 + 0), _39.Load<uint>((_1972 + 2u) * 4 + 0), _39.Load<uint>((_1972 + 3u) * 4 + 0))))), float4((_428 - ((_1894 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1894, _1894)))) * _1919.x)) + (_474 * (_1919.y * 5.0f)), 1.0f));
                                        float3 _1996 = _1992.xyz / _1992.w.xxx;
                                        uint _1998 = (_1904 + 80u) >> 2u;
                                        float4 _2011 = asfloat(uint4(_39.Load<uint>(_1998 * 4 + 0), _39.Load<uint>((_1998 + 1u) * 4 + 0), _39.Load<uint>((_1998 + 2u) * 4 + 0), _39.Load<uint>((_1998 + 3u) * 4 + 0)));
                                        float2 _2012 = _1996.xy;
                                        float2 _2014 = _2011.xy;
                                        float3 _2018 = _1996.xyz;
                                        bool3 _2019 = bool3(_2018.x <= 0.0f.xxx.x, _2018.y <= 0.0f.xxx.y, _2018.z <= 0.0f.xxx.z);
                                        bool3 _2020 = bool3(_2018.x >= 1.0f.xxx.x, _2018.y >= 1.0f.xxx.y, _2018.z >= 1.0f.xxx.z);
                                        float _2023 = _1996.z;
                                        float2 _2034 = ((_2012 * (_2011.zw - _2014)) + _2014).xy * _36_m10.zw;
                                        float2 _2036 = floor(_2034 + 0.5f.xx);
                                        float2 _2037 = _2034 - _2036;
                                        float _2038 = _2037.x;
                                        float _2039 = _2038 + 0.5f;
                                        float _2040 = _2039 * _2039;
                                        float _2043 = 1.0f - _2038;
                                        float _2044 = min(_2038, 0.0f);
                                        float _2047 = _2038 + 1.0f;
                                        float _2048 = max(_2038, 0.0f);
                                        float _2059 = _2037.y;
                                        float _2060 = _2059 + 0.5f;
                                        float _2061 = _2060 * _2060;
                                        float _2064 = 1.0f - _2059;
                                        float _2065 = min(_2059, 0.0f);
                                        float _2068 = _2059 + 1.0f;
                                        float _2069 = max(_2059, 0.0f);
                                        float3 _2081 = float3(0.1599999964237213134765625f * _2043, 0.1599999964237213134765625f * ((_2047 - (_2048 * _2048)) + 1.0f), _2040 * 0.07999999821186065673828125f);
                                        float3 _2082 = float3(0.1599999964237213134765625f * ((_2040 * 0.5f) - _2038), 0.1599999964237213134765625f * ((_2043 - (_2044 * _2044)) + 1.0f), 0.1599999964237213134765625f * _2047) + _2081;
                                        float3 _2084 = float3(0.1599999964237213134765625f * _2064, 0.1599999964237213134765625f * ((_2068 - (_2069 * _2069)) + 1.0f), _2061 * 0.07999999821186065673828125f);
                                        float3 _2085 = float3(0.1599999964237213134765625f * ((_2061 * 0.5f) - _2059), 0.1599999964237213134765625f * ((_2064 - (_2065 * _2065)) + 1.0f), 0.1599999964237213134765625f * _2068) + _2084;
                                        float3 _2091 = ((_2081 / _2082) + float3(-2.5f, -0.5f, 1.5f)) * _36_m10.xxx;
                                        float3 _2093 = ((_2084 / _2085) + float3(-2.5f, -0.5f, 1.5f)) * _36_m10.yyy;
                                        float2 _2095 = _2036 * _36_m10.xy;
                                        float _2096 = _2091.x;
                                        float _2097 = _2093.x;
                                        float _2100 = _2091.y;
                                        float _2103 = _2091.z;
                                        float _2106 = _2093.y;
                                        float _2113 = _2093.z;
                                        float _2120 = _2082.x;
                                        float _2121 = _2085.x;
                                        float _2123 = _2082.y;
                                        float _2125 = _2082.z;
                                        float _2127 = _2085.y;
                                        float _2131 = _2085.z;
                                        float _2189 = (((((((_2120 * _2121) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2096, _2097), _341).xy, _2023)) + ((_2123 * _2121) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2100, _2097), _341).xy, _2023))) + ((_2125 * _2121) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2103, _2097), _341).xy, _2023))) + ((_2120 * _2127) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2096, _2106), _341).xy, _2023))) + ((_2123 * _2127) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2100, _2106), _341).xy, _2023))) + ((_2125 * _2127) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2103, _2106), _341).xy, _2023))) + ((_2120 * _2131) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2096, _2113), _341).xy, _2023));
                                        float4 _2212 = asfloat(uint4(_39.Load<uint>(_1906 * 4 + 0), _39.Load<uint>(_1909 * 4 + 0), _39.Load<uint>(_1912 * 4 + 0), _39.Load<uint>(_1915 * 4 + 0)));
                                        float _2213 = _2212.w;
                                        float2 _2215 = min(_2012, 1.0f.xx - _2012);
                                        _2231 = _1890 ? lerp(1.0f, (any(bool3(_2019.x || _2020.x, _2019.y || _2020.y, _2019.z || _2020.z)) || ((asuint(_2023) & 2147483647u) > 2139095040u)) ? 1.0f : ((_2189 + ((_2123 * _2131) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2100, _2113), _341).xy, _2023))) + ((_2125 * _2131) * _37.SampleCmpLevelZero(_25, float3(_2095 + float2(_2103, _2113), _341).xy, _2023))), _1839 ? min(_2213, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_2212.z - _1992.w) * 0.25f, min(_2215.x, _2215.y)))) : _2213) : 1.0f;
                                    }
                                    else
                                    {
                                        _2231 = clamp(dot(_435, _1673) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _2232 = _2231;
                                }
                                else
                                {
                                    _2232 = 1.0f;
                                }
                                float _2288;
                                float3 _2289;
                                float _2290;
                                float3 _2291;
                                float3 _2292;
                                [branch]
                                if (_1583 == 0u)
                                {
                                    float3 _2238 = SourceLightRecord(_1464).xyz * _1812;
                                    float3 _2251 = _1339.xyz;
                                    _2288 = _1812;
                                    _2289 = (SourceLightRecord(_1464).xyz * ((1.0f - SourceLightRecord(_1476).y) + ((1.0f / max(1.0f, max(max(_2238.x, _2238.y), _2238.z) * lerp(0.75f, 0.5f, _1372))) * SourceLightRecord(_1476).y))) * lerp(0.25f * SourceLightRecord(_1476).x, 1.0f, clamp(_1832 + 0.5f, 0.0f, 1.0f));
                                    _2290 = _1833;
                                    _2291 = _2251;
                                    _2292 = _2251;
                                }
                                else
                                {
                                    bool _2258 = _1583 == 3u;
                                    float _2284;
                                    float3 _2285;
                                    float3 _2286;
                                    if (_2258)
                                    {
                                        _2284 = clamp(dot(_1135, -normalize(cross(_486, cross(_486, _1673)))), 0.0f, 1.0f);
                                        _2285 = lerp(0.5f.xxx, _1141, SourceLightRecord(_1476).y.xxx);
                                        _2286 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _2270 = _1583 == 1u;
                                        float _2280;
                                        float3 _2281;
                                        if (_2270)
                                        {
                                            _2280 = clamp(clamp(_1832 + SourceLightRecord(_1476).x, -1.0f, 1.0f), 0.0f, 1.0f) * _2232;
                                            _2281 = _1142 * SourceLightRecord(_1476).y;
                                        }
                                        else
                                        {
                                            _2280 = _1833;
                                            _2281 = 0.0f.xxx;
                                        }
                                        bool3 _2282 = _2270.xxx;
                                        _2284 = _2280;
                                        _2285 = float3(_2282.x ? _1141.x : 0.0f.xxx.x, _2282.y ? _1141.y : 0.0f.xxx.y, _2282.z ? _1141.z : 0.0f.xxx.z);
                                        _2286 = _2281;
                                    }
                                    _2288 = _2258 ? 0.0f : _1812;
                                    _2289 = SourceLightRecord(_1464).xyz;
                                    _2290 = _2284;
                                    _2291 = _2285;
                                    _2292 = _2286;
                                }
                                _2299 = _1425 + (((_2289 * _2288) * lerp(_2292, _2291, _2290.xxx)) * _1345);
                            }
                            else
                            {
                                _2299 = _1425;
                            }
                            _2300 = _2299;
                            break;
                        } while(false);
                        _2301 = _2300;
                        break;
                    } while(false);
                    _2302 = _2301;
                }
                else
                {
                    _2302 = _1425;
                }
                _2303 = _2302;
                break;
            } while(false);
            _1451 = _2303;
        }
    }
    float3 _2343;
    [branch]
    if (_49_m12 > 0.5f)
    {
        _2343 = lerp(lerp(0.5f.xxx, lerp(dot(_1424, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1424, _49_m14.xxx), _49_m15.xxx) * _49_m13, _49_m26.xyz, _49_m26.w.xxx) + ((_49_m27.xyz * smoothstep(1.0f - _49_m16, 1.0f, 1.0f - clamp(_1366, 0.0f, 1.0f))) * _49_m17);
    }
    else
    {
        _2343 = _1424;
    }
    float4 _2350 = float4(_2343 * _18_m20.y, _424);
    _2350.w = (_49_m8 == 1.0f) ? _424 : 1.0f;
    float4 _2739;
    [branch]
    if (_18_m94.w < 0.5f)
    {
        float3 _2359 = -_379;
        float _2376 = _428.y * _18_m46.w;
        float _2381 = max(0.00999999977648258209228515625f, _2376 + _18_m47.w);
        float3 _2395 = exp(_18_m45.xyz * ((-max(0.0f, (_380 * _18_m44.w) - _18_m43.w)) * (((1.0f - exp(-_2381)) / _2381) * exp(_2376 + _18_m48.w))));
        float _2398 = dot(_2359, _18_m44.xyz);
        float _2404 = _18_m45.w * _18_m45.w;
        float _2408 = (1.0f + _2404) - ((2.0f * _18_m45.w) * _2398);
        float3 _2731;
        float _2732;
        if (_18_m55.z > 0.0f)
        {
            uint3 _2453 = (uint3(int3(_1223, _1224, int(_18_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _2454 = _2453.y;
            uint _2455 = _2453.z;
            uint _2458 = _2453.x + (_2454 * _2455);
            uint _2460 = _2454 + (_2455 * _2458);
            uint _2462 = _2455 + (_2458 * _2460);
            uint _2464 = _2458 + (_2460 * _2462);
            float _2489 = dot(_2359, -_16_m0[2].xyz);
            float3 _2496 = _428 - _16_m11.xyz;
            float _2498 = (_18_m55.w * ((_2489 > 5.9604644775390625e-08f) ? (1.0f / _2489) : 0.0f)) * (1.0f / _380);
            float _2499 = _2496.y;
            float _2500 = _2498 * _2499;
            float _2502 = _16_m11.y + _2500;
            float _2503 = _2499 - _2500;
            float _2505 = (1.0f - _2498) * _380;
            float _2519 = max(-127.0f, _18_m49.z * _2503);
            float _2543 = max(-127.0f, _18_m52.x * _2503);
            float _2554 = ((_18_m49.y * exp2(-max(-127.0f, _18_m49.z * (_2502 - _18_m49.x)))) * ((abs(_2519) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2519)) / _2519) : (0.693147182464599609375f - (0.2402265071868896484375f * _2519)))) + ((_18_m52.y * exp2(-max(-127.0f, _18_m52.x * (_2502 - _18_m52.z)))) * ((abs(_2543) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2543)) / _2543) : (0.693147182464599609375f - (0.2402265071868896484375f * _2543))));
            float _2576 = clamp((_380 * _18_m50.w) + _18_m50.z, 0.0f, 1.0f);
            float _2579 = clamp((max(clamp(exp2(-(_2554 * _2505)), 0.0f, 1.0f), _18_m51.w) + clamp((_380 * _18_m50.y) + _18_m50.x, 0.0f, 1.0f)) + _2576, 0.0f, 1.0f);
            float4 _2619 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _59.SampleLevel(_23, float3((_1399 + ((((float3(uint3(_2464, _2460 + (_2462 * _2464), _346) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _18_m59.w).xy) * _18_m57.xy, (log2((_360 * _18_m56.x) + _18_m56.y) * _18_m56.z) / _18_m55.z), 0.0f), clamp((_360 - _18_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _2731 = _2619.xyz + (((_18_m51.xyz * (1.0f - _2579)) + (((_18_m54.xyz * pow(clamp(dot(_379, _18_m53.xyz), 0.0f, 1.0f), _18_m54.w)) * (1.0f - clamp(exp2(-(_2554 * max(_2505 - _18_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2576))) * _2619.w);
            _2732 = _2619.w * _2579;
        }
        else
        {
            float3 _2625 = _428 - _16_m11.xyz;
            float _2627 = _2625.y;
            float _2641 = max(-127.0f, _18_m49.z * _2627);
            float _2665 = max(-127.0f, _18_m52.x * _2627);
            float _2676 = ((_18_m49.y * exp2(-max(-127.0f, _18_m49.z * (_16_m11.y - _18_m49.x)))) * ((abs(_2641) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2641)) / _2641) : (0.693147182464599609375f - (0.2402265071868896484375f * _2641)))) + ((_18_m52.y * exp2(-max(-127.0f, _18_m52.x * (_16_m11.y - _18_m52.z)))) * ((abs(_2665) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2665)) / _2665) : (0.693147182464599609375f - (0.2402265071868896484375f * _2665))));
            float _2698 = clamp((_380 * _18_m50.w) + _18_m50.z, 0.0f, 1.0f);
            float _2701 = clamp((max(clamp(exp2(-(_2676 * _380)), 0.0f, 1.0f), _18_m51.w) + clamp((_380 * _18_m50.y) + _18_m50.x, 0.0f, 1.0f)) + _2698, 0.0f, 1.0f);
            _2731 = (_18_m51.xyz * (1.0f - _2701)) + (((_18_m54.xyz * pow(clamp(dot(_379, _18_m53.xyz), 0.0f, 1.0f), _18_m54.w)) * (1.0f - clamp(exp2(-(_2676 * max(_380 - _18_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2698));
            _2732 = _2701;
        }
        float3 _2737 = (_2350.xyz * (_2395 * _2732)) + ((((clamp(((_18_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2398 * _2398)))) + _18_m48.xyz) + (_18_m47.xyz * ((1.0f - _2404) / max((12.56637096405029296875f * _2408) * sqrt(_2408), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2395)) * _2732) + _2731);
        _2739 = float4(_2737.x, _2737.y, _2737.z, _2350.w);
    }
    else
    {
        _2739 = _2350;
    }
    _13 = _2739;
    _14 = _1169;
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
    _6 = mul(SourceRelativeToClip(false), float4(_4, 1)).xyw;
    _7 = mul(SourceRelativeToClip(false), float4(_4, 1)).xyw;
    _8 = input.custom[3].xyz;
    _9 = input.custom[4].xyz;
    _11 = 0u;
    frag_main();
    return _13;
}
