#define _34 DataBinding0_17
#define _43 DataBinding0_53
#define _30 SourceSceneTexture(0u)
#define _41 SourceSceneTexture(8u)
#define _44 SourceSceneTexture(1u)
#define _54 TextureBinding1_4
#define _55 TextureBinding1_5
#define _56 TextureBinding1_2
#define _57 TextureBinding0_41
#define _58 TextureBinding1_6
#define _59 TextureBinding1_3
#define _60 TextureBinding1_1
#define _61 TextureBinding0_29
#define _25 pointClamp
#define _26 linearMipPointClamp
#define _27 linearMipPointWrap
#define _28 shadowGreaterClamp
struct _22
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

static float3 _389;
static float _390;
static float3 _391;
static float _395;
static uint _396;

static const int2 _366[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _367[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

// Captured constant buffer _17_18 (1312 bytes).
#define _18_m0 (SourceWorldToView())
#define _18_m1 (SourceViewToWorld())
#define _18_m2 (SourceViewToClip())
#define _18_m3 (SourceClipToView())
#define _18_m4 (SourceWorldToClip(true))
#define _18_m5 (SourceRelativeToClip(true))
#define _18_m6 (SourceClipToWorld(true))
#define _18_m7 (SourceWorldToClip(false))
#define _18_m8 (SourceRelativeToClip(false))
#define _18_m9 (SourceClipToWorld(false))
static const float4x4 _18_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define _18_m11 (float4(SourceCameraPosition(), 0))
#define _18_m12 (SourceWorldToClip(false))
static const float4x4 _18_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _18_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 _18_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _18_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 _18_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 _18_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 _18_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 _18_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 _18_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer _19_20 (3328 bytes).
#define _20_m0 (GetViewUniforms().viewportSize)
#define _20_m1 (GetViewUniforms().viewportSize)
#define _20_m2 (SourceLinearDepthParameters())
#define _20_m3 (SourceNearFarParameters())
#define _20_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define _20_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 _20_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define _20_m8 (_20_m8_Value())
#define _20_m9 (GetViewUniforms().temporalJitter)
static const float4 _20_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 _20_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 _20_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 _20_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 _20_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 _20_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float _20_m16 = asfloat(0xbf800000u);
static const float _20_m17 = asfloat(0x3f000000u);
static const float _20_m18 = asfloat(0x00000000u);
static const uint _20_m19 = 0x00001592u;
float4 _20_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define _20_m20 (_20_m20_Value())
static const int4 _20_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 _20_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _20_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 _20_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 _20_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 _20_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 _20_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 _20_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 _20_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 _20_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 _20_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _20_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _20_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 _20_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 _20_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 _20_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 _20_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 _20_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 _20_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 _20_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _20_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _20_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 _20_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _20_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 _20_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _20_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 _20_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 _20_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define _20_m87 SourceMainLightRadiance()
static const float4 _20_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _20_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _20_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 _20_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define _20_m93 SourceMainLightDirection()
static const float4 _20_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 _20_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 _20_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 _20_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float _20_m104 = asfloat(0x00000000u);
static const float _20_m105 = asfloat(0x00000000u);
static const float _20_m106 = asfloat(0x00000000u);
static const float _20_m107 = asfloat(0x00000000u);
static const float4 _20_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 _20_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 _20_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 _20_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _20_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _20_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _20_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 _20_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 _20_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _20_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _20_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 _20_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _20_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 _20_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 _20_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 _20_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _20_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 _20_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 _20_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 _20_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 _20_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 _20_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer _21_23 (65536 bytes).
static const _22 _23_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007faf8u), asfloat(0x0007f537u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x0000000cu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



// Captured constant buffer _35_36 (32864 bytes).
#define _36_m0 (-SourcePhysicalMainLightDirection())
#define _36_m1 (SourcePhysicalMainLightColor())
#define _36_m2 (SourcePhysicalMainLightRadiance())
#define _36_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _36_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _36_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _37_38 (64 bytes).
static const int _38_m0 = asint(0x0000000au);
static const int _38_m1 = asint(0x00001fe0u);
static const int _38_m2 = asint(0x00000000u);
static const int _38_m3 = asint(0x0000ff00u);
static const int _38_m4 = asint(0x00000001u);
static const int _38_m5 = asint(0x00000f00u);
static const int _38_m6 = asint(0x00000870u);
static const int _38_m7 = asint(0x00000000u);
static const float _38_m8 = asfloat(0x42000000u);
static const float _38_m9 = asfloat(0x42f00000u);
static const float _38_m10 = asfloat(0x42880000u);
static const float _38_m11 = asfloat(0x45000000u);
static const float _38_m12 = asfloat(0x3dcccccdu);
static const float _38_m13 = asfloat(0x42480000u);
static const float _38_m14 = asfloat(0x3f800000u);
static const float _38_m15 = asfloat(0x3f800000u);

// Captured constant buffer _39_40 (6320 bytes).




static const float4 _40_m4 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));
static const float4 _40_m5 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _40_m6 = float4(asfloat(0x3f800000u), asfloat(0x40000000u), asfloat(0x39e38e39u), asfloat(0x45c80000u));
static const float4 _40_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _40_m8 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _40_m10 = float4(asfloat(0x392aaaabu), asfloat(0x39800000u), asfloat(0x45c00000u), asfloat(0x45800000u));
static const float4 _40_m11 = float4(asfloat(0x000d27b0u), asfloat(0x000e8fb0u), asfloat(0x00000000u), asfloat(0x00000000u));





static const float4 _40_m17 = float4(asfloat(0x39800000u), asfloat(0x3a000000u), asfloat(0x45800000u), asfloat(0x45000000u));
static const float4 _40_m18 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40a00000u), asfloat(0x00000000u));

static const float4x4 _40_m20 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4x4 _40_m21 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _40_m22 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _40_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _40_m24 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));



// Captured constant buffer _52_53 (448 bytes).
static const float _53_m0 = asfloat(0x00000000u);
static const float _53_m1 = asfloat(0x00000000u);
static const float _53_m2 = asfloat(0x00000000u);
static const float _53_m3 = asfloat(0x3f800000u);
static const float _53_m4 = asfloat(0x00000000u);
static const float _53_m5 = asfloat(0x00000000u);
static const float _53_m6 = asfloat(0x00000000u);
static const float _53_m7 = asfloat(0x00000000u);
static const float _53_m8 = asfloat(0x00000000u);
static const float _53_m9 = asfloat(0x00000000u);
static const float _53_m10 = asfloat(0x00000000u);
static const float _53_m11 = asfloat(0x00000000u);
static const float _53_m12 = asfloat(0x00000000u);
static const float _53_m13 = asfloat(0x3f800000u);
static const float _53_m14 = asfloat(0x3f800000u);
static const float _53_m15 = asfloat(0x3f800000u);
static const float _53_m16 = asfloat(0x3eb33333u);
static const float _53_m17 = asfloat(0x40800000u);
static const float _53_m18 = asfloat(0x3f0ccccdu);
static const float _53_m19 = asfloat(0x3f8ccccdu);
static const float _53_m20 = asfloat(0x00000000u);
static const float _53_m21 = asfloat(0x00000000u);
static const float _53_m22 = asfloat(0x00000000u);
static const float _53_m23 = asfloat(0x00000000u);
static const float4 _53_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _53_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _53_m26 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _53_m27 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _53_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _53_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _53_m30 = asfloat(0x00000000u);
static const float _53_m31 = asfloat(0x3f800000u);
static const float _53_m32 = asfloat(0x00000000u);
static const float _53_m33 = asfloat(0x00000000u);
static const float _53_m34 = asfloat(0x3efae148u);
static const float _53_m35 = asfloat(0x3f028f5cu);
static const float _53_m36 = asfloat(0x3fa66666u);
static const float _53_m37 = asfloat(0x40a00000u);
static const float _53_m38 = asfloat(0x3f000000u);
static const float _53_m39 = asfloat(0x00000000u);
static const float _53_m40 = asfloat(0x00000000u);
static const float _53_m41 = asfloat(0x00000000u);
static const float4 _53_m42 = float4(asfloat(0x3ed17b63u), asfloat(0x00000000u), asfloat(0x39b1137fu), asfloat(0x3f800000u));
static const float _53_m43 = asfloat(0x43960000u);
static const float _53_m44 = asfloat(0x3f333333u);
static const float _53_m45 = asfloat(0x3f733333u);
static const float _53_m46 = asfloat(0x3e6147aeu);
static const float _53_m47 = asfloat(0x3fc00000u);
static const float _53_m48 = asfloat(0x3f800000u);
static const float _53_m49 = asfloat(0x00000000u);
static const float _53_m50 = asfloat(0x00000000u);
static const float4 _53_m51 = float4(asfloat(0x4114cccdu), asfloat(0x3f800000u), asfloat(0xbea3d70au), asfloat(0x00000000u));
static const float _53_m52 = asfloat(0x00000000u);
static const float _53_m53 = asfloat(0x00000000u);
static const float _53_m54 = asfloat(0x00000000u);
static const float _53_m55 = asfloat(0x00000000u);
static const float4 _53_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _53_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _53_m58 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _53_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _53_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _53_m61 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _53_m62 = asfloat(0x00000000u);
static const float _53_m63 = asfloat(0x00000000u);
static const float _53_m64 = asfloat(0x00000000u);
static const float _53_m65 = asfloat(0x00000000u);
static const float _53_m66 = asfloat(0x00000000u);
static const float _53_m67 = asfloat(0x00000000u);
static const float _53_m68 = asfloat(0x00000000u);
static const float _53_m69 = asfloat(0x00000000u);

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








Texture3D<float4> _46 : register(t37, space0);
Texture3D<float4> _47 : register(t34, space0);
Texture3D<float4> _48 : register(t36, space0);
Texture3D<float4> _49 : register(t33, space0);
Texture3D<float4> _50 : register(t35, space0);
Texture3D<float4> _51 : register(t32, space0);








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
static float4 _10;
static float3 _11;
static uint _13;
static float4 _15;
static float4 _16;

struct SPIRV_Cross_Input
{
    float2 _3 : TEXCOORD0;
    float3 _4 : TEXCOORD1;
    float3 _5 : TEXCOORD2;
    float4 _6 : TEXCOORD3;
    float3 _7 : TEXCOORD4;
    float3 _8 : TEXCOORD5;
    float3 _9 : TEXCOORD6;
    float4 _10 : TEXCOORD7;
    float3 _11 : TEXCOORD8;
    nointerpolation uint _13 : TEXCOORD9;
    float4 gl_FragCoord : SV_Position;
    bool gl_FrontFacing : SV_IsFrontFace;
};

struct SPIRV_Cross_Output
{
    float4 _15 : SV_Target0;
    float4 _16 : SV_Target1;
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
    float _412 = 1.0f / gl_FragCoord.w;
    float3 _427 = lerp(-_4, float3(_18_m0[2u].x, _18_m0[2u].y, _18_m0[2u].z), _20_m4.w.xxx);
    float _428 = dot(_427, _427);
    float _430 = rsqrt(max(_428, 9.9999999392252902907785028219223e-09f));
    float3 _431 = _427 * _430;
    float _432 = _428 * _430;
    uint _435 = asuint(_23_m0_Element0._m2.x);
    bool _440 = (asuint(_23_m0_Element0._m1.w) & 16u) != 0u;
    float4 _457;
    float4 _458;
    float4 _459;
    if (_440)
    {
        _457 = _34.Load<float4>((_435 + 2u) * 16 + 0);
        _458 = _34.Load<float4>((_435 + 1u) * 16 + 0);
        _459 = _34.Load<float4>(_435 * 16 + 0);
    }
    else
    {
        _457 = _23_m0_Element0._m0[2];
        _458 = _23_m0_Element0._m0[1];
        _459 = _23_m0_Element0._m0[0];
    }
    float4 _465 = _58.SampleBias(_27, _3, _20_m16);
    float3 _470 = _465.xyz * _53_m24.xyz;
    float4 _474 = _59.SampleBias(_27, _3, _20_m16);
    float _475 = _474.x;
    float _476 = _474.y;
    float _477 = _474.z;
    float _481 = _465.w * _53_m24.w;
    float3 _485 = _4 + _18_m11.xyz;
    float3 _489 = _485 - float3(_459.w, _395, _457.w);
    _489.y = 6.103515625e-05f;
    float3 _492 = normalize(_489);
    float3 _498 = _6.xyz * 1.0f;
    float3 _499 = (cross(_5, _6.xyz) * _6.w) * 1.0f;
    float3 _500 = _5 * 1.0f;
    float3x3 _501 = float3x3(_498, _499, _500);
    float4 _505 = _60.SampleBias(_27, _3, _20_m16);
    float2 _510 = (_505.xy * 2.0f) - 1.0f.xx;
    float3 _511 = float3(_510.x, _510.y, _391.z);
    float2 _512 = _510.xy;
    _511.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_512, _512), 0.0f, 1.0f)));
    float2 _520 = _511.xy * _53_m3;
    float2 _526 = (_505.zw * 2.0f) - 1.0f.xx;
    float3 _527 = float3(_526.x, _526.y, _391.z);
    float2 _528 = _526.xy;
    _527.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_528, _528), 0.0f, 1.0f)));
    float2 _536 = _527.xy * _53_m31;
    float3 _539 = normalize(mul(float3(_536.x, _536.y, _527.z), _501));
    float3 _557 = _470 * _53_m18;
    float3 _561 = lerp(dot(_557, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _557, _53_m19.xxx);
    float4 _571 = _54.Sample(_27, (_3 * _53_m51.xy) + _53_m51.zw);
    float3 _573 = mul(float3(_520.x, _520.y, _511.z), _501);
    float _582 = gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _53_m5));
    float3 _583 = (_573 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_573, _573)))) * _582;
    float3 _584 = normalize(_5) * _582;
    float3x3 _591 = float3x3(_459.xyz, _458.xyz, _457.xyz);
    float3 _592 = mul(_591, float3(_53_m39, 1.0f, 0.0f));
    float3 _604 = cross(_539, lerp(cross(_539, (_592 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_592, _592)))).xyz), _6.xyz, _475.xxx).xyz) * lerp(1.0f, _6.w, _475);
    float3 _606 = mul(_431, _591);
    float _615 = pow(clamp(dot(normalize(mul(_539, _591).xz), normalize(_606.xz)), 0.0f, 1.0f), _53_m37);
    float2 _620 = gl_FragCoord.xy * _20_m0.zw;
    uint2 _621 = uint2(gl_FragCoord.xy);
    float3 _631 = mul(float3x3(_18_m1[0].xyz, _18_m1[1].xyz, _18_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    uint _640 = asuint((_20_m92.x > 0.5f) ? _20_m92.y : _23_m0_Element0._m7.x);
    float4 _653 = float4(float(_640 & 255u), float((_640 >> 8u) & 255u), float((_640 >> 16u) & 255u), float((_640 >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _654 = _653.x;
    float _657 = _653.w;
    float _663 = _485.y;
    float _667 = max(_653.z, smoothstep(-0.20000000298023223876953125f, 0.1500000059604644775390625f, lerp(_23_m0_Element0._m7.y, _20_m92.w, _20_m92.x) - _663) * _653.y);
    float _668 = max(_654, _667);
    float _676 = lerp(_20_m22.x, 1.0f, _20_m94.w) * _20_m20.x;
    float4 _1171;
    float3 _1172;
    float3 _1173;
    float _1174;
    if (_20_m83.y < 0.5f)
    {
        float3 _694 = _485 - (_20_m108.xyz + (_631 * (-_20_m110.w)));
        float _709 = max(min(max((max(abs(_694.x), abs(_694.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_694.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _1011;
        float4 _1012;
        float4 _1013;
        float _1014;
        float _1015;
        if ((_20_m108.w != 0.0f) && (_709 < 1.0f))
        {
            float3 _722 = _485 - (_20_m108.xyz + (_631 * (-_20_m110.y)));
            float _736 = max(clamp((max(abs(_722.x), abs(_722.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_722.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _812;
            float4 _813;
            float4 _814;
            float4 _815;
            if (_736 < 1.0f)
            {
                float3 _745 = ((_485 * 2.0f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _747 = _745 - floor(_745);
                float4 _751 = _46.SampleLevel(_27, _747, 0.0f);
                float _752 = 1.0f - _736;
                float _756 = _20_m109.y * 0.5f;
                float _761 = _747.x;
                float _762 = clamp(_747.y, _756, 1.0f - _756) * 0.3333333432674407958984375f;
                float _763 = _747.z;
                float4 _766 = _47.SampleLevel(_26, float3(_761, _762, _763), 0.0f);
                float _782 = _751.x;
                float _792 = _751.y;
                float _802 = _751.z;
                _812 = _709 + (_766.w * _752);
                _813 = float4(((_47.SampleLevel(_26, float3(_761, _762 + 0.666666686534881591796875f, _763), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _802, _802) * _752;
                _814 = float4(((_47.SampleLevel(_26, float3(_761, _762 + 0.3333333432674407958984375f, _763), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _792, _792) * _752;
                _815 = float4(((_766.xyz * 4.0f) - 2.0f.xxx) * _782, _782) * _752;
            }
            else
            {
                _812 = _709;
                _813 = 0.0f.xxxx;
                _814 = 0.0f.xxxx;
                _815 = 0.0f.xxxx;
            }
            float3 _821 = _485 - (_20_m108.xyz + (_631 * (-_20_m110.z)));
            float _835 = max(clamp((max(abs(_821.x), abs(_821.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_821.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _915;
            float4 _916;
            float4 _917;
            float4 _918;
            if (_835 < 1.0f)
            {
                float3 _844 = ((_485 * 0.5f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _846 = _844 - floor(_844);
                float4 _850 = _48.SampleLevel(_27, _846, 0.0f);
                float _852 = _736 * (1.0f - _835);
                float _856 = _20_m109.y * 0.5f;
                float _861 = _846.x;
                float _862 = clamp(_846.y, _856, 1.0f - _856) * 0.3333333432674407958984375f;
                float _863 = _846.z;
                float4 _866 = _49.SampleLevel(_26, float3(_861, _862, _863), 0.0f);
                float _882 = _850.x;
                float _893 = _850.y;
                float _904 = _850.z;
                _915 = _812 + (_866.w * _852);
                _916 = _813 + (float4(((_49.SampleLevel(_26, float3(_861, _862 + 0.666666686534881591796875f, _863), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _904, _904) * _852);
                _917 = _814 + (float4(((_49.SampleLevel(_26, float3(_861, _862 + 0.3333333432674407958984375f, _863), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _893, _893) * _852);
                _918 = _815 + (float4(((_866.xyz * 4.0f) - 2.0f.xxx) * _882, _882) * _852);
            }
            else
            {
                _915 = _812;
                _916 = _813;
                _917 = _814;
                _918 = _815;
            }
            float4 _1001;
            float4 _1002;
            float4 _1003;
            float _1004;
            if (_835 > 0.0f)
            {
                float3 _927 = ((_485 * 0.125f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _930 = _20_m109.xyz * 0.5f;
                float3 _932 = clamp(_927 - floor(_927), _930, 1.0f.xxx - _930);
                float4 _936 = _50.SampleLevel(_27, _932, 0.0f);
                float _938 = _835 * (1.0f - _709);
                float _942 = _20_m109.y * 0.5f;
                float _947 = _932.x;
                float _948 = clamp(_932.y, _942, 1.0f - _942) * 0.3333333432674407958984375f;
                float _949 = _932.z;
                float4 _952 = _51.SampleLevel(_26, float3(_947, _948, _949), 0.0f);
                float _968 = _936.x;
                float _979 = _936.y;
                float _990 = _936.z;
                _1001 = _916 + (float4(((_51.SampleLevel(_26, float3(_947, _948 + 0.666666686534881591796875f, _949), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _990, _990) * _938);
                _1002 = _917 + (float4(((_51.SampleLevel(_26, float3(_947, _948 + 0.3333333432674407958984375f, _949), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _979, _979) * _938);
                _1003 = _918 + (float4(((_952.xyz * 4.0f) - 2.0f.xxx) * _968, _968) * _938);
                _1004 = _915 + (_952.w * _938);
            }
            else
            {
                _1001 = _916;
                _1002 = _917;
                _1003 = _918;
                _1004 = _915;
            }
            float _1007 = clamp((_1004 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _1011 = _1001;
            _1012 = _1002;
            _1013 = _1003;
            _1014 = _1007 - _709;
            _1015 = (_1007 + _709) * 0.5f;
        }
        else
        {
            _1011 = 0.0f.xxxx;
            _1012 = 0.0f.xxxx;
            _1013 = 0.0f.xxxx;
            _1014 = 0.0f;
            _1015 = 1.0f;
        }
        float4 _1035 = _1013 + float4(_20_m111.x * _1015, (_20_m111.y * _1015) + ((_20_m111.w * _1014) * 0.5f), _20_m111.z * _1015, (_20_m111.w * _1015) + ((_20_m111.y * _1014) * 0.375f));
        float4 _1055 = _1012 + float4(_20_m112.x * _1015, (_20_m112.y * _1015) + ((_20_m112.w * _1014) * 0.5f), _20_m112.z * _1015, (_20_m112.w * _1015) + ((_20_m112.y * _1014) * 0.375f));
        float4 _1075 = _1011 + float4(_20_m113.x * _1015, (_20_m113.y * _1015) + ((_20_m113.w * _1014) * 0.5f), _20_m113.z * _1015, (_20_m113.w * _1015) + ((_20_m113.y * _1014) * 0.375f));
        float4 _1079 = float4(_583, 1.0f);
        float3 _1085 = max(float3(dot(_1035, _1079), dot(_1055, _1079), dot(_1075, _1079)), 0.0f.xxx) * _676;
        float3 _1093 = ((_1035.xyz * 0.2125999927520751953125f) + (_1055.xyz * 0.715200006961822509765625f)) + (_1075.xyz * 0.072200000286102294921875f);
        float3 _1097 = _1093 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1093, _1093)));
        float _1099 = abs(_1097.y);
        float3 _1100 = _1097;
        _1100.y = _1099;
        float4 _1101 = float4(_1100.x, _1100.y, _1100.z, 0.0f.xxxx.w);
        _1101.w = 1.0f;
        float4 _1105 = float4(_1097.x, _1099, _1097.z, 1.0f);
        float3 _1110 = max(float3(dot(_1035, _1105), dot(_1055, _1105), dot(_1075, _1105)), 0.0f.xxx);
        float _1118 = _1085.z;
        float _1119 = _1085.y;
        float4 _1124 = lerp(float4(_1118, _1119, -1.0f, 0.666666686534881591796875f), float4(_1119, _1118, 0.0f, -0.3333333432674407958984375f), step(_1118, _1119).xxxx);
        float _1125 = _1085.x;
        float _1126 = _1124.x;
        float4 _1134 = lerp(float4(_1126, _1124.yw, _1125), float4(_1125, _1124.yz, _1126), step(_1126, _1125).xxxx);
        float _1135 = _1134.x;
        float _1136 = _1134.w;
        float _1137 = _1134.y;
        float _1139 = _1135 - min(_1136, _1137);
        float _1149 = frac(abs(_1134.z + ((_1136 - _1137) / ((6.0f * _1139) + 9.9999997473787516355514526367188e-05f))));
        float _1156 = min(_1139 / (_1135 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_1149 - 0.5f))) * clamp(_1135, 0.0f, 1.0f));
        float _1158 = 2.0f / (2.0f - _1156);
        _1171 = _1101;
        _1172 = _1085;
        _1173 = lerp(1.0f.xxx, clamp(abs((frac(float3(_1149, _1156, _1158).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _1156.xxx) * _1158;
        _1174 = max(max(max(_1110.x, _1110.y), _1110.z), 0.0f) * _676;
    }
    else
    {
        _1171 = 0.0f.xxxx;
        _1172 = 1.0f.xxx;
        _1173 = _20_m84.xyz;
        _1174 = _676;
    }
    float3 _1981;
    float _1982;
    float _1983;
    float _1984;
    float _1985;
    float _1986;
    float3 _1987;
    float3 _1988;
    [branch]
    if ((clamp(_654 + _667, 0.0f, 1.0f) - _53_m20) > 0.00999999977648258209228515625f)
    {
        float _1331;
        bool _1332;
        bool _1201 = (step(_654, 0.00999999977648258209228515625f) * step(0.00999999977648258209228515625f, _667)) != 0.0f;
        bool3 _1202 = _440.xxx;
        float3 _1204 = _11.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1208 = float3(_1202.x ? _1204.x : _11.x, _1202.y ? _1204.y : _11.y, _1202.z ? _1204.z : _11.z) * _20_m92.z;
        float3 _1218 = float3(0.0f, -1.0f, 0.0f) + (_500 * _500.y);
        float3 _1226 = ((_10.xyz * dot(_1218, _498)) + ((cross(_9, _10.xyz) * _10.w) * dot(_1218, _499))) + (_9 * dot(_1218, _500));
        float3 _1228 = _1226.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1229 = float3(_1202.x ? _1228.x : _1226.x, _1202.y ? _1228.y : _1226.y, _1202.z ? _1228.z : _1226.z);
        bool _1230 = !_1201;
        bool2 _1231 = _1230.xx;
        float2 _1233 = (1.0f - _667).xx;
        float2 _1234 = float2(_1231.x ? float2(3.0f, 4.340000152587890625f).x : _1233.x, _1231.y ? float2(3.0f, 4.340000152587890625f).y : _1233.y);
        float _1237 = 1.0f - ((_1201 ? _667 : _654) * 0.64999997615814208984375f);
        float3 _1245 = frac(floor(((_3.xx * _20_m92.z) * 32.0f) * 1.5f).xyx * 0.103100001811981201171875f);
        float3 _1250 = _1245 + dot(_1245, _1245.yzx + 33.3300018310546875f.xxx).xxx;
        float _1267 = lerp(0.60000002384185791015625f, 1.0f, clamp((1.2000000476837158203125f * frac((_1208.y * (-3.0f)) + frac((_1250.x + _1250.y) * _1250.z))) + clamp(_1208.z * 10.0f, 0.0f, 1.0f), 0.0f, 1.0f));
        float _1268 = 1.0f - _668;
        float _1270 = _1268 + (0.800000011920928955078125f * _668);
        float _1273 = _1230 ? _20_m10.x : 1.0f;
        float _1275 = _1273 * _1234.x;
        float _1277 = _1273 * _1234.y;
        float3 _1278 = _1208 * 32.0f;
        float3 _1279 = _1208 * 48.345600128173828125f;
        float3 _1283 = pow(max(abs(float3(_1202.x ? _9.xzy.x : _9.x, _1202.y ? _9.xzy.y : _9.y, _1202.z ? _9.xzy.z : _9.z)) - 0.20000000298023223876953125f.xxx, 0.0f.xxx), 10.0f.xxx);
        float3 _1287 = _1283 / max(dot(_1283, 1.0f.xxx), 6.103515625e-05f).xxx;
        float2 _1289 = _1229.xz;
        float _1290 = _1287.y;
        float2 _1291 = _1278.xz * 1.0f;
        float2 _1292 = floor(_1291);
        float2 _1295 = frac(_1292 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1299 = _1295 + dot(_1295, _1295 + 34.345001220703125f.xx).xx;
        float _1300 = _1299.x;
        float _1301 = _1299.y;
        float2 _1305 = frac(float2(_1300 * _1301, _1300 + _1301));
        float2 _1308 = frac((_1292 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1312 = _1308 + dot(_1308, _1308 + 34.345001220703125f.xx).xx;
        float _1313 = _1312.x;
        float _1314 = _1312.y;
        float2 _1318 = frac(float2(_1313 * _1314, _1313 + _1314));
        float _1324 = _1305.x;
        float _1327 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1324)) * _1267;
        float2 _1328 = ((_1291 - _1292) + ((((_1318 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1345;
        do
        {
            _1331 = dot(_1289, _1289);
            _1332 = _1331 <= 9.9999997473787516355514526367188e-06f;
            if (_1332)
            {
                _1345 = _1328;
                break;
            }
            float2 _1336 = _1289 * rsqrt(_1331);
            _1345 = float2(dot(_1328, float2(-_1336.y, _1336.x)), -dot(_1328, _1336));
            break;
        } while(false);
        float _1428;
        bool _1429;
        float2 _1352 = float2(_1345.x * 1.25f, _1345.y * ((_1345.y < 0.0f) ? 1.25f : 0.75f));
        float _1353 = length(_1352);
        float _1355 = _1275 + _1324;
        float _1359 = _1230 ? frac(_1355) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1355, 0.0f, 1.0f));
        float _1371 = _1305.y;
        float _1374 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1359) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1359)) * step(0.001000000047497451305389404296875f, smoothstep(_1327, 0.0f, _1353))) * step(_1237, _1371 - 0.100000001490116119384765625f);
        float _1377 = _1374 * _1290;
        float2 _1386 = _1229.xy;
        float _1387 = _1287.z;
        float2 _1388 = _1278.xy * 1.0f;
        float2 _1389 = floor(_1388);
        float2 _1392 = frac(_1389 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1396 = _1392 + dot(_1392, _1392 + 34.345001220703125f.xx).xx;
        float _1397 = _1396.x;
        float _1398 = _1396.y;
        float2 _1402 = frac(float2(_1397 * _1398, _1397 + _1398));
        float2 _1405 = frac((_1389 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1409 = _1405 + dot(_1405, _1405 + 34.345001220703125f.xx).xx;
        float _1410 = _1409.x;
        float _1411 = _1409.y;
        float2 _1415 = frac(float2(_1410 * _1411, _1410 + _1411));
        float _1421 = _1402.x;
        float _1424 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1421)) * _1267;
        float2 _1425 = ((_1388 - _1389) + ((((_1415 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1442;
        do
        {
            _1428 = dot(_1386, _1386);
            _1429 = _1428 <= 9.9999997473787516355514526367188e-06f;
            if (_1429)
            {
                _1442 = _1425;
                break;
            }
            float2 _1433 = _1386 * rsqrt(_1428);
            _1442 = float2(dot(_1425, float2(-_1433.y, _1433.x)), -dot(_1425, _1433));
            break;
        } while(false);
        float _1525;
        bool _1526;
        float2 _1449 = float2(_1442.x * 1.25f, _1442.y * ((_1442.y < 0.0f) ? 1.25f : 0.75f));
        float _1450 = length(_1449);
        float _1452 = _1275 + _1421;
        float _1456 = _1230 ? frac(_1452) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1452, 0.0f, 1.0f));
        float _1468 = _1402.y;
        float _1471 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1456) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1456)) * step(0.001000000047497451305389404296875f, smoothstep(_1424, 0.0f, _1450))) * step(_1237, _1468 - 0.100000001490116119384765625f);
        float _1474 = _1471 * _1387;
        float2 _1483 = _1229.zy;
        float _1484 = _1287.x;
        float2 _1485 = _1278.zy * 1.0f;
        float2 _1486 = floor(_1485);
        float2 _1489 = frac(_1486 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1493 = _1489 + dot(_1489, _1489 + 34.345001220703125f.xx).xx;
        float _1494 = _1493.x;
        float _1495 = _1493.y;
        float2 _1499 = frac(float2(_1494 * _1495, _1494 + _1495));
        float2 _1502 = frac((_1486 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1506 = _1502 + dot(_1502, _1502 + 34.345001220703125f.xx).xx;
        float _1507 = _1506.x;
        float _1508 = _1506.y;
        float2 _1512 = frac(float2(_1507 * _1508, _1507 + _1508));
        float _1518 = _1499.x;
        float _1521 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1518)) * _1267;
        float2 _1522 = ((_1485 - _1486) + ((((_1512 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1539;
        do
        {
            _1525 = dot(_1483, _1483);
            _1526 = _1525 <= 9.9999997473787516355514526367188e-06f;
            if (_1526)
            {
                _1539 = _1522;
                break;
            }
            float2 _1530 = _1483 * rsqrt(_1525);
            _1539 = float2(dot(_1522, float2(-_1530.y, _1530.x)), -dot(_1522, _1530));
            break;
        } while(false);
        float2 _1546 = float2(_1539.x * 1.25f, _1539.y * ((_1539.y < 0.0f) ? 1.25f : 0.75f));
        float _1547 = length(_1546);
        float _1549 = _1275 + _1518;
        float _1553 = _1230 ? frac(_1549) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1549, 0.0f, 1.0f));
        float _1565 = _1499.y;
        float _1568 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1553) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1553)) * step(0.001000000047497451305389404296875f, smoothstep(_1521, 0.0f, _1547))) * step(_1237, _1565 - 0.100000001490116119384765625f);
        float _1571 = _1568 * _1484;
        float2 _1580 = max(float2(_1327 * _1374, _1327 - _1353) * _1290, max(float2(_1424 * _1471, _1424 - _1450) * _1387, float2(_1521 * _1568, _1521 - _1547) * _1484));
        float2 _1585 = (float4(((clamp(_1352 / _1327.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1318.x)) * _1374) * _1290, _1377, _1371).xy + float4(((clamp(_1449 / _1424.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1415.x)) * _1471) * _1387, _1474, _1468).xy) + float4(((clamp(_1546 / _1521.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1512.x)) * _1568) * _1484, _1571, _1565).xy;
        float _1587 = max(_1571, max(_1377, _1474));
        float4 _1590 = float4(_1585, _1587, 0.0f);
        float2 _1592 = _1279.xz * 1.0f;
        float2 _1593 = floor(_1592);
        float2 _1596 = frac(_1593 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1600 = _1596 + dot(_1596, _1596 + 34.345001220703125f.xx).xx;
        float _1601 = _1600.x;
        float _1602 = _1600.y;
        float2 _1606 = frac(float2(_1601 * _1602, _1601 + _1602));
        float2 _1609 = frac((_1593 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1613 = _1609 + dot(_1609, _1609 + 34.345001220703125f.xx).xx;
        float _1614 = _1613.x;
        float _1615 = _1613.y;
        float2 _1619 = frac(float2(_1614 * _1615, _1614 + _1615));
        float _1625 = _1606.x;
        float _1628 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1625)) * _1267;
        float2 _1629 = ((_1592 - _1593) + ((((_1619 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1644;
        do
        {
            if (_1332)
            {
                _1644 = _1629;
                break;
            }
            float2 _1635 = _1289 * rsqrt(_1331);
            _1644 = float2(dot(_1629, float2(-_1635.y, _1635.x)), -dot(_1629, _1635));
            break;
        } while(false);
        float2 _1651 = float2(_1644.x * 1.25f, _1644.y * ((_1644.y < 0.0f) ? 1.25f : 0.75f));
        float _1652 = length(_1651);
        float _1654 = _1277 + _1625;
        float _1658 = _1230 ? frac(_1654) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1654, 0.0f, 1.0f));
        float _1670 = _1606.y;
        float _1673 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1658) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1658)) * step(0.001000000047497451305389404296875f, smoothstep(_1628, 0.0f, _1652))) * step(_1237, _1670 - 0.100000001490116119384765625f);
        float _1676 = _1673 * _1290;
        float2 _1685 = _1279.xy * 1.0f;
        float2 _1686 = floor(_1685);
        float2 _1689 = frac(_1686 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1693 = _1689 + dot(_1689, _1689 + 34.345001220703125f.xx).xx;
        float _1694 = _1693.x;
        float _1695 = _1693.y;
        float2 _1699 = frac(float2(_1694 * _1695, _1694 + _1695));
        float2 _1702 = frac((_1686 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1706 = _1702 + dot(_1702, _1702 + 34.345001220703125f.xx).xx;
        float _1707 = _1706.x;
        float _1708 = _1706.y;
        float2 _1712 = frac(float2(_1707 * _1708, _1707 + _1708));
        float _1718 = _1699.x;
        float _1721 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1718)) * _1267;
        float2 _1722 = ((_1685 - _1686) + ((((_1712 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1737;
        do
        {
            if (_1429)
            {
                _1737 = _1722;
                break;
            }
            float2 _1728 = _1386 * rsqrt(_1428);
            _1737 = float2(dot(_1722, float2(-_1728.y, _1728.x)), -dot(_1722, _1728));
            break;
        } while(false);
        float2 _1744 = float2(_1737.x * 1.25f, _1737.y * ((_1737.y < 0.0f) ? 1.25f : 0.75f));
        float _1745 = length(_1744);
        float _1747 = _1277 + _1718;
        float _1751 = _1230 ? frac(_1747) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1747, 0.0f, 1.0f));
        float _1763 = _1699.y;
        float _1766 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1751) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1751)) * step(0.001000000047497451305389404296875f, smoothstep(_1721, 0.0f, _1745))) * step(_1237, _1763 - 0.100000001490116119384765625f);
        float _1769 = _1766 * _1387;
        float2 _1778 = _1279.zy * 1.0f;
        float2 _1779 = floor(_1778);
        float2 _1782 = frac(_1779 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1786 = _1782 + dot(_1782, _1782 + 34.345001220703125f.xx).xx;
        float _1787 = _1786.x;
        float _1788 = _1786.y;
        float2 _1792 = frac(float2(_1787 * _1788, _1787 + _1788));
        float2 _1795 = frac((_1779 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1799 = _1795 + dot(_1795, _1795 + 34.345001220703125f.xx).xx;
        float _1800 = _1799.x;
        float _1801 = _1799.y;
        float2 _1805 = frac(float2(_1800 * _1801, _1800 + _1801));
        float _1811 = _1792.x;
        float _1814 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1811)) * _1267;
        float2 _1815 = ((_1778 - _1779) + ((((_1805 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1830;
        do
        {
            if (_1526)
            {
                _1830 = _1815;
                break;
            }
            float2 _1821 = _1483 * rsqrt(_1525);
            _1830 = float2(dot(_1815, float2(-_1821.y, _1821.x)), -dot(_1815, _1821));
            break;
        } while(false);
        float2 _1837 = float2(_1830.x * 1.25f, _1830.y * ((_1830.y < 0.0f) ? 1.25f : 0.75f));
        float _1838 = length(_1837);
        float _1840 = _1277 + _1811;
        float _1844 = _1230 ? frac(_1840) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1840, 0.0f, 1.0f));
        float _1856 = _1792.y;
        float _1859 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1844) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1844)) * step(0.001000000047497451305389404296875f, smoothstep(_1814, 0.0f, _1838))) * step(_1237, _1856 - 0.100000001490116119384765625f);
        float _1862 = _1859 * _1484;
        float2 _1876 = (float4(((clamp(_1651 / _1628.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1619.x)) * _1673) * _1290, _1676, _1670).xy + float4(((clamp(_1744 / _1721.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1712.x)) * _1766) * _1387, _1769, _1763).xy) + float4(((clamp(_1837 / _1814.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1805.x)) * _1859) * _1484, _1862, _1856).xy;
        float4 _1881 = float4(_1876, max(_1862, max(_1676, _1769)), 0.0f);
        float _1883 = step(_1580.x, 0.00999999977648258209228515625f);
        float2 _1896 = max(_1580, (max(float2(_1628 * _1673, _1628 - _1652) * _1290, max(float2(_1721 * _1766, _1721 - _1745) * _1387, float2(_1814 * _1859, _1814 - _1838) * _1484)) * float2(0.661900997161865234375f, 1.0f)) * _1883);
        float _1901 = clamp(dot(_431, _583), 0.0f, 1.0f);
        float _1910 = max(_1590.zw * step(0.00999999977648258209228515625f, _1587), _1881.zw * _1883).x * (_1901 * lerp(0.4000000059604644775390625f, 1.0f, smoothstep(0.0f, 4.0f, abs(_18_m2[1].y) / _432)));
        float2 _1911 = (_1590.xy + (_1881.xy * _1883)).xy;
        float3 _1922 = normalize(float3(_1911 * (2.5f * _1901), max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1911, _1911), 0.0f, 1.0f)))));
        float3 _1923 = float3(_1922.x, _1922.y, 0.0f.xxx.z);
        float2 _1924 = _1922.xy;
        _1923.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1924, _1924), 0.0f, 1.0f)));
        float3 _1931 = normalize(_1923);
        float3 _1932 = cross(_583, float3(0.0f, 1.0f, 0.0f));
        bool3 _1935 = (dot(_1932, _1932) > 6.103515625e-05f).xxx;
        float3 _1936 = normalize(_1932);
        float3 _1937 = float3(_1935.x ? _1936.x : float3(1.0f, 0.0f, 0.0f).x, _1935.y ? _1936.y : float3(1.0f, 0.0f, 0.0f).y, _1935.z ? _1936.z : float3(1.0f, 0.0f, 0.0f).z);
        float _1941 = _1931.y;
        float _1948 = _1896.x * 4.0f;
        float _1958 = clamp(dot(_1931, normalize(float3(0.0f, -1.0f, 0.75f))), 0.0f, 1.0f);
        float _1964 = (0.60000002384185791015625f * _1910) * _1948;
        float _1967 = (1.0f - _1964) + (clamp(clamp(clamp(_1896.y * 17.54000091552734375f, 0.0f, 1.0f), 0.0f, 1.0f) + clamp(1.60000002384185791015625f * _1941, 0.0f, 1.0f), 0.0f, 1.0f) * _1964);
        float _1970 = smoothstep(0.60000002384185791015625f, 1.0f, _1967);
        float _1973 = _1910 * _1948;
        _1981 = normalize(((_1937 * _1931.x) + (cross(_1937, _583) * _1941)) + (_583 * _1931.z));
        _1982 = _1268 + (2.0f * _668);
        _1983 = _1973;
        _1984 = ((lerp(0.0500000007450580596923828125f, 1.7999999523162841796875f, (_1958 * _1958) * _1958) * _1948) * _1970) * _1910;
        _1985 = lerp(1.0f, 0.800000011920928955078125f * lerp(0.5f, 1.0f, _1970), _1910);
        _1986 = _1973;
        _1987 = (_561 * _1967) * _1270;
        _1988 = (_470 * _1967) * _1270;
    }
    else
    {
        _1981 = _583;
        _1982 = 1.0f;
        _1983 = 0.0f;
        _1984 = 0.0f;
        _1985 = 1.0f;
        _1986 = 0.0f;
        _1987 = _561;
        _1988 = _470;
    }
    float3 _2103;
    float3 _2104;
    float3 _2105;
    float _2106;
    [branch]
    if ((_657 - _53_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _1993 = _440.xxx;
        float3 _1995 = _11.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1996 = float3(_1993.x ? _1995.x : _11.x, _1993.y ? _1995.y : _11.y, _1993.z ? _1995.z : _11.z);
        float3 _1999 = _1996 * _20_m92.z;
        float3 _2001 = float3(_1993.x ? _9.xzy.x : _9.x, _1993.y ? _9.xzy.y : _9.y, _1993.z ? _9.xzy.z : _9.z);
        float3 _2003 = abs(_2001) - 0.20000000298023223876953125f.xxx;
        float3 _2006 = max((_2003 * _2003) * _2003, 6.103515625e-05f.xxx);
        float3 _2009 = _2006 / dot(_2006, 1.0f.xxx).xxx;
        float4 _2032 = ((_57.SampleBias(_27, _1999.xz, _20_m16) * _2009.y) + (_57.SampleBias(_27, _1999.xy, _20_m16) * _2009.z)) + (_57.SampleBias(_27, _1999.zy, _20_m16) * _2009.x);
        float _2040 = clamp(_657 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _1996.y) * clamp(_657 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _2046 = _2040 * (2.0f - _2040);
        float _2053 = smoothstep(2.0f - _2046, 2.349999904632568359375f - _2046, ((_2001.y * 0.4000000059604644775390625f) + 0.60000002384185791015625f) + _2032.z) * ((_477 * _477) * float(gl_FrontFacing));
        float3 _2055 = _2053.xxx;
        float2 _2061 = (_2032.xy * 2.0f) - 1.0f.xx;
        float3 _2062 = float3(_2061.x, _2061.y, _391.z);
        float2 _2063 = _2061.xy;
        _2062.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_2063, _2063), 0.0f, 1.0f)));
        float2 _2071 = _2062.xy * 2.0f;
        float3 _2073 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_2071.x, _2071.y, _2062.z), _2055);
        float3 _2077 = _2073 * rsqrt(max(6.103515625e-05f, dot(_2073, _2073)));
        float _2078 = _583.y;
        float _2081 = step(0.00999999977648258209228515625f, 1.0f - (_2078 * _2078));
        float _2085 = lerp(_583.z, _2078, _2081);
        float3 _2092 = (float3(0.0f, _2081, 1.0f - _2081) - (_583 * _2085)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_2085 * _2085)));
        _2103 = ((cross(_2092, _583) * _2077.x) + (_2092 * _2077.y)) + (_583 * _2077.z);
        _2104 = lerp(_1987 * 1.0f, 0.3079999983310699462890625f.xxx, _2055);
        _2105 = lerp(_1988 * 1.0f, 0.87999999523162841796875f.xxx, _2055);
        _2106 = lerp(0.0f, 0.0f, _2053);
    }
    else
    {
        _2103 = _583;
        _2104 = _1987;
        _2105 = _1988;
        _2106 = 0.0f;
    }
    float _2108 = 0.959999978542327880859375f - (_2106 * 0.959999978542327880859375f);
    float3 _2109 = _2105 * _2108;
    float3 _2112 = lerp(0.039999999105930328369140625f.xxx * _476, _2105, _2106.xxx);
    float3 _2113 = _2104 * _2108;
    float2 _2126 = (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx) - (_8.xy / max(_8.z, 9.9999999392252902907785028219223e-09f).xx);
    _2126.y = -_2126.y;
    float2 _2139 = ((sqrt(sqrt(abs(_2126 * 0.5f))) * float2(int2(sign(_2126)))) * 0.5f) + 0.5f.xx;
    float4 _2142 = float4(_2139.x, _2139.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _2142.z = 1.0f;
    _2142.w = (_1986 > 0.100000001490116119384765625f) ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _2155 = lerp(-_36_m0.xyz, _20_m93.xyz, _20_m83.w.xxx);
    float3 _2159 = normalize(float3(_2155.x, 6.103515625e-05f, _2155.z));
    float3 _2169 = lerp(_36_m3.xyz, _20_m87.xyz, _20_m94.y.xxx);
    float3 _2175 = _2169 * lerp(_36_m3.w, _20_m87.w, _20_m94.w);
    int _2179 = int(_621.x);
    int _2180 = int(_621.y);
    float4 _2184 = _44.Load(int3(int3(_2179, _2180, 0).xy, 0));
    float _2189 = _2184.y;
    float _2192 = lerp(lerp(1.0f, _2184.x, _40_m6.x), 1.0f, _20_m83.z);
    float _2193 = dot(_2103, _2155);
    float3 _2200 = _2113 * _20_m82.z;
    float3 _2201 = _2200 * 0.64999997615814208984375f;
    float _2205 = dot(_2109, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2218 = clamp(-dot(_2159.xz, normalize(_631.xz)), 0.0f, 1.0f);
    float _2222 = 1.0f - _20_m94.x;
    float4 _2236 = _55.SampleLevel(_26, float2((clamp(lerp(_2193, ((-_2193) * ((_2193 * 0.5f) - 1.0f)) + 0.5f, (_2218 * smoothstep(0.25f, 0.75f, 1.0f - abs(_631.y))) * _2222) + (_20_m93.w * _20_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2237 = _2236.w;
    float _2239 = _2236.x;
    float _2240 = _2236.y;
    float _2241 = _2236.z;
    float _2246 = max(max(_2239, _2240), _2241) - min(min(_2239, _2240), _2241);
    float4 _2254 = _55.SampleLevel(_26, float2((dot(_2103, _631) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2255 = _2254.w;
    float _2256 = _477 * _2189;
    float _2263 = min(min(_2189, _477), _2237);
    float _2264 = _2255 * _2256;
    float3 _2268 = ((clamp(dot(_583, _20_m88.xyz) + _20_m89.x, 0.0f, 1.0f) * _20_m89.y) + _20_m89.z).xxx * lerp(_1173, 1.0f.xxx, (_20_m83.y * _2263).xxx);
    float3 _2270 = _2263.xxx;
    float3 _2293 = _2192.xxx;
    float3 _2294 = lerp((_2268 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1174), 1.5f), clamp(_1174, 1.25f, 1.75f), _20_m83.x)) * _20_m82.w, (lerp(dot(_2175, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2175, _2270) + ((_2268 * clamp(_1174, 0.0f, 1.5f)) * ((1.0f - _20_m94.y).xxx + (_2169 * _20_m94.y)))) * _20_m82.y, _2293);
    float3 _2295 = lerp(lerp(lerp(dot(_2201, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2201, 1.2000000476837158203125f.xxx), _2200, clamp((_2256 * _2255) + _2237, 0.0f, 1.0f).xxx), _2109, _2270);
    float3 _2301 = _2295 * ((1.0f - _2246).xxx + (_2236.xyz * _2246));
    float3 _2310 = lerp(lerp(_2200, lerp(_2205.xxx, _2109, 1.2000000476837158203125f.xxx), _2264.xxx), _2301 * clamp(dot(_2295, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_2301, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _2293);
    float4 _2314 = float4(_2310, _2192);
    float _2316 = lerp(_2264, _2263, _2192);
    float3 _2322 = (_2294 * (((_2316 * 0.5f) + 0.5f) * lerp(_20_m82.z, 1.0f, _2316))) * 1.0f;
    float _2325 = lerp(0.5f, _2155.y, _2192);
    float3 _2328 = mul(_591, float3(_606.x, _2325, _606.z));
    float3 _2330 = _2155 * _2192;
    float3 _2336 = normalize(_604 + (_539 * ((_53_m34 * 2.0f) - 1.0f)));
    float3 _2337 = normalize(_2330 + (float3(_2328.x, _2328.y, _2328.z) * 2.0f)) + _431;
    float3 _2341 = _2337 * rsqrt(max(6.103515625e-05f, dot(_2337, _2337)));
    float _2342 = dot(_2336, _2341);
    float3 _2350 = clamp(pow(max(sqrt(1.0f - (_2342 * _2342)), 9.9999997473787516355514526367188e-05f), 200.0f).xxx * _476, 0.0f.xxx, 1.0f.xxx);
    float _2353 = _615 * _615;
    float3 _2363 = (_2350 * _56.SampleLevel(_26, float2(_2350.x, float(_2342 > 0.0f) * _2353), 0.0f).xyz) * _615;
    float _2368 = max(max(_2363.x, _2363.y), _2363.z);
    float _2384 = dot(normalize(_604 + (_539 * ((_53_m35 * 2.0f) - 1.0f))), _2341);
    float _2424 = dot(normalize(_604 + (_539 * ((2.0f * _53_m44) - 1.0f))), _2341);
    float _2438 = lerp(1.0f, lerp(1.0f, lerp(lerp(1.0f - _53_m46, 1.0f, lerp(ceil(clamp(frac(_3.x * _53_m43) - 0.5f, 0.0f, 1.0f)), 1.0f - _571.x, _53_m48)), 1.0f, _2368), clamp(pow(max(sqrt(1.0f - (_2424 * _2424)), 9.9999997473787516355514526367188e-05f), float(int(200.0f * max(1.0f - _53_m45, 0.0f)))), 0.0f, 1.0f)), _476);
    float3 _2442 = ((((((_2363 * _2112) * _53_m36) * 5.0f) * _1982) + lerp(((pow(max(sqrt(1.0f - (_2384 * _2384)), 9.9999997473787516355514526367188e-05f), float(int(200.0f * max(1.0f - _53_m38, 0.0f)))).xxx * _615) * (_53_m42.xyz * _474.w)) * _1982, 0.0f.xxx, _2368.xxx)) * _2322) * _20_m95.w;
    float3 _2446 = (_2294 * _2310) * _2438;
    float3 _2450 = lerp(dot(_2446, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2446, lerp(_53_m47, 1.0f, _2438).xxx);
    float3 _2456 = float3(_631.x, _2325, _631.z);
    float3 _2466 = normalize((_2330 + ((_2456 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2456, _2456)))) * 2.0f)) + (_431 * (2.0f + _2192)));
    float3 _2471 = normalize(float3(-_1981.z, 0.001000000047497451305389404296875f, _1981.x));
    float _2493 = (1.0f - _53_m6) + (_481 * _53_m6);
    float3 _2495 = (_2450 * _2493) + ((_2442 * _1985) + (((_2450 + _2442) * _1984) + (((((smoothstep(0.1500000059604644775390625f, 0.100000001490116119384765625f, abs(dot(_2466, _2471))) * smoothstep(0.070000000298023223876953125f, 0.0199999995529651641845703125f, abs(dot(_2466, cross(_1981, _2471))))) * max(0.0f, dot(_1981, _2466))) * 2.0f) * _1983).xxx * _2322)));
    float _2496 = dot(_2495, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2499 = clamp(_2496 - 0.5f, 0.0f, 0.5f);
    float3 _2535 = normalize(cross(_631, lerp(float3(_20_m91.xy, 0.0f), (float3(_18_m0[0].x, _18_m0[0].y, _18_m0[0].z) * _20_m91.x) + (float3(_18_m0[1].x, _18_m0[1].y, _18_m0[1].z) * _20_m91.y), _20_m97.w.xxx)));
    float2 _2559 = normalize(mul(float3x3(_18_m0[0].xyz, _18_m0[1].xyz, _18_m0[2].xyz), _2103).xy) * float2(_20_m5.y / _20_m5.x, 1.0f);
    float2 _2565 = _20_m5.zw - 1.0f.xx;
    float2 _2566 = 2.0f.xx - _20_m5.zw;
    float _2600 = dot(_2159, _2103);
    float _2611 = dot(_431, _2103);
    float _2615 = 1.0f - _2192;
    float3 _2642 = lerp(_2496.xxx, _2495, ((_2499 * _2499) + 1.0f).xxx) + (((((_20_m90.xyz * smoothstep(0.100000001490116119384765625f, 0.20000000298023223876953125f, (1.0f / ((_20_m2.z * _30.SampleLevel(_25, clamp(_620 + ((_2559 * _20_m91.w) * 0.006000000052154064178466796875f), _2565, _2566), 0.0f).x) + _20_m2.w)) - _412)) * _20_m90.w) * min(min(clamp(dot(_492, _2535) + 1.0f, 0.0f, 1.0f), _477), _2189)) * (lerp(0.25f.xxx, _2109, _20_m91.z.xxx) * clamp(dot(_2535, _2103), 0.0f, 1.0f))) + ((((((lerp(_1172 * (1.0f / max(max(max(_1172.x, _1172.y), _1172.z) * 0.5f, 1.0f)), _2175, _2293) * clamp(lerp(dot(_1171.xyz, _2103) * _1171.w, ((-_2600) * ((_2600 * 0.5f) - 1.0f)) + 0.5f, _2192), 0.0f, 1.0f)) * ((_2615 + (_2218 * _2192)) * _2222)) * smoothstep(0.60000002384185791015625f, 0.800000011920928955078125f, 1.0f - abs(_2611))) * min(_477, _2189)) * (_2615 + (smoothstep(0.100000001490116119384765625f, 0.039999999105930328369140625f, _2205) * _2192))) * max(0.1500000059604644775390625f.xxx, _2109)));
    float2 _2643 = float2(_621);
    float2 _2645 = floor(_2643 * 0.03125f);
    int _2653 = int((_2645.x + (_2645.y * _38_m9)) * 8.0f);
    float _2660 = floor(_412 - (_20_m3.y * _38_m15));
    float _2664 = clamp(_2660, 0.0f, _38_m11 - 1.0f);
    int _2666 = int(_2664 * 8.0f);
    float3 _2668;
    _2668 = _2642;
    float3 _2669;
    [loop]
    for (int _2671 = 0; _2671 < int(SourceLightWordCount()); _2668 = _2669, _2671++)
    {
        uint _2692 = SourceLightMask(uint(_2671));
        uint _2693 = uint(_2671);
        _2669 = _2668;
        uint _2698;
        float3 _2695;
        [loop]
        for (uint _2697 = _2692; _2697 != 0u; _2669 = _2695, _2697 = _2698)
        {
            uint _2702 = firstbitlow(_2697);
            _2698 = _2697 ^ (1u << (_2702 & 31u));
            int _2708 = int((32u * _2693) + _2702) * 8;
            int _2711 = _2708 + 1;
            int _2714 = _2708 + 2;
            int _2717 = _2708 + 3;
            int _2720 = _2708 + 4;
            int _2723 = _2708 + 5;
            int _2726 = _2708 + 6;
            int _2729 = _2708 + 7;
            uint _2733 = uint(SourceLightRecord(_2723).w);
            float _2808;
            if ((_2733 & 1u) == 1u)
            {
                uint _2739 = asuint(SourceLightRecord(_2723).x);
                uint _2746 = asuint(SourceLightRecord(_2723).y);
                uint _2753 = asuint(SourceLightRecord(_2723).z);
                uint _2760 = asuint(SourceLightRecord(_2726).x);
                uint _2767 = asuint(SourceLightRecord(_2726).y);
                uint _2774 = asuint(SourceLightRecord(_2726).z);
                float3 _2793 = abs(mul(float4(_485 - SourceLightRecord(_2711).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_2739).x, spvUnpackHalf2x16(_2753).x, spvUnpackHalf2x16(_2767).x, 0.0f), float4(spvUnpackHalf2x16(_2739 >> 16u).x, spvUnpackHalf2x16(_2753 >> 16u).x, spvUnpackHalf2x16(_2767 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_2746).x, spvUnpackHalf2x16(_2760).x, spvUnpackHalf2x16(_2774).x, 0.0f), float4(spvUnpackHalf2x16(_2746 >> 16u).x, spvUnpackHalf2x16(_2760 >> 16u).x, spvUnpackHalf2x16(_2774 >> 16u).x, 0.0f))).xyz);
                float _2800 = SourceLightRecord(_2729).x * 0.5f;
                float _2806 = 1.0f - clamp((max(max(_2793.x, _2793.y), _2793.z) - (_2800 + 0.5f)) / (0.5f - _2800), 0.0f, 1.0f);
                _2808 = _2806 * _2806;
            }
            else
            {
                _2808 = 1.0f;
            }
            if (false || (_2808 < 0.001000000047497451305389404296875f))
            {
                _2695 = _2669;
                continue;
            }
            float3 _3603;
            do
            {
                uint _2816 = uint(SourceLightRecord(_2708).w);
                [branch]
                if (_2816 >= 4u)
                {
                    _3603 = _2669;
                    break;
                }
                float3 _3602;
                if (SourceLightRecord(_2708).w < 1.5f)
                {
                    float3 _3601;
                    do
                    {
                        uint _2827 = asuint(SourceLightRecord(_2717).w);
                        if ((_2827 == 16u) || ((SourceLightRecord(_2717).z + _20_m94.z) < 0.5f))
                        {
                            _3601 = _2669;
                            break;
                        }
                        bool _2838 = (_2816 & 1u) == 0u;
                        bool _2842 = (!_2838) && (SourceLightRecord(_2714).z > 0.0f);
                        bool _2843 = _2827 == 4u;
                        float _2844 = float(_2838);
                        float _2852 = (0.5f + (0.5f * SourceLightRecord(_2714).y)) - abs(SourceLightRecord(_2714).x);
                        float _2853 = SourceLightRecord(_2714).y - _2852;
                        float _2860 = abs(max((1.0f - abs(_2852)) - abs(_2853), 0.00048828125f));
                        float3 _2864 = normalize(float3(_2852, _2853, (SourceLightRecord(_2714).x >= 0.0f) ? _2860 : (-_2860)));
                        float _2870 = lerp(SourceLightRecord(_2726).w, max(2.0f * SourceLightRecord(_2720).y, 0.100000001490116119384765625f), float(_2843));
                        float3 _2875 = SourceLightRecord(_2711).xyz - _485;
                        float3 _2876 = -_2864;
                        float3 _2881 = lerp(_2875, _2876 * dot(_2875, _2876), (float(_2843 && (SourceLightRecord(_2720).z > 0.5f)) * _2844).xxx);
                        float _2882 = dot(_2881, _2881);
                        float _2883 = rsqrt(_2882);
                        float3 _2884 = _2881 * _2883;
                        float3 _2917;
                        float _2918;
                        if (_2842)
                        {
                            float3 _2888 = (_2864 * SourceLightRecord(_2714).z) * 0.5f;
                            float3 _2889 = _2881 - _2888;
                            float3 _2890 = _2881 + _2888;
                            float _2891 = length(_2889);
                            float _2892 = length(_2890);
                            float3 _2901 = normalize(cross(cross(_2864, _2884), _2864));
                            _2917 = _2901;
                            _2918 = ((1.0f / ((((_2891 * _2892) + dot(_2889, _2890)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_2901, _2889) / _2891) + (dot(_2901, _2890) / _2892)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_2714).z * _2883, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _2917 = _2884;
                            _2918 = 1.0f;
                        }
                        float _2940;
                        if (_2870 < 0.0f)
                        {
                            float _2934 = _2882 * (SourceLightRecord(_2711).w * SourceLightRecord(_2711).w);
                            float _2937 = clamp(1.0f - (_2934 * _2934), 0.0f, 1.0f);
                            _2940 = lerp(1.0f / (_2882 + 1.0f), _2918, float(_2842)) * (_2937 * _2937);
                        }
                        else
                        {
                            float3 _2923 = _2881 * SourceLightRecord(_2711).w;
                            _2940 = _2918 * pow(1.0f - clamp(dot(_2923, _2923), 0.0f, 1.0f), _2870);
                        }
                        float _2945 = clamp((dot(_2917, _2876) - SourceLightRecord(_2714).z) * SourceLightRecord(_2714).w, 0.0f, 1.0f);
                        float _2948 = _2940 * lerp(1.0f, _2945 * _2945, _2844);
                        int _2950 = int(SourceLightRecord(_2729).w);
                        float _3054;
                        if ((!_2842) && (_2950 >= 0))
                        {
                            uint _2956 = uint(_2950);
                            float2 _3047;
                            [branch]
                            if (_2844 != 0.0f)
                            {
                                float4 _3037 = mul(_63_m1[_2956], float4(_485.x, _663, _485.z, 1.0f));
                                _3047 = _63_m0[_2956].xy + (clamp(_3037.xy / _3037.w.xx, 0.0f.xx, 1.0f.xx) * _63_m0[_2956].zw);
                            }
                            else
                            {
                                float3 _2971 = mul(float4(-_2881, 0.0f), _63_m1[_2956]).xyz;
                                float3 _400 = _2971;
                                float3 _399 = _2971;
                                float3 _398 = abs(_2971);
                                uint _2980 = uint(int(_398.y > _398.x));
                                uint _2986 = (_398.z > _398[_2980]) ? 2u : _2980;
                                uint _2992 = (_2986 * 2u) + uint(_399[_2986] < 0.0f);
                                float _2996 = abs(_400[_2992 / 2u]);
                                float _3016 = 0.5f - (0.000244140625f / _63_m0[_2956].w);
                                _3047 = _63_m0[_2956].xy + (clamp(float2((float(_2992) + ((((_400[uint(_366[_2992].x)] * _367[_2992].x) / _2996) * _3016) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_400[uint(_366[_2992].y)] * _367[_2992].y) / _2996) * _3016)), 0.0f.xx, 1.0f.xx) * _63_m0[_2956].zw);
                            }
                            _3054 = _2948 * _61.SampleLevel(_26, _3047, 0.0f).x;
                        }
                        else
                        {
                            _3054 = _2948;
                        }
                        float _3055 = _3054 * _2808;
                        float3 _3600;
                        do
                        {
                            float3 _3599;
                            [branch]
                            if (_3055 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_2843)
                                {
                                    _3600 = lerp(_2669, SourceLightRecord(_2708).xyz, (_3055 * (SourceLightRecord(_2720).x * ((1.0f - SourceLightRecord(_2720).w) + (smoothstep(-0.5f, 0.5f, dot(_584, _2917)) * SourceLightRecord(_2720).w)))).xxx);
                                    break;
                                }
                                float _3075 = dot(_2103, _2917);
                                float _3076 = clamp(_3075, 0.0f, 1.0f);
                                float _3475;
                                if (_2827 != 0u)
                                {
                                    bool _3082 = _2838 || ((_2733 & 2u) != 0u);
                                    int _3132;
                                    if (_3082)
                                    {
                                        _3132 = int(SourceLightRecord(_2717).x);
                                    }
                                    else
                                    {
                                        uint _3087 = asuint(SourceLightRecord(_2714).w);
                                        uint _3088 = asuint(SourceLightRecord(_2717).x);
                                        float3 _3089 = _485 - SourceLightRecord(_2711).xyz;
                                        float3 _3090 = abs(_3089);
                                        float _3091 = _3090.x;
                                        float _3092 = _3090.y;
                                        float _3094 = _3090.z;
                                        int _3127;
                                        if ((_3091 > _3092) && (_3091 > _3094))
                                        {
                                            _3127 = int((_3089.x > 0.0f) ? (_3087 & 1023u) : ((_3087 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _3119;
                                            if (_3092 > _3094)
                                            {
                                                _3119 = int((_3089.y > 0.0f) ? ((_3087 >> 20u) & 1023u) : (_3088 & 1023u));
                                            }
                                            else
                                            {
                                                _3119 = int((_3089.z > 0.0f) ? ((_3088 >> 10u) & 1023u) : ((_3088 >> 20u) & 1023u));
                                            }
                                            _3127 = _3119;
                                        }
                                        _3132 = (_3127 == 1023) ? (-1) : _3127;
                                    }
                                    bool _3133 = _3132 >= 0;
                                    float _3474;
                                    if (_3133)
                                    {
                                        float3 _3140 = _485 - SourceLightRecord(_2711).xyz;
                                        uint _3150 = asuint(_40_m11.x) + (uint(_3132) * 96u);
                                        uint _3152 = (_3150 + 64u) >> 2u;
                                        uint _3155 = _3152 + 1u;
                                        uint _3158 = _3152 + 2u;
                                        uint _3161 = _3152 + 3u;
                                        float4 _3165 = asfloat(uint4(_43.Load<uint>(_3152 * 4 + 0), _43.Load<uint>(_3155 * 4 + 0), _43.Load<uint>(_3158 * 4 + 0), _43.Load<uint>(_3161 * 4 + 0)));
                                        uint _3173 = _3150 >> 2u;
                                        uint _3188 = (_3150 + 16u) >> 2u;
                                        uint _3203 = (_3150 + 32u) >> 2u;
                                        uint _3218 = (_3150 + 48u) >> 2u;
                                        float4 _3238 = mul(transpose(float4x4(asfloat(uint4(_43.Load<uint>(_3173 * 4 + 0), _43.Load<uint>((_3173 + 1u) * 4 + 0), _43.Load<uint>((_3173 + 2u) * 4 + 0), _43.Load<uint>((_3173 + 3u) * 4 + 0))), asfloat(uint4(_43.Load<uint>(_3188 * 4 + 0), _43.Load<uint>((_3188 + 1u) * 4 + 0), _43.Load<uint>((_3188 + 2u) * 4 + 0), _43.Load<uint>((_3188 + 3u) * 4 + 0))), asfloat(uint4(_43.Load<uint>(_3203 * 4 + 0), _43.Load<uint>((_3203 + 1u) * 4 + 0), _43.Load<uint>((_3203 + 2u) * 4 + 0), _43.Load<uint>((_3203 + 3u) * 4 + 0))), asfloat(uint4(_43.Load<uint>(_3218 * 4 + 0), _43.Load<uint>((_3218 + 1u) * 4 + 0), _43.Load<uint>((_3218 + 2u) * 4 + 0), _43.Load<uint>((_3218 + 3u) * 4 + 0))))), float4((_485 - ((_3140 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_3140, _3140)))) * _3165.x)) + (_584 * (_3165.y * 5.0f)), 1.0f));
                                        float3 _3242 = _3238.xyz / _3238.w.xxx;
                                        uint _3244 = (_3150 + 80u) >> 2u;
                                        float4 _3257 = asfloat(uint4(_43.Load<uint>(_3244 * 4 + 0), _43.Load<uint>((_3244 + 1u) * 4 + 0), _43.Load<uint>((_3244 + 2u) * 4 + 0), _43.Load<uint>((_3244 + 3u) * 4 + 0)));
                                        float2 _3258 = _3242.xy;
                                        float2 _3260 = _3257.xy;
                                        float3 _3264 = _3242.xyz;
                                        bool3 _3265 = bool3(_3264.x <= 0.0f.xxx.x, _3264.y <= 0.0f.xxx.y, _3264.z <= 0.0f.xxx.z);
                                        bool3 _3266 = bool3(_3264.x >= 1.0f.xxx.x, _3264.y >= 1.0f.xxx.y, _3264.z >= 1.0f.xxx.z);
                                        float _3269 = _3242.z;
                                        float2 _3280 = ((_3258 * (_3257.zw - _3260)) + _3260).xy * _40_m10.zw;
                                        float2 _3282 = floor(_3280 + 0.5f.xx);
                                        float2 _3283 = _3280 - _3282;
                                        float _3284 = _3283.x;
                                        float _3285 = _3284 + 0.5f;
                                        float _3286 = _3285 * _3285;
                                        float _3289 = 1.0f - _3284;
                                        float _3290 = min(_3284, 0.0f);
                                        float _3293 = _3284 + 1.0f;
                                        float _3294 = max(_3284, 0.0f);
                                        float _3305 = _3283.y;
                                        float _3306 = _3305 + 0.5f;
                                        float _3307 = _3306 * _3306;
                                        float _3310 = 1.0f - _3305;
                                        float _3311 = min(_3305, 0.0f);
                                        float _3314 = _3305 + 1.0f;
                                        float _3315 = max(_3305, 0.0f);
                                        float3 _3327 = float3(0.1599999964237213134765625f * _3289, 0.1599999964237213134765625f * ((_3293 - (_3294 * _3294)) + 1.0f), _3286 * 0.07999999821186065673828125f);
                                        float3 _3328 = float3(0.1599999964237213134765625f * ((_3286 * 0.5f) - _3284), 0.1599999964237213134765625f * ((_3289 - (_3290 * _3290)) + 1.0f), 0.1599999964237213134765625f * _3293) + _3327;
                                        float3 _3330 = float3(0.1599999964237213134765625f * _3310, 0.1599999964237213134765625f * ((_3314 - (_3315 * _3315)) + 1.0f), _3307 * 0.07999999821186065673828125f);
                                        float3 _3331 = float3(0.1599999964237213134765625f * ((_3307 * 0.5f) - _3305), 0.1599999964237213134765625f * ((_3310 - (_3311 * _3311)) + 1.0f), 0.1599999964237213134765625f * _3314) + _3330;
                                        float3 _3337 = ((_3327 / _3328) + float3(-2.5f, -0.5f, 1.5f)) * _40_m10.xxx;
                                        float3 _3339 = ((_3330 / _3331) + float3(-2.5f, -0.5f, 1.5f)) * _40_m10.yyy;
                                        float2 _3341 = _3282 * _40_m10.xy;
                                        float _3342 = _3337.x;
                                        float _3343 = _3339.x;
                                        float _3346 = _3337.y;
                                        float _3349 = _3337.z;
                                        float _3352 = _3339.y;
                                        float _3359 = _3339.z;
                                        float _3366 = _3328.x;
                                        float _3367 = _3331.x;
                                        float _3369 = _3328.y;
                                        float _3371 = _3328.z;
                                        float _3373 = _3331.y;
                                        float _3377 = _3331.z;
                                        float _3435 = (((((((_3366 * _3367) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3342, _3343), _390).xy, _3269)) + ((_3369 * _3367) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3346, _3343), _390).xy, _3269))) + ((_3371 * _3367) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3349, _3343), _390).xy, _3269))) + ((_3366 * _3373) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3342, _3352), _390).xy, _3269))) + ((_3369 * _3373) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3346, _3352), _390).xy, _3269))) + ((_3371 * _3373) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3349, _3352), _390).xy, _3269))) + ((_3366 * _3377) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3342, _3359), _390).xy, _3269));
                                        float4 _3458 = asfloat(uint4(_43.Load<uint>(_3152 * 4 + 0), _43.Load<uint>(_3155 * 4 + 0), _43.Load<uint>(_3158 * 4 + 0), _43.Load<uint>(_3161 * 4 + 0)));
                                        float _3459 = _3458.w;
                                        float2 _3461 = min(_3258, 1.0f.xx - _3258);
                                        _3474 = _3133 ? lerp(1.0f, (any(bool3(_3265.x || _3266.x, _3265.y || _3266.y, _3265.z || _3266.z)) || ((asuint(_3269) & 2147483647u) > 2139095040u)) ? 1.0f : ((_3435 + ((_3369 * _3377) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3346, _3359), _390).xy, _3269))) + ((_3371 * _3377) * _41.SampleCmpLevelZero(_28, float3(_3341 + float2(_3349, _3359), _390).xy, _3269))), _3082 ? min(_3459, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_3458.z - _3238.w) * 0.25f, min(_3461.x, _3461.y)))) : _3459) : 1.0f;
                                    }
                                    else
                                    {
                                        _3474 = clamp(dot(_492, _2917) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _3475 = _3474;
                                }
                                else
                                {
                                    _3475 = 1.0f;
                                }
                                float _3548;
                                float3 _3549;
                                float _3550;
                                float3 _3551;
                                float3 _3552;
                                [branch]
                                if (_2827 == 0u)
                                {
                                    float3 _3528 = SourceLightRecord(_2708).xyz * _3055;
                                    float3 _3541 = _2314.xyz;
                                    _3548 = _3055;
                                    _3549 = (SourceLightRecord(_2708).xyz * ((1.0f - SourceLightRecord(_2720).y) + ((1.0f / max(1.0f, max(max(_3528.x, _3528.y), _3528.z) * lerp(0.75f, 0.5f, _2615))) * SourceLightRecord(_2720).y))) * lerp(0.25f * SourceLightRecord(_2720).x, 1.0f, clamp(_3075 + 0.5f, 0.0f, 1.0f));
                                    _3550 = _3076;
                                    _3551 = _3541;
                                    _3552 = _3541;
                                }
                                else
                                {
                                    float _3523;
                                    float _3524;
                                    float3 _3525;
                                    float3 _3526;
                                    if (_2827 == 3u)
                                    {
                                        _3523 = _3055 * (smoothstep(0.100000001490116119384765625f, 0.20000000298023223876953125f, (1.0f / ((_20_m2.z * _30.SampleLevel(_25, clamp(_620 + ((_2559 * SourceLightRecord(_2720).x) * 0.006000000052154064178466796875f), _2565, _2566), 0.0f).x) + _20_m2.w)) - _412) * _3475);
                                        _3524 = clamp(dot(_2103, -normalize(cross(_631, cross(_631, _2917)))), 0.0f, 1.0f);
                                        _3525 = lerp(0.5f.xxx, _2109, SourceLightRecord(_2720).y.xxx);
                                        _3526 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _3484 = _2827 == 1u;
                                        float _3494;
                                        float3 _3495;
                                        if (_3484)
                                        {
                                            _3494 = clamp(clamp(_3075 + SourceLightRecord(_2720).x, -1.0f, 1.0f), 0.0f, 1.0f) * _3475;
                                            _3495 = _2113 * SourceLightRecord(_2720).y;
                                        }
                                        else
                                        {
                                            _3494 = _3076;
                                            _3495 = 0.0f.xxx;
                                        }
                                        bool3 _3496 = _3484.xxx;
                                        _3523 = _3055;
                                        _3524 = _3494;
                                        _3525 = float3(_3496.x ? _2109.x : 0.0f.xxx.x, _3496.y ? _2109.y : 0.0f.xxx.y, _3496.z ? _2109.z : 0.0f.xxx.z);
                                        _3526 = _3495;
                                    }
                                    _3548 = _3523;
                                    _3549 = SourceLightRecord(_2708).xyz;
                                    _3550 = _3524;
                                    _3551 = _3525;
                                    _3552 = _3526;
                                }
                                float3 _3589;
                                [branch]
                                if (_2827 != 3u)
                                {
                                    float3 _3557 = _2917 + _431;
                                    float _3562 = dot(_2336, _3557 * rsqrt(max(6.103515625e-05f, dot(_3557, _3557))));
                                    float3 _3570 = clamp(pow(max(sqrt(1.0f - (_3562 * _3562)), 9.9999997473787516355514526367188e-05f), 200.0f).xxx * _476, 0.0f.xxx, 1.0f.xxx);
                                    _3589 = (((((((_3570 * _56.SampleLevel(_26, float2(_3570.x, float(_3562 > 0.0f) * _2353), 0.0f).xyz) * _615) * _2112) * _53_m36) * 5.0f) * _1982) * 1.0f) * SourceLightRecord(_2729).z;
                                }
                                else
                                {
                                    _3589 = 0.0f.xxx;
                                }
                                float3 _3592 = _3549 * _3548;
                                _3599 = _2669 + (((_3592 * lerp(_3552, _3551, _3550.xxx)) * _2493) + ((_3592 * _3589) * _3550));
                            }
                            else
                            {
                                _3599 = _2669;
                            }
                            _3600 = _3599;
                            break;
                        } while(false);
                        _3601 = _3600;
                        break;
                    } while(false);
                    _3602 = _3601;
                }
                else
                {
                    _3602 = _2669;
                }
                _3603 = _3602;
                break;
            } while(false);
            _2695 = _3603;
        }
    }
    float3 _3643;
    [branch]
    if (_53_m12 > 0.5f)
    {
        _3643 = lerp(lerp(0.5f.xxx, lerp(dot(_2668, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2668, _53_m14.xxx), _53_m15.xxx) * _53_m13, _53_m26.xyz, _53_m26.w.xxx) + ((_53_m27.xyz * smoothstep(1.0f - _53_m16, 1.0f, 1.0f - clamp(_2611, 0.0f, 1.0f))) * _53_m17);
    }
    else
    {
        _3643 = _2668;
    }
    float4 _3650 = float4(_3643 * _20_m20.y, _481);
    _3650.w = (_53_m8 == 1.0f) ? _481 : 1.0f;
    float4 _4035;
    [branch]
    if (_20_m94.w < 0.5f)
    {
        float3 _3659 = -_431;
        float _3675 = _663 * _20_m46.w;
        float _3680 = max(0.00999999977648258209228515625f, _3675 + _20_m47.w);
        float3 _3694 = exp(_20_m45.xyz * ((-max(0.0f, (_432 * _20_m44.w) - _20_m43.w)) * (((1.0f - exp(-_3680)) / _3680) * exp(_3675 + _20_m48.w))));
        float _3697 = dot(_3659, _20_m44.xyz);
        float _3703 = _20_m45.w * _20_m45.w;
        float _3707 = (1.0f + _3703) - ((2.0f * _20_m45.w) * _3697);
        float3 _4027;
        float _4028;
        if (_20_m55.z > 0.0f)
        {
            uint3 _3858 = (uint3(int3(_2179, _2180, int(_20_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _3859 = _3858.y;
            uint _3860 = _3858.z;
            uint _3863 = _3858.x + (_3859 * _3860);
            uint _3865 = _3859 + (_3860 * _3863);
            uint _3867 = _3860 + (_3863 * _3865);
            uint _3869 = _3863 + (_3865 * _3867);
            float _3891 = dot(_3659, -_18_m0[2].xyz);
            float3 _3898 = _485 - _18_m11.xyz;
            float _3900 = (_20_m55.w * ((_3891 > 5.9604644775390625e-08f) ? (1.0f / _3891) : 0.0f)) * (1.0f / _432);
            float _3901 = _3898.y;
            float _3902 = _3900 * _3901;
            float _3904 = _18_m11.y + _3902;
            float _3905 = _3901 - _3902;
            float _3907 = (1.0f - _3900) * _432;
            float _3921 = max(-127.0f, _20_m49.z * _3905);
            float _3945 = max(-127.0f, _20_m52.x * _3905);
            float _3956 = ((_20_m49.y * exp2(-max(-127.0f, _20_m49.z * (_3904 - _20_m49.x)))) * ((abs(_3921) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3921)) / _3921) : (0.693147182464599609375f - (0.2402265071868896484375f * _3921)))) + ((_20_m52.y * exp2(-max(-127.0f, _20_m52.x * (_3904 - _20_m52.z)))) * ((abs(_3945) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3945)) / _3945) : (0.693147182464599609375f - (0.2402265071868896484375f * _3945))));
            float _3978 = clamp((_432 * _20_m50.w) + _20_m50.z, 0.0f, 1.0f);
            float _3981 = clamp((max(clamp(exp2(-(_3956 * _3907)), 0.0f, 1.0f), _20_m51.w) + clamp((_432 * _20_m50.y) + _20_m50.x, 0.0f, 1.0f)) + _3978, 0.0f, 1.0f);
            float4 _4021 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _66.SampleLevel(_26, float3((_2643 + ((((float3(uint3(_3869, _3865 + (_3867 * _3869), _396) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _20_m59.w).xy) * _20_m57.xy, (log2((_412 * _20_m56.x) + _20_m56.y) * _20_m56.z) / _20_m55.z), 0.0f), clamp((_412 - _20_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _4027 = _4021.xyz + (((_20_m51.xyz * (1.0f - _3981)) + (((_20_m54.xyz * pow(clamp(dot(_431, _20_m53.xyz), 0.0f, 1.0f), _20_m54.w)) * (1.0f - clamp(exp2(-(_3956 * max(_3907 - _20_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3978))) * _4021.w);
            _4028 = _4021.w * _3981;
        }
        else
        {
            float3 _3734 = _485 - _18_m11.xyz;
            float _3736 = _3734.y;
            float _3750 = max(-127.0f, _20_m49.z * _3736);
            float _3774 = max(-127.0f, _20_m52.x * _3736);
            float _3785 = ((_20_m49.y * exp2(-max(-127.0f, _20_m49.z * (_18_m11.y - _20_m49.x)))) * ((abs(_3750) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3750)) / _3750) : (0.693147182464599609375f - (0.2402265071868896484375f * _3750)))) + ((_20_m52.y * exp2(-max(-127.0f, _20_m52.x * (_18_m11.y - _20_m52.z)))) * ((abs(_3774) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_3774)) / _3774) : (0.693147182464599609375f - (0.2402265071868896484375f * _3774))));
            float _3807 = clamp((_432 * _20_m50.w) + _20_m50.z, 0.0f, 1.0f);
            float _3810 = clamp((max(clamp(exp2(-(_3785 * _432)), 0.0f, 1.0f), _20_m51.w) + clamp((_432 * _20_m50.y) + _20_m50.x, 0.0f, 1.0f)) + _3807, 0.0f, 1.0f);
            _4027 = (_20_m51.xyz * (1.0f - _3810)) + (((_20_m54.xyz * pow(clamp(dot(_431, _20_m53.xyz), 0.0f, 1.0f), _20_m54.w)) * (1.0f - clamp(exp2(-(_3785 * max(_432 - _20_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _3807));
            _4028 = _3810;
        }
        float3 _4033 = (_3650.xyz * (_3694 * _4028)) + ((((clamp(((_20_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_3697 * _3697)))) + _20_m48.xyz) + (_20_m47.xyz * ((1.0f - _3703) / max((12.56637096405029296875f * _3707) * sqrt(_3707), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _3694)) * _4028) + _4027);
        _4035 = float4(_4033.x, _4033.y, _4033.z, _3650.w);
    }
    else
    {
        _4035 = _3650;
    }
    _15 = _4035;
    _16 = _2142;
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
    _10 = input.custom[5];
    _11 = input.custom[6].xyz;
    _13 = 0u;
    frag_main();
    return _15;
}
