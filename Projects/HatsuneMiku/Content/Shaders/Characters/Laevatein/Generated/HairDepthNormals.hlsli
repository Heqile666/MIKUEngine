#define DepthNormals__26 TextureBinding1_1
#define DepthNormals__27 DepthNormals_TextureBinding1_2
#define DepthNormals__21 linearMipPointWrap
struct DepthNormals__18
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

static float3 DepthNormals__98;

// Captured constant buffer DepthNormals__15_16 (3328 bytes).
#define DepthNormals__16_m0 (GetViewUniforms().viewportSize)
#define DepthNormals__16_m1 (GetViewUniforms().viewportSize)
#define DepthNormals__16_m2 (SourceLinearDepthParameters())
#define DepthNormals__16_m3 (SourceNearFarParameters())
#define DepthNormals__16_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define DepthNormals__16_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 DepthNormals__16_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define DepthNormals__16_m8 (DepthNormals__16_m8_Value())
#define DepthNormals__16_m9 (GetViewUniforms().temporalJitter)
static const float4 DepthNormals__16_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 DepthNormals__16_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 DepthNormals__16_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 DepthNormals__16_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 DepthNormals__16_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 DepthNormals__16_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float DepthNormals__16_m16 = asfloat(0xbf800000u);
static const float DepthNormals__16_m17 = asfloat(0x3f000000u);
static const float DepthNormals__16_m18 = asfloat(0x00000000u);
static const uint DepthNormals__16_m19 = 0x00001592u;
float4 DepthNormals__16_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define DepthNormals__16_m20 (DepthNormals__16_m20_Value())
static const int4 DepthNormals__16_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 DepthNormals__16_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 DepthNormals__16_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 DepthNormals__16_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 DepthNormals__16_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 DepthNormals__16_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 DepthNormals__16_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 DepthNormals__16_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 DepthNormals__16_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 DepthNormals__16_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 DepthNormals__16_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 DepthNormals__16_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 DepthNormals__16_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 DepthNormals__16_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 DepthNormals__16_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 DepthNormals__16_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 DepthNormals__16_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 DepthNormals__16_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 DepthNormals__16_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 DepthNormals__16_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define DepthNormals__16_m87 SourceMainLightRadiance()
static const float4 DepthNormals__16_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 DepthNormals__16_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 DepthNormals__16_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define DepthNormals__16_m93 SourceMainLightDirection()
static const float4 DepthNormals__16_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 DepthNormals__16_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float DepthNormals__16_m104 = asfloat(0x00000000u);
static const float DepthNormals__16_m105 = asfloat(0x00000000u);
static const float DepthNormals__16_m106 = asfloat(0x00000000u);
static const float DepthNormals__16_m107 = asfloat(0x00000000u);
static const float4 DepthNormals__16_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 DepthNormals__16_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 DepthNormals__16_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__16_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__16_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__16_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__16_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 DepthNormals__16_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 DepthNormals__16_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 DepthNormals__16_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 DepthNormals__16_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 DepthNormals__16_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 DepthNormals__16_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 DepthNormals__16_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 DepthNormals__16_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer DepthNormals__17_19 (65536 bytes).
static const DepthNormals__18 DepthNormals__19_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007faf8u), asfloat(0x0007f537u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x0000000cu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};

// Captured constant buffer DepthNormals__23_24 (304 bytes).
static const float DepthNormals__24_m0 = asfloat(0x00000000u);
static const float DepthNormals__24_m1 = asfloat(0x00000000u);
static const float DepthNormals__24_m2 = asfloat(0x00000000u);
static const float DepthNormals__24_m3 = asfloat(0x3f800000u);
static const float DepthNormals__24_m4 = asfloat(0x00000000u);
static const float DepthNormals__24_m5 = asfloat(0x00000000u);
static const float DepthNormals__24_m6 = asfloat(0x00000000u);
static const float DepthNormals__24_m7 = asfloat(0x00000000u);
static const float DepthNormals__24_m8 = asfloat(0x00000000u);
static const float DepthNormals__24_m9 = asfloat(0x00000000u);
static const float DepthNormals__24_m10 = asfloat(0x00000000u);
static const float DepthNormals__24_m11 = asfloat(0x00000000u);
static const float DepthNormals__24_m12 = asfloat(0x00000000u);
static const float DepthNormals__24_m13 = asfloat(0x00000000u);
static const float DepthNormals__24_m14 = asfloat(0x00000000u);
static const float DepthNormals__24_m15 = asfloat(0x00000000u);
static const float DepthNormals__24_m16 = asfloat(0x00000000u);
static const float DepthNormals__24_m17 = asfloat(0x00000000u);
static const float DepthNormals__24_m18 = asfloat(0x00000000u);
static const float DepthNormals__24_m19 = asfloat(0x00000000u);
static const float DepthNormals__24_m20 = asfloat(0x00000000u);
static const float DepthNormals__24_m21 = asfloat(0x00000000u);
static const float DepthNormals__24_m22 = asfloat(0x00000000u);
static const float DepthNormals__24_m23 = asfloat(0x00000000u);
static const float4 DepthNormals__24_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__24_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__24_m26 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__24_m27 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__24_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__24_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float DepthNormals__24_m30 = asfloat(0x3f000000u);
static const float DepthNormals__24_m31 = asfloat(0x00000000u);
static const float DepthNormals__24_m32 = asfloat(0x00000000u);
static const float DepthNormals__24_m33 = asfloat(0x00000000u);
static const float4 DepthNormals__24_m34 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__24_m35 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__24_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__24_m37 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float DepthNormals__24_m38 = asfloat(0x00000000u);
static const float DepthNormals__24_m39 = asfloat(0x00000000u);
static const float DepthNormals__24_m40 = asfloat(0x00000000u);
static const float DepthNormals__24_m41 = asfloat(0x00000000u);
static const float DepthNormals__24_m42 = asfloat(0x00000000u);
static const float DepthNormals__24_m43 = asfloat(0x00000000u);
static const float DepthNormals__24_m44 = asfloat(0x00000000u);
static const float DepthNormals__24_m45 = asfloat(0x00000000u);


Texture2D<float4> DepthNormals__25 : register(t3, space1);



static bool DepthNormals_gl_FrontFacing;
static float2 DepthNormals__3;
static float3 DepthNormals__4;
static float4 DepthNormals__5;
static float3 DepthNormals__6;
static float3 DepthNormals__7;
static uint DepthNormals__8;
static float4 DepthNormals__10;
static float4 DepthNormals__11;
static float4 DepthNormals__12;
static float4 DepthNormals__13;
static float4 DepthNormals__14;

struct DepthNormals_SPIRV_Cross_Input
{
    float2 DepthNormals__3 : TEXCOORD0;
    float3 DepthNormals__4 : TEXCOORD2;
    float4 DepthNormals__5 : TEXCOORD3;
    float3 DepthNormals__6 : TEXCOORD4;
    float3 DepthNormals__7 : TEXCOORD5;
    nointerpolation uint DepthNormals__8 : TEXCOORD6;
    bool DepthNormals_gl_FrontFacing : SV_IsFrontFace;
};

struct DepthNormals_SPIRV_Cross_Output
{
    float4 DepthNormals__10 : SV_Target0;
    float4 DepthNormals__14 : SV_Target1;
    float4 DepthNormals__11 : SV_Target2;
    float4 DepthNormals__12 : SV_Target3;
    float4 DepthNormals__13 : SV_Target4;
};

void DepthNormals_frag_main()
{
    float4 DepthNormals__113 = DepthNormals__25.SampleBias(DepthNormals__21, DepthNormals__3, DepthNormals__16_m16);
    if ((DepthNormals__27.SampleBias(DepthNormals__21, DepthNormals__3, DepthNormals__16_m16).x - DepthNormals__24_m30) < 0.0f)
    {
        discard;
    }
    float3 DepthNormals__129 = DepthNormals__113.xyz * DepthNormals__24_m24.xyz;
    float2 DepthNormals__147 = (DepthNormals__26.SampleBias(DepthNormals__21, DepthNormals__3, DepthNormals__16_m16).xy * 2.0f) - 1.0f.xx;
    float3 DepthNormals__148 = float3(DepthNormals__147.x, DepthNormals__147.y, DepthNormals__98.z);
    float2 DepthNormals__149 = DepthNormals__147.xy;
    DepthNormals__148.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(DepthNormals__149, DepthNormals__149), 0.0f, 1.0f)));
    float2 DepthNormals__157 = DepthNormals__148.xy * DepthNormals__24_m3;
    float3 DepthNormals__159 = mul(float3(DepthNormals__157.x, DepthNormals__157.y, DepthNormals__148.z), float3x3(DepthNormals__5.xyz * 1.0f, (cross(DepthNormals__4, DepthNormals__5.xyz) * DepthNormals__5.w) * 1.0f, DepthNormals__4 * 1.0f));
    float2 DepthNormals__182 = (DepthNormals__6.xy / max(DepthNormals__6.z, 9.9999999392252902907785028219223e-09f).xx) - (DepthNormals__7.xy / max(DepthNormals__7.z, 9.9999999392252902907785028219223e-09f).xx);
    DepthNormals__182.y = -DepthNormals__182.y;
    float2 DepthNormals__195 = ((sqrt(sqrt(abs(DepthNormals__182 * 0.5f))) * float2(int2(sign(DepthNormals__182)))) * 0.5f) + 0.5f.xx;
    uint DepthNormals__198 = asuint(DepthNormals__19_m0_Element0._m2.z);
    float3 DepthNormals__215 = normalize((DepthNormals__159 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(DepthNormals__159, DepthNormals__159)))) * (DepthNormals_gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * DepthNormals__24_m5))));
    float2 DepthNormals__220 = DepthNormals__215.xz / dot(1.0f.xxx, abs(DepthNormals__215)).xx;
    float3 DepthNormals__234;
    if (DepthNormals__215.y <= 0.0f)
    {
        float2 DepthNormals__229 = DepthNormals__220.xy;
        bool2 DepthNormals__230 = bool2(DepthNormals__229.x >= 0.0f.xx.x, DepthNormals__229.y >= 0.0f.xx.y);
        float2 DepthNormals__232 = (1.0f.xx - abs(DepthNormals__220.yx)) * float2(DepthNormals__230.x ? 1.0f.xx.x : (-1.0f).xx.x, DepthNormals__230.y ? 1.0f.xx.y : (-1.0f).xx.y);
        DepthNormals__234 = float3(DepthNormals__232.x, DepthNormals__215.y, DepthNormals__232.y);
    }
    else
    {
        DepthNormals__234 = float3(DepthNormals__220.x, DepthNormals__215.y, DepthNormals__220.y);
    }
    float2 DepthNormals__237 = (DepthNormals__234.xz * 0.5f) + 0.5f.xx;
    float4 DepthNormals__238 = float4(DepthNormals__237.x, DepthNormals__237.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    DepthNormals__238.z = 0.0f;
    DepthNormals__238.w = 1.0f;
    float4 DepthNormals__241 = float4(DepthNormals__129.x, DepthNormals__129.y, DepthNormals__129.z, 0.0f.xxxx.w);
    DepthNormals__241.w = 1.0f;
    float4 DepthNormals__243 = float4(DepthNormals__195.x, DepthNormals__195.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    DepthNormals__243.z = 1.0f;
    DepthNormals__243.w = 0.4000000059604644775390625f;
    DepthNormals__10 = 0.0f.xxxx;
    DepthNormals__11 = float4(float(DepthNormals__198 & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__198 >> 10u) & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__198 >> 20u) & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__198 >> 30u) & 3u) * 0.3333333432674407958984375f);
    DepthNormals__12 = DepthNormals__238;
    DepthNormals__13 = DepthNormals__241;
    DepthNormals__14 = DepthNormals__243;
}


float4 DepthNormals_EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -0.184791785152, 1.88724113794e-10, 0.998875742711, -0.0474046046288, -1.11190017257, 0.0393561840829, 0.0473678746383, 0.998101822089, -3.78342154193, 0, 0, 0, 1);

    DepthNormals_gl_FrontFacing = frontFace;
    DepthNormals__3 = input.uv;
    DepthNormals__4 = input.custom[0].xyz;
    DepthNormals__5 = input.custom[1];
    DepthNormals__6 = 0;
    DepthNormals__7 = 0;
    DepthNormals__8 = 0u;
    DepthNormals_frag_main();
    return DepthNormals__12;
}
