#define DepthNormals__29 TextureBinding1_3
#define DepthNormals__24 linearMipPointWrap
struct DepthNormals__21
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

static float3 DepthNormals__107;

// Captured constant buffer DepthNormals__16_17 (1312 bytes).
#define DepthNormals__17_m0 (SourceWorldToView())
#define DepthNormals__17_m1 (SourceViewToWorld())
#define DepthNormals__17_m2 (SourceViewToClip())
#define DepthNormals__17_m3 (SourceClipToView())
#define DepthNormals__17_m4 (SourceWorldToClip(true))
#define DepthNormals__17_m5 (SourceRelativeToClip(true))
#define DepthNormals__17_m6 (SourceClipToWorld(true))
#define DepthNormals__17_m7 (SourceWorldToClip(false))
#define DepthNormals__17_m8 (SourceRelativeToClip(false))
#define DepthNormals__17_m9 (SourceClipToWorld(false))
static const float4x4 DepthNormals__17_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define DepthNormals__17_m11 (float4(SourceCameraPosition(), 0))
#define DepthNormals__17_m12 (SourceWorldToClip(false))
static const float4x4 DepthNormals__17_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 DepthNormals__17_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 DepthNormals__17_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 DepthNormals__17_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 DepthNormals__17_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 DepthNormals__17_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 DepthNormals__17_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 DepthNormals__17_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 DepthNormals__17_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer DepthNormals__18_19 (3328 bytes).
#define DepthNormals__19_m0 (GetViewUniforms().viewportSize)
#define DepthNormals__19_m1 (GetViewUniforms().viewportSize)
#define DepthNormals__19_m2 (SourceLinearDepthParameters())
#define DepthNormals__19_m3 (SourceNearFarParameters())
#define DepthNormals__19_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define DepthNormals__19_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 DepthNormals__19_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define DepthNormals__19_m8 (DepthNormals__19_m8_Value())
#define DepthNormals__19_m9 (GetViewUniforms().temporalJitter)
static const float4 DepthNormals__19_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 DepthNormals__19_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 DepthNormals__19_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 DepthNormals__19_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 DepthNormals__19_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 DepthNormals__19_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float DepthNormals__19_m16 = asfloat(0xbf800000u);
static const float DepthNormals__19_m17 = asfloat(0x3f000000u);
static const float DepthNormals__19_m18 = asfloat(0x00000000u);
static const uint DepthNormals__19_m19 = 0x00001592u;
float4 DepthNormals__19_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define DepthNormals__19_m20 (DepthNormals__19_m20_Value())
static const int4 DepthNormals__19_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 DepthNormals__19_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 DepthNormals__19_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 DepthNormals__19_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 DepthNormals__19_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 DepthNormals__19_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 DepthNormals__19_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 DepthNormals__19_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 DepthNormals__19_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 DepthNormals__19_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 DepthNormals__19_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 DepthNormals__19_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 DepthNormals__19_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 DepthNormals__19_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 DepthNormals__19_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 DepthNormals__19_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 DepthNormals__19_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 DepthNormals__19_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 DepthNormals__19_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 DepthNormals__19_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define DepthNormals__19_m87 SourceMainLightRadiance()
static const float4 DepthNormals__19_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 DepthNormals__19_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 DepthNormals__19_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define DepthNormals__19_m93 SourceMainLightDirection()
static const float4 DepthNormals__19_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 DepthNormals__19_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float DepthNormals__19_m104 = asfloat(0x00000000u);
static const float DepthNormals__19_m105 = asfloat(0x00000000u);
static const float DepthNormals__19_m106 = asfloat(0x00000000u);
static const float DepthNormals__19_m107 = asfloat(0x00000000u);
static const float4 DepthNormals__19_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 DepthNormals__19_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 DepthNormals__19_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__19_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__19_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__19_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__19_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 DepthNormals__19_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 DepthNormals__19_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 DepthNormals__19_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 DepthNormals__19_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 DepthNormals__19_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 DepthNormals__19_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 DepthNormals__19_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 DepthNormals__19_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer DepthNormals__20_22 (65536 bytes).
static const DepthNormals__21 DepthNormals__22_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fc3cu), asfloat(0x0007f6a5u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000001u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};

// Captured constant buffer DepthNormals__26_27 (320 bytes).
static const float DepthNormals__27_m0 = asfloat(0x00000000u);
static const float DepthNormals__27_m1 = asfloat(0x00000000u);
static const float DepthNormals__27_m2 = asfloat(0x00000000u);
static const float DepthNormals__27_m3 = asfloat(0x3f800000u);
static const float DepthNormals__27_m4 = asfloat(0x00000000u);
static const float DepthNormals__27_m5 = asfloat(0x00000000u);
static const float DepthNormals__27_m6 = asfloat(0x00000000u);
static const float DepthNormals__27_m7 = asfloat(0x00000000u);
static const float DepthNormals__27_m8 = asfloat(0x00000000u);
static const float DepthNormals__27_m9 = asfloat(0x00000000u);
static const float DepthNormals__27_m10 = asfloat(0x00000000u);
static const float DepthNormals__27_m11 = asfloat(0x00000000u);
static const float DepthNormals__27_m12 = asfloat(0x00000000u);
static const float DepthNormals__27_m13 = asfloat(0x00000000u);
static const float DepthNormals__27_m14 = asfloat(0x00000000u);
static const float DepthNormals__27_m15 = asfloat(0x00000000u);
static const float DepthNormals__27_m16 = asfloat(0x00000000u);
static const float DepthNormals__27_m17 = asfloat(0x00000000u);
static const float DepthNormals__27_m18 = asfloat(0x00000000u);
static const float DepthNormals__27_m19 = asfloat(0x00000000u);
static const float DepthNormals__27_m20 = asfloat(0x00000000u);
static const float DepthNormals__27_m21 = asfloat(0x00000000u);
static const float DepthNormals__27_m22 = asfloat(0x00000000u);
static const float DepthNormals__27_m23 = asfloat(0x00000000u);
static const float4 DepthNormals__27_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__27_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__27_m26 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__27_m27 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__27_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__27_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float DepthNormals__27_m30 = asfloat(0x3f333333u);
static const float DepthNormals__27_m31 = asfloat(0x00000000u);
static const float DepthNormals__27_m32 = asfloat(0x00000000u);
static const float DepthNormals__27_m33 = asfloat(0x00000000u);
static const float4 DepthNormals__27_m34 = float4(asfloat(0x3ec33d2du), asfloat(0x3dff8861u), asfloat(0x3e0dc105u), asfloat(0x3f800000u));
static const float4 DepthNormals__27_m35 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__27_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__27_m37 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__27_m38 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float DepthNormals__27_m39 = asfloat(0x00000000u);
static const float DepthNormals__27_m40 = asfloat(0x00000000u);
static const float DepthNormals__27_m41 = asfloat(0x00000000u);
static const float DepthNormals__27_m42 = asfloat(0x00000000u);
static const float DepthNormals__27_m43 = asfloat(0x00000000u);
static const float DepthNormals__27_m44 = asfloat(0x00000000u);
static const float DepthNormals__27_m45 = asfloat(0x00000000u);
static const float DepthNormals__27_m46 = asfloat(0x00000000u);


Texture2D<float4> DepthNormals__28 : register(t2, space1);


static bool DepthNormals_gl_FrontFacing;
static float2 DepthNormals__3;
static float3 DepthNormals__4;
static float3 DepthNormals__5;
static float4 DepthNormals__6;
static float3 DepthNormals__7;
static float3 DepthNormals__8;
static uint DepthNormals__9;
static float4 DepthNormals__11;
static float4 DepthNormals__12;
static float4 DepthNormals__13;
static float4 DepthNormals__14;
static float4 DepthNormals__15;

struct DepthNormals_SPIRV_Cross_Input
{
    float2 DepthNormals__3 : TEXCOORD0;
    float3 DepthNormals__4 : TEXCOORD1;
    float3 DepthNormals__5 : TEXCOORD2;
    float4 DepthNormals__6 : TEXCOORD3;
    float3 DepthNormals__7 : TEXCOORD4;
    float3 DepthNormals__8 : TEXCOORD5;
    nointerpolation uint DepthNormals__9 : TEXCOORD6;
    bool DepthNormals_gl_FrontFacing : SV_IsFrontFace;
};

struct DepthNormals_SPIRV_Cross_Output
{
    float4 DepthNormals__11 : SV_Target0;
    float4 DepthNormals__15 : SV_Target1;
    float4 DepthNormals__12 : SV_Target2;
    float4 DepthNormals__13 : SV_Target3;
    float4 DepthNormals__14 : SV_Target4;
};

void DepthNormals_frag_main()
{
    float3 DepthNormals__129 = lerp(-DepthNormals__4, float3(DepthNormals__17_m0[2u].x, DepthNormals__17_m0[2u].y, DepthNormals__17_m0[2u].z), DepthNormals__19_m4.w.xxx);
    float4 DepthNormals__139 = DepthNormals__28.SampleBias(DepthNormals__24, DepthNormals__3, DepthNormals__19_m16);
    float4 DepthNormals__157 = DepthNormals__29.SampleBias(DepthNormals__24, DepthNormals__3, DepthNormals__19_m16);
    DepthNormals__157.w = DepthNormals__157.w * DepthNormals__157.x;
    float2 DepthNormals__166 = (DepthNormals__157.wy * 2.0f) - 1.0f.xx;
    float3 DepthNormals__167 = float3(DepthNormals__166.x, DepthNormals__166.y, DepthNormals__107.z);
    float2 DepthNormals__168 = DepthNormals__166.xy;
    DepthNormals__167.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(DepthNormals__168, DepthNormals__168), 0.0f, 1.0f)));
    float2 DepthNormals__176 = DepthNormals__167.xy * DepthNormals__27_m3;
    float3 DepthNormals__178 = mul(float3(DepthNormals__176.x, DepthNormals__176.y, DepthNormals__167.z), float3x3(DepthNormals__6.xyz * 1.0f, (cross(DepthNormals__5, DepthNormals__6.xyz) * DepthNormals__6.w) * 1.0f, DepthNormals__5 * 1.0f));
    float3 DepthNormals__188 = (DepthNormals__178 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(DepthNormals__178, DepthNormals__178)))) * (DepthNormals_gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * DepthNormals__27_m5)));
    float DepthNormals__198 = clamp((1.0f - clamp((clamp(dot(DepthNormals__188, DepthNormals__129 * rsqrt(max(dot(DepthNormals__129, DepthNormals__129), 9.9999999392252902907785028219223e-09f))), 0.0f, 1.0f) * 0.85000002384185791015625f) + 0.1500000059604644775390625f, 0.0f, 1.0f)) * DepthNormals__27_m30, 0.0f, 1.0f);
    float3 DepthNormals__206 = (DepthNormals__139.xyz * DepthNormals__27_m24.xyz) * ((1.0f - DepthNormals__198).xxx + (DepthNormals__27_m34.xyz * DepthNormals__198));
    float2 DepthNormals__219 = (DepthNormals__7.xy / max(DepthNormals__7.z, 9.9999999392252902907785028219223e-09f).xx) - (DepthNormals__8.xy / max(DepthNormals__8.z, 9.9999999392252902907785028219223e-09f).xx);
    DepthNormals__219.y = -DepthNormals__219.y;
    float2 DepthNormals__232 = ((sqrt(sqrt(abs(DepthNormals__219 * 0.5f))) * float2(int2(sign(DepthNormals__219)))) * 0.5f) + 0.5f.xx;
    uint DepthNormals__235 = asuint(DepthNormals__22_m0_Element0._m2.z);
    float3 DepthNormals__252 = normalize(DepthNormals__188);
    float2 DepthNormals__257 = DepthNormals__252.xz / dot(1.0f.xxx, abs(DepthNormals__252)).xx;
    float3 DepthNormals__271;
    if (DepthNormals__252.y <= 0.0f)
    {
        float2 DepthNormals__266 = DepthNormals__257.xy;
        bool2 DepthNormals__267 = bool2(DepthNormals__266.x >= 0.0f.xx.x, DepthNormals__266.y >= 0.0f.xx.y);
        float2 DepthNormals__269 = (1.0f.xx - abs(DepthNormals__257.yx)) * float2(DepthNormals__267.x ? 1.0f.xx.x : (-1.0f).xx.x, DepthNormals__267.y ? 1.0f.xx.y : (-1.0f).xx.y);
        DepthNormals__271 = float3(DepthNormals__269.x, DepthNormals__252.y, DepthNormals__269.y);
    }
    else
    {
        DepthNormals__271 = float3(DepthNormals__257.x, DepthNormals__252.y, DepthNormals__257.y);
    }
    float2 DepthNormals__274 = (DepthNormals__271.xz * 0.5f) + 0.5f.xx;
    float4 DepthNormals__275 = float4(DepthNormals__274.x, DepthNormals__274.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    DepthNormals__275.z = 0.0f;
    DepthNormals__275.w = 0.4000000059604644775390625f;
    float4 DepthNormals__278 = float4(DepthNormals__206.x, DepthNormals__206.y, DepthNormals__206.z, 0.0f.xxxx.w);
    DepthNormals__278.w = 1.0f;
    float4 DepthNormals__280 = float4(DepthNormals__232.x, DepthNormals__232.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    DepthNormals__280.z = 1.0f;
    DepthNormals__280.w = 0.4000000059604644775390625f;
    DepthNormals__11 = 0.0f.xxxx;
    DepthNormals__12 = float4(float(DepthNormals__235 & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__235 >> 10u) & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__235 >> 20u) & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__235 >> 30u) & 3u) * 0.3333333432674407958984375f);
    DepthNormals__13 = DepthNormals__275;
    DepthNormals__14 = DepthNormals__278;
    DepthNormals__15 = DepthNormals__280;
}


float4 DepthNormals_EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -0.184791785152, 1.88724113794e-10, 0.998875742711, -0.0474046046288, -1.11190017257, 0.0393561840829, 0.0473678746383, 0.998101822089, -3.78342154193, 0, 0, 0, 1);

    DepthNormals_gl_FrontFacing = frontFace;
    DepthNormals__3 = input.uv;
    DepthNormals__4 = 0;
    DepthNormals__5 = input.custom[0].xyz;
    DepthNormals__6 = input.custom[1];
    DepthNormals__7 = 0;
    DepthNormals__8 = 0;
    DepthNormals__9 = 0u;
    DepthNormals_frag_main();
    return DepthNormals__13;
}
