#define DepthNormals__23 linearMipPointWrap
struct DepthNormals__20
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

// Captured constant buffer DepthNormals__15_16 (1312 bytes).
#define DepthNormals__16_m0 (SourceWorldToView())
#define DepthNormals__16_m1 (SourceViewToWorld())
#define DepthNormals__16_m2 (SourceViewToClip())
#define DepthNormals__16_m3 (SourceClipToView())
#define DepthNormals__16_m4 (SourceWorldToClip(true))
#define DepthNormals__16_m5 (SourceRelativeToClip(true))
#define DepthNormals__16_m6 (SourceClipToWorld(true))
#define DepthNormals__16_m7 (SourceWorldToClip(false))
#define DepthNormals__16_m8 (SourceRelativeToClip(false))
#define DepthNormals__16_m9 (SourceClipToWorld(false))
static const float4x4 DepthNormals__16_m10 = float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
#define DepthNormals__16_m11 (float4(SourceCameraPosition(), 0))
#define DepthNormals__16_m12 (SourceWorldToClip(false))
static const float4x4 DepthNormals__16_m13 = float4x4(asfloat(0xc04c021eu), asfloat(0x36cf2c1du), asfloat(0x3e006e18u), asfloat(0x00000000u), asfloat(0xbc2d7425u), asfloat(0xc0b546d9u), asfloat(0xbe899eedu), asfloat(0x80000000u), asfloat(0x38a53558u), asfloat(0xb8c737c5u), asfloat(0x3b031430u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 DepthNormals__16_m14 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0xc465a0f8u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x44cae113u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3f3ed5f6u), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0xc3a0fe5bu));
static const float4x4 DepthNormals__16_m15 = float4x4(asfloat(0xc04c0209u), asfloat(0xaf4c2a87u), asfloat(0x3e00902cu), asfloat(0x00000000u), asfloat(0xbc2d5ab2u), asfloat(0xc0b546e8u), asfloat(0xbe898abcu), asfloat(0x80000000u), asfloat(0x38a5369au), asfloat(0xb8c7394au), asfloat(0x3b031530u), asfloat(0x3dcd35deu), asfloat(0xbd21058bu), asfloat(0x3d422b55u), asfloat(0xbf7f839cu), asfloat(0x00000000u));
static const float4x4 DepthNormals__16_m16 = float4x4(asfloat(0xbea05f56u), asfloat(0xb9ac7931u), asfloat(0xc53b048du), asfloat(0xc0c12318u), asfloat(0x2e20ad69u), asfloat(0xbe345b18u), asfloat(0x453bd3e4u), asfloat(0x40c23aaeu), asfloat(0x3c4a2114u), asfloat(0xbc08d7d0u), asfloat(0xc538ef42u), asfloat(0xc0ddaeadu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d4f3u));
static const float4x4 DepthNormals__16_m17 = float4x4(asfloat(0xbea05f55u), asfloat(0xb9ac79edu), asfloat(0xc53b0492u), asfloat(0xc0c124eau), asfloat(0xb23bd2b5u), asfloat(0xbe345b19u), asfloat(0x453bd3e9u), asfloat(0x40c23bf2u), asfloat(0x3c4a2120u), asfloat(0xbc08d7d7u), asfloat(0xc538ef46u), asfloat(0xc0ddb025u), asfloat(0xae1fae19u), asfloat(0x2d9fae19u), asfloat(0x411fae19u), asfloat(0x3ca3d638u));
static const float4x4 DepthNormals__16_m18 = float4x4(asfloat(0x3f7fffffu), asfloat(0x2f626e00u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xb0c2f0e0u), asfloat(0x3f7fffffu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x2d43dd50u), asfloat(0xab8f7540u), asfloat(0x3f800000u), asfloat(0xb0800000u), asfloat(0xb1ee5224u), asfloat(0x30394890u), asfloat(0x39800000u), asfloat(0x3f800000u));
static const float4x4 DepthNormals__16_m19 = float4x4(asfloat(0xbfcadf42u), asfloat(0x2f4b2fd2u), asfloat(0x3d7fb1dfu), asfloat(0xc3e459adu), asfloat(0xbbac639eu), asfloat(0xc0344486u), asfloat(0xbe08c6afu), asfloat(0x4449bfe6u), asfloat(0x38a5369fu), asfloat(0xb8c7394au), asfloat(0x3b03152fu), asfloat(0x3f3ed5f5u), asfloat(0xbd210590u), asfloat(0x3d422b55u), asfloat(0xbf7f839bu), asfloat(0xc3a0fe5au));
static const float4x4 DepthNormals__16_m20 = float4x4(asfloat(0xbf214533u), asfloat(0xba2d706bu), asfloat(0xc53b048du), asfloat(0xc0c124e5u), asfloat(0x00000000u), asfloat(0xbeb55d9cu), asfloat(0x453bd3e4u), asfloat(0x40c23bedu), asfloat(0x3ccb42d1u), asfloat(0xbc899bf5u), asfloat(0xc538ef40u), asfloat(0xc0ddb01eu), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x411fae15u), asfloat(0x3ca3d633u));
static const float4 DepthNormals__16_m21 = float4(asfloat(0xc395e9ffu), asfloat(0x43969033u), asfloat(0xc3943e80u), asfloat(0x00000000u));

// Captured constant buffer DepthNormals__17_18 (3328 bytes).
#define DepthNormals__18_m0 (GetViewUniforms().viewportSize)
#define DepthNormals__18_m1 (GetViewUniforms().viewportSize)
#define DepthNormals__18_m2 (SourceLinearDepthParameters())
#define DepthNormals__18_m3 (SourceNearFarParameters())
#define DepthNormals__18_m4 (float4(0, 0, 0, GetViewUniforms().viewToClip[3][2] == 0 ? 1 : 0))
#define DepthNormals__18_m5 (float4(GetViewUniforms().viewportSize.xy, 1 + GetViewUniforms().viewportSize.zw))


float4 DepthNormals__18_m8_Value() { float4 result = float4(asfloat(0x00000000u), asfloat(0x3f100000u), asfloat(0x40000000u), asfloat(0x3f800000u)); result.y = GetViewUniforms().viewportSize.y / GetViewUniforms().viewportSize.x; return result; }
#define DepthNormals__18_m8 (DepthNormals__18_m8_Value())
#define DepthNormals__18_m9 (GetViewUniforms().temporalJitter)
static const float4 DepthNormals__18_m10 = float4(asfloat(0x40ccbfd4u), asfloat(0x42ffefc9u), asfloat(0x437fefc9u), asfloat(0x40608024u));
static const float4 DepthNormals__18_m11 = float4(asfloat(0xbe9176ddu), asfloat(0x3f0b7850u), asfloat(0x3f69e8a2u), asfloat(0x3f3e1c19u));
static const float4 DepthNormals__18_m12 = float4(asfloat(0xbf75735fu), asfloat(0x3f56ac11u), asfloat(0x3ed01082u), asfloat(0xbf2b7296u));
static const float4 DepthNormals__18_m13 = float4(asfloat(0x3c888a48u), asfloat(0x426ffcedu), asfloat(0x3c888a4au), asfloat(0x426ffceau));
static const float4 DepthNormals__18_m14 = float4(asfloat(0x42ffefc9u), asfloat(0x3f3e1c19u), asfloat(0xbf2b7296u), asfloat(0x40608024u));
static const float4 DepthNormals__18_m15 = float4(asfloat(0x42ffe740u), asfloat(0x3f40f0f8u), asfloat(0xbf284138u), asfloat(0x405efa89u));
static const float DepthNormals__18_m16 = asfloat(0xbf800000u);
static const float DepthNormals__18_m17 = asfloat(0x3f000000u);
static const float DepthNormals__18_m18 = asfloat(0x00000000u);
static const uint DepthNormals__18_m19 = 0x00001592u;
float4 DepthNormals__18_m20_Value() { float4 result = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3fe38e39u), asfloat(0x3dcd35dfu)); result.z = GetViewUniforms().viewportSize.x / GetViewUniforms().viewportSize.y; return result; }
#define DepthNormals__18_m20 (DepthNormals__18_m20_Value())
static const int4 DepthNormals__18_m21 = int4(asint(0x00000000u), asint(0x0000ff00u), asint(0x00013f00u), asint(0x00015ee0u));
static const float4 DepthNormals__18_m22 = float4(asfloat(0x3e93505cu), asfloat(0x3e93505cu), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m24 = float4(asfloat(0x40e00000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m25 = float4(asfloat(0x3e800000u), asfloat(0x40852bfcu), asfloat(0x33800000u), asfloat(0x3f7fffffu));
static const float4 DepthNormals__18_m26 = float4(asfloat(0xb4852bfcu), asfloat(0xc0852bfcu), asfloat(0xb4852817u), asfloat(0xc0852817u));
static const float4 DepthNormals__18_m27 = float4(asfloat(0xc3c51b8fu), asfloat(0x42eca466u), asfloat(0xc33c9efbu), asfloat(0x3eb33333u));
static const float4 DepthNormals__18_m28 = float4(asfloat(0xc3c3af49u), asfloat(0x42eca4a8u), asfloat(0xc33babfeu), asfloat(0x3eb33333u));
static const float4 DepthNormals__18_m29 = float4(asfloat(0xc3c5bd9bu), asfloat(0x42eca4b5u), asfloat(0xc3377aa8u), asfloat(0x3eb33333u));
static const float4 DepthNormals__18_m30 = float4(asfloat(0xc3c680b4u), asfloat(0x42eca4a8u), asfloat(0xc33b84d1u), asfloat(0x3eb33333u));
static const float4 DepthNormals__18_m31 = float4(asfloat(0x3fdeb852u), asfloat(0x3fdeb852u), asfloat(0x3fd47ae1u), asfloat(0x3fe66666u));




static const float4 DepthNormals__18_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m37 = float4(asfloat(0x3e800000u), asfloat(0x40852817u), asfloat(0x33800000u), asfloat(0x3f7fffffu));



static const float4 DepthNormals__18_m41 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m42 = float4(asfloat(0xc3c52000u), asfloat(0x42eb7133u), asfloat(0xc33ca000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m43 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m44 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3a83126fu));
static const float4 DepthNormals__18_m45 = float4(asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x3727c5acu), asfloat(0x00000000u));
static const float4 DepthNormals__18_m46 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xbf800000u));
static const float4 DepthNormals__18_m47 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m48 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc77fff00u));
static const float4 DepthNormals__18_m49 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m50 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m51 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m52 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m53 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m54 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m55 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m58 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m61 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m62 = float4(asfloat(0x3f000000u), asfloat(0x3ec00000u), asfloat(0x40000000u), asfloat(0xbf400000u));
static const float4 DepthNormals__18_m63 = float4(asfloat(0x3f6147aeu), asfloat(0xc24a0000u), asfloat(0x3f7d7721u), asfloat(0x42c80000u));
static const float4 DepthNormals__18_m64 = float4(asfloat(0x40000000u), asfloat(0xbf800000u), asfloat(0x3f000000u), asfloat(0x3f000000u));
static const float4 DepthNormals__18_m65 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m66 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m67 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m68 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m69 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m70 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m71 = float4(asfloat(0x43480000u), asfloat(0x43960000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m72 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m73 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 DepthNormals__18_m74 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m75 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m76 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m77 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0x42ffefc9u));
static const float4 DepthNormals__18_m78 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m79 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m80 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m81 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m82 = float4(asfloat(0x3f800000u), asfloat(0x3f866666u), asfloat(0x3f0ccccdu), asfloat(0x3f4ccccdu));
static const float4 DepthNormals__18_m83 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m84 = float4(asfloat(0x3f60d8b8u), asfloat(0x3f6e2382u), asfloat(0x3f8f93a4u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m85 = float4(asfloat(0x3f97eff2u), asfloat(0x3f6d5edcu), asfloat(0x3f50201bu), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m86 = float4(asfloat(0x3f800000u), asfloat(0x3f6d1a43u), asfloat(0x3f5ddddeu), asfloat(0x3f800000u));
#define DepthNormals__18_m87 SourceMainLightRadiance()
static const float4 DepthNormals__18_m88 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x333bbd2eu), asfloat(0x00000000u));
static const float4 DepthNormals__18_m89 = float4(asfloat(0x3e19999au), asfloat(0x3fc00000u), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m90 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m91 = float4(asfloat(0x33bbbd2eu), asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x3ecccccdu));
static const float4 DepthNormals__18_m92 = float4(asfloat(0x00000000u), asfloat(0x0000ff00u), asfloat(0x40100000u), asfloat(0xc2c80000u));
#define DepthNormals__18_m93 SourceMainLightDirection()
static const float4 DepthNormals__18_m94 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m95 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m96 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m97 = float4(asfloat(0x80000000u), asfloat(0x3a83126fu), asfloat(0xbf800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m98 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m99 = float4(asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x45fa0000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m100 = float4(asfloat(0x00000000u), asfloat(0x3c800000u), asfloat(0x40d80000u), asfloat(0x405b8000u));
static const float4 DepthNormals__18_m101 = float4(asfloat(0xc3c80000u), asfloat(0xc33c0000u), asfloat(0x42000000u), asfloat(0x00000000u));


static const float DepthNormals__18_m104 = asfloat(0x00000000u);
static const float DepthNormals__18_m105 = asfloat(0x00000000u);
static const float DepthNormals__18_m106 = asfloat(0x00000000u);
static const float DepthNormals__18_m107 = asfloat(0x00000000u);
static const float4 DepthNormals__18_m108 = float4(asfloat(0xc3c51b8fu), asfloat(0x42ed7133u), asfloat(0xc33c9efbu), asfloat(0xbf800000u));
static const float4 DepthNormals__18_m109 = float4(asfloat(0x3c000000u), asfloat(0x3c800000u), asfloat(0x3c000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m110 = float4(asfloat(0x40c00000u), asfloat(0x41500000u), asfloat(0x42500000u), asfloat(0x43100000u));
static const float4 DepthNormals__18_m111 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__18_m112 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__18_m113 = float4(asfloat(0xbbf76c60u), asfloat(0x3ef1c917u), asfloat(0x3c476813u), asfloat(0x3f8c53beu));
static const float4 DepthNormals__18_m114 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m115 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m116 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m117 = float4(asfloat(0xbf800000u), asfloat(0x00000000u), asfloat(0x40c00000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m118 = float4(asfloat(0x42000000u), asfloat(0x3f263324u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m119 = float4(asfloat(0x3d000000u), asfloat(0x3e4ccccdu), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m120 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m121 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m122 = float4(asfloat(0x3f000000u), asfloat(0x3f000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m123 = float4(asfloat(0x3fe66666u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m124 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m125 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m126 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m127 = float4(asfloat(0x3e19999au), asfloat(0x3f99999au), asfloat(0x3f000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m128 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 DepthNormals__18_m129 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m130 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m131 = float4(asfloat(0x44000000u), asfloat(0x3b000000u), asfloat(0x3ec80000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m132 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m133 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m134 = float4(asfloat(0x42000000u), asfloat(0x44000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m135 = float4(asfloat(0xc3c52000u), asfloat(0xc33ca000u), asfloat(0xc3c52000u), asfloat(0xc33ca000u));
static const float4 DepthNormals__18_m136 = float4(asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x461c4000u), asfloat(0x3a83126fu));
static const float4 DepthNormals__18_m137 = float4(asfloat(0x461c4400u), asfloat(0x461c4000u), asfloat(0x461c4400u), asfloat(0x00000000u));
static const float4x4 DepthNormals__18_m138 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m139 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m140 = float4(asfloat(0x00000000u), asfloat(0x41c80000u), asfloat(0x3d23d70au), asfloat(0x00000000u));
static const float4 DepthNormals__18_m141 = float4(asfloat(0xc4240000u), asfloat(0x42b00000u), asfloat(0xc3e00000u), asfloat(0x00000000u));
static const float4 DepthNormals__18_m142 = float4(asfloat(0x3d800000u), asfloat(0x3e000000u), asfloat(0x3d800000u), asfloat(0x00000000u));
static const int4 DepthNormals__18_m143 = int4(asint(0x00000020u), asint(0x00000008u), asint(0x00000020u), asint(0x00000001u));
static const int4 DepthNormals__18_m144 = int4(asint(0x00000001u), asint(0x00000000u), asint(0x00000000u), asint(0x00000000u));
static const int4 DepthNormals__18_m145 = int4(asint(0x00000000u), asint(0x00020000u), asint(0x00022000u), asint(0x00000000u));


// Captured constant buffer DepthNormals__19_21 (65536 bytes).
static const DepthNormals__20 DepthNormals__21_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fb7fu), asfloat(0x0007f5e8u), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000008u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};

// Captured constant buffer DepthNormals__25_26 (320 bytes).
static const float DepthNormals__26_m0 = asfloat(0x00000000u);
static const float DepthNormals__26_m1 = asfloat(0x00000000u);
static const float DepthNormals__26_m2 = asfloat(0x00000000u);
static const float DepthNormals__26_m3 = asfloat(0x00000000u);
static const float DepthNormals__26_m4 = asfloat(0x00000000u);
static const float DepthNormals__26_m5 = asfloat(0x00000000u);
static const float DepthNormals__26_m6 = asfloat(0x00000000u);
static const float DepthNormals__26_m7 = asfloat(0x00000000u);
static const float DepthNormals__26_m8 = asfloat(0x00000000u);
static const float DepthNormals__26_m9 = asfloat(0x00000000u);
static const float DepthNormals__26_m10 = asfloat(0x00000000u);
static const float DepthNormals__26_m11 = asfloat(0x00000000u);
static const float DepthNormals__26_m12 = asfloat(0x00000000u);
static const float DepthNormals__26_m13 = asfloat(0x00000000u);
static const float DepthNormals__26_m14 = asfloat(0x00000000u);
static const float DepthNormals__26_m15 = asfloat(0x00000000u);
static const float DepthNormals__26_m16 = asfloat(0x00000000u);
static const float DepthNormals__26_m17 = asfloat(0x00000000u);
static const float DepthNormals__26_m18 = asfloat(0x00000000u);
static const float DepthNormals__26_m19 = asfloat(0x00000000u);
static const float DepthNormals__26_m20 = asfloat(0x00000000u);
static const float DepthNormals__26_m21 = asfloat(0x00000000u);
static const float DepthNormals__26_m22 = asfloat(0x00000000u);
static const float DepthNormals__26_m23 = asfloat(0x00000000u);
static const float4 DepthNormals__26_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 DepthNormals__26_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__26_m26 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__26_m27 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__26_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__26_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float DepthNormals__26_m30 = asfloat(0x3f333333u);
static const float DepthNormals__26_m31 = asfloat(0x00000000u);
static const float DepthNormals__26_m32 = asfloat(0x00000000u);
static const float DepthNormals__26_m33 = asfloat(0x00000000u);
static const float4 DepthNormals__26_m34 = float4(asfloat(0x3ec33d2du), asfloat(0x3dff8861u), asfloat(0x3e0dc105u), asfloat(0x3f800000u));
static const float4 DepthNormals__26_m35 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__26_m36 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__26_m37 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 DepthNormals__26_m38 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float DepthNormals__26_m39 = asfloat(0x00000000u);
static const float DepthNormals__26_m40 = asfloat(0x00000000u);
static const float DepthNormals__26_m41 = asfloat(0x00000000u);
static const float DepthNormals__26_m42 = asfloat(0x00000000u);
static const float DepthNormals__26_m43 = asfloat(0x00000000u);
static const float DepthNormals__26_m44 = asfloat(0x00000000u);
static const float DepthNormals__26_m45 = asfloat(0x00000000u);
static const float DepthNormals__26_m46 = asfloat(0x00000000u);


Texture2D<float4> DepthNormals__27 : register(t1, space1);

static bool DepthNormals_gl_FrontFacing;
static float2 DepthNormals__3;
static float3 DepthNormals__4;
static float3 DepthNormals__5;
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
    float3 DepthNormals__4 : TEXCOORD1;
    float3 DepthNormals__5 : TEXCOORD2;
    float3 DepthNormals__6 : TEXCOORD3;
    float3 DepthNormals__7 : TEXCOORD4;
    nointerpolation uint DepthNormals__8 : TEXCOORD5;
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
    float3 DepthNormals__121 = lerp(-DepthNormals__4, float3(DepthNormals__16_m0[2u].x, DepthNormals__16_m0[2u].y, DepthNormals__16_m0[2u].z), DepthNormals__18_m4.w.xxx);
    float4 DepthNormals__131 = DepthNormals__27.SampleBias(DepthNormals__23, DepthNormals__3, DepthNormals__18_m16);
    float3 DepthNormals__143 = normalize(DepthNormals__5) * (DepthNormals_gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * DepthNormals__26_m5)));
    float DepthNormals__153 = clamp((1.0f - clamp((clamp(dot(DepthNormals__143, DepthNormals__121 * rsqrt(max(dot(DepthNormals__121, DepthNormals__121), 9.9999999392252902907785028219223e-09f))), 0.0f, 1.0f) * 0.85000002384185791015625f) + 0.1500000059604644775390625f, 0.0f, 1.0f)) * DepthNormals__26_m30, 0.0f, 1.0f);
    float3 DepthNormals__161 = (DepthNormals__131.xyz * DepthNormals__26_m24.xyz) * ((1.0f - DepthNormals__153).xxx + (DepthNormals__26_m34.xyz * DepthNormals__153));
    float2 DepthNormals__174 = (DepthNormals__6.xy / max(DepthNormals__6.z, 9.9999999392252902907785028219223e-09f).xx) - (DepthNormals__7.xy / max(DepthNormals__7.z, 9.9999999392252902907785028219223e-09f).xx);
    DepthNormals__174.y = -DepthNormals__174.y;
    float2 DepthNormals__187 = ((sqrt(sqrt(abs(DepthNormals__174 * 0.5f))) * float2(int2(sign(DepthNormals__174)))) * 0.5f) + 0.5f.xx;
    uint DepthNormals__190 = asuint(DepthNormals__21_m0_Element0._m2.z);
    float3 DepthNormals__207 = normalize(DepthNormals__143);
    float2 DepthNormals__212 = DepthNormals__207.xz / dot(1.0f.xxx, abs(DepthNormals__207)).xx;
    float3 DepthNormals__226;
    if (DepthNormals__207.y <= 0.0f)
    {
        float2 DepthNormals__221 = DepthNormals__212.xy;
        bool2 DepthNormals__222 = bool2(DepthNormals__221.x >= 0.0f.xx.x, DepthNormals__221.y >= 0.0f.xx.y);
        float2 DepthNormals__224 = (1.0f.xx - abs(DepthNormals__212.yx)) * float2(DepthNormals__222.x ? 1.0f.xx.x : (-1.0f).xx.x, DepthNormals__222.y ? 1.0f.xx.y : (-1.0f).xx.y);
        DepthNormals__226 = float3(DepthNormals__224.x, DepthNormals__207.y, DepthNormals__224.y);
    }
    else
    {
        DepthNormals__226 = float3(DepthNormals__212.x, DepthNormals__207.y, DepthNormals__212.y);
    }
    float2 DepthNormals__229 = (DepthNormals__226.xz * 0.5f) + 0.5f.xx;
    float4 DepthNormals__230 = float4(DepthNormals__229.x, DepthNormals__229.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    DepthNormals__230.z = 0.0f;
    DepthNormals__230.w = 0.4000000059604644775390625f;
    float4 DepthNormals__233 = float4(DepthNormals__161.x, DepthNormals__161.y, DepthNormals__161.z, 0.0f.xxxx.w);
    DepthNormals__233.w = 1.0f;
    float4 DepthNormals__235 = float4(DepthNormals__187.x, DepthNormals__187.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    DepthNormals__235.z = 1.0f;
    DepthNormals__235.w = 0.4000000059604644775390625f;
    DepthNormals__10 = 0.0f.xxxx;
    DepthNormals__11 = float4(float(DepthNormals__190 & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__190 >> 10u) & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__190 >> 20u) & 1023u) * 0.000977517105638980865478515625f, float((DepthNormals__190 >> 30u) & 3u) * 0.3333333432674407958984375f);
    DepthNormals__12 = DepthNormals__230;
    DepthNormals__13 = DepthNormals__233;
    DepthNormals__14 = DepthNormals__235;
}


float4 DepthNormals_EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -0.184791785152, 1.88724113794e-10, 0.998875742711, -0.0474046046288, -1.11190017257, 0.0393561840829, 0.0473678746383, 0.998101822089, -3.78342154193, 0, 0, 0, 1);

    DepthNormals_gl_FrontFacing = frontFace;
    DepthNormals__3 = 0;
    DepthNormals__4 = 0;
    DepthNormals__5 = input.custom[0].xyz;
    DepthNormals__6 = 0;
    DepthNormals__7 = 0;
    DepthNormals__8 = 0u;
    DepthNormals_frag_main();
    return DepthNormals__12;
}
