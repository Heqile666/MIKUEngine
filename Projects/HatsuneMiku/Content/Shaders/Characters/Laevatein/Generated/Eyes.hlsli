#define _31 DataBinding0_17
#define _40 DataBinding0_53
#define _38 SourceSceneTexture(8u)
#define _51 TextureBinding1_2
#define _52 TextureBinding0_41
#define _53 TextureBinding1_3
#define _54 TextureBinding1_1
#define _55 TextureBinding0_29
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

static float _339;
static float3 _340;
static float _342;
static uint _343;

static const int2 _319[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _320[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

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
static const _21 _22_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000031u)), float4(asfloat(0x0007fe82u), asfloat(0x0007f8ebu), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x0000000au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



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



// Captured constant buffer _49_50 (400 bytes).
static const float _50_m0 = asfloat(0x00000000u);
static const float _50_m1 = asfloat(0x00000000u);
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
static const float _50_m18 = asfloat(0x3f0ccccdu);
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
static const float _50_m31 = asfloat(0x3e19999au);
static const float _50_m32 = asfloat(0x00000000u);
static const float _50_m33 = asfloat(0x00000000u);
static const float4 _50_m34 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m35 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m36 = float4(asfloat(0x00000000u), asfloat(0x40521fd9u), asfloat(0x41879648u), asfloat(0x3f800000u));
static const float4 _50_m37 = float4(asfloat(0x405c4306u), asfloat(0x404095beu), asfloat(0x4033e653u), asfloat(0x3f800000u));
static const float _50_m38 = asfloat(0x00000000u);
static const float _50_m39 = asfloat(0x3f800000u);
static const float _50_m40 = asfloat(0x00000000u);
static const float _50_m41 = asfloat(0x00000000u);
static const float4 _50_m42 = float4(asfloat(0x3fa342a6u), asfloat(0x3e73f75fu), asfloat(0x3f3ba4c2u), asfloat(0x3f800000u));
static const float4 _50_m43 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _50_m45 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _50_m46 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _50_m47 = asfloat(0x00000000u);
static const float _50_m48 = asfloat(0x00000000u);
static const float _50_m49 = asfloat(0x00000000u);
static const float _50_m50 = asfloat(0x00000000u);
static const float _50_m51 = asfloat(0x00000000u);
static const float _50_m52 = asfloat(0x00000000u);
static const float _50_m53 = asfloat(0x00000000u);
static const float _50_m54 = asfloat(0x00000000u);

// Captured constant buffer _56_57 (2560 bytes).
static const float4 _57_m0[32] = {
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
static const float4x4 _57_m1[32] = {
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





Texture2D<float4> _41 : register(t22, space0);
Texture3D<float4> _43 : register(t37, space0);
Texture3D<float4> _44 : register(t34, space0);
Texture3D<float4> _45 : register(t36, space0);
Texture3D<float4> _46 : register(t33, space0);
Texture3D<float4> _47 : register(t35, space0);
Texture3D<float4> _48 : register(t32, space0);





Texture3D<float4> _60 : register(t38, space0);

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
    float _358 = 1.0f / gl_FragCoord.w;
    float3 _373 = lerp(-_4, float3(_17_m0[2u].x, _17_m0[2u].y, _17_m0[2u].z), _19_m4.w.xxx);
    float _374 = dot(_373, _373);
    float _376 = rsqrt(max(_374, 9.9999999392252902907785028219223e-09f));
    float3 _377 = _373 * _376;
    float _378 = _374 * _376;
    uint _381 = asuint(_22_m0_Element0._m2.x);
    bool _386 = (asuint(_22_m0_Element0._m1.w) & 16u) != 0u;
    float4 _403;
    float4 _404;
    float4 _405;
    if (_386)
    {
        _403 = _31.Load<float4>((_381 + 2u) * 16 + 0);
        _404 = _31.Load<float4>((_381 + 1u) * 16 + 0);
        _405 = _31.Load<float4>(_381 * 16 + 0);
    }
    else
    {
        _403 = _22_m0_Element0._m0[2];
        _404 = _22_m0_Element0._m0[1];
        _405 = _22_m0_Element0._m0[0];
    }
    float2 _406 = frac(_3);
    float2 _407 = _406 - 0.5f.xx;
    float _408 = dot(_407, _407);
    float _409 = step(0.25f, _408);
    float _411 = 1.0f / length(_5);
    float3 _417 = cross(_5, _6.xyz);
    float4 _438 = _53.SampleBias(_25, _3 - (((normalize(mul(float3x3(_6.xyz * _411, (_417 * ((_6.w > 0.0f) ? 1.0f : (-1.0f))) * _411, _5 * _411), _377)).xy * _50_m31) * float2(1.0f, 0.25f)) * smoothstep(0.25f, 0.0500000007450580596923828125f, _408)), _19_m16);
    float3 _443 = _438.xyz * _50_m24.xyz;
    float _449 = _438.w * _50_m24.w;
    float3 _453 = _4 + _17_m11.xyz;
    float3 _457 = _453 - float3(_405.w, _342, _403.w);
    _457.y = 6.103515625e-05f;
    float3 _460 = normalize(_457);
    float3x3 _465 = float3x3(_6.xyz * 1.0f, (_417 * _6.w) * 1.0f, _5 * 1.0f);
    float3 _470 = _443 * _50_m18;
    float3 _474 = lerp(dot(_470, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _470, _50_m19.xxx);
    float3 _480 = normalize(_5) * (gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _50_m5)));
    float2 _485 = (_406 * 2.0f) - 1.0f.xx;
    float3 _486 = float3(_485.x, _485.y, _340.z);
    float2 _487 = _485.xy;
    _486.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_487, _487), 0.0f, 1.0f)));
    float2 _495 = _486.xy * (-_50_m39);
    float3 _496 = float3(_495.x, _495.y, _486.z);
    float3 _501 = normalize(mul(lerp(_496 * float3(-0.125f, -0.125f, 1.0f), float3(0.0f, 0.0f, 1.0f), _409.xxx), _465));
    uint2 _504 = uint2(gl_FragCoord.xy);
    float3 _514 = mul(float3x3(_17_m1[0].xyz, _17_m1[1].xyz, _17_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    float4 _528 = float4(_342, _342, _342, float((asuint((_19_m92.x > 0.5f) ? _19_m92.y : _22_m0_Element0._m7.x) >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _529 = _528.w;
    float _537 = lerp(_19_m22.x, 1.0f, _19_m94.w) * _19_m20.x;
    float _539 = _501.z;
    float3 _541 = normalize(float3(_501.x, 6.103515625e-05f, _539));
    float4 _1036;
    float3 _1037;
    float3 _1038;
    float _1039;
    if (_19_m83.y < 0.5f)
    {
        float3 _559 = _453 - (_19_m108.xyz + (_514 * (-_19_m110.w)));
        float _574 = max(min(max((max(abs(_559.x), abs(_559.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_559.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _876;
        float4 _877;
        float4 _878;
        float _879;
        float _880;
        if ((_19_m108.w != 0.0f) && (_574 < 1.0f))
        {
            float3 _587 = _453 - (_19_m108.xyz + (_514 * (-_19_m110.y)));
            float _601 = max(clamp((max(abs(_587.x), abs(_587.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_587.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _677;
            float4 _678;
            float4 _679;
            float4 _680;
            if (_601 < 1.0f)
            {
                float3 _610 = ((_453 * 2.0f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _612 = _610 - floor(_610);
                float4 _616 = _43.SampleLevel(_25, _612, 0.0f);
                float _617 = 1.0f - _601;
                float _621 = _19_m109.y * 0.5f;
                float _626 = _612.x;
                float _627 = clamp(_612.y, _621, 1.0f - _621) * 0.3333333432674407958984375f;
                float _628 = _612.z;
                float4 _631 = _44.SampleLevel(_24, float3(_626, _627, _628), 0.0f);
                float _647 = _616.x;
                float _657 = _616.y;
                float _667 = _616.z;
                _677 = _574 + (_631.w * _617);
                _678 = float4(((_44.SampleLevel(_24, float3(_626, _627 + 0.666666686534881591796875f, _628), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _667, _667) * _617;
                _679 = float4(((_44.SampleLevel(_24, float3(_626, _627 + 0.3333333432674407958984375f, _628), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _657, _657) * _617;
                _680 = float4(((_631.xyz * 4.0f) - 2.0f.xxx) * _647, _647) * _617;
            }
            else
            {
                _677 = _574;
                _678 = 0.0f.xxxx;
                _679 = 0.0f.xxxx;
                _680 = 0.0f.xxxx;
            }
            float3 _686 = _453 - (_19_m108.xyz + (_514 * (-_19_m110.z)));
            float _700 = max(clamp((max(abs(_686.x), abs(_686.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_686.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _780;
            float4 _781;
            float4 _782;
            float4 _783;
            if (_700 < 1.0f)
            {
                float3 _709 = ((_453 * 0.5f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _711 = _709 - floor(_709);
                float4 _715 = _45.SampleLevel(_25, _711, 0.0f);
                float _717 = _601 * (1.0f - _700);
                float _721 = _19_m109.y * 0.5f;
                float _726 = _711.x;
                float _727 = clamp(_711.y, _721, 1.0f - _721) * 0.3333333432674407958984375f;
                float _728 = _711.z;
                float4 _731 = _46.SampleLevel(_24, float3(_726, _727, _728), 0.0f);
                float _747 = _715.x;
                float _758 = _715.y;
                float _769 = _715.z;
                _780 = _677 + (_731.w * _717);
                _781 = _678 + (float4(((_46.SampleLevel(_24, float3(_726, _727 + 0.666666686534881591796875f, _728), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _769, _769) * _717);
                _782 = _679 + (float4(((_46.SampleLevel(_24, float3(_726, _727 + 0.3333333432674407958984375f, _728), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _758, _758) * _717);
                _783 = _680 + (float4(((_731.xyz * 4.0f) - 2.0f.xxx) * _747, _747) * _717);
            }
            else
            {
                _780 = _677;
                _781 = _678;
                _782 = _679;
                _783 = _680;
            }
            float4 _866;
            float4 _867;
            float4 _868;
            float _869;
            if (_700 > 0.0f)
            {
                float3 _792 = ((_453 * 0.125f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _795 = _19_m109.xyz * 0.5f;
                float3 _797 = clamp(_792 - floor(_792), _795, 1.0f.xxx - _795);
                float4 _801 = _47.SampleLevel(_25, _797, 0.0f);
                float _803 = _700 * (1.0f - _574);
                float _807 = _19_m109.y * 0.5f;
                float _812 = _797.x;
                float _813 = clamp(_797.y, _807, 1.0f - _807) * 0.3333333432674407958984375f;
                float _814 = _797.z;
                float4 _817 = _48.SampleLevel(_24, float3(_812, _813, _814), 0.0f);
                float _833 = _801.x;
                float _844 = _801.y;
                float _855 = _801.z;
                _866 = _781 + (float4(((_48.SampleLevel(_24, float3(_812, _813 + 0.666666686534881591796875f, _814), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _855, _855) * _803);
                _867 = _782 + (float4(((_48.SampleLevel(_24, float3(_812, _813 + 0.3333333432674407958984375f, _814), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _844, _844) * _803);
                _868 = _783 + (float4(((_817.xyz * 4.0f) - 2.0f.xxx) * _833, _833) * _803);
                _869 = _780 + (_817.w * _803);
            }
            else
            {
                _866 = _781;
                _867 = _782;
                _868 = _783;
                _869 = _780;
            }
            float _872 = clamp((_869 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _876 = _866;
            _877 = _867;
            _878 = _868;
            _879 = _872 - _574;
            _880 = (_872 + _574) * 0.5f;
        }
        else
        {
            _876 = 0.0f.xxxx;
            _877 = 0.0f.xxxx;
            _878 = 0.0f.xxxx;
            _879 = 0.0f;
            _880 = 1.0f;
        }
        float4 _900 = _878 + float4(_19_m111.x * _880, (_19_m111.y * _880) + ((_19_m111.w * _879) * 0.5f), _19_m111.z * _880, (_19_m111.w * _880) + ((_19_m111.y * _879) * 0.375f));
        float4 _920 = _877 + float4(_19_m112.x * _880, (_19_m112.y * _880) + ((_19_m112.w * _879) * 0.5f), _19_m112.z * _880, (_19_m112.w * _880) + ((_19_m112.y * _879) * 0.375f));
        float4 _940 = _876 + float4(_19_m113.x * _880, (_19_m113.y * _880) + ((_19_m113.w * _879) * 0.5f), _19_m113.z * _880, (_19_m113.w * _880) + ((_19_m113.y * _879) * 0.375f));
        float4 _944 = float4(_541, 1.0f);
        float3 _950 = max(float3(dot(_900, _944), dot(_920, _944), dot(_940, _944)), 0.0f.xxx) * _537;
        float3 _958 = ((_900.xyz * 0.2125999927520751953125f) + (_920.xyz * 0.715200006961822509765625f)) + (_940.xyz * 0.072200000286102294921875f);
        float3 _962 = _958 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_958, _958)));
        float _964 = abs(_962.y);
        float3 _965 = _962;
        _965.y = _964;
        float4 _966 = float4(_965.x, _965.y, _965.z, 0.0f.xxxx.w);
        _966.w = 1.0f;
        float4 _970 = float4(_962.x, _964, _962.z, 1.0f);
        float3 _975 = max(float3(dot(_900, _970), dot(_920, _970), dot(_940, _970)), 0.0f.xxx);
        float _983 = _950.z;
        float _984 = _950.y;
        float4 _989 = lerp(float4(_983, _984, -1.0f, 0.666666686534881591796875f), float4(_984, _983, 0.0f, -0.3333333432674407958984375f), step(_983, _984).xxxx);
        float _990 = _950.x;
        float _991 = _989.x;
        float4 _999 = lerp(float4(_991, _989.yw, _990), float4(_990, _989.yz, _991), step(_991, _990).xxxx);
        float _1000 = _999.x;
        float _1001 = _999.w;
        float _1002 = _999.y;
        float _1004 = _1000 - min(_1001, _1002);
        float _1014 = frac(abs(_999.z + ((_1001 - _1002) / ((6.0f * _1004) + 9.9999997473787516355514526367188e-05f))));
        float _1021 = min(_1004 / (_1000 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_1014 - 0.5f))) * clamp(_1000, 0.0f, 1.0f));
        float _1023 = 2.0f / (2.0f - _1021);
        _1036 = _966;
        _1037 = _950;
        _1038 = lerp(1.0f.xxx, clamp(abs((frac(float3(_1014, _1021, _1023).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _1021.xxx) * _1023;
        _1039 = max(max(max(_975.x, _975.y), _975.z), 0.0f) * _537;
    }
    else
    {
        _1036 = 0.0f.xxxx;
        _1037 = 1.0f.xxx;
        _1038 = _19_m84.xyz;
        _1039 = _537;
    }
    float3 _1163;
    float3 _1164;
    float3 _1165;
    float _1166;
    [branch]
    if ((_529 - _50_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _1061 = _386.xxx;
        float3 _1063 = _10.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1064 = float3(_1061.x ? _1063.x : _10.x, _1061.y ? _1063.y : _10.y, _1061.z ? _1063.z : _10.z);
        float3 _1067 = _1064 * _19_m92.z;
        float3 _1071 = abs(float3(_1061.x ? _9.xzy.x : _9.x, _1061.y ? _9.xzy.y : _9.y, _1061.z ? _9.xzy.z : _9.z)) - 0.20000000298023223876953125f.xxx;
        float3 _1074 = max((_1071 * _1071) * _1071, 6.103515625e-05f.xxx);
        float3 _1077 = _1074 / dot(_1074, 1.0f.xxx).xxx;
        float _1107 = clamp(_529 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _1064.y) * clamp(_529 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _1109 = _1107 * (2.0f - _1107);
        float _1114 = smoothstep(2.0f - _1109, 2.349999904632568359375f - _1109, 0.0f) * float(gl_FrontFacing);
        float3 _1116 = _1114.xxx;
        float2 _1122 = ((((_52.SampleBias(_25, _1067.xz, _19_m16) * _1077.y) + (_52.SampleBias(_25, _1067.xy, _19_m16) * _1077.z)) + (_52.SampleBias(_25, _1067.zy, _19_m16) * _1077.x)).xy * 2.0f) - 1.0f.xx;
        float3 _1123 = float3(_1122.x, _1122.y, _340.z);
        float2 _1124 = _1122.xy;
        _1123.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1124, _1124), 0.0f, 1.0f)));
        float2 _1132 = _1123.xy * 2.0f;
        float3 _1134 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_1132.x, _1132.y, _1123.z), _1116);
        float3 _1138 = _1134 * rsqrt(max(6.103515625e-05f, dot(_1134, _1134)));
        float _1139 = _501.y;
        float _1142 = step(0.00999999977648258209228515625f, 1.0f - (_1139 * _1139));
        float _1145 = lerp(_539, _1139, _1142);
        float3 _1152 = (float3(0.0f, _1142, 1.0f - _1142) - (_501 * _1145)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_1145 * _1145)));
        _1163 = ((cross(_1152, _501) * _1138.x) + (_1152 * _1138.y)) + (_501 * _1138.z);
        _1164 = lerp(_474 * 1.0f, 0.3079999983310699462890625f.xxx, _1116);
        _1165 = lerp(_443 * 1.0f, 0.87999999523162841796875f.xxx, _1116);
        _1166 = lerp(_50_m2, 0.0f, _1114);
    }
    else
    {
        _1163 = _501;
        _1164 = _474;
        _1165 = _443;
        _1166 = _50_m2;
    }
    float _1168 = 0.959999978542327880859375f - (_1166 * 0.959999978542327880859375f);
    float3 _1169 = _1165 * _1168;
    float3 _1170 = _1164 * _1168;
    float2 _1183 = (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx) - (_8.xy / max(_8.z, 9.9999999392252902907785028219223e-09f).xx);
    _1183.y = -_1183.y;
    float2 _1196 = ((sqrt(sqrt(abs(_1183 * 0.5f))) * float2(int2(sign(_1183)))) * 0.5f) + 0.5f.xx;
    float4 _1197 = float4(_1196.x, _1196.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _1197.z = 1.0f;
    _1197.w = 0.4000000059604644775390625f;
    float3 _1210 = lerp(-_33_m0.xyz, _19_m93.xyz, _19_m83.w.xxx);
    float3 _1214 = normalize(float3(_1210.x, 6.103515625e-05f, _1210.z));
    float3 _1224 = lerp(_33_m3.xyz, _19_m87.xyz, _19_m94.y.xxx);
    float3 _1230 = _1224 * lerp(_33_m3.w, _19_m87.w, _19_m94.w);
    float3x3 _1235 = float3x3(_405.xyz, _404.xyz, _403.xyz);
    float3 _1236 = mul(_1210, _1235);
    float3 _1241 = (_1236 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1236, _1236)))).xyz;
    _1241.y = 0.0f;
    float3 _1243 = mul(_1235, _1241);
    int _1251 = int(_504.x);
    int _1252 = int(_504.y);
    float _1263 = lerp(lerp(1.0f, _41.Load(int3(int3(_1251, _1252, 0).xy, 0)).x, _37_m6.x), 1.0f, _19_m83.z);
    float3 _1271 = _1170 * _19_m82.z;
    float3 _1272 = _1271 * 0.64999997615814208984375f;
    float _1279 = 1.0f - _409;
    float3 _1281 = _50_m37.xyz * _409;
    float3 _1288 = _50_m36.xyz * _449;
    float3 _1291 = _1169 * ((_1279.xxx + _1281) * ((1.0f - _449).xxx + _1288));
    float4 _1305 = _51.SampleLevel(_24, float2((clamp(dot(_1163, (_1243 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1243, _1243)))).xyz) + (_19_m93.w * _19_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1306 = _1305.w;
    float _1308 = _1305.x;
    float _1309 = _1305.y;
    float _1310 = _1305.z;
    float _1315 = max(max(_1308, _1309), _1310) - min(min(_1308, _1309), _1310);
    float4 _1323 = _51.SampleLevel(_24, float2((dot(_1163, _514) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _1324 = _1323.w;
    float _1329 = min(1.0f, 1.0f);
    float _1330 = min(_1329, _1306);
    float3 _1334 = ((clamp(dot(_541, _19_m88.xyz) + _19_m89.x, 0.0f, 1.0f) * _19_m89.y) + _19_m89.z).xxx * lerp(_1038, 1.0f.xxx, (_19_m83.y * _1330).xxx);
    float3 _1336 = _1330.xxx;
    float3 _1359 = _1263.xxx;
    float3 _1360 = lerp((_1334 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1039), 1.5f), clamp(_1039, 1.25f, 1.75f), _19_m83.x)) * _19_m82.w, (lerp(dot(_1230, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1230, _1336) + ((_1334 * clamp(_1039, 0.0f, 1.5f)) * ((1.0f - _19_m94.y).xxx + (_1224 * _19_m94.y)))) * _19_m82.y, _1359);
    float3 _1361 = lerp(lerp(lerp(dot(_1272, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1272, 1.2000000476837158203125f.xxx), _1271, clamp(_1324 + _1306, 0.0f, 1.0f).xxx), _1291, _1336);
    float3 _1367 = _1361 * ((1.0f - _1315).xxx + (_1305.xyz * _1315));
    float3 _1376 = lerp(lerp(_1271, _1291, _1324.xxx), _1367 * clamp(dot(_1361, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_1367, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _1359);
    float4 _1380 = float4(_1376, _1263);
    float _1382 = lerp(_1324, _1330, _1263);
    float4 _1405 = _54.SampleBias(_24, (normalize(mul(float3x3(_17_m0[0].xyz, _17_m0[1].xyz, _17_m0[2].xyz), mul(_496, _465))).xy * 0.5f) + 0.5f.xx, _19_m16);
    float _1422 = (1.0f - _50_m6) + (_449 * _50_m6);
    float3 _1424 = ((_1360 * _1376) * _1422) + ((((_1405.xyz * _50_m42.w) + (_50_m42.xyz * _1405.w)) * _1279) * ((_1360 * (((_1382 * 0.5f) + 0.5f) * lerp(_19_m82.z, 1.0f, _1382))) * 1.0f));
    float _1425 = dot(_1424, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _1428 = clamp(_1425 - 0.5f, 0.0f, 0.5f);
    float _1433 = dot(_1214, _1163);
    float _1444 = dot(_377, _1163);
    float _1450 = 1.0f - _1263;
    float3 _1490 = (lerp(_1425.xxx, _1424, ((_1428 * _1428) + 1.0f).xxx) + ((((((lerp(_1037 * (1.0f / max(max(max(_1037.x, _1037.y), _1037.z) * 0.5f, 1.0f)), _1230, _1359) * clamp(lerp(dot(_1036.xyz, _1163) * _1036.w, ((-_1433) * ((_1433 * 0.5f) - 1.0f)) + 0.5f, _1263), 0.0f, 1.0f)) * ((_1450 + (clamp(-dot(_1214.xz, normalize(_514.xz)), 0.0f, 1.0f) * _1263)) * (1.0f - _19_m94.x))) * smoothstep(0.60000002384185791015625f, 0.800000011920928955078125f, 1.0f - abs(_1444))) * _1329) * (_1450 + (smoothstep(0.100000001490116119384765625f, 0.039999999105930328369140625f, dot(_1169, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f))) * _1263))) * max(0.1500000059604644775390625f.xxx, _1169))) + ((((_1281 * _19_m95.y) + (_1288 * _19_m95.z)) + (_1165 * _19_m95.x)) * _1422);
    float2 _1491 = float2(_504);
    float2 _1493 = floor(_1491 * 0.03125f);
    int _1501 = int((_1493.x + (_1493.y * _35_m9)) * 8.0f);
    float _1508 = floor(_358 - (_19_m3.y * _35_m15));
    float _1512 = clamp(_1508, 0.0f, _35_m11 - 1.0f);
    int _1514 = int(_1512 * 8.0f);
    float3 _1516;
    _1516 = _1490;
    float3 _1517;
    [loop]
    for (int _1519 = 0; _1519 < int(SourceLightWordCount()); _1516 = _1517, _1519++)
    {
        uint _1540 = SourceLightMask(uint(_1519));
        uint _1541 = uint(_1519);
        _1517 = _1516;
        uint _1546;
        float3 _1543;
        [loop]
        for (uint _1545 = _1540; _1545 != 0u; _1517 = _1543, _1545 = _1546)
        {
            uint _1550 = firstbitlow(_1545);
            _1546 = _1545 ^ (1u << (_1550 & 31u));
            int _1556 = int((32u * _1541) + _1550) * 8;
            int _1559 = _1556 + 1;
            int _1562 = _1556 + 2;
            int _1565 = _1556 + 3;
            int _1568 = _1556 + 4;
            int _1571 = _1556 + 5;
            int _1574 = _1556 + 6;
            int _1577 = _1556 + 7;
            uint _1581 = uint(SourceLightRecord(_1571).w);
            float _1656;
            if ((_1581 & 1u) == 1u)
            {
                uint _1587 = asuint(SourceLightRecord(_1571).x);
                uint _1594 = asuint(SourceLightRecord(_1571).y);
                uint _1601 = asuint(SourceLightRecord(_1571).z);
                uint _1608 = asuint(SourceLightRecord(_1574).x);
                uint _1615 = asuint(SourceLightRecord(_1574).y);
                uint _1622 = asuint(SourceLightRecord(_1574).z);
                float3 _1641 = abs(mul(float4(_453 - SourceLightRecord(_1559).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_1587).x, spvUnpackHalf2x16(_1601).x, spvUnpackHalf2x16(_1615).x, 0.0f), float4(spvUnpackHalf2x16(_1587 >> 16u).x, spvUnpackHalf2x16(_1601 >> 16u).x, spvUnpackHalf2x16(_1615 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_1594).x, spvUnpackHalf2x16(_1608).x, spvUnpackHalf2x16(_1622).x, 0.0f), float4(spvUnpackHalf2x16(_1594 >> 16u).x, spvUnpackHalf2x16(_1608 >> 16u).x, spvUnpackHalf2x16(_1622 >> 16u).x, 0.0f))).xyz);
                float _1648 = SourceLightRecord(_1577).x * 0.5f;
                float _1654 = 1.0f - clamp((max(max(_1641.x, _1641.y), _1641.z) - (_1648 + 0.5f)) / (0.5f - _1648), 0.0f, 1.0f);
                _1656 = _1654 * _1654;
            }
            else
            {
                _1656 = 1.0f;
            }
            if (false || (_1656 < 0.001000000047497451305389404296875f))
            {
                _1543 = _1517;
                continue;
            }
            float3 _2395;
            do
            {
                uint _1664 = uint(SourceLightRecord(_1556).w);
                [branch]
                if (_1664 >= 4u)
                {
                    _2395 = _1517;
                    break;
                }
                float3 _2394;
                if (SourceLightRecord(_1556).w < 1.5f)
                {
                    float3 _2393;
                    do
                    {
                        uint _1675 = asuint(SourceLightRecord(_1565).w);
                        if ((_1675 == 16u) || ((SourceLightRecord(_1565).z + _19_m94.z) < 0.5f))
                        {
                            _2393 = _1517;
                            break;
                        }
                        bool _1686 = (_1664 & 1u) == 0u;
                        bool _1690 = (!_1686) && (SourceLightRecord(_1562).z > 0.0f);
                        bool _1691 = _1675 == 4u;
                        float _1692 = float(_1686);
                        float _1700 = (0.5f + (0.5f * SourceLightRecord(_1562).y)) - abs(SourceLightRecord(_1562).x);
                        float _1701 = SourceLightRecord(_1562).y - _1700;
                        float _1708 = abs(max((1.0f - abs(_1700)) - abs(_1701), 0.00048828125f));
                        float3 _1712 = normalize(float3(_1700, _1701, (SourceLightRecord(_1562).x >= 0.0f) ? _1708 : (-_1708)));
                        float _1718 = lerp(SourceLightRecord(_1574).w, max(2.0f * SourceLightRecord(_1568).y, 0.100000001490116119384765625f), float(_1691));
                        float3 _1723 = SourceLightRecord(_1559).xyz - _453;
                        float3 _1724 = -_1712;
                        float3 _1729 = lerp(_1723, _1724 * dot(_1723, _1724), (float(_1691 && (SourceLightRecord(_1568).z > 0.5f)) * _1692).xxx);
                        float _1730 = dot(_1729, _1729);
                        float _1731 = rsqrt(_1730);
                        float3 _1732 = _1729 * _1731;
                        float3 _1765;
                        float _1766;
                        if (_1690)
                        {
                            float3 _1736 = (_1712 * SourceLightRecord(_1562).z) * 0.5f;
                            float3 _1737 = _1729 - _1736;
                            float3 _1738 = _1729 + _1736;
                            float _1739 = length(_1737);
                            float _1740 = length(_1738);
                            float3 _1749 = normalize(cross(cross(_1712, _1732), _1712));
                            _1765 = _1749;
                            _1766 = ((1.0f / ((((_1739 * _1740) + dot(_1737, _1738)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_1749, _1737) / _1739) + (dot(_1749, _1738) / _1740)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_1562).z * _1731, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _1765 = _1732;
                            _1766 = 1.0f;
                        }
                        float _1788;
                        if (_1718 < 0.0f)
                        {
                            float _1782 = _1730 * (SourceLightRecord(_1559).w * SourceLightRecord(_1559).w);
                            float _1785 = clamp(1.0f - (_1782 * _1782), 0.0f, 1.0f);
                            _1788 = lerp(1.0f / (_1730 + 1.0f), _1766, float(_1690)) * (_1785 * _1785);
                        }
                        else
                        {
                            float3 _1771 = _1729 * SourceLightRecord(_1559).w;
                            _1788 = _1766 * pow(1.0f - clamp(dot(_1771, _1771), 0.0f, 1.0f), _1718);
                        }
                        float _1793 = clamp((dot(_1765, _1724) - SourceLightRecord(_1562).z) * SourceLightRecord(_1562).w, 0.0f, 1.0f);
                        float _1796 = _1788 * lerp(1.0f, _1793 * _1793, _1692);
                        int _1798 = int(SourceLightRecord(_1577).w);
                        float _1903;
                        if ((!_1690) && (_1798 >= 0))
                        {
                            uint _1804 = uint(_1798);
                            float2 _1896;
                            [branch]
                            if (_1692 != 0.0f)
                            {
                                float4 _1886 = mul(_57_m1[_1804], float4(_453, 1.0f));
                                _1896 = _57_m0[_1804].xy + (clamp(_1886.xy / _1886.w.xx, 0.0f.xx, 1.0f.xx) * _57_m0[_1804].zw);
                            }
                            else
                            {
                                float3 _1819 = mul(float4(-_1729, 0.0f), _57_m1[_1804]).xyz;
                                float3 _347 = _1819;
                                float3 _346 = _1819;
                                float3 _345 = abs(_1819);
                                uint _1828 = uint(int(_345.y > _345.x));
                                uint _1834 = (_345.z > _345[_1828]) ? 2u : _1828;
                                uint _1840 = (_1834 * 2u) + uint(_346[_1834] < 0.0f);
                                float _1844 = abs(_347[_1840 / 2u]);
                                float _1864 = 0.5f - (0.000244140625f / _57_m0[_1804].w);
                                _1896 = _57_m0[_1804].xy + (clamp(float2((float(_1840) + ((((_347[uint(_319[_1840].x)] * _320[_1840].x) / _1844) * _1864) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_347[uint(_319[_1840].y)] * _320[_1840].y) / _1844) * _1864)), 0.0f.xx, 1.0f.xx) * _57_m0[_1804].zw);
                            }
                            _1903 = _1796 * _55.SampleLevel(_24, _1896, 0.0f).x;
                        }
                        else
                        {
                            _1903 = _1796;
                        }
                        float _1904 = _1903 * _1656;
                        float3 _2392;
                        do
                        {
                            float3 _2391;
                            [branch]
                            if (_1904 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_1691)
                                {
                                    _2392 = lerp(_1517, SourceLightRecord(_1556).xyz, (_1904 * (SourceLightRecord(_1568).x * ((1.0f - SourceLightRecord(_1568).w) + (smoothstep(-0.5f, 0.5f, dot(_480, _1765)) * SourceLightRecord(_1568).w)))).xxx);
                                    break;
                                }
                                float _1924 = dot(_1163, _1765);
                                float _1925 = clamp(_1924, 0.0f, 1.0f);
                                float _2324;
                                if (_1675 != 0u)
                                {
                                    bool _1931 = _1686 || ((_1581 & 2u) != 0u);
                                    int _1981;
                                    if (_1931)
                                    {
                                        _1981 = int(SourceLightRecord(_1565).x);
                                    }
                                    else
                                    {
                                        uint _1936 = asuint(SourceLightRecord(_1562).w);
                                        uint _1937 = asuint(SourceLightRecord(_1565).x);
                                        float3 _1938 = _453 - SourceLightRecord(_1559).xyz;
                                        float3 _1939 = abs(_1938);
                                        float _1940 = _1939.x;
                                        float _1941 = _1939.y;
                                        float _1943 = _1939.z;
                                        int _1976;
                                        if ((_1940 > _1941) && (_1940 > _1943))
                                        {
                                            _1976 = int((_1938.x > 0.0f) ? (_1936 & 1023u) : ((_1936 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _1968;
                                            if (_1941 > _1943)
                                            {
                                                _1968 = int((_1938.y > 0.0f) ? ((_1936 >> 20u) & 1023u) : (_1937 & 1023u));
                                            }
                                            else
                                            {
                                                _1968 = int((_1938.z > 0.0f) ? ((_1937 >> 10u) & 1023u) : ((_1937 >> 20u) & 1023u));
                                            }
                                            _1976 = _1968;
                                        }
                                        _1981 = (_1976 == 1023) ? (-1) : _1976;
                                    }
                                    bool _1982 = _1981 >= 0;
                                    float _2323;
                                    if (_1982)
                                    {
                                        float3 _1989 = _453 - SourceLightRecord(_1559).xyz;
                                        uint _1999 = asuint(_37_m11.x) + (uint(_1981) * 96u);
                                        uint _2001 = (_1999 + 64u) >> 2u;
                                        uint _2004 = _2001 + 1u;
                                        uint _2007 = _2001 + 2u;
                                        uint _2010 = _2001 + 3u;
                                        float4 _2014 = asfloat(uint4(_40.Load<uint>(_2001 * 4 + 0), _40.Load<uint>(_2004 * 4 + 0), _40.Load<uint>(_2007 * 4 + 0), _40.Load<uint>(_2010 * 4 + 0)));
                                        uint _2022 = _1999 >> 2u;
                                        uint _2037 = (_1999 + 16u) >> 2u;
                                        uint _2052 = (_1999 + 32u) >> 2u;
                                        uint _2067 = (_1999 + 48u) >> 2u;
                                        float4 _2087 = mul(transpose(float4x4(asfloat(uint4(_40.Load<uint>(_2022 * 4 + 0), _40.Load<uint>((_2022 + 1u) * 4 + 0), _40.Load<uint>((_2022 + 2u) * 4 + 0), _40.Load<uint>((_2022 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_2037 * 4 + 0), _40.Load<uint>((_2037 + 1u) * 4 + 0), _40.Load<uint>((_2037 + 2u) * 4 + 0), _40.Load<uint>((_2037 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_2052 * 4 + 0), _40.Load<uint>((_2052 + 1u) * 4 + 0), _40.Load<uint>((_2052 + 2u) * 4 + 0), _40.Load<uint>((_2052 + 3u) * 4 + 0))), asfloat(uint4(_40.Load<uint>(_2067 * 4 + 0), _40.Load<uint>((_2067 + 1u) * 4 + 0), _40.Load<uint>((_2067 + 2u) * 4 + 0), _40.Load<uint>((_2067 + 3u) * 4 + 0))))), float4((_453 - ((_1989 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1989, _1989)))) * _2014.x)) + (_480 * (_2014.y * 5.0f)), 1.0f));
                                        float3 _2091 = _2087.xyz / _2087.w.xxx;
                                        uint _2093 = (_1999 + 80u) >> 2u;
                                        float4 _2106 = asfloat(uint4(_40.Load<uint>(_2093 * 4 + 0), _40.Load<uint>((_2093 + 1u) * 4 + 0), _40.Load<uint>((_2093 + 2u) * 4 + 0), _40.Load<uint>((_2093 + 3u) * 4 + 0)));
                                        float2 _2107 = _2091.xy;
                                        float2 _2109 = _2106.xy;
                                        float3 _2113 = _2091.xyz;
                                        bool3 _2114 = bool3(_2113.x <= 0.0f.xxx.x, _2113.y <= 0.0f.xxx.y, _2113.z <= 0.0f.xxx.z);
                                        bool3 _2115 = bool3(_2113.x >= 1.0f.xxx.x, _2113.y >= 1.0f.xxx.y, _2113.z >= 1.0f.xxx.z);
                                        float _2118 = _2091.z;
                                        float2 _2129 = ((_2107 * (_2106.zw - _2109)) + _2109).xy * _37_m10.zw;
                                        float2 _2131 = floor(_2129 + 0.5f.xx);
                                        float2 _2132 = _2129 - _2131;
                                        float _2133 = _2132.x;
                                        float _2134 = _2133 + 0.5f;
                                        float _2135 = _2134 * _2134;
                                        float _2138 = 1.0f - _2133;
                                        float _2139 = min(_2133, 0.0f);
                                        float _2142 = _2133 + 1.0f;
                                        float _2143 = max(_2133, 0.0f);
                                        float _2154 = _2132.y;
                                        float _2155 = _2154 + 0.5f;
                                        float _2156 = _2155 * _2155;
                                        float _2159 = 1.0f - _2154;
                                        float _2160 = min(_2154, 0.0f);
                                        float _2163 = _2154 + 1.0f;
                                        float _2164 = max(_2154, 0.0f);
                                        float3 _2176 = float3(0.1599999964237213134765625f * _2138, 0.1599999964237213134765625f * ((_2142 - (_2143 * _2143)) + 1.0f), _2135 * 0.07999999821186065673828125f);
                                        float3 _2177 = float3(0.1599999964237213134765625f * ((_2135 * 0.5f) - _2133), 0.1599999964237213134765625f * ((_2138 - (_2139 * _2139)) + 1.0f), 0.1599999964237213134765625f * _2142) + _2176;
                                        float3 _2179 = float3(0.1599999964237213134765625f * _2159, 0.1599999964237213134765625f * ((_2163 - (_2164 * _2164)) + 1.0f), _2156 * 0.07999999821186065673828125f);
                                        float3 _2180 = float3(0.1599999964237213134765625f * ((_2156 * 0.5f) - _2154), 0.1599999964237213134765625f * ((_2159 - (_2160 * _2160)) + 1.0f), 0.1599999964237213134765625f * _2163) + _2179;
                                        float3 _2186 = ((_2176 / _2177) + float3(-2.5f, -0.5f, 1.5f)) * _37_m10.xxx;
                                        float3 _2188 = ((_2179 / _2180) + float3(-2.5f, -0.5f, 1.5f)) * _37_m10.yyy;
                                        float2 _2190 = _2131 * _37_m10.xy;
                                        float _2191 = _2186.x;
                                        float _2192 = _2188.x;
                                        float _2195 = _2186.y;
                                        float _2198 = _2186.z;
                                        float _2201 = _2188.y;
                                        float _2208 = _2188.z;
                                        float _2215 = _2177.x;
                                        float _2216 = _2180.x;
                                        float _2218 = _2177.y;
                                        float _2220 = _2177.z;
                                        float _2222 = _2180.y;
                                        float _2226 = _2180.z;
                                        float _2284 = (((((((_2215 * _2216) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2191, _2192), _339).xy, _2118)) + ((_2218 * _2216) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2195, _2192), _339).xy, _2118))) + ((_2220 * _2216) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2198, _2192), _339).xy, _2118))) + ((_2215 * _2222) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2191, _2201), _339).xy, _2118))) + ((_2218 * _2222) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2195, _2201), _339).xy, _2118))) + ((_2220 * _2222) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2198, _2201), _339).xy, _2118))) + ((_2215 * _2226) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2191, _2208), _339).xy, _2118));
                                        float4 _2307 = asfloat(uint4(_40.Load<uint>(_2001 * 4 + 0), _40.Load<uint>(_2004 * 4 + 0), _40.Load<uint>(_2007 * 4 + 0), _40.Load<uint>(_2010 * 4 + 0)));
                                        float _2308 = _2307.w;
                                        float2 _2310 = min(_2107, 1.0f.xx - _2107);
                                        _2323 = _1982 ? lerp(1.0f, (any(bool3(_2114.x || _2115.x, _2114.y || _2115.y, _2114.z || _2115.z)) || ((asuint(_2118) & 2147483647u) > 2139095040u)) ? 1.0f : ((_2284 + ((_2218 * _2226) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2195, _2208), _339).xy, _2118))) + ((_2220 * _2226) * _38.SampleCmpLevelZero(_26, float3(_2190 + float2(_2198, _2208), _339).xy, _2118))), _1931 ? min(_2308, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_2307.z - _2087.w) * 0.25f, min(_2310.x, _2310.y)))) : _2308) : 1.0f;
                                    }
                                    else
                                    {
                                        _2323 = clamp(dot(_460, _1765) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _2324 = _2323;
                                }
                                else
                                {
                                    _2324 = 1.0f;
                                }
                                float _2380;
                                float3 _2381;
                                float _2382;
                                float3 _2383;
                                float3 _2384;
                                [branch]
                                if (_1675 == 0u)
                                {
                                    float3 _2360 = SourceLightRecord(_1556).xyz * _1904;
                                    float3 _2373 = _1380.xyz;
                                    _2380 = _1904;
                                    _2381 = (SourceLightRecord(_1556).xyz * ((1.0f - SourceLightRecord(_1568).y) + ((1.0f / max(1.0f, max(max(_2360.x, _2360.y), _2360.z) * lerp(0.75f, 0.5f, _1450))) * SourceLightRecord(_1568).y))) * lerp(0.25f * SourceLightRecord(_1568).x, 1.0f, clamp(_1924 + 0.5f, 0.0f, 1.0f));
                                    _2382 = _1925;
                                    _2383 = _2373;
                                    _2384 = _2373;
                                }
                                else
                                {
                                    bool _2329 = _1675 == 3u;
                                    float _2355;
                                    float3 _2356;
                                    float3 _2357;
                                    if (_2329)
                                    {
                                        _2355 = clamp(dot(_1163, -normalize(cross(_514, cross(_514, _1765)))), 0.0f, 1.0f);
                                        _2356 = lerp(0.5f.xxx, _1169, SourceLightRecord(_1568).y.xxx);
                                        _2357 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _2333 = _1675 == 1u;
                                        float _2343;
                                        float3 _2344;
                                        if (_2333)
                                        {
                                            _2343 = clamp(clamp(_1924 + SourceLightRecord(_1568).x, -1.0f, 1.0f), 0.0f, 1.0f) * _2324;
                                            _2344 = _1170 * SourceLightRecord(_1568).y;
                                        }
                                        else
                                        {
                                            _2343 = _1925;
                                            _2344 = 0.0f.xxx;
                                        }
                                        bool3 _2345 = _2333.xxx;
                                        _2355 = _2343;
                                        _2356 = float3(_2345.x ? _1169.x : 0.0f.xxx.x, _2345.y ? _1169.y : 0.0f.xxx.y, _2345.z ? _1169.z : 0.0f.xxx.z);
                                        _2357 = _2344;
                                    }
                                    _2380 = _2329 ? 0.0f : _1904;
                                    _2381 = SourceLightRecord(_1556).xyz;
                                    _2382 = _2355;
                                    _2383 = _2356;
                                    _2384 = _2357;
                                }
                                _2391 = _1517 + (((_2381 * _2380) * lerp(_2384, _2383, _2382.xxx)) * _1422);
                            }
                            else
                            {
                                _2391 = _1517;
                            }
                            _2392 = _2391;
                            break;
                        } while(false);
                        _2393 = _2392;
                        break;
                    } while(false);
                    _2394 = _2393;
                }
                else
                {
                    _2394 = _1517;
                }
                _2395 = _2394;
                break;
            } while(false);
            _1543 = _2395;
        }
    }
    float3 _2435;
    [branch]
    if (_50_m12 > 0.5f)
    {
        _2435 = lerp(lerp(0.5f.xxx, lerp(dot(_1516, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _1516, _50_m14.xxx), _50_m15.xxx) * _50_m13, _50_m26.xyz, _50_m26.w.xxx) + ((_50_m27.xyz * smoothstep(1.0f - _50_m16, 1.0f, 1.0f - clamp(_1444, 0.0f, 1.0f))) * _50_m17);
    }
    else
    {
        _2435 = _1516;
    }
    float4 _2442 = float4(_2435 * _19_m20.y, _449);
    _2442.w = (_50_m8 == 1.0f) ? _449 : 1.0f;
    float4 _2828;
    [branch]
    if (_19_m94.w < 0.5f)
    {
        float3 _2451 = -_377;
        float _2468 = _453.y * _19_m46.w;
        float _2473 = max(0.00999999977648258209228515625f, _2468 + _19_m47.w);
        float3 _2487 = exp(_19_m45.xyz * ((-max(0.0f, (_378 * _19_m44.w) - _19_m43.w)) * (((1.0f - exp(-_2473)) / _2473) * exp(_2468 + _19_m48.w))));
        float _2490 = dot(_2451, _19_m44.xyz);
        float _2496 = _19_m45.w * _19_m45.w;
        float _2500 = (1.0f + _2496) - ((2.0f * _19_m45.w) * _2490);
        float3 _2820;
        float _2821;
        if (_19_m55.z > 0.0f)
        {
            uint3 _2651 = (uint3(int3(_1251, _1252, int(_19_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _2652 = _2651.y;
            uint _2653 = _2651.z;
            uint _2656 = _2651.x + (_2652 * _2653);
            uint _2658 = _2652 + (_2653 * _2656);
            uint _2660 = _2653 + (_2656 * _2658);
            uint _2662 = _2656 + (_2658 * _2660);
            float _2684 = dot(_2451, -_17_m0[2].xyz);
            float3 _2691 = _453 - _17_m11.xyz;
            float _2693 = (_19_m55.w * ((_2684 > 5.9604644775390625e-08f) ? (1.0f / _2684) : 0.0f)) * (1.0f / _378);
            float _2694 = _2691.y;
            float _2695 = _2693 * _2694;
            float _2697 = _17_m11.y + _2695;
            float _2698 = _2694 - _2695;
            float _2700 = (1.0f - _2693) * _378;
            float _2714 = max(-127.0f, _19_m49.z * _2698);
            float _2738 = max(-127.0f, _19_m52.x * _2698);
            float _2749 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_2697 - _19_m49.x)))) * ((abs(_2714) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2714)) / _2714) : (0.693147182464599609375f - (0.2402265071868896484375f * _2714)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_2697 - _19_m52.z)))) * ((abs(_2738) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2738)) / _2738) : (0.693147182464599609375f - (0.2402265071868896484375f * _2738))));
            float _2771 = clamp((_378 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _2774 = clamp((max(clamp(exp2(-(_2749 * _2700)), 0.0f, 1.0f), _19_m51.w) + clamp((_378 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _2771, 0.0f, 1.0f);
            float4 _2814 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _60.SampleLevel(_24, float3((_1491 + ((((float3(uint3(_2662, _2658 + (_2660 * _2662), _343) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _19_m59.w).xy) * _19_m57.xy, (log2((_358 * _19_m56.x) + _19_m56.y) * _19_m56.z) / _19_m55.z), 0.0f), clamp((_358 - _19_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _2820 = _2814.xyz + (((_19_m51.xyz * (1.0f - _2774)) + (((_19_m54.xyz * pow(clamp(dot(_377, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_2749 * max(_2700 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2771))) * _2814.w);
            _2821 = _2814.w * _2774;
        }
        else
        {
            float3 _2527 = _453 - _17_m11.xyz;
            float _2529 = _2527.y;
            float _2543 = max(-127.0f, _19_m49.z * _2529);
            float _2567 = max(-127.0f, _19_m52.x * _2529);
            float _2578 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_17_m11.y - _19_m49.x)))) * ((abs(_2543) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2543)) / _2543) : (0.693147182464599609375f - (0.2402265071868896484375f * _2543)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_17_m11.y - _19_m52.z)))) * ((abs(_2567) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_2567)) / _2567) : (0.693147182464599609375f - (0.2402265071868896484375f * _2567))));
            float _2600 = clamp((_378 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _2603 = clamp((max(clamp(exp2(-(_2578 * _378)), 0.0f, 1.0f), _19_m51.w) + clamp((_378 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _2600, 0.0f, 1.0f);
            _2820 = (_19_m51.xyz * (1.0f - _2603)) + (((_19_m54.xyz * pow(clamp(dot(_377, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_2578 * max(_378 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _2600));
            _2821 = _2603;
        }
        float3 _2826 = (_2442.xyz * (_2487 * _2821)) + ((((clamp(((_19_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_2490 * _2490)))) + _19_m48.xyz) + (_19_m47.xyz * ((1.0f - _2496) / max((12.56637096405029296875f * _2500) * sqrt(_2500), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _2487)) * _2821) + _2820);
        _2828 = float4(_2826.x, _2826.y, _2826.z, _2442.w);
    }
    else
    {
        _2828 = _2442;
    }
    _14 = _2828;
    _15 = _1197;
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
