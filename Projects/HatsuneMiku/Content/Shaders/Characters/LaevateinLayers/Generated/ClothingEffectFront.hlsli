#define _27 TextureBinding1_1
#define _28 SourceSceneTexture(2u)
#define _12 pointClamp
#define _13 linearMipPointClamp
#define _14 linearMipPointWrap
static uint _149;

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



// Captured constant buffer _20_21 (32864 bytes).
#define _21_m0 (-SourcePhysicalMainLightDirection())
#define _21_m1 (SourcePhysicalMainLightColor())
#define _21_m2 (SourcePhysicalMainLightRadiance())
#define _21_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _21_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _21_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _22_23 (64 bytes).
static const int _23_m0 = asint(0x0000000au);
static const int _23_m1 = asint(0x00001fe0u);
static const int _23_m2 = asint(0x00000000u);
static const int _23_m3 = asint(0x0000ff00u);
static const int _23_m4 = asint(0x00000001u);
static const int _23_m5 = asint(0x00000f00u);
static const int _23_m6 = asint(0x00000870u);
static const int _23_m7 = asint(0x00000000u);
static const float _23_m8 = asfloat(0x42000000u);
static const float _23_m9 = asfloat(0x42f00000u);
static const float _23_m10 = asfloat(0x42880000u);
static const float _23_m11 = asfloat(0x45000000u);
static const float _23_m12 = asfloat(0x3dcccccdu);
static const float _23_m13 = asfloat(0x42480000u);
static const float _23_m14 = asfloat(0x3f800000u);
static const float _23_m15 = asfloat(0x3f800000u);

// Captured constant buffer _25_26 (80 bytes).
static const float _26_m0 = asfloat(0x3f800000u);
static const float _26_m1 = asfloat(0x00000000u);
static const float _26_m2 = asfloat(0x00000000u);
static const float _26_m3 = asfloat(0x00000000u);
static const float _26_m4 = asfloat(0x3df5c28fu);
static const float3 _26_m5 = float3(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _26_m6 = float4(asfloat(0x3f24fca0u), asfloat(0x3f031566u), asfloat(0x3ef19027u), asfloat(0x3f800000u));
static const float4 _26_m7 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _26_m8 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));




Texture2D<float4> _16 : register(t47, space0);
Texture3D<float4> _24 : register(t37, space0);



static float4 gl_FragCoord;
static float2 _3;
static float3 _5;
static float4 _6;

struct SPIRV_Cross_Input
{
    float2 _3 : TEXCOORD0;
    float3 _5 : TEXCOORD1;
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
    float _154 = 1.0f / gl_FragCoord.w;
    uint2 _161 = uint2(gl_FragCoord.xy);
    [branch]
    if (_26_m3 > 0.5f)
    {
        if ((_26_m4 - abs((1.0f / ((_10_m2.z * _16.SampleLevel(_12, gl_FragCoord.xy * _10_m0.zw, 0.0f).x) + _10_m2.w)) - _154)) < 0.0f)
        {
            discard;
        }
    }
    float4 _192 = _27.SampleBias(_14, _3, _10_m16);
    float4 _201 = lerp(_192, float4(1.0f, 1.0f, 1.0f, _192.x), _26_m0.xxxx) * _26_m6;
    float2 _202 = float2(_161);
    float2 _204 = floor(_202 * 0.03125f);
    int _212 = int((_204.x + (_204.y * _23_m9)) * 8.0f);
    float _219 = floor(_154 - (_10_m3.y * _23_m15));
    float _223 = clamp(_219, 0.0f, _23_m11 - 1.0f);
    int _225 = int(_223 * 8.0f);
    float3 _227;
    _227 = 0.0f.xxx;
    float3 _228;
    [loop]
    for (int _230 = 0; _230 < int(SourceLightWordCount()); _227 = _228, _230++)
    {
        uint _251 = SourceLightMask(uint(_230));
        uint _252 = uint(_230);
        _228 = _227;
        uint _257;
        float3 _254;
        [loop]
        for (uint _256 = _251; _256 != 0u; _228 = _254, _256 = _257)
        {
            uint _261 = firstbitlow(_256);
            _257 = _256 ^ (1u << (_261 & 31u));
            int _267 = int((32u * _252) + _261) * 8;
            int _270 = _267 + 1;
            int _273 = _267 + 2;
            int _276 = _267 + 3;
            int _279 = _267 + 4;
            int _282 = _267 + 5;
            int _285 = _267 + 6;
            float _367;
            if ((uint(SourceLightRecord(_282).w) & 1u) == 1u)
            {
                uint _298 = asuint(SourceLightRecord(_282).x);
                uint _305 = asuint(SourceLightRecord(_282).y);
                uint _312 = asuint(SourceLightRecord(_282).z);
                uint _319 = asuint(SourceLightRecord(_285).x);
                uint _326 = asuint(SourceLightRecord(_285).y);
                uint _333 = asuint(SourceLightRecord(_285).z);
                float3 _352 = abs(mul(float4(_5 - SourceLightRecord(_270).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_298).x, spvUnpackHalf2x16(_312).x, spvUnpackHalf2x16(_326).x, 0.0f), float4(spvUnpackHalf2x16(_298 >> 16u).x, spvUnpackHalf2x16(_312 >> 16u).x, spvUnpackHalf2x16(_326 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_305).x, spvUnpackHalf2x16(_319).x, spvUnpackHalf2x16(_333).x, 0.0f), float4(spvUnpackHalf2x16(_305 >> 16u).x, spvUnpackHalf2x16(_319 >> 16u).x, spvUnpackHalf2x16(_333 >> 16u).x, 0.0f))).xyz);
                float _359 = SourceLightRecord(_267 + 7).x * 0.5f;
                float _365 = 1.0f - clamp((max(max(_352.x, _352.y), _352.z) - (_359 + 0.5f)) / (0.5f - _359), 0.0f, 1.0f);
                _367 = _365 * _365;
            }
            else
            {
                _367 = 1.0f;
            }
            if (false || (_367 < 0.001000000047497451305389404296875f))
            {
                _254 = _228;
                continue;
            }
            float3 _523;
            do
            {
                uint _375 = uint(SourceLightRecord(_267).w);
                [branch]
                if (_375 >= 4u)
                {
                    _523 = _228;
                    break;
                }
                float3 _522;
                if (SourceLightRecord(_267).w < 1.5f)
                {
                    float3 _521;
                    do
                    {
                        uint _386 = asuint(SourceLightRecord(_276).w);
                        if ((_386 == 16u) || ((SourceLightRecord(_276).z + _10_m94.z) < 0.5f))
                        {
                            _521 = _228;
                            break;
                        }
                        bool _397 = (_375 & 1u) == 0u;
                        bool _401 = (!_397) && (SourceLightRecord(_273).z > 0.0f);
                        bool _402 = _386 == 4u;
                        float _403 = float(_397);
                        float _411 = (0.5f + (0.5f * SourceLightRecord(_273).y)) - abs(SourceLightRecord(_273).x);
                        float _412 = SourceLightRecord(_273).y - _411;
                        float _419 = abs(max((1.0f - abs(_411)) - abs(_412), 0.00048828125f));
                        float3 _423 = normalize(float3(_411, _412, (SourceLightRecord(_273).x >= 0.0f) ? _419 : (-_419)));
                        float _429 = lerp(SourceLightRecord(_285).w, max(2.0f * SourceLightRecord(_279).y, 0.100000001490116119384765625f), float(_402));
                        float3 _434 = SourceLightRecord(_270).xyz - _5;
                        float3 _435 = -_423;
                        float3 _440 = lerp(_434, _435 * dot(_434, _435), (float(_402 && (SourceLightRecord(_279).z > 0.5f)) * _403).xxx);
                        float _441 = dot(_440, _440);
                        float _442 = rsqrt(_441);
                        float3 _443 = _440 * _442;
                        float3 _476;
                        float _477;
                        if (_401)
                        {
                            float3 _447 = (_423 * SourceLightRecord(_273).z) * 0.5f;
                            float3 _448 = _440 - _447;
                            float3 _449 = _440 + _447;
                            float _450 = length(_448);
                            float _451 = length(_449);
                            float3 _460 = normalize(cross(cross(_423, _443), _423));
                            _476 = _460;
                            _477 = ((1.0f / ((((_450 * _451) + dot(_448, _449)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_460, _448) / _450) + (dot(_460, _449) / _451)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_273).z * _442, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _476 = _443;
                            _477 = 1.0f;
                        }
                        float _499;
                        if (_429 < 0.0f)
                        {
                            float _493 = _441 * (SourceLightRecord(_270).w * SourceLightRecord(_270).w);
                            float _496 = clamp(1.0f - (_493 * _493), 0.0f, 1.0f);
                            _499 = lerp(1.0f / (_441 + 1.0f), _477, float(_401)) * (_496 * _496);
                        }
                        else
                        {
                            float3 _482 = _440 * SourceLightRecord(_270).w;
                            _499 = _477 * pow(1.0f - clamp(dot(_482, _482), 0.0f, 1.0f), _429);
                        }
                        float _504 = clamp((dot(_476, _435) - SourceLightRecord(_273).z) * SourceLightRecord(_273).w, 0.0f, 1.0f);
                        float _508 = (_499 * lerp(1.0f, _504 * _504, _403)) * _367;
                        float3 _520;
                        [branch]
                        if (_508 > 9.9999997473787516355514526367188e-05f)
                        {
                            float3 _519;
                            if (_402)
                            {
                                _519 = clamp(_228 + (_508 * SourceLightRecord(_279).x).xxx, 0.0f.xxx, 1.0f.xxx);
                            }
                            else
                            {
                                _519 = _228;
                            }
                            _520 = _519;
                        }
                        else
                        {
                            _520 = _228;
                        }
                        _521 = _520;
                        break;
                    } while(false);
                    _522 = _521;
                }
                else
                {
                    _522 = _228;
                }
                _523 = _522;
                break;
            } while(false);
            _254 = _523;
        }
    }
    float _538 = (_28.Load(int3(int3(int(gl_FragCoord.x), int(gl_FragCoord.y), 0).xy, 0)).w == 1.0f) ? 0.0f : (_201.w * (1.0f - _227.x));
    float4 _539 = _201;
    _539.w = _538;
    float4 _964;
    [branch]
    if (_10_m94.w < 0.5f)
    {
        float3 _561;
        do
        {
            if (_10_m4.w == 0.0f)
            {
                _561 = _8_m11.xyz - _5;
                break;
            }
            else
            {
                _561 = _8_m0[2].xyz;
                break;
            }
            break; // unreachable workaround
        } while(false);
        float3 _562 = -_561;
        float _563 = dot(_562, _562);
        float _565 = rsqrt(max(_563, 9.9999999392252902907785028219223e-09f));
        float _566 = _563 * _565;
        float3 _567 = _562 * _565;
        float _584 = _5.y * _10_m46.w;
        float _589 = max(0.00999999977648258209228515625f, _584 + _10_m47.w);
        float3 _603 = exp(_10_m45.xyz * ((-max(0.0f, (_566 * _10_m44.w) - _10_m43.w)) * (((1.0f - exp(-_589)) / _589) * exp(_584 + _10_m48.w))));
        float _606 = dot(_567, _10_m44.xyz);
        float _612 = _10_m45.w * _10_m45.w;
        float _616 = (1.0f + _612) - ((2.0f * _10_m45.w) * _606);
        float3 _952;
        float _953;
        if (_10_m55.z > 0.0f)
        {
            uint3 _775 = (uint3(int3(int(_161.x), int(_161.y), int(_10_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _776 = _775.y;
            uint _777 = _775.z;
            uint _780 = _775.x + (_776 * _777);
            uint _782 = _776 + (_777 * _780);
            uint _784 = _777 + (_780 * _782);
            uint _786 = _780 + (_782 * _784);
            float _812 = dot(_567, -_8_m0[2].xyz);
            float3 _822 = _5 - _8_m11.xyz;
            float _824 = (_10_m55.w * ((_812 > 5.9604644775390625e-08f) ? (1.0f / _812) : 0.0f)) * (1.0f / _566);
            float _825 = _822.y;
            float _826 = _824 * _825;
            float _828 = _8_m11.y + _826;
            float _829 = _825 - _826;
            float _831 = (1.0f - _824) * _566;
            float _845 = max(-127.0f, _10_m49.z * _829);
            float _869 = max(-127.0f, _10_m52.x * _829);
            float _880 = ((_10_m49.y * exp2(-max(-127.0f, _10_m49.z * (_828 - _10_m49.x)))) * ((abs(_845) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_845)) / _845) : (0.693147182464599609375f - (0.2402265071868896484375f * _845)))) + ((_10_m52.y * exp2(-max(-127.0f, _10_m52.x * (_828 - _10_m52.z)))) * ((abs(_869) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_869)) / _869) : (0.693147182464599609375f - (0.2402265071868896484375f * _869))));
            float _902 = clamp((_566 * _10_m50.w) + _10_m50.z, 0.0f, 1.0f);
            float _905 = clamp((max(clamp(exp2(-(_880 * _831)), 0.0f, 1.0f), _10_m51.w) + clamp((_566 * _10_m50.y) + _10_m50.x, 0.0f, 1.0f)) + _902, 0.0f, 1.0f);
            float4 _946 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _24.SampleLevel(_13, float3((_202 + ((((float3(uint3(_786, _782 + (_784 * _786), _149) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _10_m59.w).xy) * _10_m57.xy, (log2((_154 * _10_m56.x) + _10_m56.y) * _10_m56.z) / _10_m55.z), 0.0f), clamp((_154 - _10_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _952 = _946.xyz + (((_10_m51.xyz * (1.0f - _905)) + (((_10_m54.xyz * pow(clamp(dot(-_567, _10_m53.xyz), 0.0f, 1.0f), _10_m54.w)) * (1.0f - clamp(exp2(-(_880 * max(_831 - _10_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _902))) * _946.w);
            _953 = _946.w * _905;
        }
        else
        {
            float3 _646 = _5 - _8_m11.xyz;
            float _648 = _646.y;
            float _662 = max(-127.0f, _10_m49.z * _648);
            float _686 = max(-127.0f, _10_m52.x * _648);
            float _697 = ((_10_m49.y * exp2(-max(-127.0f, _10_m49.z * (_8_m11.y - _10_m49.x)))) * ((abs(_662) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_662)) / _662) : (0.693147182464599609375f - (0.2402265071868896484375f * _662)))) + ((_10_m52.y * exp2(-max(-127.0f, _10_m52.x * (_8_m11.y - _10_m52.z)))) * ((abs(_686) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_686)) / _686) : (0.693147182464599609375f - (0.2402265071868896484375f * _686))));
            float _719 = clamp((_566 * _10_m50.w) + _10_m50.z, 0.0f, 1.0f);
            float _722 = clamp((max(clamp(exp2(-(_697 * _566)), 0.0f, 1.0f), _10_m51.w) + clamp((_566 * _10_m50.y) + _10_m50.x, 0.0f, 1.0f)) + _719, 0.0f, 1.0f);
            _952 = (_10_m51.xyz * (1.0f - _722)) + (((_10_m54.xyz * pow(clamp(dot(-_567, _10_m53.xyz), 0.0f, 1.0f), _10_m54.w)) * (1.0f - clamp(exp2(-(_697 * max(_566 - _10_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _719));
            _953 = _722;
        }
        float4 _963 = _539;
        _963.w = _538 * (dot(_603 * _953, 0.3333333432674407958984375f.xxx) * (1.0f - clamp(dot((((clamp(((_10_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_606 * _606)))) + _10_m48.xyz) + (_10_m47.xyz * ((1.0f - _612) / max((12.56637096405029296875f * _616) * sqrt(_616), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _603)) * _953) + _952, 0.3333333432674407958984375f.xxx), 0.0f, 1.0f)));
        _964 = _963;
    }
    else
    {
        _964 = _539;
    }
    float3 _987 = lerp(1.0f.xxx, lerp(_964.xyz, _26_m7.xyz, (_26_m2 * _26_m7.w).xxx).xyz, ((_964.w * _26_m6.w) * ((1.0f - _26_m2) + ((1.0f - _26_m7.w) * _26_m2))).xxx);
    _6 = float4(_987.x, _987.y, _987.z, _964.w);
}


float4 EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);

    gl_FragCoord = input.position;
    gl_FragCoord.y = GetViewUniforms().viewportSize.y * 1 - gl_FragCoord.y;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    _3 = input.uv;
    _5 = input.custom[0].xyz;
    frag_main();
    return _6;
}
