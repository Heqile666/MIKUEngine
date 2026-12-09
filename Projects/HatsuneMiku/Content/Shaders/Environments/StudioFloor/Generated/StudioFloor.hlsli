#define _16 TextureBinding1_2
#define _18 TextureBinding1_3
#define _14 linearMipPointClamp
#define _17 linearMipPointWrap
#define _19 linearMipPointWrap
static uint _136;

// Captured constant buffer _9_10 (1312 bytes).
#define _10_m0 (SourceWorldToView())
#define _10_m1 (SourceViewToWorld())
#define _10_m2 (SourceViewToClip())
#define _10_m3 (SourceClipToView())
#define _10_m4 (SourceWorldToClip(true))
#define _10_m5 (SourceRelativeToClip(true))
#define _10_m6 (SourceClipToWorld(true))
#define _10_m7 (SourceWorldToClip(false))
#define _10_m8 (SourceRelativeToClip(false))
#define _10_m9 (SourceClipToWorld(false))
static const float4x4 _10_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define _10_m11 (float4(SourceCameraPosition(), 0))
#define _10_m12 (SourceWorldToClip(false))
static const float4x4 _10_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _10_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 _10_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 _10_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 _10_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 _10_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 _10_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 _10_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 _10_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer _11_12 (3328 bytes).
#define _12_m0 (GetViewUniforms().viewportSize)
#define _12_m1 (GetViewUniforms().viewportSize)
#define _12_m2 (SourceLinearDepthParameters())
#define _12_m3 (SourceNearFarParameters())
#define _12_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define _12_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 _12_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define _12_m8 (_12_m8_Value())
#define _12_m9 (GetViewUniforms().temporalJitter)
static const float4 _12_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 _12_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 _12_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 _12_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 _12_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 _12_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float _12_m16 = asfloat(0xbf800000u);
static const float _12_m17 = asfloat(0x3f000000u);
static const float _12_m18 = asfloat(0x00000000u);
static const uint _12_m19 = 0x00001592u;
float4 _12_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define _12_m20 (_12_m20_Value())
static const int4 _12_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 _12_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _12_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _12_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 _12_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 _12_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 _12_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 _12_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 _12_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 _12_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 _12_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 _12_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _12_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 _12_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 _12_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 _12_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 _12_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 _12_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _12_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _12_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 _12_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 _12_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 _12_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _12_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _12_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _12_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _12_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _12_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _12_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 _12_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _12_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 _12_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _12_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 _12_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 _12_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define _12_m87 SourceMainLightRadiance()
static const float4 _12_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 _12_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _12_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _12_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 _12_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define _12_m93 SourceMainLightDirection()
static const float4 _12_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _12_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _12_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _12_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 _12_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 _12_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 _12_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float _12_m104 = asfloat(0x00000000u);
static const float _12_m105 = asfloat(0x00000000u);
static const float _12_m106 = asfloat(0x00000000u);
static const float _12_m107 = asfloat(0x00000000u);
static const float4 _12_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 _12_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 _12_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 _12_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _12_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _12_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 _12_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 _12_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 _12_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 _12_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _12_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 _12_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _12_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 _12_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 _12_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 _12_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _12_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 _12_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 _12_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 _12_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 _12_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 _12_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer _20_21 (112 bytes).
static const float _21_m0 = asfloat(0x3f800000u);
static const float _21_m1 = asfloat(0x3f800000u);
static const float _21_m2 = asfloat(0x3f800000u);
static const float _21_m3 = asfloat(0x00000000u);
static const float _21_m4 = asfloat(0x3f800000u);
static const float _21_m5 = asfloat(0x3f800000u);
static const float _21_m6 = asfloat(0x00000000u);
static const float _21_m7 = asfloat(0x00000000u);
static const float _21_m8 = asfloat(0x41f5999au);
static const float _21_m9 = asfloat(0x4161999au);
static const float _21_m10 = asfloat(0x00000000u);
static const float _21_m11 = asfloat(0x00000000u);
static const float4 _21_m12 = float4(asfloat(0x3f4a88e2u), asfloat(0x3f4a88e2u), asfloat(0x3f4a88e2u), asfloat(0x3f800000u));
static const float4 _21_m13 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3c40c0c1u));
static const float4 _21_m14 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f3851ecu), asfloat(0x3ee66666u));
static const float4 _21_m15 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));






Texture3D<float4> _23 : register(t37, space0);

static float4 gl_FragCoord;
static float2 _4;
static float3 _5;
static float3 _6;
static float4 _7;
static float4 _8;

struct SPIRV_Cross_Input
{
    float2 _4 : TEXCOORD0;
    float3 _5 : TEXCOORD3;
    float3 _6 : TEXCOORD4;
    float4 gl_FragCoord : SV_Position;
};

struct SPIRV_Cross_Output
{
    float4 _7 : SV_Target0;
    float4 _8 : SV_Target1;
};

void frag_main()
{
    uint2 _152 = uint2(gl_FragCoord.xy);
    float2 _154 = ((gl_FragCoord.xy * _12_m0.zw) * 2.0f) - 1.0f.xx;
    float4 _157 = float4(_154, gl_FragCoord.z, 1.0f);
    _157.y = -_154.y;
    float4 _160 = mul(_10_m6, _157);
    float3 _164 = _160.xyz / _160.w.xxx;
    float _171 = abs(mul(_10_m0, float4(_164, 1.0f)).z);
    float3 _186;
    do
    {
        if (_12_m4.w == 0.0f)
        {
            _186 = _10_m11.xyz - _164;
            break;
        }
        else
        {
            _186 = _10_m0[2].xyz;
            break;
        }
        break; // unreachable workaround
    } while(false);
    float _187 = dot(_186, _186);
    float _189 = rsqrt(max(_187, 9.9999999392252902907785028219223e-09f));
    float3 _190 = _186 * _189;
    float _191 = _187 * _189;
    float4 _203 = _18.SampleBias(_19, (_4 * _21_m15.xy) + _21_m15.zw, _12_m16);
    float4 _206 = _203 * _21_m12;
    float3 _217 = (_206.xyz * _21_m2).xyz * lerp(1.0f, _12_m20.y, _21_m1);
    float _222 = _206.w * _21_m5;
    float4 _234 = _16.SampleBias(_17, (_4 * _21_m14.xy) + _21_m14.zw, _12_m16);
    float _235 = _234.w;
    float _241 = 0.5f - _234.x;
    float4 _261 = (((_21_m13 * clamp(0.5f - lerp(_241, _241 / length(float2(ddx(_241), ddy(_241))), clamp((_171 - _21_m8) / (_21_m9 - _21_m8), 0.0f, 1.0f)), 0.0f, 1.0f)) * clamp((_222 + _235) * _21_m13.w, 0.0f, 1.0f)) * _235) + float4(_217.x, _217.y, _217.z, _206.w);
    float2 _288 = (_5.xy / max(_5.z, 9.9999999392252902907785028219223e-09f).xx) - (_6.xy / max(_6.z, 9.9999999392252902907785028219223e-09f).xx);
    _288.y = -_288.y;
    float4 _308 = float4(_261.x, _261.y, _261.z, 0.0f.xxxx.w);
    _308.w = _222;
    float3 _310 = -_190;
    float _326 = _164.y * _12_m46.w;
    float _331 = max(0.00999999977648258209228515625f, _326 + _12_m47.w);
    float3 _345 = exp(_12_m45.xyz * ((-max(0.0f, (_191 * _12_m44.w) - _12_m43.w)) * (((1.0f - exp(-_331)) / _331) * exp(_326 + _12_m48.w))));
    float _348 = dot(_310, _12_m44.xyz);
    float _354 = _12_m45.w * _12_m45.w;
    float _358 = (1.0f + _354) - ((2.0f * _12_m45.w) * _348);
    float3 _691;
    float _692;
    if (_12_m55.z > 0.0f)
    {
        uint3 _516 = (uint3(int3(int(_152.x), int(_152.y), int(_12_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
        uint _517 = _516.y;
        uint _518 = _516.z;
        uint _521 = _516.x + (_517 * _518);
        uint _523 = _517 + (_518 * _521);
        uint _525 = _518 + (_521 * _523);
        uint _527 = _521 + (_523 * _525);
        float _552 = dot(_310, -_10_m0[2].xyz);
        float3 _562 = _164 - _10_m11.xyz;
        float _564 = (_12_m55.w * ((_552 > 5.9604644775390625e-08f) ? (1.0f / _552) : 0.0f)) * (1.0f / _191);
        float _565 = _562.y;
        float _566 = _564 * _565;
        float _568 = _10_m11.y + _566;
        float _569 = _565 - _566;
        float _571 = (1.0f - _564) * _191;
        float _585 = max(-127.0f, _12_m49.z * _569);
        float _609 = max(-127.0f, _12_m52.x * _569);
        float _620 = ((_12_m49.y * exp2(-max(-127.0f, _12_m49.z * (_568 - _12_m49.x)))) * ((abs(_585) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_585)) / _585) : (0.693147182464599609375f - (0.2402265071868896484375f * _585)))) + ((_12_m52.y * exp2(-max(-127.0f, _12_m52.x * (_568 - _12_m52.z)))) * ((abs(_609) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_609)) / _609) : (0.693147182464599609375f - (0.2402265071868896484375f * _609))));
        float _642 = clamp((_191 * _12_m50.w) + _12_m50.z, 0.0f, 1.0f);
        float _645 = clamp((max(clamp(exp2(-(_620 * _571)), 0.0f, 1.0f), _12_m51.w) + clamp((_191 * _12_m50.y) + _12_m50.x, 0.0f, 1.0f)) + _642, 0.0f, 1.0f);
        float4 _685 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _23.SampleLevel(_14, float3((float2(_152) + ((((float3(uint3(_527, _523 + (_525 * _527), _136) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _12_m59.w).xy) * _12_m57.xy, (log2((_171 * _12_m56.x) + _12_m56.y) * _12_m56.z) / _12_m55.z), 0.0f), clamp((_171 - _12_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
        float _687 = _685.w;
        _691 = _685.xyz + (((_12_m51.xyz * (1.0f - _645)) + (((_12_m54.xyz * pow(clamp(dot(_190, _12_m53.xyz), 0.0f, 1.0f), _12_m54.w)) * (1.0f - clamp(exp2(-(_620 * max(_571 - _12_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _642))) * _687);
        _692 = _687 * _645;
    }
    else
    {
        float3 _388 = _164 - _10_m11.xyz;
        float _390 = _388.y;
        float _404 = max(-127.0f, _12_m49.z * _390);
        float _428 = max(-127.0f, _12_m52.x * _390);
        float _439 = ((_12_m49.y * exp2(-max(-127.0f, _12_m49.z * (_10_m11.y - _12_m49.x)))) * ((abs(_404) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_404)) / _404) : (0.693147182464599609375f - (0.2402265071868896484375f * _404)))) + ((_12_m52.y * exp2(-max(-127.0f, _12_m52.x * (_10_m11.y - _12_m52.z)))) * ((abs(_428) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_428)) / _428) : (0.693147182464599609375f - (0.2402265071868896484375f * _428))));
        float _461 = clamp((_191 * _12_m50.w) + _12_m50.z, 0.0f, 1.0f);
        float _464 = clamp((max(clamp(exp2(-(_439 * _191)), 0.0f, 1.0f), _12_m51.w) + clamp((_191 * _12_m50.y) + _12_m50.x, 0.0f, 1.0f)) + _461, 0.0f, 1.0f);
        _691 = (_12_m51.xyz * (1.0f - _464)) + (((_12_m54.xyz * pow(clamp(dot(_190, _12_m53.xyz), 0.0f, 1.0f), _12_m54.w)) * (1.0f - clamp(exp2(-(_439 * max(_191 - _12_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _461));
        _692 = _464;
    }
    float3 _697 = (_308.xyz * (_345 * _692)) + ((((clamp(((_12_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_348 * _348)))) + _12_m48.xyz) + (_12_m47.xyz * ((1.0f - _354) / max((12.56637096405029296875f * _358) * sqrt(_358), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _345)) * _692) + _691);
    float2 _699 = min((((sqrt(sqrt(abs(_288 * 0.5f))) * float2(int2(sign(_288)))) * 0.5f) + 0.5f.xx) * clamp((_21_m10 + 1.0f) - _21_m7, 0.0f, 1.0f), 1.0f.xx);
    float4 _700 = float4(_699.x, _699.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _700.z = 1.0f;
    _700.w = (_21_m6 * _21_m7) * float(clamp(max(dot(_261.xyz, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * _222, _222) * 10.0f, 0.0f, 1.0f) > 0.5f);
    _7 = float4(_697.x, _697.y, _697.z, _308.w);
    _8 = _700;
}


float4 EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);

    gl_FragCoord = input.position;
    gl_FragCoord.y = GetViewUniforms().viewportSize.y - gl_FragCoord.y;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    _4 = input.uv;
    _5 = input.custom[0].xyz;
    _6 = input.custom[1].xyz;
    frag_main();
    return _7;
}
