#define _31 DataBinding0_17
#define _40 DataBinding0_53
#define _38 SourceSceneTexture(8u)
#define _41 SourceSceneTexture(1u)
#define _51 TextureBinding1_6
#define _52 TextureBinding1_4
#define _54 TextureBinding1_1
#define _55 TextureBinding0_45
#define _56 TextureBinding0_44
#define _57 TextureBinding0_41
#define _58 TextureBinding1_7
#define _59 TextureBinding1_3
#define _60 TextureBinding1_2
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

static float3 _372;
static float _373;
static float3 _374;
static float _377;
static uint _378;

static const int2 _348[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _349[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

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
static const _21 _22_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fb7fu), asfloat(0x0007f5e8u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000008u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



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



// Captured constant buffer _49_50 (384 bytes).
static const float _50_m0 = asfloat(0x00000000u);
static const float _50_m1 = asfloat(0x3ee872b0u);
static const float _50_m2 = asfloat(0x00000000u);
static const float _50_m3 = asfloat(0x00000000u);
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
static const float _50_m18 = asfloat(0x00000000u);
static const float _50_m19 = asfloat(0x00000000u);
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
static const float _50_m30 = asfloat(0x3f333333u);
static const float _50_m31 = asfloat(0x3f800000u);
static const float _50_m32 = asfloat(0x00000000u);
static const float _50_m33 = asfloat(0x00000000u);
static const float4 _50_m34 = float4(asfloat(0x3ec33d2du), asfloat(0x3dff8861u), asfloat(0x3e0dc105u), asfloat(0x3f800000u));
static const float _50_m35 = asfloat(0x00000000u);
static const float _50_m36 = asfloat(0x00000000u);
static const float _50_m37 = asfloat(0x00000000u);
static const float _50_m38 = asfloat(0x00000000u);
static const float4 _50_m39 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m40 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m41 = float4(asfloat(0x3cf5c28fu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m42 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _50_m45 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _50_m46 = asfloat(0x00000000u);
static const float _50_m47 = asfloat(0x00000000u);
static const float _50_m48 = asfloat(0x00000000u);
static const float _50_m49 = asfloat(0x00000000u);
static const float _50_m50 = asfloat(0x00000000u);
static const float _50_m51 = asfloat(0x00000000u);
static const float _50_m52 = asfloat(0x00000000u);
static const float _50_m53 = asfloat(0x00000000u);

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


Texture2D<float4> _53 : register(t5, space1);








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
    float2 _383 = _3;
    float _393 = 1.0f / gl_FragCoord.w;
    float3 _408 = lerp(-_4, float3(_17_m0[2u].x, _17_m0[2u].y, _17_m0[2u].z), _19_m4.w.xxx);
    float _409 = dot(_408, _408);
    float _411 = rsqrt(max(_409, 9.9999999392252902907785028219223e-09f));
    float3 _412 = _408 * _411;
    float _413 = _409 * _411;
    uint _416 = asuint(_22_m0_Element0._m2.x);
    bool _421 = (asuint(_22_m0_Element0._m1.w) & 16u) != 0u;
    float4 _438;
    float4 _439;
    float4 _440;
    if (_421)
    {
        _438 = _31.Load<float4>((_416 + 2u) * 16 + 0);
        _439 = _31.Load<float4>((_416 + 1u) * 16 + 0);
        _440 = _31.Load<float4>(_416 * 16 + 0);
    }
    else
    {
        _438 = _22_m0_Element0._m0[2];
        _439 = _22_m0_Element0._m0[1];
        _440 = _22_m0_Element0._m0[0];
    }
    float4 _446 = _58.SampleBias(_25, _383, _19_m16);
    float _458 = 1.0f - _50_m0;
    float _459 = _446.w;
    float3 _463 = _4 + _17_m11.xyz;
    float3 _467 = _463 - float3(_440.w, _377, _438.w);
    _467.y = 6.103515625e-05f;
    float3 _470 = normalize(_467);
    float4 _493 = _53.SampleBias(_25, float2(fmod(_50_m32, 2.0f) * 0.5f, floor(_50_m32 * 0.5f) * 0.5f) + (0.5f.xx * _383), _19_m16);
    float3 _500 = lerp(_446.xyz * _50_m24.xyz, _493.xyz, (_493.w * _50_m33).xxx);
    float3 _501 = _500 * 12.9200000762939453125f;
    float3 _505 = (pow(abs(_500), 0.4166666567325592041015625f.xxx) * 1.05499994754791259765625f) - 0.054999999701976776123046875f.xxx;
    bool3 _506 = bool3(_500.x <= 0.003130800090730190277099609375f.xxx.x, _500.y <= 0.003130800090730190277099609375f.xxx.y, _500.z <= 0.003130800090730190277099609375f.xxx.z);
    float3 _508 = clamp(float3(_506.x ? _501.x : _505.x, _506.y ? _501.y : _505.y, _506.z ? _501.z : _505.z), 0.0f.xxx, 1.0f.xxx);
    float _512 = _508.z * 31.0f;
    float _513 = floor(_512);
    float2 _517 = ((_508.xy * 31.0f) * float2(0.0009765625f, 0.03125f)) + float2(0.00048828125f, 0.015625f);
    float3 _518 = float3(_517.x, _517.y, _508.z);
    _518.x = _517.x + (_513 * 0.03125f);
    float3 _533 = lerp(_54.SampleLevel(_24, _518.xy, 0.0f).xyz, _54.SampleLevel(_24, _518.xy + float2(0.03125f, 0.0f), 0.0f).xyz, (_512 - _513).xxx);
    float4 _537 = _60.SampleBias(_24, _383, _19_m16);
    float _539 = _537.y;
    float _540 = _537.z;
    float _541 = _537.w;
    float _546 = gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _50_m5));
    float3 _547 = normalize(_5) * _546;
    uint2 _549 = uint2(gl_FragCoord.xy);
    float3 _559 = mul(float3x3(_17_m1[0].xyz, _17_m1[1].xyz, _17_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float3x3 _563 = float3x3(_440.xyz, _439.xyz, _438.xyz);
    float3 _564 = mul(_559, _563);
    float2 _570 = normalize((_564 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_564, _564)))).xz);
    float _571 = _570.y;
    uint _580 = asuint((_19_m92.x > 0.5f) ? _19_m92.y : _22_m0_Element0._m7.x);
    float4 _593 = float4(float(_580 & 255u), float((_580 >> 8u) & 255u), float((_580 >> 16u) & 255u), float((_580 >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _594 = _593.x;
    float _597 = _593.w;
    float _603 = _463.y;
    float _607 = max(_593.z, smoothstep(-0.20000000298023223876953125f, 0.1500000059604644775390625f, lerp(_22_m0_Element0._m7.y, _19_m92.w, _19_m92.x) - _603) * _593.y);
    float _608 = max(_594, _607);
    float _616 = lerp(_19_m22.x, 1.0f, _19_m94.w) * _19_m20.x;
    float _618 = _547.z;
    float3 _621 = _539.xxx;
    float3 _623 = normalize(lerp(_470, normalize(float3(_547.x, 6.103515625e-05f, _618)), _621));
    float3 _1115;
    float _1116;
    if (_19_m83.y < 0.5f)
    {
        float3 _641 = _463 - (_19_m108.xyz + (_559 * (-_19_m110.w)));
        float _656 = max(min(max((max(abs(_641.x), abs(_641.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_641.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _958;
        float4 _959;
        float4 _960;
        float _961;
        float _962;
        if ((_19_m108.w != 0.0f) && (_656 < 1.0f))
        {
            float3 _669 = _463 - (_19_m108.xyz + (_559 * (-_19_m110.y)));
            float _683 = max(clamp((max(abs(_669.x), abs(_669.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_669.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _759;
            float4 _760;
            float4 _761;
            float4 _762;
            if (_683 < 1.0f)
            {
                float3 _692 = ((_463 * 2.0f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _694 = _692 - floor(_692);
                float4 _698 = _43.SampleLevel(_25, _694, 0.0f);
                float _699 = 1.0f - _683;
                float _703 = _19_m109.y * 0.5f;
                float _708 = _694.x;
                float _709 = clamp(_694.y, _703, 1.0f - _703) * 0.3333333432674407958984375f;
                float _710 = _694.z;
                float4 _713 = _44.SampleLevel(_24, float3(_708, _709, _710), 0.0f);
                float _729 = _698.x;
                float _739 = _698.y;
                float _749 = _698.z;
                _759 = _656 + (_713.w * _699);
                _760 = float4(((_44.SampleLevel(_24, float3(_708, _709 + 0.666666686534881591796875f, _710), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _749, _749) * _699;
                _761 = float4(((_44.SampleLevel(_24, float3(_708, _709 + 0.3333333432674407958984375f, _710), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _739, _739) * _699;
                _762 = float4(((_713.xyz * 4.0f) - 2.0f.xxx) * _729, _729) * _699;
            }
            else
            {
                _759 = _656;
                _760 = 0.0f.xxxx;
                _761 = 0.0f.xxxx;
                _762 = 0.0f.xxxx;
            }
            float3 _768 = _463 - (_19_m108.xyz + (_559 * (-_19_m110.z)));
            float _782 = max(clamp((max(abs(_768.x), abs(_768.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_768.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _862;
            float4 _863;
            float4 _864;
            float4 _865;
            if (_782 < 1.0f)
            {
                float3 _791 = ((_463 * 0.5f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _793 = _791 - floor(_791);
                float4 _797 = _45.SampleLevel(_25, _793, 0.0f);
                float _799 = _683 * (1.0f - _782);
                float _803 = _19_m109.y * 0.5f;
                float _808 = _793.x;
                float _809 = clamp(_793.y, _803, 1.0f - _803) * 0.3333333432674407958984375f;
                float _810 = _793.z;
                float4 _813 = _46.SampleLevel(_24, float3(_808, _809, _810), 0.0f);
                float _829 = _797.x;
                float _840 = _797.y;
                float _851 = _797.z;
                _862 = _759 + (_813.w * _799);
                _863 = _760 + (float4(((_46.SampleLevel(_24, float3(_808, _809 + 0.666666686534881591796875f, _810), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _851, _851) * _799);
                _864 = _761 + (float4(((_46.SampleLevel(_24, float3(_808, _809 + 0.3333333432674407958984375f, _810), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _840, _840) * _799);
                _865 = _762 + (float4(((_813.xyz * 4.0f) - 2.0f.xxx) * _829, _829) * _799);
            }
            else
            {
                _862 = _759;
                _863 = _760;
                _864 = _761;
                _865 = _762;
            }
            float4 _948;
            float4 _949;
            float4 _950;
            float _951;
            if (_782 > 0.0f)
            {
                float3 _874 = ((_463 * 0.125f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _877 = _19_m109.xyz * 0.5f;
                float3 _879 = clamp(_874 - floor(_874), _877, 1.0f.xxx - _877);
                float4 _883 = _47.SampleLevel(_25, _879, 0.0f);
                float _885 = _782 * (1.0f - _656);
                float _889 = _19_m109.y * 0.5f;
                float _894 = _879.x;
                float _895 = clamp(_879.y, _889, 1.0f - _889) * 0.3333333432674407958984375f;
                float _896 = _879.z;
                float4 _899 = _48.SampleLevel(_24, float3(_894, _895, _896), 0.0f);
                float _915 = _883.x;
                float _926 = _883.y;
                float _937 = _883.z;
                _948 = _863 + (float4(((_48.SampleLevel(_24, float3(_894, _895 + 0.666666686534881591796875f, _896), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _937, _937) * _885);
                _949 = _864 + (float4(((_48.SampleLevel(_24, float3(_894, _895 + 0.3333333432674407958984375f, _896), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _926, _926) * _885);
                _950 = _865 + (float4(((_899.xyz * 4.0f) - 2.0f.xxx) * _915, _915) * _885);
                _951 = _862 + (_899.w * _885);
            }
            else
            {
                _948 = _863;
                _949 = _864;
                _950 = _865;
                _951 = _862;
            }
            float _954 = clamp((_951 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _958 = _948;
            _959 = _949;
            _960 = _950;
            _961 = _954 - _656;
            _962 = (_954 + _656) * 0.5f;
        }
        else
        {
            _958 = 0.0f.xxxx;
            _959 = 0.0f.xxxx;
            _960 = 0.0f.xxxx;
            _961 = 0.0f;
            _962 = 1.0f;
        }
        float4 _982 = _960 + float4(_19_m111.x * _962, (_19_m111.y * _962) + ((_19_m111.w * _961) * 0.5f), _19_m111.z * _962, (_19_m111.w * _962) + ((_19_m111.y * _961) * 0.375f));
        float4 _1002 = _959 + float4(_19_m112.x * _962, (_19_m112.y * _962) + ((_19_m112.w * _961) * 0.5f), _19_m112.z * _962, (_19_m112.w * _962) + ((_19_m112.y * _961) * 0.375f));
        float4 _1022 = _958 + float4(_19_m113.x * _962, (_19_m113.y * _962) + ((_19_m113.w * _961) * 0.5f), _19_m113.z * _962, (_19_m113.w * _962) + ((_19_m113.y * _961) * 0.375f));
        float4 _1026 = float4(_623, 1.0f);
        float3 _1032 = max(float3(dot(_982, _1026), dot(_1002, _1026), dot(_1022, _1026)), 0.0f.xxx) * _616;
        float3 _1040 = ((_982.xyz * 0.2125999927520751953125f) + (_1002.xyz * 0.715200006961822509765625f)) + (_1022.xyz * 0.072200000286102294921875f);
        float3 _1044 = _1040 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1040, _1040)));
        float4 _1049 = float4(_1044.x, abs(_1044.y), _1044.z, 1.0f);
        float3 _1054 = max(float3(dot(_982, _1049), dot(_1002, _1049), dot(_1022, _1049)), 0.0f.xxx);
        float _1062 = _1032.z;
        float _1063 = _1032.y;
        float4 _1068 = lerp(float4(_1062, _1063, -1.0f, 0.666666686534881591796875f), float4(_1063, _1062, 0.0f, -0.3333333432674407958984375f), step(_1062, _1063).xxxx);
        float _1069 = _1032.x;
        float _1070 = _1068.x;
        float4 _1078 = lerp(float4(_1070, _1068.yw, _1069), float4(_1069, _1068.yz, _1070), step(_1070, _1069).xxxx);
        float _1079 = _1078.x;
        float _1080 = _1078.w;
        float _1081 = _1078.y;
        float _1083 = _1079 - min(_1080, _1081);
        float _1093 = frac(abs(_1078.z + ((_1080 - _1081) / ((6.0f * _1083) + 9.9999997473787516355514526367188e-05f))));
        float _1100 = min(_1083 / (_1079 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_1093 - 0.5f))) * clamp(_1079, 0.0f, 1.0f));
        float _1102 = 2.0f / (2.0f - _1100);
        _1115 = lerp(1.0f.xxx, clamp(abs((frac(float3(_1093, _1100, _1102).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _1100.xxx) * _1102;
        _1116 = max(max(max(_1054.x, _1054.y), _1054.z), 0.0f) * _616;
    }
    else
    {
        _1115 = _19_m85.xyz;
        _1116 = _616;
    }
    float _1135 = _537.x * lerp(clamp(_571 + 0.5f, 0.0f, 1.0f), 1.0f, _539);
    float _1149 = clamp((1.0f - clamp((clamp(dot(_547, _412), 0.0f, 1.0f) * 0.85000002384185791015625f) + 0.1500000059604644775390625f, 0.0f, 1.0f)) * (_1135 * lerp(_50_m31, _50_m30, _540)), 0.0f, 1.0f);
    float3 _1157 = _500 * ((1.0f - _1149).xxx + (_50_m34.xyz * _1149));
    float _1158 = lerp(0.0f, _50_m1, _539);
    float _1244;
    float _1245;
    float3 _1246;
    float _1247;
    float _1248;
    [branch]
    if ((clamp(_594 + _607, 0.0f, 1.0f) - _50_m20) > 0.00999999977648258209228515625f)
    {
        float _1171 = _19_m10.x * 0.800000011920928955078125f;
        float4 _1176 = _55.SampleBias(_25, _383 + float2(0.0f, frac(_1171)), _19_m16);
        float4 _1190 = float4(_1176.xy, _55.SampleBias(_25, _383 + float2(0.0f, frac(_1171 + 0.004999999888241291046142578125f)), _19_m16).w, _1176.w);
        float4 _1194 = _56.SampleBias(_25, _383, _19_m16);
        float _1195 = _1194.z;
        float2 _1197 = _1190.zw * _1195;
        float _1199 = _1197.y;
        float2 _1202 = (_1190.xy * 2.0f) - 1.0f.xx;
        float _1203 = _1197.x;
        float _1206 = clamp(_1203 + _1199, 0.0f, 1.0f) * _608;
        float _1207 = (_1176.z * _1195) * _608;
        float3 _1210 = float3(_1202, 0.0f);
        float2 _1211 = _1210.xy;
        _1210.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1211, _1211), 0.0f, 1.0f)));
        float _1225 = lerp(smoothstep(0.0f, 0.800000011920928955078125f, (_1202.y * 0.5f) + 0.5f), 1.0f, clamp(_1203 - _1199, 0.0f, 1.0f));
        _1244 = lerp(_1158, 3.0f, clamp((_1206 * 2.0f) + _1207, 0.0f, 1.0f) * _608);
        _1245 = _459 * ((1.0f - _1206) + (lerp((1.0f - _1225) + (0.800000011920928955078125f * _1225), 0.89999997615814208984375f, _539) * _1206));
        _1246 = normalize(mul(_1210, float3x3(_6.xyz * 1.0f, (cross(_5, _6.xyz) * _6.w) * 1.0f, _5 * 1.0f))) * _546;
        _1247 = lerp(_458, 0.5f, _608);
        _1248 = clamp(clamp(_1206 + _1207, 0.0f, 1.0f), 0.0f, 1.0f);
    }
    else
    {
        _1244 = _1158;
        _1245 = _459;
        _1246 = _547;
        _1247 = _458;
        _1248 = 0.0f;
    }
    float3 _1367;
    float _1368;
    float3 _1369;
    float3 _1370;
    float _1371;
    [branch]
    if ((_597 - _50_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _1253 = _421.xxx;
        float3 _1255 = _10.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1256 = float3(_1253.x ? _1255.x : _10.x, _1253.y ? _1255.y : _10.y, _1253.z ? _1255.z : _10.z);
        float3 _1259 = _1256 * _19_m92.z;
        float3 _1261 = float3(_1253.x ? _9.xzy.x : _9.x, _1253.y ? _9.xzy.y : _9.y, _1253.z ? _9.xzy.z : _9.z);
        float3 _1263 = abs(_1261) - 0.20000000298023223876953125f.xxx;
        float3 _1266 = max((_1263 * _1263) * _1263, 6.103515625e-05f.xxx);
        float3 _1269 = _1266 / dot(_1266, 1.0f.xxx).xxx;
        float4 _1292 = ((_57.SampleBias(_25, _1259.xz, _19_m16) * _1269.y) + (_57.SampleBias(_25, _1259.xy, _19_m16) * _1269.z)) + (_57.SampleBias(_25, _1259.zy, _19_m16) * _1269.x);
        float _1300 = clamp(_597 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _1256.y) * clamp(_597 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _1308 = _1300 * (2.0f - _1300);
        float _1315 = smoothstep(2.0f - _1308, 2.349999904632568359375f - _1308, lerp(0.0f, (smoothstep(-1.0f, 0.0f, _1261.y) + _1292.z) * 0.60000002384185791015625f, _539 * _1135)) * ((_1245 * _1245) * float(gl_FrontFacing));
        float3 _1317 = _1315.xxx;
        float2 _1323 = (_1292.xy * 2.0f) - 1.0f.xx;
        float3 _1324 = float3(_1323.x, _1323.y, _374.z);
        float2 _1325 = _1323.xy;
        _1324.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1325, _1325), 0.0f, 1.0f)));
        float2 _1333 = _1324.xy * 2.0f;
        float3 _1335 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_1333.x, _1333.y, _1324.z), _1317);
        float3 _1339 = _1335 * rsqrt(max(6.103515625e-05f, dot(_1335, _1335)));
        float _1340 = _547.y;
        float _1343 = step(0.00999999977648258209228515625f, 1.0f - (_1340 * _1340));
        float _1346 = lerp(_618, _1340, _1343);
        float3 _1353 = (float3(0.0f, _1343, 1.0f - _1343) - (_547 * _1346)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_1346 * _1346)));
        _1367 = ((cross(_1353, _547) * _1339.x) + (_1353 * _1339.y)) + (_547 * _1339.z);
        _1368 = lerp(_1247, 0.89999997615814208984375f, clamp(_1315 * 4.0f, 0.0f, 1.0f));
        _1369 = lerp(_533 * 1.0f, 0.3079999983310699462890625f.xxx, _1317);
        _1370 = lerp(_1157 * 1.0f, 0.87999999523162841796875f.xxx, _1317);
        _1371 = lerp(_50_m2, 0.0f, _1315);
    }
    else
    {
        _1367 = _547;
        _1368 = _1247;
        _1369 = _533;
        _1370 = _1157;
        _1371 = _50_m2;
    }
    float _1373 = 0.959999978542327880859375f - (_1371 * 0.959999978542327880859375f);
    float3 _1374 = _1370 * _1373;
    float3 _1377 = lerp(0.039999999105930328369140625f.xxx * _1244, _1370, _1371.xxx);
    float3 _1378 = _1369 * _1373;
    float _1380 = max(_1368 * _1368, 0.0078125f);
    float2 _1393 = (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx) - (_8.xy / max(_8.z, 9.9999999392252902907785028219223e-09f).xx);
    _1393.y = -_1393.y;
    float2 _1406 = ((sqrt(sqrt(abs(_1393 * 0.5f))) * float2(int2(sign(_1393)))) * 0.5f) + 0.5f.xx;
    float4 _1407 = float4(_1406.x, _1406.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _1407.z = 1.0f;
    _1407.w = 0.4000000059604644775390625f;
    float3 _1420 = lerp(-_33_m0.xyz, _19_m93.xyz, _19_m83.w.xxx);
    float3 _1434 = lerp(_33_m3.xyz, _19_m86.xyz, _19_m94.y.xxx);
    float3 _1440 = _1434 * lerp(_33_m3.w, _19_m87.w, _19_m94.w);
    int _1444 = int(_549.x);
    int _1445 = int(_549.y);
    float4 _1449 = _41.Load(int3(int3(_1444, _1445, 0).xy, 0));
    float _1454 = _1449.y;
    float _1457 = lerp(lerp(1.0f, _1449.x, _37_m6.x), 1.0f, _19_m83.z);
    float3 _1465 = _1378 * _19_m82.z;
    float3 _1466 = _1465 * 0.64999997615814208984375f;
    float3 _1480 = mul(_1420, _563);
    float3 _1481 = float3(_1480.x, _1480.y, _1480.z);
    _1481.y = 6.103515625e-05f;
    float3 _1483 = normalize(_1481);
    float _1486 = float(_1483.x > 0.0f);
    float2 _1490 = _383;
    _1490.x = lerp(1.0f - _383.x, _383.x, _1486);
    float4 _1494 = _59.SampleLevel(_24, _1490, 0.0f);
    float _1496 = _1494.z * 2.0f;
    float _1499 = lerp(1.0f - _1496, _1496 - 1.0f, _1486);
    float3 _1504 = mul(_563, normalize(float3(_1499, 6.103515625e-05f, 1.0f - abs(_1499))));
    float3 _1511 = normalize(lerp((_1504 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1504, _1504)))).xyz, _1367, _621));
    float _1512 = _1494.w;
    float _1513 = _1483.z;
    float _1514 = -_1513;
    float _1534 = clamp(lerp(_1513, (_1514 * ((_1513 * 0.5f) - 1.0f)) + 0.5f, (clamp(-dot(normalize(float3(_1420.x, 6.103515625e-05f, _1420.z)).xz, normalize(_559.xz)), 0.0f, 1.0f) * clamp(_1514, 0.0f, 1.0f)) * (1.0f - _19_m94.x)) + (_19_m98.w * _19_m83.w), -1.0f, 1.0f) * 0.5f;
    float _1536 = clamp(0.5f - _1534, 0.001000000047497451305389404296875f, 0.999000012874603271484375f);
    float _1542 = (_1494.x + _1494.y) * 0.5f;
    float _1553 = _19_m97.z * 0.5f;
    float _1555 = clamp(0.5f - _1553, 0.001000000047497451305389404296875f, 0.999000012874603271484375f);
    float4 _1576 = _51.SampleLevel(_24, float2((lerp(lerp(-1.0f, 1.0f, abs((-smoothstep(max(_1536 - (1.0f - _1536), 0.0f), min(_1536 + _1536, 1.0f), _1542)) - (_1534 * ceil(_1534)))), clamp(dot(_1367, _1420) + (_19_m93.w * _19_m94.x), -1.0f, 1.0f), _539) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1577 = _1576.w;
    float _1579 = _1576.x;
    float _1580 = _1576.y;
    float _1581 = _1576.z;
    float _1586 = max(max(_1579, _1580), _1581) - min(min(_1579, _1580), _1581);
    float _1589 = max(_539, _540 * smoothstep(0.75f, 0.25f, _571));
    float _1592 = (1.0f - _1589) + (_1454 * _1589);
    float _1593 = 1.0f - _539;
    float _1602 = min(min(_1592, _1245), _1577);
    float _1603 = _1245 * _1592;
    float3 _1607 = ((clamp(dot(_623, _19_m88.xyz) + _19_m89.x, 0.0f, 1.0f) * _19_m89.y) + _19_m89.z).xxx * lerp(_1115, 1.0f.xxx, (_19_m83.y * _1602).xxx);
    float3 _1609 = _1602.xxx;
    float3 _1632 = _1457.xxx;
    float3 _1633 = lerp((_1607 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1116), 1.5f), clamp(_1116, 1.25f, 1.75f), _19_m83.x)) * _19_m82.w, (lerp(dot(_1440, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1440, _1609) + ((_1607 * clamp(_1116, 0.0f, 1.5f)) * ((1.0f - _19_m94.y).xxx + (_1434 * _19_m94.y)))) * _19_m82.y, _1632);
    float3 _1634 = lerp(lerp(lerp(dot(_1466, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1466, 1.2000000476837158203125f.xxx), _1465, clamp((_1245 * (_1593 + (_1592 * _539))) + _1577, 0.0f, 1.0f).xxx), _1374, _1609);
    float3 _1640 = _1634 * ((1.0f - _1586).xxx + (_1576.xyz * _1586));
    float3 _1649 = lerp(lerp(_1465, lerp(dot(_1374, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1374, 1.2000000476837158203125f.xxx), _1603.xxx), _1640 * clamp(dot(_1634, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1640, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1632);
    float4 _1653 = float4(_1649, _1457);
    float _1655 = lerp(_1603, _1602, _1457);
    float3 _1661 = (_1633 * (((_1655 * 0.5f) + 0.5f) * lerp(_19_m82.z, 1.0f, _1655))) * 1.0f;
    float3 _1666 = float3(_559.x, lerp(0.5f, _1420.y, _1457), _559.z);
    float _1679 = clamp(dot(_1246, _412), 0.0f, 1.0f);
    float _1680 = dot(_1246, normalize(((_1420 * _1457) + ((_1666 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1666, _1666)))) * 2.0f)) + (_412 * (2.0f + _1457))));
    float _1681 = _1380 * _1380;
    float _1685 = (((_1680 * _1681) - _1680) * _1680) + 1.0f;
    float _1686 = _1685 * _1685;
    float _1690 = 2.0f * _1679;
    float _1692 = (1.0f + _1679) - _1679;
    float4 _1715 = _52.SampleBias(_25, _383 + (mul(_412, _563).xy * _50_m41.xy), _19_m16);
    float3 _1747;
    if (_1248 > 0.001000000047497451305389404296875f)
    {
        _1747 = ((_56.SampleBias(_24, (normalize(mul(float3x3(_17_m0[0].xyz, _17_m0[1].xyz, _17_m0[2].xyz), _1246)).xy * 0.5f) + 0.5f.xx, _19_m16).w.xxx * _1592) * (clamp(_1116, 0.5f, 1.5f) * _19_m82.w)) * (_1248 * _1248);
    }
    else
    {
        _1747 = 0.0f.xxx;
    }
    float3 _1750 = ((_1633 * _1649) * 1.0f) + (((((_1377 * clamp((((_1681 != _1686) ? (_1681 / _1686) : 1.0f) * (0.5f / ((_1690 + (_1380 * _1692)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * _1661) * _19_m95.w) + (_1715.xyz * _1661)) + _1747);
    float _1751 = dot(_1750, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1754 = clamp(_1751 - 0.5f, 0.0f, 0.5f);
    float3 _1790 = normalize(cross(_559, lerp(float3(_19_m91.xy, 0.0f), (float3(_17_m0[0].x, _17_m0[0].y, _17_m0[0].z) * _19_m91.x) + (float3(_17_m0[1].x, _17_m0[1].y, _17_m0[1].z) * _19_m91.y), _19_m97.w.xxx)));
    float _1796 = dot(_412, _1511);
    float _1798 = 1.0f - abs(_1796);
    float _1803 = smoothstep(0.89999997615814208984375f, 1.0f, abs(_571));
    float3 _1847 = lerp(_1751.xxx, _1750, ((_1754 * _1754) + 1.0f).xxx) + ((((((_19_m90.xyz * lerp(smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _19_m91.w), lerp(0.89999997615814208984375f, 0.5f, _19_m91.w), _1798) * _1803, max(_1803, float(dot(_559, _1790) < (-0.00999999977648258209228515625f))) * _541, clamp((_19_m91.w * 10.0f) - 3.0f, 0.0f, 1.0f))) * _19_m90.w) * min(min(clamp(dot(_470, _1790) + 1.0f, 0.0f, 1.0f), _1245), _1454)) * (lerp(0.25f.xxx, _1374, _19_m91.z.xxx) * clamp(dot(_1790, _1511), 0.0f, 1.0f))) * (1.0f - (_19_m98.z * _1593))) + (((_19_m96.xyz * (smoothstep(-0.5f, 0.5f, lerp(-1.0f, 1.0f, abs((-smoothstep(max(_1555 - (1.0f - _1555), 0.0f), min(_1555 + _1555, 1.0f), _1542)) - (_1553 * ceil(_1553))))) * _1593)) * _19_m96.w) * _1374));
    float2 _1848 = float2(_549);
    float2 _1850 = floor(_1848 * 0.03125f);
    int _1858 = int((_1850.x + (_1850.y * _35_m9)) * 8.0f);
    float _1865 = floor(_393 - (_19_m3.y * _35_m15));
    float _1869 = clamp(_1865, 0.0f, _35_m11 - 1.0f);
    int _1871 = int(_1869 * 8.0f);
    float3 _1873;
    _1873 = _1847;
    float3 _1874;
    [loop]
    for (int _1876 = 0; _1876 < int(SourceLightWordCount()); _1873 = _1874, _1876++)
    {
        uint _1897 = SourceLightMask(uint(_1876));
        uint _1898 = uint(_1876);
        _1874 = _1873;
        uint _1903;
        float3 _1900;
        [loop]
        for (uint _1902 = _1897; _1902 != 0u; _1874 = _1900, _1902 = _1903)
        {
            uint _1907 = firstbitlow(_1902);
            _1903 = _1902 ^ (1u << (_1907 & 31u));
            int _1913 = int((32u * _1898) + _1907) * 8;
            int _1916 = _1913 + 1;
            int _1919 = _1913 + 2;
            int _1922 = _1913 + 3;
            int _1925 = _1913 + 4;
            int _1928 = _1913 + 5;
            int _1931 = _1913 + 6;
            int _1934 = _1913 + 7;
            uint _1938 = uint(SourceLightRecord(_1928).w);
            float _2013;
            if ((_1938 & 1u) == 1u)
            {
                uint _1944 = asuint(SourceLightRecord(_1928).x);
                uint _1951 = asuint(SourceLightRecord(_1928).y);
                uint _1958 = asuint(SourceLightRecord(_1928).z);
                uint _1965 = asuint(SourceLightRecord(_1931).x);
                uint _1972 = asuint(SourceLightRecord(_1931).y);
                uint _1979 = asuint(SourceLightRecord(_1931).z);
                float3 _1998 = abs(mul(float4(_463 - SourceLightRecord(_1916).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1944).x, spvUnpackHalf2x16(_1958).x, spvUnpackHalf2x16(_1972).x, 0.0f), float4(spvUnpackHalf2x16(_1944 >> 16u).x, spvUnpackHalf2x16(_1958 >> 16u).x, spvUnpackHalf2x16(_1972 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1951).x, spvUnpackHalf2x16(_1965).x, spvUnpackHalf2x16(_1979).x, 0.0f), float4(spvUnpackHalf2x16(_1951 >> 16u).x, spvUnpackHalf2x16(_1965 >> 16u).x, spvUnpackHalf2x16(_1979 >> 16u).x, 0.0f))).xyz);
                float _2005 = SourceLightRecord(_1934).x * 0.5f;
                float _2011 = 1.0f - clamp((max(max(_1998.x, _1998.y), _1998.z) - (_2005 + 0.5f)) / (0.5f - _2005), 0.0f, 1.0f);
                _2013 = _2011 * _2011;
            }
            else
            {
                _2013 = 1.0f;
            }
            if (false || (_2013 < 0.001000000047497451305389404296875f))
            {
                _1900 = _1874;
                continue;
            }
            float3 _2832;
            do
            {
                uint _2021 = uint(SourceLightRecord(_1913).w);
                [branch]
                if (_2021 >= 4u)
                {
                    _2832 = _1874;
                    break;
                }
                float3 _2831;
                if (SourceLightRecord(_1913).w < 1.5f)
                {
                    float3 _2830;
                    do
                    {
                        uint _2032 = asuint(SourceLightRecord(_1922).w);
                        if ((_2032 == 16u) || ((SourceLightRecord(_1922).z + _19_m94.z) < 0.5f))
                        {
                            _2830 = _1874;
                            break;
                        }
                        bool _2043 = (_2021 & 1u) == 0u;
                        bool _2047 = (!_2043) && (SourceLightRecord(_1919).z > 0.0f);
                        bool _2048 = _2032 == 4u;
                        float _2049 = float(_2043);
                        float _2057 = (0.5f + (0.5f * SourceLightRecord(_1919).y)) - abs(SourceLightRecord(_1919).x);
                        float _2058 = SourceLightRecord(_1919).y - _2057;
                        float _2065 = abs(max((1.0f - abs(_2057)) - abs(_2058), 0.00048828125f));
                        float3 _2069 = normalize(float3(_2057, _2058, (SourceLightRecord(_1919).x >= 0.0f) ? _2065 : (-_2065)));
                        float _2075 = lerp(SourceLightRecord(_1931).w, max(2.0f * SourceLightRecord(_1925).y, 0.100000001490116119384765625f), float(_2048));
                        float3 _2080 = SourceLightRecord(_1916).xyz - _463;
                        float3 _2081 = -_2069;
                        float3 _2086 = lerp(_2080, _2081 * dot(_2080, _2081), (float(_2048 && (SourceLightRecord(_1925).z > 0.5f)) * _2049).xxx);
                        float _2087 = dot(_2086, _2086);
                        float _2088 = rsqrt(_2087);
                        float3 _2089 = _2086 * _2088;
                        float3 _2122;
                        float _2123;
                        if (_2047)
                        {
                            float3 _2093 = (_2069 * SourceLightRecord(_1919).z) * 0.5f;
                            float3 _2094 = _2086 - _2093;
                            float3 _2095 = _2086 + _2093;
                            float _2096 = length(_2094);
                            float _2097 = length(_2095);
                            float3 _2106 = normalize(cross(cross(_2069, _2089), _2069));
                            _2122 = _2106;
                            _2123 = ((1.0f / ((((_2096 * _2097) + dot(_2094, _2095)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_2106, _2094) / _2096) + (dot(_2106, _2095) / _2097)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1919).z * _2088, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _2122 = _2089;
                            _2123 = 1.0f;
                        }
                        float _2145;
                        if (_2075 < 0.0f)
                        {
                            float _2139 = _2087 * (SourceLightRecord(_1916).w * SourceLightRecord(_1916).w);
                            float _2142 = clamp(1.0f - (_2139 * _2139), 0.0f, 1.0f);
                            _2145 = lerp(1.0f / (_2087 + 1.0f), _2123, float(_2047)) * (_2142 * _2142);
                        }
                        else
                        {
                            float3 _2128 = _2086 * SourceLightRecord(_1916).w;
                            _2145 = _2123 * pow(1.0f - clamp(dot(_2128, _2128), 0.0f, 1.0f), _2075);
                        }
                        float _2150 = clamp((dot(_2122, _2081) - SourceLightRecord(_1919).z) * SourceLightRecord(_1919).w, 0.0f, 1.0f);
                        float _2153 = _2145 * lerp(1.0f, _2150 * _2150, _2049);
                        int _2155 = int(SourceLightRecord(_1934).w);
                        float _2259;
                        if ((!_2047) && (_2155 >= 0))
                        {
                            uint _2161 = uint(_2155);
                            float2 _2252;
                            [branch]
                            if (_2049 != 0.0f)
                            {
                                float4 _2242 = mul(_63_m1[_2161], float4(_463.x, _603, _463.z, 1.0f));
                                _2252 = _63_m0[_2161].xy + (clamp(_2242.xy / _2242.w.xx, 0.0f.xx, 1.0f.xx) * _63_m0[_2161].zw);
                            }
                            else
                            {
                                float3 _2176 = mul(float4(-_2086, 0.0f), _63_m1[_2161]).xyz;
                                float3 _382 = _2176;
                                float3 _381 = _2176;
                                float3 _380 = abs(_2176);
                                uint _2185 = uint(int(_380.y > _380.x));
                                uint _2191 = (_380.z > _380[_2185]) ? 2u : _2185;
                                uint _2197 = (_2191 * 2u) + uint(_381[_2191] < 0.0f);
                                float _2201 = abs(_382[_2197 / 2u]);
                                float _2221 = 0.5f - (0.000244140625f / _63_m0[_2161].w);
                                _2252 = _63_m0[_2161].xy + (clamp(float2((float(_2197) + ((((_382[uint(_348[_2197].x)] * _349[_2197].x) / _2201) * _2221) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_382[uint(_348[_2197].y)] * _349[_2197].y) / _2201) * _2221)), 0.0f.xx, 1.0f.xx) * _63_m0[_2161].zw);
                            }
                            _2259 = _2153 * _61.SampleLevel(_24, _2252, 0.0f).x;
                        }
                        else
                        {
                            _2259 = _2153;
                        }
                        float _2260 = _2259 * _2013;
                        float3 _2829;
                        do
                        {
                            float3 _2828;
                            [branch]
                            if (_2260 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_2048)
                                {
                                    _2829 = lerp(_1874, SourceLightRecord(_1913).xyz, (_2260 * (SourceLightRecord(_1925).x * ((1.0f - SourceLightRecord(_1925).w) + (smoothstep(-0.5f, 0.5f, dot(_547, _2122)) * SourceLightRecord(_1925).w)))).xxx);
                                    break;
                                }
                                float _2280 = dot(_1511, _2122);
                                float _2281 = clamp(_2280, 0.0f, 1.0f);
                                float _2680;
                                if (_2032 != 0u)
                                {
                                    bool _2287 = _2043 || ((_1938 & 2u) != 0u);
                                    int _2337;
                                    if (_2287)
                                    {
                                        _2337 = int(SourceLightRecord(_1922).x);
                                    }
                                    else
                                    {
                                        uint _2292 = asuint(SourceLightRecord(_1919).w);
                                        uint _2293 = asuint(SourceLightRecord(_1922).x);
                                        float3 _2294 = _463 - SourceLightRecord(_1916).xyz;
                                        float3 _2295 = abs(_2294);
                                        float _2296 = _2295.x;
                                        float _2297 = _2295.y;
                                        float _2299 = _2295.z;
                                        int _2332;
                                        if ((_2296 > _2297) && (_2296 > _2299))
                                        {
                                            _2332 = int((_2294.x > 0.0f) ? (_2292 & 1023u) : ((_2292 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _2324;
                                            if (_2297 > _2299)
                                            {
                                                _2324 = int((_2294.y > 0.0f) ? ((_2292 >> 20u) & 1023u) : (_2293 & 1023u));
                                            }
                                            else
                                            {
                                                _2324 = int((_2294.z > 0.0f) ? ((_2293 >> 10u) & 1023u) : ((_2293 >> 20u) & 1023u));
                                            }
                                            _2332 = _2324;
                                        }
                                        _2337 = (_2332 == 1023) ? (-1) : _2332;
                                    }
                                    bool _2338 = _2337 >= 0;
                                    float _2679;
                                    if (_2338)
                                    {
                                        float3 _2345 = _463 - SourceLightRecord(_1916).xyz;
                                        uint _2355 = asuint(_37_m11.x) + (uint(_2337) * 96u);
                                        uint _2357 = (_2355 + 64u) >> 2u;
                                        uint _2360 = _2357 + 1u;
                                        uint _2363 = _2357 + 2u;
                                        uint _2366 = _2357 + 3u;
                                        float4 _2370 = asfloat(uint4(_40.Load<uint>(_2357 * 4 + 0), _40.Load<uint>(_2360 * 4 + 0), _40.Load<uint>(_2363 * 4 + 0), _40.Load<uint>(_2366 * 4 + 0)));
                                        uint _2378 = _2355 >> 2u;
                                        uint _2393 = (_2355 + 16u) >> 2u;
                                        uint _2408 = (_2355 + 32u) >> 2u;
                                        uint _2423 = (_2355 + 48u) >> 2u;
                                        float4 _2443 = mul(transpose(float4x4(asfloat(uint4(_40.Load<uint>(_2378 * 4 + 0), _40.Load<uint>((_2378 + 1u) * 4 + 0), _40.Load<uint>((_2378 + 2u) * 4 + 0), _40.Load<uint>((_2378 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_2393 * 4 + 0), _40.Load<uint>((_2393 + 1u) * 4 + 0), _40.Load<uint>((_2393 + 2u) * 4 + 0), _40.Load<uint>((_2393 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_2408 * 4 + 0), _40.Load<uint>((_2408 + 1u) * 4 + 0), _40.Load<uint>((_2408 + 2u) * 4 + 0), _40.Load<uint>((_2408 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_2423 * 4 + 0), _40.Load<uint>((_2423 + 1u) * 4 + 0), _40.Load<uint>((_2423 + 2u) * 4 + 0), _40.Load<uint>((_2423 + 3u) * 4 + 0))))), float4((_463 - ((_2345 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2345, _2345)))) * _2370.x)) + (_547 * (_2370.y * 5.0f)), 1.0f));
                                        float3 _2447 = _2443.xyz / _2443.w.xxx;
                                        uint _2449 = (_2355 + 80u) >> 2u;
                                        float4 _2462 = asfloat(uint4(_40.Load<uint>(_2449 * 4 + 0), _40.Load<uint>((_2449 + 1u) * 4 + 0), _40.Load<uint>((_2449 + 2u) * 4 + 0), _40.Load<uint>((_2449 + 3u) * 4 + 0)));
                                        float2 _2463 = _2447.xy;
                                        float2 _2465 = _2462.xy;
                                        float3 _2469 = _2447.xyz;
                                        bool3 _2470 = bool3(_2469.x <= 0.0f.xxx.x, _2469.y <= 0.0f.xxx.y, _2469.z <= 0.0f.xxx.z);
                                        bool3 _2471 = bool3(_2469.x >= 1.0f.xxx.x, _2469.y >= 1.0f.xxx.y, _2469.z >= 1.0f.xxx.z);
                                        float _2474 = _2447.z;
                                        float2 _2485 = ((_2463 * (_2462.zw - _2465)) + _2465).xy * _37_m10.zw;
                                        float2 _2487 = floor(_2485 + 0.5f.xx);
                                        float2 _2488 = _2485 - _2487;
                                        float _2489 = _2488.x;
                                        float _2490 = _2489 + 0.5f;
                                        float _2491 = _2490 * _2490;
                                        float _2494 = 1.0f - _2489;
                                        float _2495 = min(_2489, 0.0f);
                                        float _2498 = _2489 + 1.0f;
                                        float _2499 = max(_2489, 0.0f);
                                        float _2510 = _2488.y;
                                        float _2511 = _2510 + 0.5f;
                                        float _2512 = _2511 * _2511;
                                        float _2515 = 1.0f - _2510;
                                        float _2516 = min(_2510, 0.0f);
                                        float _2519 = _2510 + 1.0f;
                                        float _2520 = max(_2510, 0.0f);
                                        float3 _2532 = float3(0.1599999964237213134765625f * _2494, 0.1599999964237213134765625f * ((_2498 - (_2499 * _2499)) + 1.0f), _2491 * 0.07999999821186065673828125f);
                                        float3 _2533 = float3(0.1599999964237213134765625f * ((_2491 * 0.5f) - _2489), 0.1599999964237213134765625f * ((_2494 - (_2495 * _2495)) + 1.0f), 0.1599999964237213134765625f * _2498) + _2532;
                                        float3 _2535 = float3(0.1599999964237213134765625f * _2515, 0.1599999964237213134765625f * ((_2519 - (_2520 * _2520)) + 1.0f), _2512 * 0.07999999821186065673828125f);
                                        float3 _2536 = float3(0.1599999964237213134765625f * ((_2512 * 0.5f) - _2510), 0.1599999964237213134765625f * ((_2515 - (_2516 * _2516)) + 1.0f), 0.1599999964237213134765625f * _2519) + _2535;
                                        float3 _2542 = ((_2532 / _2533) + float3(-2.5f, -0.5f, 1.5f)) * _37_m10.xxx;
                                        float3 _2544 = ((_2535 / _2536) + float3(-2.5f, -0.5f, 1.5f)) * _37_m10.yyy;
                                        float2 _2546 = _2487 * _37_m10.xy;
                                        float _2547 = _2542.x;
                                        float _2548 = _2544.x;
                                        float _2551 = _2542.y;
                                        float _2554 = _2542.z;
                                        float _2557 = _2544.y;
                                        float _2564 = _2544.z;
                                        float _2571 = _2533.x;
                                        float _2572 = _2536.x;
                                        float _2574 = _2533.y;
                                        float _2576 = _2533.z;
                                        float _2578 = _2536.y;
                                        float _2582 = _2536.z;
                                        float _2640 = (((((((_2571 * _2572) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2547, _2548), _373).xy, _2474)) + ((_2574 * _2572) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2551, _2548), _373).xy, _2474))) + ((_2576 * _2572) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2554, _2548), _373).xy, _2474))) + ((_2571 * _2578) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2547, _2557), _373).xy, _2474))) + ((_2574 * _2578) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2551, _2557), _373).xy, _2474))) + ((_2576 * _2578) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2554, _2557), _373).xy, _2474))) + ((_2571 * _2582) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2547, _2564), _373).xy, _2474));
                                        float4 _2663 = asfloat(uint4(_40.Load<uint>(_2357 * 4 + 0), _40.Load<uint>(_2360 * 4 + 0), _40.Load<uint>(_2363 * 4 + 0), _40.Load<uint>(_2366 * 4 + 0)));
                                        float _2664 = _2663.w;
                                        float2 _2666 = min(_2463, 1.0f.xx - _2463);
                                        _2679 = _2338 ? lerp(1.0f, (any(bool3(_2470.x || _2471.x, _2470.y || _2471.y, _2470.z || _2471.z)) || ((asuint(_2474) & 2147483647u) > 2139095040u)) ? 1.0f : ((_2640 + ((_2574 * _2582) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2551, _2564), _373).xy, _2474))) + ((_2576 * _2582) * _38.SampleCmpLevelZero(_26, float3(_2546 + float2(_2554, _2564), _373).xy, _2474))), _2287 ? min(_2664, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_2663.z - _2443.w) * 0.25f, min(_2666.x, _2666.y)))) : _2664) : 1.0f;
                                    }
                                    else
                                    {
                                        _2679 = clamp(dot(_470, _2122) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _2680 = _2679;
                                }
                                else
                                {
                                    _2680 = 1.0f;
                                }
                                float _2784;
                                float3 _2785;
                                float _2786;
                                float3 _2787;
                                float3 _2788;
                                float _2789;
                                float _2790;
                                [branch]
                                if (_2032 == 0u)
                                {
                                    float3 _2758 = SourceLightRecord(_1913).xyz * _2260;
                                    float3 _2771 = _1653.xyz;
                                    _2784 = _2260;
                                    _2785 = (SourceLightRecord(_1913).xyz * ((1.0f - SourceLightRecord(_1925).y) + ((1.0f / max(1.0f, max(max(_2758.x, _2758.y), _2758.z) * lerp(0.75f, 0.5f, 1.0f - _1457))) * SourceLightRecord(_1925).y))) * lerp(0.5f * SourceLightRecord(_1925).x, 1.0f, clamp(dot(normalize(lerp(float3(_470.x, 6.103515625e-05f, _470.z), _1511, _621)), _2122) + 0.5f, 0.0f, 1.0f));
                                    _2786 = _2281;
                                    _2787 = _2771;
                                    _2788 = _2771;
                                    _2789 = 1.0f;
                                    _2790 = 0.0f;
                                }
                                else
                                {
                                    float _2750;
                                    float _2751;
                                    float3 _2752;
                                    float3 _2753;
                                    float _2754;
                                    float _2755;
                                    if (_2032 == 3u)
                                    {
                                        float3 _2730 = -normalize(cross(_559, cross(_559, _2122)));
                                        _2750 = _2260 * (lerp(smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_1925).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_1925).x), _1798) * _1803, max(_1803, float(dot(_559, _2730) < (-0.00999999977648258209228515625f))) * _541, clamp((SourceLightRecord(_1925).x * 10.0f) - 3.0f, 0.0f, 1.0f)) * _2680);
                                        _2751 = clamp(dot(_1511, _2730), 0.0f, 1.0f);
                                        _2752 = lerp(0.5f.xxx, _1374, SourceLightRecord(_1925).y.xxx);
                                        _2753 = 0.0f.xxx;
                                        _2754 = 1.0f;
                                        _2755 = 0.0f;
                                    }
                                    else
                                    {
                                        bool _2689 = _2032 == 1u;
                                        float _2720;
                                        float3 _2721;
                                        float _2722;
                                        float _2723;
                                        if (_2689)
                                        {
                                            _2720 = max(smoothstep(0.0f, -0.20000000298023223876953125f, _1512 - SourceLightRecord(_1925).w), smoothstep(0.0f, lerp(0.100000001490116119384765625f, 1.0f, _539), clamp(_2280 + SourceLightRecord(_1925).x, -1.0f, 1.0f) + (SourceLightRecord(_1925).z * _1593)) * _2680);
                                            _2721 = _1378 * SourceLightRecord(_1925).y;
                                            _2722 = 1.0f;
                                            _2723 = 0.0f;
                                        }
                                        else
                                        {
                                            bool _2693 = _2032 == 2u;
                                            float _2705;
                                            if (_2693)
                                            {
                                                _2705 = smoothstep(SourceLightRecord(_1925).x + 0.0500000007450580596923828125f, SourceLightRecord(_1925).x - 0.0500000007450580596923828125f, _1368) * ((1.0f - SourceLightRecord(_1925).z) + (step(0.5f, _1371) * SourceLightRecord(_1925).z));
                                            }
                                            else
                                            {
                                                _2705 = 1.0f;
                                            }
                                            _2720 = _2281;
                                            _2721 = 0.0f.xxx;
                                            _2722 = _2705;
                                            _2723 = _2693 ? SourceLightRecord(_1925).y : 0.0f;
                                        }
                                        bool3 _2724 = _2689.xxx;
                                        _2750 = _2260;
                                        _2751 = _2720;
                                        _2752 = float3(_2724.x ? _1374.x : 0.0f.xxx.x, _2724.y ? _1374.y : 0.0f.xxx.y, _2724.z ? _1374.z : 0.0f.xxx.z);
                                        _2753 = _2721;
                                        _2754 = _2722;
                                        _2755 = _2723;
                                    }
                                    _2784 = _2750;
                                    _2785 = SourceLightRecord(_1913).xyz;
                                    _2786 = _2751;
                                    _2787 = _2752;
                                    _2788 = _2753;
                                    _2789 = _2754;
                                    _2790 = _2755;
                                }
                                float3 _2818;
                                [branch]
                                if (_2032 != 3u)
                                {
                                    float _2795 = lerp(_1380, 0.00999999977648258209228515625f, _2790);
                                    float _2798 = dot(_1246, normalize(_2122 + _412));
                                    float _2799 = _2795 * _2795;
                                    float _2803 = (((_2798 * _2799) - _2798) * _2798) + 1.0f;
                                    float _2804 = _2803 * _2803;
                                    _2818 = ((_1377 * clamp((((_2799 != _2804) ? (_2799 / _2804) : 1.0f) * (0.5f / ((_1690 + (_2795 * _1692)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * _2789) * SourceLightRecord(_1934).z;
                                }
                                else
                                {
                                    _2818 = 0.0f.xxx;
                                }
                                float3 _2821 = _2785 * _2784;
                                _2828 = _1874 + (((_2821 * lerp(_2788, _2787, _2786.xxx)) * 1.0f) + ((_2821 * _2818) * _2786));
                            }
                            else
                            {
                                _2828 = _1874;
                            }
                            _2829 = _2828;
                            break;
                        } while(false);
                        _2830 = _2829;
                        break;
                    } while(false);
                    _2831 = _2830;
                }
                else
                {
                    _2831 = _1874;
                }
                _2832 = _2831;
                break;
            } while(false);
            _1900 = _2832;
        }
    }
    float3 _2873;
    [branch]
    if (_50_m12 > 0.5f)
    {
        _2873 = lerp(lerp(0.5f.xxx, lerp(dot(_1873, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1873, _50_m14.xxx), _50_m15.xxx) * _50_m13, _50_m26.xyz, _50_m26.w.xxx) + ((_50_m27.xyz * (smoothstep(1.0f - _50_m16, 1.0f, 1.0f - clamp(_1796, 0.0f, 1.0f)) * _1135)) * _50_m17);
    }
    else
    {
        _2873 = _1873;
    }
    float4 _2880 = float4(_2873 * _19_m20.y, 1.0f);
    _2880.w = 1.0f;
    float4 _3264;
    [branch]
    if (_19_m94.w < 0.5f)
    {
        float3 _2885 = -_412;
        float _2901 = _603 * _19_m46.w;
        float _2906 = max(0.00999999977648258209228515625f, _2901 + _19_m47.w);
        float3 _2920 = exp(_19_m45.xyz * ((-max(0.0f, (_413 * _19_m44.w) - _19_m43.w)) * (((1.0f - exp(-_2906)) / _2906) * exp(_2901 + _19_m48.w))));
        float _2923 = dot(_2885, _19_m44.xyz);
        float _2929 = _19_m45.w * _19_m45.w;
        float _2933 = (1.0f + _2929) - ((2.0f * _19_m45.w) * _2923);
        float3 _3256;
        float _3257;
        if (_19_m55.z > 0.0f)
        {
            uint3 _3084 = (uint3(int3(_1444, _1445, int(_19_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _3085 = _3084.y;
            uint _3086 = _3084.z;
            uint _3089 = _3084.x + (_3085 * _3086);
            uint _3091 = _3085 + (_3086 * _3089);
            uint _3093 = _3086 + (_3089 * _3091);
            uint _3095 = _3089 + (_3091 * _3093);
            float _3120 = dot(_2885, -_17_m0[2].xyz);
            float3 _3127 = _463 - _17_m11.xyz;
            float _3129 = (_19_m55.w * ((_3120 > 5.9604644775390625e-08f) ? (1.0f / _3120) : 0.0f)) * (1.0f / _413);
            float _3130 = _3127.y;
            float _3131 = _3129 * _3130;
            float _3133 = _17_m11.y + _3131;
            float _3134 = _3130 - _3131;
            float _3136 = (1.0f - _3129) * _413;
            float _3150 = max(-127.0f, _19_m49.z * _3134);
            float _3174 = max(-127.0f, _19_m52.x * _3134);
            float _3185 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_3133 - _19_m49.x)))) * ((abs(_3150) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3150)) / _3150) : (0.693147182464599609375f - (0.2402265071868896484375f * _3150)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_3133 - _19_m52.z)))) * ((abs(_3174) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3174)) / _3174) : (0.693147182464599609375f - (0.2402265071868896484375f * _3174))));
            float _3207 = clamp((_413 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _3210 = clamp((max(clamp(exp2(-(_3185 * _3136)), 0.0f, 1.0f), _19_m51.w) + clamp((_413 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _3207, 0.0f, 1.0f);
            float4 _3250 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _66.SampleLevel(_24, float3((_1848 + ((((float3(uint3(_3095, _3091 + (_3093 * _3095), _378) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _19_m59.w).xy) * _19_m57.xy, (log2((_393 * _19_m56.x) + _19_m56.y) * _19_m56.z) / _19_m55.z), 0.0f), clamp((_393 - _19_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _3256 = _3250.xyz + (((_19_m51.xyz * (1.0f - _3210)) + (((_19_m54.xyz * pow(clamp(dot(_412, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_3185 * max(_3136 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3207))) * _3250.w);
            _3257 = _3250.w * _3210;
        }
        else
        {
            float3 _2960 = _463 - _17_m11.xyz;
            float _2962 = _2960.y;
            float _2976 = max(-127.0f, _19_m49.z * _2962);
            float _3000 = max(-127.0f, _19_m52.x * _2962);
            float _3011 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_17_m11.y - _19_m49.x)))) * ((abs(_2976) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2976)) / _2976) : (0.693147182464599609375f - (0.2402265071868896484375f * _2976)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_17_m11.y - _19_m52.z)))) * ((abs(_3000) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3000)) / _3000) : (0.693147182464599609375f - (0.2402265071868896484375f * _3000))));
            float _3033 = clamp((_413 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _3036 = clamp((max(clamp(exp2(-(_3011 * _413)), 0.0f, 1.0f), _19_m51.w) + clamp((_413 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _3033, 0.0f, 1.0f);
            _3256 = (_19_m51.xyz * (1.0f - _3036)) + (((_19_m54.xyz * pow(clamp(dot(_412, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_3011 * max(_413 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3033));
            _3257 = _3036;
        }
        float3 _3262 = (_2880.xyz * (_2920 * _3257)) + ((((clamp(((_19_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2923 * _2923)))) + _19_m48.xyz) + (_19_m47.xyz * ((1.0f - _2929) / max((12.56637096405029296875f * _2933) * sqrt(_2933), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2920)) * _3257) + _3256);
        _3264 = float4(_3262.x, _3262.y, _3262.z, _2880.w);
    }
    else
    {
        _3264 = _2880;
    }
    _14 = _3264;
    _15 = _1407;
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
