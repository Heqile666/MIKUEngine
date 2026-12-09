#define _9 SourceSceneTexture(4u)
#define _10 SourceSceneTexture(5u)
#define _11 TextureBinding3_2
#define _12 linearMipPointClamp
// Captured constant buffer _5_6 (3328 bytes).
#define _6_m0 (GetViewUniforms().viewportSize)
#define _6_m1 (GetViewUniforms().viewportSize)
#define _6_m2 (SourceLinearDepthParameters())
#define _6_m3 (SourceNearFarParameters())
#define _6_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define _6_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 _6_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define _6_m8 (_6_m8_Value())
#define _6_m9 (GetViewUniforms().temporalJitter)
static const float4 _6_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 _6_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 _6_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 _6_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 _6_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 _6_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float _6_m16 = asfloat(0xbf800000u);
static const float _6_m17 = asfloat(0x3f000000u);
static const float _6_m18 = asfloat(0x00000000u);
static const uint _6_m19 = 0x00001592u;
float4 _6_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define _6_m20 (_6_m20_Value())
static const int4 _6_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 _6_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _6_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _6_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 _6_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 _6_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 _6_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 _6_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 _6_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 _6_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 _6_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 _6_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _6_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _6_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 _6_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 _6_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 _6_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 _6_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _6_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _6_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 _6_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 _6_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 _6_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _6_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _6_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _6_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _6_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _6_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _6_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 _6_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _6_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 _6_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _6_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 _6_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 _6_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define _6_m87 SourceMainLightRadiance()
static const float4 _6_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _6_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _6_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _6_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 _6_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define _6_m93 SourceMainLightDirection()
static const float4 _6_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _6_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _6_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _6_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 _6_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 _6_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 _6_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float _6_m104 = asfloat(0x00000000u);
static const float _6_m105 = asfloat(0x00000000u);
static const float _6_m106 = asfloat(0x00000000u);
static const float _6_m107 = asfloat(0x00000000u);
static const float4 _6_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 _6_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 _6_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 _6_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _6_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _6_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _6_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 _6_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 _6_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _6_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _6_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 _6_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _6_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 _6_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 _6_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 _6_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _6_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 _6_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 _6_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 _6_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 _6_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 _6_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer _13_14 (464 bytes).
static const float4 _14_m0 = float4(asfloat(0x3e99999au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m1 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m2 = float4(asfloat(0x3f666667u), asfloat(0x40033333u), asfloat(0x3fa66666u), asfloat(0x00000000u));
static const float4 _14_m3 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m4 = float4(asfloat(0x3d888889u), asfloat(0x3d8992d3u), asfloat(0x3d989899u), asfloat(0x3f800000u));
static const float4 _14_m5 = float4(asfloat(0x404c2a87u), asfloat(0x80000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m6 = float4(asfloat(0x00000000u), asfloat(0xc0b57b23u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m7 = float4(asfloat(0x3a800000u), asfloat(0x3d000000u), asfloat(0x41f80000u), asfloat(0x3f800000u));
static const float4 _14_m8 = float4(asfloat(0x3e99999au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m9 = float4(asfloat(0x3ebb69a0u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m10 = float4(asfloat(0x3f05c3fau), asfloat(0x3e85c2aau), asfloat(0x3f05c54au), asfloat(0x3f74f4e1u));
static const float4 _14_m11 = float4(asfloat(0x3f7ffffeu), asfloat(0x3f7ffffeu), asfloat(0x3f7ffffeu), asfloat(0x3f7ffffeu));
static const float4 _14_m12 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m13 = float4(asfloat(0x404c2a87u), asfloat(0x80000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m14 = float4(asfloat(0x00000000u), asfloat(0xc0b57b23u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m15 = float4(asfloat(0x00000000u), asfloat(0x80000000u), asfloat(0x3b035500u), asfloat(0xbf800000u));
static const float4 _14_m16 = float4(asfloat(0x00000000u), asfloat(0x80000000u), asfloat(0x3dcd35deu), asfloat(0x00000000u));
static const float4 _14_m17 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m18 = float4(asfloat(0x3f666667u), asfloat(0x40033333u), asfloat(0x3fa66666u), asfloat(0x00000000u));
static const float4 _14_m19 = float4(asfloat(0xbd168151u), asfloat(0xbedfdc19u), asfloat(0x3b02eeb5u), asfloat(0xbf7f389au));
static const float4 _14_m20 = float4(asfloat(0x3d888889u), asfloat(0x3d8992d3u), asfloat(0x3d989899u), asfloat(0x3f800000u));
static const float4 _14_m21 = float4(asfloat(0x404c2a87u), asfloat(0x80000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m22 = float4(asfloat(0x00000000u), asfloat(0xc0b57b23u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m23 = float4(asfloat(0x00000000u), asfloat(0x80000000u), asfloat(0x3b035500u), asfloat(0xbf800000u));
static const float4 _14_m24 = float4(asfloat(0x3e99999au), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m25 = float4(asfloat(0x3ebb69a0u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m26 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0xbf000000u), asfloat(0xbf800000u));
static const float4 _14_m27 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _14_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));






static float2 _3;
static float4 _4;

struct SPIRV_Cross_Input
{
    float2 _3 : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 _4 : SV_Target0;
};

void frag_main()
{
    float4 _478;
    do
    {
        float _125 = dot(_14_m26.xy, _3) + _14_m26.z;
        bool4 _127 = (_125 < 0.0f).xxxx;
        float4 _132 = float4(_127.x ? _14_m27.x : _14_m28.x, _127.y ? _14_m27.y : _14_m28.y, _127.z ? _14_m27.z : _14_m28.z, _127.w ? _14_m27.w : _14_m28.w);
        if (abs(_125) <= _14_m26.w)
        {
            _478 = float4(0.0f, 0.0f, 0.0f, 1.0f);
            break;
        }
        float2 _142 = (_3 * _132.xy) + _132.zw;
        if (any(bool2(_142.x < 0.0f.xx.x, _142.y < 0.0f.xx.y)) || any(bool2(_142.x > 1.0f.xx.x, _142.y > 1.0f.xx.y)))
        {
            _478 = float4(0.0f, 0.0f, 0.0f, 1.0f);
            break;
        }
        float4 _153 = _9.SampleLevel(_12, _142, 0.0f);
        float3 _160 = float3(_6_m0.z, _6_m0.w, 0.0f);
        float2 _163 = _160.zy;
        float4 _166 = _9.SampleLevel(_12, _142 + _163, 0.0f);
        float2 _169 = _160.xz;
        float4 _172 = _9.SampleLevel(_12, _142 - _169, 0.0f);
        float4 _177 = _9.SampleLevel(_12, _142 + _169, 0.0f);
        float4 _182 = _9.SampleLevel(_12, _142 - _163, 0.0f);
        float _185 = _166.x;
        float _186 = _166.y;
        float _187 = _166.z;
        float _188 = _172.x;
        float _189 = _172.y;
        float _190 = _172.z;
        float _191 = _153.x;
        float _192 = _153.y;
        float _193 = _153.z;
        float _194 = _177.x;
        float _195 = _177.y;
        float _196 = _177.z;
        float _197 = _182.x;
        float _198 = _182.y;
        float _199 = _182.z;
        float _203 = (_187 * 0.5f) + ((_185 * 0.5f) + _186);
        float _207 = (_190 * 0.5f) + ((_188 * 0.5f) + _189);
        float _211 = (_193 * 0.5f) + ((_191 * 0.5f) + _192);
        float _215 = (_196 * 0.5f) + ((_194 * 0.5f) + _195);
        float _219 = (_199 * 0.5f) + ((_197 * 0.5f) + _198);
        float _242 = min(min(_185, min(_188, _194)), _197);
        float _245 = min(min(_186, min(_189, _195)), _198);
        float _248 = min(min(_187, min(_190, _196)), _199);
        float _251 = max(max(_185, max(_188, _194)), _197);
        float _254 = max(max(_186, max(_189, _195)), _198);
        float _257 = max(max(_187, max(_190, _196)), _199);
        float _290 = (max(-0.1875f, min(max(max(-(_242 * (0.25f / _251)), (1.0f - _251) * (1.0f / ((4.0f * _242) + (-4.0f)))), max(max(-(_245 * (0.25f / _254)), (1.0f - _254) * (1.0f / ((4.0f * _245) + (-4.0f)))), max(-(_248 * (0.25f / _257)), (1.0f - _257) * (1.0f / ((4.0f * _248) + (-4.0f)))))), 0.0f)) * _14_m24.x) * (((-0.5f) * clamp(abs((0.25f * (((_203 + _207) + _215) + _219)) - _211) * (1.0f / (max(max(_203, max(_207, _211)), max(_215, _219)) - min(min(_203, min(_207, _211)), min(_215, _219)))), 0.0f, 1.0f)) + 1.0f);
        float _293 = 1.0f / ((4.0f * _290) + 1.0f);
        float3 _315 = float3(((_290 * (((_185 + _188) + _197) + _194)) + _191) * _293, ((_290 * (((_186 + _189) + _198) + _195)) + _192) * _293, ((_290 * (((_187 + _190) + _199) + _196)) + _193) * _293) * _6_m20.x;
        float3 _320 = _10.SampleLevel(_12, _142, 0.0f).xyz;
        float3 _324 = _320 * (1.0f - _14_m9.z);
        bool3 _325 = bool3(_324.x > 0.300000011920928955078125f.xxx.x, _324.y > 0.300000011920928955078125f.xxx.y, _324.z > 0.300000011920928955078125f.xxx.z);
        float3 _328 = (pow(_320, 0.3300000131130218505859375f.xxx) * 1.49380004405975341796875f) - 0.699999988079071044921875f.xxx;
        float _338 = max(max(_315.x, _315.y), _315.z);
        float _342 = clamp(_338 - _14_m10.y, 0.0f, _14_m10.z);
        float2 _380 = abs(_3 - _14_m1.xy) * lerp(_14_m2.x, 1.0f, _14_m1.w);
        float _395 = _380.x * lerp(1.0f, 1.5f * clamp(_14_m2.x * 1.0499999523162841796875f, 0.0f, 1.0f), _14_m1.w);
        float2 _396 = float2(_395, clamp((_380.y * lerp(1.0f, _14_m2.x * 2.0f, _14_m1.w)) + (clamp(_14_m2.x - 2.7999999523162841796875f, 0.0f, 1.0f) * 5.0f), 0.0f, 1.0f));
        _396.x = _395 * lerp(lerp(1.0f, _6_m20.z, _14_m2.w), _6_m20.z * 0.5625f, _14_m1.w);
        float2 _404 = pow(clamp(_396, 0.0f.xx, 1.0f.xx), _14_m2.z.xx);
        float3 _423 = clamp(((log2(max((((lerp(_315, (_315 - ((_315 * (max((_14_m10.w * _342) * _342, _338 - _14_m10.x) / max(_338, 9.9999997473787516355514526367188e-05f))) * _14_m9.z)) + (float3(_325.x ? _328.x : _320.x, _325.y ? _328.y : _320.y, _325.z ? _328.z : _320.z) * _14_m11.xyz), _14_m9.x.xxx) * lerp(_14_m4.xyz, 1.0f.xxx, pow(clamp(1.0f - dot(_404, _404), 0.0f, 1.0f), _14_m2.y).xxx)) * _14_m7.w) * 5.555555820465087890625f) + 0.04799599945545196533203125f.xxx, 0.0f.xxx)) * 0.3010300099849700927734375f) * 0.24416099488735198974609375f) + 0.3860360085964202880859375f.xxx, 0.0f.xxx, 1.0f.xxx);
        float _429 = _423.z * _14_m7.z;
        float _430 = floor(_429);
        float2 _436 = ((_423.xy * _14_m7.z) * _14_m7.xy) + (_14_m7.xy * 0.5f);
        float3 _437 = float3(_436.x, _436.y, _423.z);
        _437.x = _436.x + (_430 * _14_m7.y);
        float3 _454 = lerp(_11.SampleLevel(_12, _437.xy, 0.0f).xyz, _11.SampleLevel(_12, _437.xy + float2(_14_m7.y, 0.0f), 0.0f).xyz, (_429 - _430).xxx);
        float3 _455 = _454 * 12.9200000762939453125f;
        float3 _459 = (pow(abs(_454), 0.4166666567325592041015625f.xxx) * 1.05499994754791259765625f) - 0.054999999701976776123046875f.xxx;
        bool3 _460 = bool3(_454.x <= 0.003130800090730190277099609375f.xxx.x, _454.y <= 0.003130800090730190277099609375f.xxx.y, _454.z <= 0.003130800090730190277099609375f.xxx.z);
        float3 _472 = float3(_460.x ? _455.x : _459.x, _460.y ? _455.y : _459.y, _460.z ? _455.z : _459.z) + (((frac(dot(float2(171.0f, 231.0f), _3 * _6_m0.xy).xxx * float3(0.00970873795449733734130859375f, 0.0140845067799091339111328125f, 0.010309278033673763275146484375f)) - 0.5f.xxx) * 0.0039215688593685626983642578125f.xxx) * 0.3499999940395355224609375f);
        _478 = float4(_472, min(_153.w, 1.0f));
        break;
    } while(false);
    _4 = _478;
}


float4 EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -0.184791785152, 1.88724113794e-10, 0.998875742711, -0.0474046046288, -1.11190017257, 0.0393561840829, 0.0473678746383, 0.998101822089, -3.78342154193, 0, 0, 0, 1);

    _3 = float2(input.uv.x, 1.0 - input.uv.y);
    frag_main();
    return _4;
}
