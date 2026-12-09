#define DepthNormals__20 linearMipPointWrap
struct DepthNormals__17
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

// Captured constant buffer DepthNormals__14_15 (3328 bytes).
#define DepthNormals__15_m0 (GetViewUniforms().viewportSize)
#define DepthNormals__15_m1 (GetViewUniforms().viewportSize)
#define DepthNormals__15_m2 (SourceLinearDepthParameters())
#define DepthNormals__15_m3 (SourceNearFarParameters())
#define DepthNormals__15_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define DepthNormals__15_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 DepthNormals__15_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define DepthNormals__15_m8 (DepthNormals__15_m8_Value())
#define DepthNormals__15_m9 (GetViewUniforms().temporalJitter)
static const float4 DepthNormals__15_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 DepthNormals__15_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 DepthNormals__15_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 DepthNormals__15_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 DepthNormals__15_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 DepthNormals__15_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float DepthNormals__15_m16 = asfloat(0xbf800000u);
static const float DepthNormals__15_m17 = asfloat(0x3f000000u);
static const float DepthNormals__15_m18 = asfloat(0x00000000u);
static const uint DepthNormals__15_m19 = 0x00001592u;
float4 DepthNormals__15_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define DepthNormals__15_m20 (DepthNormals__15_m20_Value())
static const int4 DepthNormals__15_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 DepthNormals__15_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 DepthNormals__15_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 DepthNormals__15_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 DepthNormals__15_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 DepthNormals__15_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 DepthNormals__15_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 DepthNormals__15_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 DepthNormals__15_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 DepthNormals__15_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 DepthNormals__15_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 DepthNormals__15_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 DepthNormals__15_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 DepthNormals__15_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 DepthNormals__15_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 DepthNormals__15_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 DepthNormals__15_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 DepthNormals__15_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 DepthNormals__15_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 DepthNormals__15_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define DepthNormals__15_m87 SourceMainLightRadiance()
static const float4 DepthNormals__15_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 DepthNormals__15_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 DepthNormals__15_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define DepthNormals__15_m93 SourceMainLightDirection()
static const float4 DepthNormals__15_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 DepthNormals__15_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float DepthNormals__15_m104 = asfloat(0x00000000u);
static const float DepthNormals__15_m105 = asfloat(0x00000000u);
static const float DepthNormals__15_m106 = asfloat(0x00000000u);
static const float DepthNormals__15_m107 = asfloat(0x00000000u);
static const float4 DepthNormals__15_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 DepthNormals__15_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 DepthNormals__15_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__15_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__15_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__15_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__15_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 DepthNormals__15_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 DepthNormals__15_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 DepthNormals__15_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 DepthNormals__15_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 DepthNormals__15_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 DepthNormals__15_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 DepthNormals__15_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 DepthNormals__15_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer DepthNormals__16_18 (65536 bytes).
static const DepthNormals__17 DepthNormals__18_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000031u)), float4(asfloat(0x0007fe82u), asfloat(0x0007f8ebu), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x0000000au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};

// Captured constant buffer DepthNormals__22_23 (288 bytes).
static const float DepthNormals__23_m0 = asfloat(0x00000000u);
static const float DepthNormals__23_m1 = asfloat(0x00000000u);
static const float DepthNormals__23_m2 = asfloat(0x00000000u);
static const float DepthNormals__23_m3 = asfloat(0x00000000u);
static const float DepthNormals__23_m4 = asfloat(0x00000000u);
static const float DepthNormals__23_m5 = asfloat(0x00000000u);
static const float DepthNormals__23_m6 = asfloat(0x00000000u);
static const float DepthNormals__23_m7 = asfloat(0x00000000u);
static const float DepthNormals__23_m8 = asfloat(0x00000000u);
static const float DepthNormals__23_m9 = asfloat(0x00000000u);
static const float DepthNormals__23_m10 = asfloat(0x00000000u);
static const float DepthNormals__23_m11 = asfloat(0x00000000u);
static const float DepthNormals__23_m12 = asfloat(0x00000000u);
static const float DepthNormals__23_m13 = asfloat(0x00000000u);
static const float DepthNormals__23_m14 = asfloat(0x00000000u);
static const float DepthNormals__23_m15 = asfloat(0x00000000u);
static const float DepthNormals__23_m16 = asfloat(0x00000000u);
static const float DepthNormals__23_m17 = asfloat(0x00000000u);
static const float DepthNormals__23_m18 = asfloat(0x00000000u);
static const float DepthNormals__23_m19 = asfloat(0x00000000u);
static const float DepthNormals__23_m20 = asfloat(0x00000000u);
static const float DepthNormals__23_m21 = asfloat(0x00000000u);
static const float DepthNormals__23_m22 = asfloat(0x00000000u);
static const float DepthNormals__23_m23 = asfloat(0x00000000u);
static const float4 DepthNormals__23_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__23_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__23_m26 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__23_m27 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__23_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__23_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__23_m30 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__23_m31 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__23_m32 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__23_m33 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float DepthNormals__23_m34 = asfloat(0x00000000u);
static const float DepthNormals__23_m35 = asfloat(0x00000000u);
static const float DepthNormals__23_m36 = asfloat(0x00000000u);
static const float DepthNormals__23_m37 = asfloat(0x00000000u);
static const float DepthNormals__23_m38 = asfloat(0x00000000u);
static const float DepthNormals__23_m39 = asfloat(0x00000000u);
static const float DepthNormals__23_m40 = asfloat(0x00000000u);
static const float DepthNormals__23_m41 = asfloat(0x00000000u);


Texture2D<float4> DepthNormals__24 : register(t1, space1);

static bool DepthNormals_gl_FrontFacing;
static float2 DepthNormals__3;
static float3 DepthNormals__4;
static float3 DepthNormals__5;
static float3 DepthNormals__6;
static uint DepthNormals__7;
static float4 DepthNormals__9;
static float4 DepthNormals__10;
static float4 DepthNormals__11;
static float4 DepthNormals__12;
static float4 DepthNormals__13;

struct DepthNormals_SPIRV_Cross_Input
{
    float2 DepthNormals__3 : TEXCOORD0;
    float3 DepthNormals__4 : TEXCOORD2;
    float3 DepthNormals__5 : TEXCOORD3;
    float3 DepthNormals__6 : TEXCOORD4;
    nointerpolation uint DepthNormals__7 : TEXCOORD5;
    bool DepthNormals_gl_FrontFacing : SV_IsFrontFace;
};

struct DepthNormals_SPIRV_Cross_Output
{
    float4 DepthNormals__9 : SV_Target0;
    float4 DepthNormals__13 : SV_Target1;
    float4 DepthNormals__10 : SV_Target2;
    float4 DepthNormals__11 : SV_Target3;
    float4 DepthNormals__12 : SV_Target4;
};

void DepthNormals_frag_main()
{
    float4 DepthNormals__103 = DepthNormals__24.SampleBias(DepthNormals__20, DepthNormals__3, DepthNormals__15_m16);
    float3 DepthNormals__108 = DepthNormals__103.xyz * DepthNormals__23_m24.xyz;
    float2 DepthNormals__128 = (DepthNormals__5.xy / max(DepthNormals__5.z, 9.9999999392252902907785028219223e-09f).xx) - (DepthNormals__6.xy / max(DepthNormals__6.z, 9.9999999392252902907785028219223e-09f).xx);
    DepthNormals__128.y = -DepthNormals__128.y;
    float2 DepthNormals__141 = ((sqrt(sqrt(abs(DepthNormals__128 * 0.5f))) * float2(int2(sign(DepthNormals__128)))) * 0.5f) + 0.5f.xx;
    uint DepthNormals__144 = asuint(DepthNormals__18_m0_Element0._m2.z);
    float3 DepthNormals__161 = normalize(normalize(DepthNormals__4) * (DepthNormals_gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * DepthNormals__23_m5))));
    float2 DepthNormals__166 = DepthNormals__161.xz / dot(1.0f.xxx, abs(DepthNormals__161)).xx;
    float3 DepthNormals__180;
    if (DepthNormals__161.y <= 0.0f)
    {
        float2 DepthNormals__175 = DepthNormals__166.xy;
        bool2 DepthNormals__176 = bool2(DepthNormals__175.x >= 0.0f.xx.x, DepthNormals__175.y >= 0.0f.xx.y);
        float2 DepthNormals__178 = (1.0f.xx - abs(DepthNormals__166.yx)) * float2(DepthNormals__176.x ? 1.0f.xx.x : (-1.0f).xx.x, DepthNormals__176.y ? 1.0f.xx.y : (-1.0f).xx.y);
        DepthNormals__180 = float3(DepthNormals__178.x, DepthNormals__161.y, DepthNormals__178.y);
    }
    else
    {
        DepthNormals__180 = float3(DepthNormals__166.x, DepthNormals__161.y, DepthNormals__166.y);
    }
    float2 DepthNormals__183 = (DepthNormals__180.xz * 0.5f) + 0.5f.xx;
    float4 DepthNormals__184 = float4(DepthNormals__183.x, DepthNormals__183.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    DepthNormals__184.z = 0.0f;
    DepthNormals__184.w = 0.699999988079071044921875f;
    float4 DepthNormals__187 = float4(DepthNormals__108.x, DepthNormals__108.y, DepthNormals__108.z, 0.0f.xxxx.w);
    DepthNormals__187.w = 1.0f;
    float4 DepthNormals__189 = float4(DepthNormals__141.x, DepthNormals__141.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    DepthNormals__189.z = 1.0f;
    DepthNormals__189.w = 0.4000000059604644775390625f;
    DepthNormals__9 = 0.0f.xxxx;
    DepthNormals__10 = float4(float(DepthNormals__144 & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__144 >> 10u) & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__144 >> 20u) & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__144 >> 30u) & 3u) * 0.3333333432674407958984375f);
    DepthNormals__11 = DepthNormals__184;
    DepthNormals__12 = DepthNormals__187;
    DepthNormals__13 = DepthNormals__189;
}


float4 DepthNormals_EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -0.184791785152, 1.88724113794e-10, 0.998875742711, -0.0474046046288, -1.11190017257, 0.0393561840829, 0.0473678746383, 0.998101822089, -3.78342154193, 0, 0, 0, 1);

    DepthNormals_gl_FrontFacing = frontFace;
    DepthNormals__3 = 0;
    DepthNormals__4 = input.custom[0].xyz;
    DepthNormals__5 = 0;
    DepthNormals__6 = 0;
    DepthNormals__7 = 0u;
    DepthNormals_frag_main();
    return DepthNormals__11;
}
