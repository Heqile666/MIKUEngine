#define _32 DataBinding0_17
#define _44 DataBinding0_52
#define _42 SourceSceneTexture(8u)
#define _45 SourceSceneTexture(3u)
#define _57 TextureBinding1_4
#define _58 TextureBinding1_5
#define _59 TextureBinding1_2
#define _60 TextureBinding0_40
#define _61 TextureBinding1_6
#define _62 TextureBinding1_3
#define _63 TextureBinding1_1
#define _64 TextureBinding0_28
#define _25 linearMipPointClamp
#define _26 linearMipPointWrap
#define _27 shadowGreaterClamp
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

static float _512;
static float3 _513;
static float3 _514;
static float _518;
static uint _519;

static const float2 _487[16] = { float2(-0.94201624393463134765625f, -0.39906215667724609375f), float2(0.94558608531951904296875f, -0.768907248973846435546875f), float2(-0.094184100627899169921875f, -0.929388701915740966796875f), float2(0.34495937824249267578125f, 0.29387760162353515625f), float2(-0.91588580608367919921875f, 0.4577143192291259765625f), float2(-0.8154423236846923828125f, -0.87912464141845703125f), float2(-0.38277542591094970703125f, 0.2767684459686279296875f), float2(0.9748439788818359375f, 0.7564837932586669921875f), float2(0.4432332515716552734375f, -0.9751155376434326171875f), float2(0.5374298095703125f, -0.473734200000762939453125f), float2(-0.2649691104888916015625f, -0.418930232524871826171875f), float2(0.79197514057159423828125f, 0.19090187549591064453125f), float2(-0.24188840389251708984375f, 0.997065067291259765625f), float2(-0.8140995502471923828125f, 0.91437590122222900390625f), float2(0.1998412609100341796875f, 0.786413669586181640625f), float2(0.14383161067962646484375f, -0.141007900238037109375f) };
static const float2 _488[16] = { float2(-0.3996559083461761474609375f, 0.91666519641876220703125f), float2(0.12451229989528656005859375f, -0.992218077182769775390625f), float2(0.8523542881011962890625f, 0.5229647159576416015625f), float2(-0.22931249439716339111328125f, 0.973352909088134765625f), float2(-0.772406101226806640625f, 0.63512897491455078125f), float2(0.7927525043487548828125f, -0.60954368114471435546875f), float2(-0.578049719333648681640625f, 0.816001594066619873046875f), float2(-0.831129610538482666015625f, -0.55607879161834716796875f), float2(0.8077948093414306640625f, 0.589463770389556884765625f), float2(0.47141540050506591796875f, 0.88191127777099609375f), float2(-0.3139738142490386962890625f, -0.949431717395782470703125f), float2(-0.94500672817230224609375f, -0.3270510137081146240234375f), float2(-0.1850374042987823486328125f, -0.982731521129608154296875f), float2(-0.9337558746337890625f, 0.35791051387786865234375f), float2(-0.997614085674285888671875f, 0.069036297500133514404296875f), float2(0.3061277866363525390625f, 0.951990425586700439453125f) };
static const int2 _489[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _490[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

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



// Captured constant buffer _33_34 (32864 bytes).
#define _34_m0 (-SourcePhysicalMainLightDirection())
#define _34_m1 (SourcePhysicalMainLightColor())
#define _34_m2 (SourcePhysicalMainLightRadiance())
#define _34_m3 (SourcePhysicalMainLightDiffuseRadiance())
static const float4 _34_m4 = float4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const uint4 _34_m5 = uint4(0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u);


// Captured constant buffer _35_36 (64 bytes).
static const int _36_m0 = asint(0x0000000au);
static const int _36_m1 = asint(0x00001fe0u);
static const int _36_m2 = asint(0x00000000u);
static const int _36_m3 = asint(0x0000ff00u);
static const int _36_m4 = asint(0x00000001u);
static const int _36_m5 = asint(0x00000f00u);
static const int _36_m6 = asint(0x00000870u);
static const int _36_m7 = asint(0x00000000u);
static const float _36_m8 = asfloat(0x42000000u);
static const float _36_m9 = asfloat(0x42f00000u);
static const float _36_m10 = asfloat(0x42880000u);
static const float _36_m11 = asfloat(0x45000000u);
static const float _36_m12 = asfloat(0x3dcccccdu);
static const float _36_m13 = asfloat(0x42480000u);
static const float _36_m14 = asfloat(0x3f800000u);
static const float _36_m15 = asfloat(0x3f800000u);

// Captured constant buffer _39_40 (6320 bytes).
static const float4x4 _40_m0[5] = {
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
static const float4 _40_m1_Element0 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _40_m1_Element1 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _40_m1_Element2 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _40_m1_Element3 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _40_m3[4] = {
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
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
#define _40_m24 (SourceShadowAtlasSize())
static const float4 _40_m25[128] = {
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};


// Captured constant buffer _55_56 (448 bytes).
static const float _56_m0 = asfloat(0x00000000u);
static const float _56_m1 = asfloat(0x00000000u);
static const float _56_m2 = asfloat(0x00000000u);
static const float _56_m3 = asfloat(0x3f800000u);
static const float _56_m4 = asfloat(0x00000000u);
static const float _56_m5 = asfloat(0x00000000u);
static const float _56_m6 = asfloat(0x00000000u);
static const float _56_m7 = asfloat(0x00000000u);
static const float _56_m8 = asfloat(0x3f800000u);
static const float _56_m9 = asfloat(0x00000000u);
static const float _56_m10 = asfloat(0x00000000u);
static const float _56_m11 = asfloat(0x00000000u);
static const float _56_m12 = asfloat(0x00000000u);
static const float _56_m13 = asfloat(0x3f800000u);
static const float _56_m14 = asfloat(0x3f800000u);
static const float _56_m15 = asfloat(0x3f800000u);
static const float _56_m16 = asfloat(0x3eb33333u);
static const float _56_m17 = asfloat(0x40800000u);
static const float _56_m18 = asfloat(0x3f0ccccdu);
static const float _56_m19 = asfloat(0x3f8ccccdu);
static const float _56_m20 = asfloat(0x00000000u);
static const float _56_m21 = asfloat(0x00000000u);
static const float _56_m22 = asfloat(0x00000000u);
static const float _56_m23 = asfloat(0x00000000u);
static const float4 _56_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _56_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _56_m26 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _56_m27 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _56_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _56_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _56_m30 = asfloat(0x00000000u);
static const float _56_m31 = asfloat(0x3f800000u);
static const float _56_m32 = asfloat(0x00000000u);
static const float _56_m33 = asfloat(0x00000000u);
static const float _56_m34 = asfloat(0x3efae148u);
static const float _56_m35 = asfloat(0x3f028f5cu);
static const float _56_m36 = asfloat(0x3fa66666u);
static const float _56_m37 = asfloat(0x40a00000u);
static const float _56_m38 = asfloat(0x3f000000u);
static const float _56_m39 = asfloat(0x00000000u);
static const float _56_m40 = asfloat(0x00000000u);
static const float _56_m41 = asfloat(0x00000000u);
static const float4 _56_m42 = float4(asfloat(0x3ed17b63u), asfloat(0x00000000u), asfloat(0x39b1137fu), asfloat(0x3f800000u));
static const float _56_m43 = asfloat(0x43960000u);
static const float _56_m44 = asfloat(0x3f333333u);
static const float _56_m45 = asfloat(0x3f733333u);
static const float _56_m46 = asfloat(0x3e6147aeu);
static const float _56_m47 = asfloat(0x3fc00000u);
static const float _56_m48 = asfloat(0x3f800000u);
static const float _56_m49 = asfloat(0x00000000u);
static const float _56_m50 = asfloat(0x00000000u);
static const float4 _56_m51 = float4(asfloat(0x4114cccdu), asfloat(0x3f800000u), asfloat(0xbea3d70au), asfloat(0x00000000u));
static const float _56_m52 = asfloat(0x00000000u);
static const float _56_m53 = asfloat(0x00000000u);
static const float _56_m54 = asfloat(0x00000000u);
static const float _56_m55 = asfloat(0x00000000u);
static const float4 _56_m56 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _56_m57 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _56_m58 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _56_m59 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _56_m60 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _56_m61 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _56_m62 = asfloat(0x00000000u);
static const float _56_m63 = asfloat(0x00000000u);
static const float _56_m64 = asfloat(0x00000000u);
static const float _56_m65 = asfloat(0x00000000u);
static const float _56_m66 = asfloat(0x00000000u);
static const float _56_m67 = asfloat(0x00000000u);
static const float _56_m68 = asfloat(0x00000000u);
static const float _56_m69 = asfloat(0x00000000u);

// Captured constant buffer _65_66 (2560 bytes).
static const float4 _66_m0[32] = {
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
static const float4x4 _66_m1[32] = {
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




Texture2D<float4> _41 : register(t8, space0);


Texture2D<float4> _46 : register(t7, space0);
Texture2D<float4> _47 : register(t10, space0);
Texture3D<float4> _49 : register(t36, space0);
Texture3D<float4> _50 : register(t33, space0);
Texture3D<float4> _51 : register(t35, space0);
Texture3D<float4> _52 : register(t32, space0);
Texture3D<float4> _53 : register(t34, space0);
Texture3D<float4> _54 : register(t31, space0);








Texture3D<float4> _69 : register(t37, space0);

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
    float _535 = 1.0f / gl_FragCoord.w;
    float3 _550 = lerp(-_4, float3(_18_m0[2u].x, _18_m0[2u].y, _18_m0[2u].z), _20_m4.w.xxx);
    float _551 = dot(_550, _550);
    float _553 = rsqrt(max(_551, 9.9999999392252902907785028219223e-09f));
    float3 _554 = _550 * _553;
    float _555 = _551 * _553;
    uint _558 = asuint(_23_m0_Element0._m2.x);
    bool _563 = (asuint(_23_m0_Element0._m1.w) & 16u) != 0u;
    float4 _580;
    float4 _581;
    float4 _582;
    if (_563)
    {
        _580 = _32.Load<float4>((_558 + 2u) * 16 + 0);
        _581 = _32.Load<float4>((_558 + 1u) * 16 + 0);
        _582 = _32.Load<float4>(_558 * 16 + 0);
    }
    else
    {
        _580 = _23_m0_Element0._m0[2];
        _581 = _23_m0_Element0._m0[1];
        _582 = _23_m0_Element0._m0[0];
    }
    float4 _588 = _61.SampleBias(_26, _3, _20_m16);
    float3 _593 = _588.xyz * _56_m24.xyz;
    float4 _597 = _62.SampleBias(_26, _3, _20_m16);
    float _598 = _597.x;
    float _599 = _597.y;
    float _600 = _597.z;
    float _604 = _588.w * _56_m24.w;
    float3 _608 = _4 + _18_m11.xyz;
    float3 _612 = _608 - float3(_582.w, _518, _580.w);
    _612.y = 6.103515625e-05f;
    float3 _615 = normalize(_612);
    float3 _621 = _6.xyz * 1.0f;
    float3 _622 = (cross(_5, _6.xyz) * _6.w) * 1.0f;
    float3 _623 = _5 * 1.0f;
    float3x3 _624 = float3x3(_621, _622, _623);
    float4 _628 = _63.SampleBias(_26, _3, _20_m16);
    float2 _633 = (_628.xy * 2.0f) - 1.0f.xx;
    float3 _634 = float3(_633.x, _633.y, _514.z);
    float2 _635 = _633.xy;
    _634.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_635, _635), 0.0f, 1.0f)));
    float2 _643 = _634.xy * _56_m3;
    float2 _649 = (_628.zw * 2.0f) - 1.0f.xx;
    float3 _650 = float3(_649.x, _649.y, _514.z);
    float2 _651 = _649.xy;
    _650.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_651, _651), 0.0f, 1.0f)));
    float2 _659 = _650.xy * _56_m31;
    float3 _662 = normalize(mul(float3(_659.x, _659.y, _650.z), _624));
    float3 _680 = _593 * _56_m18;
    float3 _684 = lerp(dot(_680, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _680, _56_m19.xxx);
    float4 _694 = _57.Sample(_26, (_3 * _56_m51.xy) + _56_m51.zw);
    float3 _696 = mul(float3(_643.x, _643.y, _634.z), _624);
    float _705 = gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _56_m5));
    float3 _706 = (_696 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_696, _696)))) * _705;
    float3 _707 = normalize(_5) * _705;
    float3x3 _714 = float3x3(_582.xyz, _581.xyz, _580.xyz);
    float3 _715 = mul(_714, float3(_56_m39, 1.0f, 0.0f));
    float3 _727 = cross(_662, lerp(cross(_662, (_715 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_715, _715)))).xyz), _6.xyz, _598.xxx).xyz) * lerp(1.0f, _6.w, _598);
    float3 _729 = mul(_554, _714);
    float _738 = pow(clamp(dot(normalize(mul(_662, _714).xz), normalize(_729.xz)), 0.0f, 1.0f), _56_m37);
    uint2 _740 = uint2(gl_FragCoord.xy);
    float3 _750 = mul(float3x3(_18_m1[0].xyz, _18_m1[1].xyz, _18_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    uint _759 = asuint((_20_m92.x > 0.5f) ? _20_m92.y : _23_m0_Element0._m7.x);
    float4 _772 = float4(float(_759 & 255u), float((_759 >> 8u) & 255u), float((_759 >> 16u) & 255u), float((_759 >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _773 = _772.x;
    float _776 = _772.w;
    float _782 = _608.y;
    float _786 = max(_772.z, smoothstep(-0.20000000298023223876953125f, 0.1500000059604644775390625f, lerp(_23_m0_Element0._m7.y, _20_m92.w, _20_m92.x) - _782) * _772.y);
    float _787 = max(_773, _786);
    float _795 = lerp(_20_m22.x, 1.0f, _20_m94.w) * _20_m20.x;
    float4 _1290;
    float3 _1291;
    float3 _1292;
    float _1293;
    if (_20_m83.y < 0.5f)
    {
        float3 _810 = _608 - (_20_m108.xyz + (_750 * (-_20_m110.w)));
        float _825 = max(min(max((max(abs(_810.x), abs(_810.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_810.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _1127;
        float4 _1128;
        float4 _1129;
        float _1130;
        float _1131;
        if ((_20_m108.w != 0.0f) && (_825 < 1.0f))
        {
            float3 _838 = _608 - (_20_m108.xyz + (_750 * (-_20_m110.y)));
            float _852 = max(clamp((max(abs(_838.x), abs(_838.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_838.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _928;
            float4 _929;
            float4 _930;
            float4 _931;
            if (_852 < 1.0f)
            {
                float3 _861 = ((_608 * 2.0f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _863 = _861 - floor(_861);
                float4 _867 = _49.SampleLevel(_26, _863, 0.0f);
                float _868 = 1.0f - _852;
                float _872 = _20_m109.y * 0.5f;
                float _877 = _863.x;
                float _878 = clamp(_863.y, _872, 1.0f - _872) * 0.3333333432674407958984375f;
                float _879 = _863.z;
                float4 _882 = _50.SampleLevel(_25, float3(_877, _878, _879), 0.0f);
                float _898 = _867.x;
                float _908 = _867.y;
                float _918 = _867.z;
                _928 = _825 + (_882.w * _868);
                _929 = float4(((_50.SampleLevel(_25, float3(_877, _878 + 0.666666686534881591796875f, _879), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _918, _918) * _868;
                _930 = float4(((_50.SampleLevel(_25, float3(_877, _878 + 0.3333333432674407958984375f, _879), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _908, _908) * _868;
                _931 = float4(((_882.xyz * 4.0f) - 2.0f.xxx) * _898, _898) * _868;
            }
            else
            {
                _928 = _825;
                _929 = 0.0f.xxxx;
                _930 = 0.0f.xxxx;
                _931 = 0.0f.xxxx;
            }
            float3 _937 = _608 - (_20_m108.xyz + (_750 * (-_20_m110.z)));
            float _951 = max(clamp((max(abs(_937.x), abs(_937.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_937.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _1031;
            float4 _1032;
            float4 _1033;
            float4 _1034;
            if (_951 < 1.0f)
            {
                float3 _960 = ((_608 * 0.5f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _962 = _960 - floor(_960);
                float4 _966 = _51.SampleLevel(_26, _962, 0.0f);
                float _968 = _852 * (1.0f - _951);
                float _972 = _20_m109.y * 0.5f;
                float _977 = _962.x;
                float _978 = clamp(_962.y, _972, 1.0f - _972) * 0.3333333432674407958984375f;
                float _979 = _962.z;
                float4 _982 = _52.SampleLevel(_25, float3(_977, _978, _979), 0.0f);
                float _998 = _966.x;
                float _1009 = _966.y;
                float _1020 = _966.z;
                _1031 = _928 + (_982.w * _968);
                _1032 = _929 + (float4(((_52.SampleLevel(_25, float3(_977, _978 + 0.666666686534881591796875f, _979), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _1020, _1020) * _968);
                _1033 = _930 + (float4(((_52.SampleLevel(_25, float3(_977, _978 + 0.3333333432674407958984375f, _979), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _1009, _1009) * _968);
                _1034 = _931 + (float4(((_982.xyz * 4.0f) - 2.0f.xxx) * _998, _998) * _968);
            }
            else
            {
                _1031 = _928;
                _1032 = _929;
                _1033 = _930;
                _1034 = _931;
            }
            float4 _1117;
            float4 _1118;
            float4 _1119;
            float _1120;
            if (_951 > 0.0f)
            {
                float3 _1043 = ((_608 * 0.125f) + 0.5f.xxx) * _20_m109.xyz;
                float3 _1046 = _20_m109.xyz * 0.5f;
                float3 _1048 = clamp(_1043 - floor(_1043), _1046, 1.0f.xxx - _1046);
                float4 _1052 = _53.SampleLevel(_26, _1048, 0.0f);
                float _1054 = _951 * (1.0f - _825);
                float _1058 = _20_m109.y * 0.5f;
                float _1063 = _1048.x;
                float _1064 = clamp(_1048.y, _1058, 1.0f - _1058) * 0.3333333432674407958984375f;
                float _1065 = _1048.z;
                float4 _1068 = _54.SampleLevel(_25, float3(_1063, _1064, _1065), 0.0f);
                float _1084 = _1052.x;
                float _1095 = _1052.y;
                float _1106 = _1052.z;
                _1117 = _1032 + (float4(((_54.SampleLevel(_25, float3(_1063, _1064 + 0.666666686534881591796875f, _1065), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _1106, _1106) * _1054);
                _1118 = _1033 + (float4(((_54.SampleLevel(_25, float3(_1063, _1064 + 0.3333333432674407958984375f, _1065), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _1095, _1095) * _1054);
                _1119 = _1034 + (float4(((_1068.xyz * 4.0f) - 2.0f.xxx) * _1084, _1084) * _1054);
                _1120 = _1031 + (_1068.w * _1054);
            }
            else
            {
                _1117 = _1032;
                _1118 = _1033;
                _1119 = _1034;
                _1120 = _1031;
            }
            float _1123 = clamp((_1120 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _1127 = _1117;
            _1128 = _1118;
            _1129 = _1119;
            _1130 = _1123 - _825;
            _1131 = (_1123 + _825) * 0.5f;
        }
        else
        {
            _1127 = 0.0f.xxxx;
            _1128 = 0.0f.xxxx;
            _1129 = 0.0f.xxxx;
            _1130 = 0.0f;
            _1131 = 1.0f;
        }
        float4 _1151 = _1129 + float4(_20_m111.x * _1131, (_20_m111.y * _1131) + ((_20_m111.w * _1130) * 0.5f), _20_m111.z * _1131, (_20_m111.w * _1131) + ((_20_m111.y * _1130) * 0.375f));
        float4 _1171 = _1128 + float4(_20_m112.x * _1131, (_20_m112.y * _1131) + ((_20_m112.w * _1130) * 0.5f), _20_m112.z * _1131, (_20_m112.w * _1131) + ((_20_m112.y * _1130) * 0.375f));
        float4 _1191 = _1127 + float4(_20_m113.x * _1131, (_20_m113.y * _1131) + ((_20_m113.w * _1130) * 0.5f), _20_m113.z * _1131, (_20_m113.w * _1131) + ((_20_m113.y * _1130) * 0.375f));
        float4 _1195 = float4(_706, 1.0f);
        float3 _1201 = max(float3(dot(_1151, _1195), dot(_1171, _1195), dot(_1191, _1195)), 0.0f.xxx) * _795;
        float3 _1209 = ((_1151.xyz * 0.2125999927520751953125f) + (_1171.xyz * 0.715200006961822509765625f)) + (_1191.xyz * 0.072200000286102294921875f);
        float3 _1213 = _1209 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1209, _1209)));
        float _1215 = abs(_1213.y);
        float3 _1216 = _1213;
        _1216.y = _1215;
        float4 _1217 = float4(_1216.x, _1216.y, _1216.z, 0.0f.xxxx.w);
        _1217.w = 1.0f;
        float4 _1221 = float4(_1213.x, _1215, _1213.z, 1.0f);
        float3 _1226 = max(float3(dot(_1151, _1221), dot(_1171, _1221), dot(_1191, _1221)), 0.0f.xxx);
        float _1234 = _1201.z;
        float _1235 = _1201.y;
        float4 _1240 = lerp(float4(_1234, _1235, -1.0f, 0.666666686534881591796875f), float4(_1235, _1234, 0.0f, -0.3333333432674407958984375f), step(_1234, _1235).xxxx);
        float _1241 = _1201.x;
        float _1242 = _1240.x;
        float4 _1250 = lerp(float4(_1242, _1240.yw, _1241), float4(_1241, _1240.yz, _1242), step(_1242, _1241).xxxx);
        float _1251 = _1250.x;
        float _1252 = _1250.w;
        float _1253 = _1250.y;
        float _1255 = _1251 - min(_1252, _1253);
        float _1265 = frac(abs(_1250.z + ((_1252 - _1253) / ((6.0f * _1255) + 9.9999997473787516355514526367188e-05f))));
        float _1272 = min(_1255 / (_1251 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_1265 - 0.5f))) * clamp(_1251, 0.0f, 1.0f));
        float _1274 = 2.0f / (2.0f - _1272);
        _1290 = _1217;
        _1291 = _1201;
        _1292 = lerp(1.0f.xxx, clamp(abs((frac(float3(_1265, _1272, _1274).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _1272.xxx) * _1274;
        _1293 = max(max(max(_1226.x, _1226.y), _1226.z), 0.0f) * _795;
    }
    else
    {
        _1290 = 0.0f.xxxx;
        _1291 = 1.0f.xxx;
        _1292 = _20_m84.xyz;
        _1293 = _795;
    }
    float3 _2100;
    float _2101;
    float _2102;
    float _2103;
    float _2104;
    float _2105;
    float3 _2106;
    float3 _2107;
    [branch]
    if ((clamp(_773 + _786, 0.0f, 1.0f) - _56_m20) > 0.00999999977648258209228515625f)
    {
        float _1450;
        bool _1451;
        bool _1320 = (step(_773, 0.00999999977648258209228515625f) * step(0.00999999977648258209228515625f, _786)) != 0.0f;
        bool3 _1321 = _563.xxx;
        float3 _1323 = _11.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1327 = float3(_1321.x ? _1323.x : _11.x, _1321.y ? _1323.y : _11.y, _1321.z ? _1323.z : _11.z) * _20_m92.z;
        float3 _1337 = float3(0.0f, -1.0f, 0.0f) + (_623 * _623.y);
        float3 _1345 = ((_10.xyz * dot(_1337, _621)) + ((cross(_9, _10.xyz) * _10.w) * dot(_1337, _622))) + (_9 * dot(_1337, _623));
        float3 _1347 = _1345.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1348 = float3(_1321.x ? _1347.x : _1345.x, _1321.y ? _1347.y : _1345.y, _1321.z ? _1347.z : _1345.z);
        bool _1349 = !_1320;
        bool2 _1350 = _1349.xx;
        float2 _1352 = (1.0f - _786).xx;
        float2 _1353 = float2(_1350.x ? float2(3.0f, 4.340000152587890625f).x : _1352.x, _1350.y ? float2(3.0f, 4.340000152587890625f).y : _1352.y);
        float _1356 = 1.0f - ((_1320 ? _786 : _773) * 0.64999997615814208984375f);
        float3 _1364 = frac(floor(((_3.xx * _20_m92.z) * 32.0f) * 1.5f).xyx * 0.103100001811981201171875f);
        float3 _1369 = _1364 + dot(_1364, _1364.yzx + 33.3300018310546875f.xxx).xxx;
        float _1386 = lerp(0.60000002384185791015625f, 1.0f, clamp((1.2000000476837158203125f * frac((_1327.y * (-3.0f)) + frac((_1369.x + _1369.y) * _1369.z))) + clamp(_1327.z * 10.0f, 0.0f, 1.0f), 0.0f, 1.0f));
        float _1387 = 1.0f - _787;
        float _1389 = _1387 + (0.800000011920928955078125f * _787);
        float _1392 = _1349 ? _20_m10.x : 1.0f;
        float _1394 = _1392 * _1353.x;
        float _1396 = _1392 * _1353.y;
        float3 _1397 = _1327 * 32.0f;
        float3 _1398 = _1327 * 48.345600128173828125f;
        float3 _1402 = pow(max(abs(float3(_1321.x ? _9.xzy.x : _9.x, _1321.y ? _9.xzy.y : _9.y, _1321.z ? _9.xzy.z : _9.z)) - 0.20000000298023223876953125f.xxx, 0.0f.xxx), 10.0f.xxx);
        float3 _1406 = _1402 / max(dot(_1402, 1.0f.xxx), 6.103515625e-05f).xxx;
        float2 _1408 = _1348.xz;
        float _1409 = _1406.y;
        float2 _1410 = _1397.xz * 1.0f;
        float2 _1411 = floor(_1410);
        float2 _1414 = frac(_1411 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1418 = _1414 + dot(_1414, _1414 + 34.345001220703125f.xx).xx;
        float _1419 = _1418.x;
        float _1420 = _1418.y;
        float2 _1424 = frac(float2(_1419 * _1420, _1419 + _1420));
        float2 _1427 = frac((_1411 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1431 = _1427 + dot(_1427, _1427 + 34.345001220703125f.xx).xx;
        float _1432 = _1431.x;
        float _1433 = _1431.y;
        float2 _1437 = frac(float2(_1432 * _1433, _1432 + _1433));
        float _1443 = _1424.x;
        float _1446 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1443)) * _1386;
        float2 _1447 = ((_1410 - _1411) + ((((_1437 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1464;
        do
        {
            _1450 = dot(_1408, _1408);
            _1451 = _1450 <= 9.9999997473787516355514526367188e-06f;
            if (_1451)
            {
                _1464 = _1447;
                break;
            }
            float2 _1455 = _1408 * rsqrt(_1450);
            _1464 = float2(dot(_1447, float2(-_1455.y, _1455.x)), -dot(_1447, _1455));
            break;
        } while(false);
        float _1547;
        bool _1548;
        float2 _1471 = float2(_1464.x * 1.25f, _1464.y * ((_1464.y < 0.0f) ? 1.25f : 0.75f));
        float _1472 = length(_1471);
        float _1474 = _1394 + _1443;
        float _1478 = _1349 ? frac(_1474) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1474, 0.0f, 1.0f));
        float _1490 = _1424.y;
        float _1493 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1478) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1478)) * step(0.001000000047497451305389404296875f, smoothstep(_1446, 0.0f, _1472))) * step(_1356, _1490 - 0.100000001490116119384765625f);
        float _1496 = _1493 * _1409;
        float2 _1505 = _1348.xy;
        float _1506 = _1406.z;
        float2 _1507 = _1397.xy * 1.0f;
        float2 _1508 = floor(_1507);
        float2 _1511 = frac(_1508 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1515 = _1511 + dot(_1511, _1511 + 34.345001220703125f.xx).xx;
        float _1516 = _1515.x;
        float _1517 = _1515.y;
        float2 _1521 = frac(float2(_1516 * _1517, _1516 + _1517));
        float2 _1524 = frac((_1508 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1528 = _1524 + dot(_1524, _1524 + 34.345001220703125f.xx).xx;
        float _1529 = _1528.x;
        float _1530 = _1528.y;
        float2 _1534 = frac(float2(_1529 * _1530, _1529 + _1530));
        float _1540 = _1521.x;
        float _1543 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1540)) * _1386;
        float2 _1544 = ((_1507 - _1508) + ((((_1534 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1561;
        do
        {
            _1547 = dot(_1505, _1505);
            _1548 = _1547 <= 9.9999997473787516355514526367188e-06f;
            if (_1548)
            {
                _1561 = _1544;
                break;
            }
            float2 _1552 = _1505 * rsqrt(_1547);
            _1561 = float2(dot(_1544, float2(-_1552.y, _1552.x)), -dot(_1544, _1552));
            break;
        } while(false);
        float _1644;
        bool _1645;
        float2 _1568 = float2(_1561.x * 1.25f, _1561.y * ((_1561.y < 0.0f) ? 1.25f : 0.75f));
        float _1569 = length(_1568);
        float _1571 = _1394 + _1540;
        float _1575 = _1349 ? frac(_1571) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1571, 0.0f, 1.0f));
        float _1587 = _1521.y;
        float _1590 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1575) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1575)) * step(0.001000000047497451305389404296875f, smoothstep(_1543, 0.0f, _1569))) * step(_1356, _1587 - 0.100000001490116119384765625f);
        float _1593 = _1590 * _1506;
        float2 _1602 = _1348.zy;
        float _1603 = _1406.x;
        float2 _1604 = _1397.zy * 1.0f;
        float2 _1605 = floor(_1604);
        float2 _1608 = frac(_1605 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1612 = _1608 + dot(_1608, _1608 + 34.345001220703125f.xx).xx;
        float _1613 = _1612.x;
        float _1614 = _1612.y;
        float2 _1618 = frac(float2(_1613 * _1614, _1613 + _1614));
        float2 _1621 = frac((_1605 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1625 = _1621 + dot(_1621, _1621 + 34.345001220703125f.xx).xx;
        float _1626 = _1625.x;
        float _1627 = _1625.y;
        float2 _1631 = frac(float2(_1626 * _1627, _1626 + _1627));
        float _1637 = _1618.x;
        float _1640 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1637)) * _1386;
        float2 _1641 = ((_1604 - _1605) + ((((_1631 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1658;
        do
        {
            _1644 = dot(_1602, _1602);
            _1645 = _1644 <= 9.9999997473787516355514526367188e-06f;
            if (_1645)
            {
                _1658 = _1641;
                break;
            }
            float2 _1649 = _1602 * rsqrt(_1644);
            _1658 = float2(dot(_1641, float2(-_1649.y, _1649.x)), -dot(_1641, _1649));
            break;
        } while(false);
        float2 _1665 = float2(_1658.x * 1.25f, _1658.y * ((_1658.y < 0.0f) ? 1.25f : 0.75f));
        float _1666 = length(_1665);
        float _1668 = _1394 + _1637;
        float _1672 = _1349 ? frac(_1668) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1668, 0.0f, 1.0f));
        float _1684 = _1618.y;
        float _1687 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1672) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1672)) * step(0.001000000047497451305389404296875f, smoothstep(_1640, 0.0f, _1666))) * step(_1356, _1684 - 0.100000001490116119384765625f);
        float _1690 = _1687 * _1603;
        float2 _1699 = max(float2(_1446 * _1493, _1446 - _1472) * _1409, max(float2(_1543 * _1590, _1543 - _1569) * _1506, float2(_1640 * _1687, _1640 - _1666) * _1603));
        float2 _1704 = (float4(((clamp(_1471 / _1446.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1437.x)) * _1493) * _1409, _1496, _1490).xy + float4(((clamp(_1568 / _1543.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1534.x)) * _1590) * _1506, _1593, _1587).xy) + float4(((clamp(_1665 / _1640.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1631.x)) * _1687) * _1603, _1690, _1684).xy;
        float _1706 = max(_1690, max(_1496, _1593));
        float4 _1709 = float4(_1704, _1706, 0.0f);
        float2 _1711 = _1398.xz * 1.0f;
        float2 _1712 = floor(_1711);
        float2 _1715 = frac(_1712 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1719 = _1715 + dot(_1715, _1715 + 34.345001220703125f.xx).xx;
        float _1720 = _1719.x;
        float _1721 = _1719.y;
        float2 _1725 = frac(float2(_1720 * _1721, _1720 + _1721));
        float2 _1728 = frac((_1712 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1732 = _1728 + dot(_1728, _1728 + 34.345001220703125f.xx).xx;
        float _1733 = _1732.x;
        float _1734 = _1732.y;
        float2 _1738 = frac(float2(_1733 * _1734, _1733 + _1734));
        float _1744 = _1725.x;
        float _1747 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1744)) * _1386;
        float2 _1748 = ((_1711 - _1712) + ((((_1738 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1763;
        do
        {
            if (_1451)
            {
                _1763 = _1748;
                break;
            }
            float2 _1754 = _1408 * rsqrt(_1450);
            _1763 = float2(dot(_1748, float2(-_1754.y, _1754.x)), -dot(_1748, _1754));
            break;
        } while(false);
        float2 _1770 = float2(_1763.x * 1.25f, _1763.y * ((_1763.y < 0.0f) ? 1.25f : 0.75f));
        float _1771 = length(_1770);
        float _1773 = _1396 + _1744;
        float _1777 = _1349 ? frac(_1773) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1773, 0.0f, 1.0f));
        float _1789 = _1725.y;
        float _1792 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1777) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1777)) * step(0.001000000047497451305389404296875f, smoothstep(_1747, 0.0f, _1771))) * step(_1356, _1789 - 0.100000001490116119384765625f);
        float _1795 = _1792 * _1409;
        float2 _1804 = _1398.xy * 1.0f;
        float2 _1805 = floor(_1804);
        float2 _1808 = frac(_1805 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1812 = _1808 + dot(_1808, _1808 + 34.345001220703125f.xx).xx;
        float _1813 = _1812.x;
        float _1814 = _1812.y;
        float2 _1818 = frac(float2(_1813 * _1814, _1813 + _1814));
        float2 _1821 = frac((_1805 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1825 = _1821 + dot(_1821, _1821 + 34.345001220703125f.xx).xx;
        float _1826 = _1825.x;
        float _1827 = _1825.y;
        float2 _1831 = frac(float2(_1826 * _1827, _1826 + _1827));
        float _1837 = _1818.x;
        float _1840 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1837)) * _1386;
        float2 _1841 = ((_1804 - _1805) + ((((_1831 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1856;
        do
        {
            if (_1548)
            {
                _1856 = _1841;
                break;
            }
            float2 _1847 = _1505 * rsqrt(_1547);
            _1856 = float2(dot(_1841, float2(-_1847.y, _1847.x)), -dot(_1841, _1847));
            break;
        } while(false);
        float2 _1863 = float2(_1856.x * 1.25f, _1856.y * ((_1856.y < 0.0f) ? 1.25f : 0.75f));
        float _1864 = length(_1863);
        float _1866 = _1396 + _1837;
        float _1870 = _1349 ? frac(_1866) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1866, 0.0f, 1.0f));
        float _1882 = _1818.y;
        float _1885 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1870) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1870)) * step(0.001000000047497451305389404296875f, smoothstep(_1840, 0.0f, _1864))) * step(_1356, _1882 - 0.100000001490116119384765625f);
        float _1888 = _1885 * _1506;
        float2 _1897 = _1398.zy * 1.0f;
        float2 _1898 = floor(_1897);
        float2 _1901 = frac(_1898 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1905 = _1901 + dot(_1901, _1901 + 34.345001220703125f.xx).xx;
        float _1906 = _1905.x;
        float _1907 = _1905.y;
        float2 _1911 = frac(float2(_1906 * _1907, _1906 + _1907));
        float2 _1914 = frac((_1898 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1918 = _1914 + dot(_1914, _1914 + 34.345001220703125f.xx).xx;
        float _1919 = _1918.x;
        float _1920 = _1918.y;
        float2 _1924 = frac(float2(_1919 * _1920, _1919 + _1920));
        float _1930 = _1911.x;
        float _1933 = (0.25f * lerp(0.60000002384185791015625f, 1.0f, _1930)) * _1386;
        float2 _1934 = ((_1897 - _1898) + ((((_1924 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float2 _1949;
        do
        {
            if (_1645)
            {
                _1949 = _1934;
                break;
            }
            float2 _1940 = _1602 * rsqrt(_1644);
            _1949 = float2(dot(_1934, float2(-_1940.y, _1940.x)), -dot(_1934, _1940));
            break;
        } while(false);
        float2 _1956 = float2(_1949.x * 1.25f, _1949.y * ((_1949.y < 0.0f) ? 1.25f : 0.75f));
        float _1957 = length(_1956);
        float _1959 = _1396 + _1930;
        float _1963 = _1349 ? frac(_1959) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1959, 0.0f, 1.0f));
        float _1975 = _1911.y;
        float _1978 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1963) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1963)) * step(0.001000000047497451305389404296875f, smoothstep(_1933, 0.0f, _1957))) * step(_1356, _1975 - 0.100000001490116119384765625f);
        float _1981 = _1978 * _1603;
        float2 _1995 = (float4(((clamp(_1770 / _1747.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1738.x)) * _1792) * _1409, _1795, _1789).xy + float4(((clamp(_1863 / _1840.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1831.x)) * _1885) * _1506, _1888, _1882).xy) + float4(((clamp(_1956 / _1933.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1924.x)) * _1978) * _1603, _1981, _1975).xy;
        float4 _2000 = float4(_1995, max(_1981, max(_1795, _1888)), 0.0f);
        float _2002 = step(_1699.x, 0.00999999977648258209228515625f);
        float2 _2015 = max(_1699, (max(float2(_1747 * _1792, _1747 - _1771) * _1409, max(float2(_1840 * _1885, _1840 - _1864) * _1506, float2(_1933 * _1978, _1933 - _1957) * _1603)) * float2(0.661900997161865234375f, 1.0f)) * _2002);
        float _2020 = clamp(dot(_554, _706), 0.0f, 1.0f);
        float _2029 = max(_1709.zw * step(0.00999999977648258209228515625f, _1706), _2000.zw * _2002).x * (_2020 * lerp(0.4000000059604644775390625f, 1.0f, smoothstep(0.0f, 4.0f, abs(_18_m2[1].y) / _555)));
        float2 _2030 = (_1709.xy + (_2000.xy * _2002)).xy;
        float3 _2041 = normalize(float3(_2030 * (2.5f * _2020), max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_2030, _2030), 0.0f, 1.0f)))));
        float3 _2042 = float3(_2041.x, _2041.y, 0.0f.xxx.z);
        float2 _2043 = _2041.xy;
        _2042.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_2043, _2043), 0.0f, 1.0f)));
        float3 _2050 = normalize(_2042);
        float3 _2051 = cross(_706, float3(0.0f, 1.0f, 0.0f));
        bool3 _2054 = (dot(_2051, _2051) > 6.103515625e-05f).xxx;
        float3 _2055 = normalize(_2051);
        float3 _2056 = float3(_2054.x ? _2055.x : float3(1.0f, 0.0f, 0.0f).x, _2054.y ? _2055.y : float3(1.0f, 0.0f, 0.0f).y, _2054.z ? _2055.z : float3(1.0f, 0.0f, 0.0f).z);
        float _2060 = _2050.y;
        float _2067 = _2015.x * 4.0f;
        float _2077 = clamp(dot(_2050, normalize(float3(0.0f, -1.0f, 0.75f))), 0.0f, 1.0f);
        float _2083 = (0.60000002384185791015625f * _2029) * _2067;
        float _2086 = (1.0f - _2083) + (clamp(clamp(clamp(_2015.y * 17.54000091552734375f, 0.0f, 1.0f), 0.0f, 1.0f) + clamp(1.60000002384185791015625f * _2060, 0.0f, 1.0f), 0.0f, 1.0f) * _2083);
        float _2089 = smoothstep(0.60000002384185791015625f, 1.0f, _2086);
        float _2092 = _2029 * _2067;
        _2100 = normalize(((_2056 * _2050.x) + (cross(_2056, _706) * _2060)) + (_706 * _2050.z));
        _2101 = _1387 + (2.0f * _787);
        _2102 = _2092;
        _2103 = ((lerp(0.0500000007450580596923828125f, 1.7999999523162841796875f, (_2077 * _2077) * _2077) * _2067) * _2089) * _2029;
        _2104 = lerp(1.0f, 0.800000011920928955078125f * lerp(0.5f, 1.0f, _2089), _2029);
        _2105 = _2092;
        _2106 = (_684 * _2086) * _1389;
        _2107 = (_593 * _2086) * _1389;
    }
    else
    {
        _2100 = _706;
        _2101 = 1.0f;
        _2102 = 0.0f;
        _2103 = 0.0f;
        _2104 = 1.0f;
        _2105 = 0.0f;
        _2106 = _684;
        _2107 = _593;
    }
    float3 _2222;
    float3 _2223;
    float3 _2224;
    float _2225;
    [branch]
    if ((_776 - _56_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _2112 = _563.xxx;
        float3 _2114 = _11.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _2115 = float3(_2112.x ? _2114.x : _11.x, _2112.y ? _2114.y : _11.y, _2112.z ? _2114.z : _11.z);
        float3 _2118 = _2115 * _20_m92.z;
        float3 _2120 = float3(_2112.x ? _9.xzy.x : _9.x, _2112.y ? _9.xzy.y : _9.y, _2112.z ? _9.xzy.z : _9.z);
        float3 _2122 = abs(_2120) - 0.20000000298023223876953125f.xxx;
        float3 _2125 = max((_2122 * _2122) * _2122, 6.103515625e-05f.xxx);
        float3 _2128 = _2125 / dot(_2125, 1.0f.xxx).xxx;
        float4 _2151 = ((_60.SampleBias(_26, _2118.xz, _20_m16) * _2128.y) + (_60.SampleBias(_26, _2118.xy, _20_m16) * _2128.z)) + (_60.SampleBias(_26, _2118.zy, _20_m16) * _2128.x);
        float _2159 = clamp(_776 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _2115.y) * clamp(_776 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _2165 = _2159 * (2.0f - _2159);
        float _2172 = smoothstep(2.0f - _2165, 2.349999904632568359375f - _2165, ((_2120.y * 0.4000000059604644775390625f) + 0.60000002384185791015625f) + _2151.z) * ((_600 * _600) * float(gl_FrontFacing));
        float3 _2174 = _2172.xxx;
        float2 _2180 = (_2151.xy * 2.0f) - 1.0f.xx;
        float3 _2181 = float3(_2180.x, _2180.y, _514.z);
        float2 _2182 = _2180.xy;
        _2181.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_2182, _2182), 0.0f, 1.0f)));
        float2 _2190 = _2181.xy * 2.0f;
        float3 _2192 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_2190.x, _2190.y, _2181.z), _2174);
        float3 _2196 = _2192 * rsqrt(max(6.103515625e-05f, dot(_2192, _2192)));
        float _2197 = _706.y;
        float _2200 = step(0.00999999977648258209228515625f, 1.0f - (_2197 * _2197));
        float _2204 = lerp(_706.z, _2197, _2200);
        float3 _2211 = (float3(0.0f, _2200, 1.0f - _2200) - (_706 * _2204)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_2204 * _2204)));
        _2222 = ((cross(_2211, _706) * _2196.x) + (_2211 * _2196.y)) + (_706 * _2196.z);
        _2223 = lerp(_2106 * 1.0f, 0.3079999983310699462890625f.xxx, _2174);
        _2224 = lerp(_2107 * 1.0f, 0.87999999523162841796875f.xxx, _2174);
        _2225 = lerp(0.0f, 0.0f, _2172);
    }
    else
    {
        _2222 = _706;
        _2223 = _2106;
        _2224 = _2107;
        _2225 = 0.0f;
    }
    float _2227 = 0.959999978542327880859375f - (_2225 * 0.959999978542327880859375f);
    float3 _2228 = _2224 * _2227;
    float3 _2231 = lerp(0.039999999105930328369140625f.xxx * _599, _2224, _2225.xxx);
    float3 _2232 = _2223 * _2227;
    float2 _2245 = (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx) - (_8.xy / max(_8.z, 9.9999999392252902907785028219223e-09f).xx);
    _2245.y = -_2245.y;
    float2 _2258 = ((sqrt(sqrt(abs(_2245 * 0.5f))) * float2(int2(sign(_2245)))) * 0.5f) + 0.5f.xx;
    float4 _2261 = float4(_2258.x, _2258.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _2261.z = 1.0f;
    _2261.w = (_2105 > 0.100000001490116119384765625f) ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _2274 = lerp(-_34_m0.xyz, _20_m93.xyz, _20_m83.w.xxx);
    float3 _2278 = normalize(float3(_2274.x, 6.103515625e-05f, _2274.z));
    float3 _2288 = lerp(_34_m3.xyz, _20_m87.xyz, _20_m94.y.xxx);
    float3 _2294 = _2288 * lerp(_34_m3.w, _20_m87.w, _20_m94.w);
    float _2421;
    do
    {
        float _2303 = log2(float(asuint(_23_m0_Element0._m2.z))) - 8.0f;
        float _2420;
        if ((_2303 >= 0.0f) && (_2303 < _40_m18.z))
        {
            int _2311 = int(_2303);
            float _2317 = 1.0f - clamp(dot(_707, SourcePrimaryShadowDirection(_2311).xyz), 0.0f, 0.89999997615814208984375f);
            float4 _2334 = mul(SourcePrimaryShadowTransform(_2311), float4((_608 - (SourcePrimaryShadowDirection(_2311).xyz * (_2317 * SourcePrimaryShadowBias(_2311).x))) + (_707 * (_2317 * SourcePrimaryShadowBias(_2311).y)), 1.0f));
            float _2336 = max(_2334.z, 0.00999999977648258209228515625f);
            float4 _2337 = _2334;
            _2337.z = _2336;
            bool3 _2339 = bool3(_2337.xyz.x <= 0.0f.xxx.x, _2337.xyz.y <= 0.0f.xxx.y, _2337.xyz.z <= 0.0f.xxx.z);
            bool3 _2340 = bool3(_2337.xyz.x >= 1.0f.xxx.x, _2337.xyz.y >= 1.0f.xxx.y, _2337.xyz.z >= 1.0f.xxx.z);
            if (any(bool3(_2339.x || _2340.x, _2339.y || _2340.y, _2339.z || _2340.z)) || ((asuint(_2336) & 2147483647u) > 2139095040u))
            {
                _2421 = 1.0f;
                break;
            }
            float _2361 = 4.0f * _40_m17.x;
            float2 _2362 = (SourcePrimaryShadowRect(_2311).xy + (_2337.xy * SourcePrimaryShadowRect(_2311).zw)).xy;
            int2 _2364 = int2(_740 % uint2(4u, 4u));
            int _2368 = (_2364.x * 4) + _2364.y;
            float2x2 _2375 = float2x2(_488[_2368], float2(-_488[_2368].y, _488[_2368].x));
            float _2377;
            float _2380;
            _2377 = 0.0f;
            _2380 = 0.0f;
            for (uint _2382 = 0u; _2382 < 16u; )
            {
                float4 _2394 = _45.GatherRed(_25, _2362 + (mul(_487[_2382], _2375) * _2361)) - _2336.xxxx;
                float4 _2395 = step(0.0f.xxxx, _2394);
                _2377 += dot(_2394, _2395);
                _2380 += dot(_2395, 1.0f.xxxx);
                _2382++;
                continue;
            }
            float _2406 = (2.0f * clamp(_2380 * 0.015625f, 0.0f, 1.0f)) - 1.0f;
            float _2409 = float(int(sign(_2406)));
            float _2411 = 1.0f - (_2409 * _2406);
            _2420 = min(1.0f, 0.5f - (0.5f * ((1.0f - lerp((_2411 * _2411) * _2411, _2411, clamp((_2377 * (1.0f / _2380)) * (1.0f / _2336), 0.0f, 1.0f))) * _2409)));
        }
        else
        {
            _2420 = 1.0f;
        }
        _2421 = _2420;
        break;
    } while(false);
    float2 _2920;
    do
    {
        if (_40_m7.w >= 0.9900000095367431640625f)
        {
            _2920 = float2(_40_m7.z, 1.0f);
            break;
        }
        int _2434 = int(_40_m7.x);
        bool3 _2436 = (_2434 == 2).xxx;
        float3 _2441 = _608 - float3(_2436.x ? _40_m1_Element0.xyz.x : _18_m11.xyz.x, _2436.y ? _40_m1_Element0.xyz.y : _18_m11.xyz.y, _2436.z ? _40_m1_Element0.xyz.z : _18_m11.xyz.z);
        float _2452 = max(clamp((_40_m6.w - dot(_2441, _2441)) * _40_m6.z, 0.0f, 1.0f), _40_m8.x);
        float _2640;
        bool _2641;
        if (_2452 > 0.0f)
        {
            float _2638;
            bool _2639;
            if (_2434 > 0)
            {
                float3 _2459 = _608 - _40_m1_Element0.xyz;
                float3 _2463 = _608 - _40_m1_Element1.xyz;
                float3 _2467 = _608 - _40_m1_Element2.xyz;
                float3 _2471 = _608 - _40_m1_Element3.xyz;
                float4 _2476 = float4(dot(_2459, _2459), dot(_2463, _2463), dot(_2467, _2467), dot(_2471, _2471));
                float4 _2485 = float4(_40_m1_Element0.w, _40_m1_Element1.w, _40_m1_Element2.w, _40_m1_Element3.w);
                float4 _2487 = float4(bool4(_2476.x < _2485.x, _2476.y < _2485.y, _2476.z < _2485.z, _2476.w < _2485.w));
                float3 _2491 = clamp(_2487.yzw - _2487.xyz, 0.0f.xxx, 1.0f.xxx);
                float _2498 = max(clamp(4.0f - dot(float4(_2487.x, _2491.x, _2491.y, _2491.z), float4(4.0f, 3.0f, 2.0f, 1.0f)), 0.0f, 3.0f), _40_m6.y);
                float4 _2505 = mul(_40_m0[uint(_2498)], float4(_608.x, _782, _608.z, 1.0f));
                float _2508 = _2505.z;
                float4 _2509 = float4(_2505.xy, _2508, _2498);
                float3 _2510 = _2509.xyz;
                bool3 _2511 = bool3(_2510.x <= 0.0f.xxx.x, _2510.y <= 0.0f.xxx.y, _2510.z <= 0.0f.xxx.z);
                bool3 _2512 = bool3(_2510.x >= 1.0f.xxx.x, _2510.y >= 1.0f.xxx.y, _2510.z >= 1.0f.xxx.z);
                bool _2518 = any(bool3(_2511.x || _2512.x, _2511.y || _2512.y, _2511.z || _2512.z)) || ((asuint(_2508) & 2147483647u) > 2139095040u);
                int _2519 = int(_2498);
                float2 _2536 = float4(_40_m3[_2519].xy + (_2509.xy * _40_m3[_2519].zw), _2508, _2498).xy * _40_m4.zw;
                float2 _2538 = floor(_2536 + 0.5f.xx);
                float2 _2539 = _2536 - _2538;
                float _2540 = _2539.x;
                float _2541 = _2540 + 0.5f;
                float _2543 = (_2541 * _2541) * 0.5f;
                float _2546 = min(_2540, 0.0f);
                float _2550 = max(_2540, 0.0f);
                float4 _2554 = float4(_2543 - _2540, (1.0f - _2540) - (_2546 * _2546), (_2540 + 1.0f) - (_2550 * _2550), _2543) * 0.44444000720977783203125f;
                float _2555 = _2539.y;
                float _2556 = _2555 + 0.5f;
                float _2558 = (_2556 * _2556) * 0.5f;
                float _2561 = min(_2555, 0.0f);
                float _2565 = max(_2555, 0.0f);
                float4 _2569 = float4(_2558 - _2555, (1.0f - _2555) - (_2561 * _2561), (_2555 + 1.0f) - (_2565 * _2565), _2558) * 0.44444000720977783203125f;
                float2 _2571 = _2554.yw;
                float2 _2572 = _2554.xz + _2571;
                float2 _2574 = _2569.yw;
                float2 _2575 = _2569.xz + _2574;
                float2 _2581 = ((_2571 / _2572) + float2(-1.5f, 0.5f)) * _40_m4.xx;
                float2 _2583 = ((_2574 / _2575) + float2(-1.5f, 0.5f)) * _40_m4.yy;
                float2 _2585 = _2538 * _40_m4.xy;
                float _2586 = _2581.x;
                float _2587 = _2583.x;
                float _2590 = _2581.y;
                float _2593 = _2583.y;
                float _2598 = _2572.x;
                float _2599 = _2575.x;
                float _2601 = _2572.y;
                float _2603 = _2575.y;
                _2638 = _2518 ? 1.0f : (((((_2598 * _2599) * _41.SampleCmpLevelZero(_27, float3(_2585 + float2(_2586, _2587), _512).xy, _2508)) + ((_2601 * _2599) * _41.SampleCmpLevelZero(_27, float3(_2585 + float2(_2590, _2587), _512).xy, _2508))) + ((_2598 * _2603) * _41.SampleCmpLevelZero(_27, float3(_2585 + float2(_2586, _2593), _512).xy, _2508))) + ((_2601 * _2603) * _41.SampleCmpLevelZero(_27, float3(_2585 + float2(_2590, _2593), _512).xy, _2508)));
                _2639 = _2518;
            }
            else
            {
                _2638 = 1.0f;
                _2639 = false;
            }
            _2640 = _2638;
            _2641 = _2639;
        }
        else
        {
            _2640 = 1.0f;
            _2641 = false;
        }
        float _2838;
        float _2839;
        if ((_2452 < 1.0f) || (_40_m8.x > 0.5f))
        {
            float _2649 = 1.0f - clamp(dot(_707, _34_m0.xyz), 0.0f, 0.89999997615814208984375f);
            float4 _2666 = float4((_608 - (_34_m0.xyz * (_2649 * _40_m22.x))) + (_707 * (_2649 * _40_m22.y)), 1.0f);
            float4 _2667 = mul(_40_m21, _2666);
            float2 _2668 = _2667.xy;
            float _2836;
            if (all(bool2(_2668.x > 0.0f.xx.x, _2668.y > 0.0f.xx.y)) && all(bool2(_2668.x < 1.0f.xx.x, _2668.y < 1.0f.xx.y)))
            {
                uint _2687 = clamp(uint((floor(_2667.y * _40_m23.z) + _2667.x) * _40_m23.y), 0u, 127u);
                uint _2691 = asuint(_40_m25[_2687].x);
                float2 _2692 = spvUnpackHalf2x16(_2691);
                float _2693 = _2692.x;
                float _2835;
                if (_2693 >= 0.0f)
                {
                    float4x4 _2702 = _40_m20;
                    _2702[0].w = _40_m25[_2687].y;
                    _2702[1].w = _40_m25[_2687].z;
                    _2702[2].w = _40_m25[_2687].w;
                    float4 _2709 = mul(_2702, _2666);
                    float3 _2710 = _2709.xyz;
                    float _2834;
                    if (all(bool3(_2710.x > 0.0f.xxx.x, _2710.y > 0.0f.xxx.y, _2710.z > 0.0f.xxx.z)) && all(bool3(_2710.x < 1.0f.xxx.x, _2710.y < 1.0f.xxx.y, _2710.z < 1.0f.xxx.z)))
                    {
                        float2 _2722 = (_2709.xy * _40_m22.zw) + float2(_2693, spvUnpackHalf2x16(_2691 >> 16u).x);
                        float _2727 = _2709.z;
                        float2 _2733 = float4(_2722, _2727, 1.0f).xy * _40_m24.zw;
                        float2 _2735 = floor(_2733 + 0.5f.xx);
                        float2 _2736 = _2733 - _2735;
                        float _2737 = _2736.x;
                        float _2738 = _2737 + 0.5f;
                        float _2740 = (_2738 * _2738) * 0.5f;
                        float _2743 = min(_2737, 0.0f);
                        float _2747 = max(_2737, 0.0f);
                        float4 _2751 = float4(_2740 - _2737, (1.0f - _2737) - (_2743 * _2743), (_2737 + 1.0f) - (_2747 * _2747), _2740) * 0.44444000720977783203125f;
                        float _2752 = _2736.y;
                        float _2753 = _2752 + 0.5f;
                        float _2755 = (_2753 * _2753) * 0.5f;
                        float _2758 = min(_2752, 0.0f);
                        float _2762 = max(_2752, 0.0f);
                        float4 _2766 = float4(_2755 - _2752, (1.0f - _2752) - (_2758 * _2758), (_2752 + 1.0f) - (_2762 * _2762), _2755) * 0.44444000720977783203125f;
                        float2 _2768 = _2751.yw;
                        float2 _2769 = _2751.xz + _2768;
                        float2 _2771 = _2766.yw;
                        float2 _2772 = _2766.xz + _2771;
                        float2 _2778 = ((_2768 / _2769) + float2(-1.5f, 0.5f)) * _40_m24.xx;
                        float2 _2780 = ((_2771 / _2772) + float2(-1.5f, 0.5f)) * _40_m24.yy;
                        float2 _2782 = _2735 * _40_m24.xy;
                        float _2783 = _2778.x;
                        float _2784 = _2780.x;
                        float _2787 = _2778.y;
                        float _2790 = _2780.y;
                        _2834 = ((((_2769.x * _2772.x) * _47.SampleCmpLevelZero(_27, float3(_2782 + float2(_2783, _2784), _512).xy, _2727)) + ((_2769.y * _2772.x) * _47.SampleCmpLevelZero(_27, float3(_2782 + float2(_2787, _2784), _512).xy, _2727))) + ((_2769.x * _2772.y) * _47.SampleCmpLevelZero(_27, float3(_2782 + float2(_2783, _2790), _512).xy, _2727))) + ((_2769.y * _2772.y) * _47.SampleCmpLevelZero(_27, float3(_2782 + float2(_2787, _2790), _512).xy, _2727));
                    }
                    else
                    {
                        _2834 = 1.0f;
                    }
                    _2835 = _2834;
                }
                else
                {
                    _2835 = 1.0f;
                }
                _2836 = _2835;
            }
            else
            {
                _2836 = 1.0f;
            }
            _2838 = _2641 ? _2836 : _2640;
            _2839 = _2836;
        }
        else
        {
            _2838 = _2640;
            _2839 = 1.0f;
        }
        float _2842 = lerp(lerp(_2839, _2838, _2452), min(_2839, _2838), _40_m8.x);
        float _2915;
        if (_2842 > 0.001000000047497451305389404296875f)
        {
            float3 _2877 = _608 - _20_m65.xyz;
            float2 _2882 = (_2877 + (_20_m68.xyz * _2877.y)).xz * _20_m66.z;
            float2 _2883 = _20_m67.xy * _20_m77.w;
            float3 _2890 = _608 - _20_m69.xyz;
            float2 _2898 = _20_m69.w.xx;
            float4 _2905 = _46.SampleLevel(_26, lerp(_2882 * _20_m67.w, (_2890 + (_20_m68.xyz * _2890.y)).xz * _20_m70.x, _2898) + lerp(_2883, _20_m70.yz * _20_m77.w, _2898), 0.0f);
            _2915 = _2842 * lerp(1.0f, lerp(_46.SampleLevel(_26, _2882 + _2883, 0.0f).x, lerp(_2905.x, _2905.y, _20_m69.w), smoothstep(_20_m66.x, _20_m66.y, length(_2877.xz))), _20_m67.z);
        }
        else
        {
            _2915 = _2842;
        }
        _2920 = float2(lerp(_2915, _40_m7.z, _40_m7.w), _2915);
        break;
    } while(false);
    float _2924 = lerp(1.0f, _2421, _40_m6.x);
    float _2928 = lerp(lerp(1.0f, _2920.x, _40_m6.x), 1.0f, _20_m83.z);
    float _2929 = dot(_2222, _2274);
    float3 _2936 = _2232 * _20_m82.z;
    float3 _2937 = _2936 * 0.64999997615814208984375f;
    float _2941 = dot(_2228, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2954 = clamp(-dot(_2278.xz, normalize(_750.xz)), 0.0f, 1.0f);
    float _2958 = 1.0f - _20_m94.x;
    float4 _2972 = _58.SampleLevel(_25, float2((clamp(lerp(_2929, ((-_2929) * ((_2929 * 0.5f) - 1.0f)) + 0.5f, (_2954 * smoothstep(0.25f, 0.75f, 1.0f - abs(_750.y))) * _2958) + (_20_m93.w * _20_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2973 = _2972.w;
    float _2975 = _2972.x;
    float _2976 = _2972.y;
    float _2977 = _2972.z;
    float _2982 = max(max(_2975, _2976), _2977) - min(min(_2975, _2976), _2977);
    float4 _2990 = _58.SampleLevel(_25, float2((dot(_2222, _750) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2991 = _2990.w;
    float _2992 = _600 * _2924;
    float _2999 = min(min(_2924, _600), _2973);
    float _3000 = _2991 * _2992;
    float3 _3004 = ((clamp(dot(_706, _20_m88.xyz) + _20_m89.x, 0.0f, 1.0f) * _20_m89.y) + _20_m89.z).xxx * lerp(_1292, 1.0f.xxx, (_20_m83.y * _2999).xxx);
    float3 _3006 = _2999.xxx;
    float3 _3029 = _2928.xxx;
    float3 _3030 = lerp((_3004 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1293), 1.5f), clamp(_1293, 1.25f, 1.75f), _20_m83.x)) * _20_m82.w, (lerp(dot(_2294, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2294, _3006) + ((_3004 * clamp(_1293, 0.0f, 1.5f)) * ((1.0f - _20_m94.y).xxx + (_2288 * _20_m94.y)))) * _20_m82.y, _3029);
    float3 _3031 = lerp(lerp(lerp(dot(_2937, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2937, 1.2000000476837158203125f.xxx), _2936, clamp((_2992 * _2991) + _2973, 0.0f, 1.0f).xxx), _2228, _3006);
    float3 _3037 = _3031 * ((1.0f - _2982).xxx + (_2972.xyz * _2982));
    float3 _3046 = lerp(lerp(_2936, lerp(_2941.xxx, _2228, 1.2000000476837158203125f.xxx), _3000.xxx), _3037 * clamp(dot(_3031, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_3037, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _3029);
    float4 _3050 = float4(_3046, _2928);
    float _3052 = lerp(_3000, _2999, _2928);
    float3 _3058 = (_3030 * (((_3052 * 0.5f) + 0.5f) * lerp(_20_m82.z, 1.0f, _3052))) * 1.0f;
    float _3061 = lerp(0.5f, _2274.y, _2928);
    float3 _3064 = mul(_714, float3(_729.x, _3061, _729.z));
    float3 _3066 = _2274 * _2928;
    float3 _3072 = normalize(_727 + (_662 * ((_56_m34 * 2.0f) - 1.0f)));
    float3 _3073 = normalize(_3066 + (float3(_3064.x, _3064.y, _3064.z) * 2.0f)) + _554;
    float3 _3077 = _3073 * rsqrt(max(6.103515625e-05f, dot(_3073, _3073)));
    float _3078 = dot(_3072, _3077);
    float3 _3086 = clamp(pow(max(sqrt(1.0f - (_3078 * _3078)), 9.9999997473787516355514526367188e-05f), 200.0f).xxx * _599, 0.0f.xxx, 1.0f.xxx);
    float _3089 = _738 * _738;
    float3 _3099 = (_3086 * _59.SampleLevel(_25, float2(_3086.x, float(_3078 > 0.0f) * _3089), 0.0f).xyz) * _738;
    float _3104 = max(max(_3099.x, _3099.y), _3099.z);
    float _3120 = dot(normalize(_727 + (_662 * ((_56_m35 * 2.0f) - 1.0f))), _3077);
    float _3160 = dot(normalize(_727 + (_662 * ((2.0f * _56_m44) - 1.0f))), _3077);
    float _3174 = lerp(1.0f, lerp(1.0f, lerp(lerp(1.0f - _56_m46, 1.0f, lerp(ceil(clamp(frac(_3.x * _56_m43) - 0.5f, 0.0f, 1.0f)), 1.0f - _694.x, _56_m48)), 1.0f, _3104), clamp(pow(max(sqrt(1.0f - (_3160 * _3160)), 9.9999997473787516355514526367188e-05f), float(int(200.0f * max(1.0f - _56_m45, 0.0f)))), 0.0f, 1.0f)), _599);
    float3 _3178 = ((((((_3099 * _2231) * _56_m36) * 5.0f) * _2101) + lerp(((pow(max(sqrt(1.0f - (_3120 * _3120)), 9.9999997473787516355514526367188e-05f), float(int(200.0f * max(1.0f - _56_m38, 0.0f)))).xxx * _738) * (_56_m42.xyz * _597.w)) * _2101, 0.0f.xxx, _3104.xxx)) * _3058) * _20_m95.w;
    float3 _3182 = (_3030 * _3046) * _3174;
    float3 _3186 = lerp(dot(_3182, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _3182, lerp(_56_m47, 1.0f, _3174).xxx);
    float3 _3192 = float3(_750.x, _3061, _750.z);
    float3 _3202 = normalize((_3066 + ((_3192 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_3192, _3192)))) * 2.0f)) + (_554 * (2.0f + _2928)));
    float3 _3207 = normalize(float3(-_2100.z, 0.001000000047497451305389404296875f, _2100.x));
    float _3229 = (1.0f - _56_m6) + (_604 * _56_m6);
    float3 _3231 = (_3186 * _3229) + ((_3178 * _2104) + (((_3186 + _3178) * _2103) + (((((smoothstep(0.1500000059604644775390625f, 0.100000001490116119384765625f, abs(dot(_3202, _3207))) * smoothstep(0.070000000298023223876953125f, 0.0199999995529651641845703125f, abs(dot(_3202, cross(_2100, _3207))))) * max(0.0f, dot(_2100, _3202))) * 2.0f) * _2102).xxx * _3058)));
    float _3232 = dot(_3231, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _3235 = clamp(_3232 - 0.5f, 0.0f, 0.5f);
    float3 _3271 = normalize(cross(_750, lerp(float3(_20_m91.xy, 0.0f), (float3(_18_m0[0].x, _18_m0[0].y, _18_m0[0].z) * _20_m91.x) + (float3(_18_m0[1].x, _18_m0[1].y, _18_m0[1].z) * _20_m91.y), _20_m97.w.xxx)));
    float _3277 = dot(_554, _2222);
    float _3279 = 1.0f - abs(_3277);
    float _3301 = dot(_2278, _2222);
    float _3313 = 1.0f - _2928;
    float3 _3340 = lerp(_3232.xxx, _3231, ((_3235 * _3235) + 1.0f).xxx) + (((((_20_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _20_m91.w), lerp(0.89999997615814208984375f, 0.5f, _20_m91.w), _3279)) * _20_m90.w) * min(min(clamp(dot(_615, _3271) + 1.0f, 0.0f, 1.0f), _600), _2924)) * (lerp(0.25f.xxx, _2228, _20_m91.z.xxx) * clamp(dot(_3271, _2222), 0.0f, 1.0f))) + ((((((lerp(_1291 * (1.0f / max(max(max(_1291.x, _1291.y), _1291.z) * 0.5f, 1.0f)), _2294, _3029) * clamp(lerp(dot(_1290.xyz, _2222) * _1290.w, ((-_3301) * ((_3301 * 0.5f) - 1.0f)) + 0.5f, _2928), 0.0f, 1.0f)) * ((_3313 + (_2954 * _2928)) * _2958)) * smoothstep(0.60000002384185791015625f, 0.800000011920928955078125f, _3279)) * min(_600, _2924)) * (_3313 + (smoothstep(0.100000001490116119384765625f, 0.039999999105930328369140625f, _2941) * _2928))) * max(0.1500000059604644775390625f.xxx, _2228)));
    float2 _3341 = float2(_740);
    float2 _3343 = floor(_3341 * 0.03125f);
    int _3351 = int((_3343.x + (_3343.y * _36_m9)) * 8.0f);
    float _3358 = floor(_535 - (_20_m3.y * _36_m15));
    float _3362 = clamp(_3358, 0.0f, _36_m11 - 1.0f);
    int _3364 = int(_3362 * 8.0f);
    float3 _3366;
    _3366 = _3340;
    float3 _3367;
    [loop]
    for (int _3369 = 0; _3369 < int(SourceLightWordCount()); _3366 = _3367, _3369++)
    {
        uint _3390 = SourceLightMask(uint(_3369));
        uint _3391 = uint(_3369);
        _3367 = _3366;
        uint _3396;
        float3 _3393;
        [loop]
        for (uint _3395 = _3390; _3395 != 0u; _3367 = _3393, _3395 = _3396)
        {
            uint _3400 = firstbitlow(_3395);
            _3396 = _3395 ^ (1u << (_3400 & 31u));
            int _3406 = int((32u * _3391) + _3400) * 8;
            int _3409 = _3406 + 1;
            int _3412 = _3406 + 2;
            int _3415 = _3406 + 3;
            int _3418 = _3406 + 4;
            int _3421 = _3406 + 5;
            int _3424 = _3406 + 6;
            int _3427 = _3406 + 7;
            uint _3431 = uint(SourceLightRecord(_3421).w);
            float _3506;
            if ((_3431 & 1u) == 1u)
            {
                uint _3437 = asuint(SourceLightRecord(_3421).x);
                uint _3444 = asuint(SourceLightRecord(_3421).y);
                uint _3451 = asuint(SourceLightRecord(_3421).z);
                uint _3458 = asuint(SourceLightRecord(_3424).x);
                uint _3465 = asuint(SourceLightRecord(_3424).y);
                uint _3472 = asuint(SourceLightRecord(_3424).z);
                float3 _3491 = abs(mul(float4(_608 - SourceLightRecord(_3409).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_3437).x, spvUnpackHalf2x16(_3451).x, spvUnpackHalf2x16(_3465).x, 0.0f), float4(spvUnpackHalf2x16(_3437 >> 16u).x, spvUnpackHalf2x16(_3451 >> 16u).x, spvUnpackHalf2x16(_3465 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_3444).x, spvUnpackHalf2x16(_3458).x, spvUnpackHalf2x16(_3472).x, 0.0f), float4(spvUnpackHalf2x16(_3444 >> 16u).x, spvUnpackHalf2x16(_3458 >> 16u).x, spvUnpackHalf2x16(_3472 >> 16u).x, 0.0f))).xyz);
                float _3498 = SourceLightRecord(_3427).x * 0.5f;
                float _3504 = 1.0f - clamp((max(max(_3491.x, _3491.y), _3491.z) - (_3498 + 0.5f)) / (0.5f - _3498), 0.0f, 1.0f);
                _3506 = _3504 * _3504;
            }
            else
            {
                _3506 = 1.0f;
            }
            if (false || (_3506 < 0.001000000047497451305389404296875f))
            {
                _3393 = _3367;
                continue;
            }
            float3 _4290;
            do
            {
                uint _3514 = uint(SourceLightRecord(_3406).w);
                [branch]
                if (_3514 >= 4u)
                {
                    _4290 = _3367;
                    break;
                }
                float3 _4289;
                if (SourceLightRecord(_3406).w < 1.5f)
                {
                    float3 _4288;
                    do
                    {
                        uint _3525 = asuint(SourceLightRecord(_3415).w);
                        if ((_3525 == 16u) || ((SourceLightRecord(_3415).z + _20_m94.z) < 0.5f))
                        {
                            _4288 = _3367;
                            break;
                        }
                        bool _3536 = (_3514 & 1u) == 0u;
                        bool _3540 = (!_3536) && (SourceLightRecord(_3412).z > 0.0f);
                        bool _3541 = _3525 == 4u;
                        float _3542 = float(_3536);
                        float _3550 = (0.5f + (0.5f * SourceLightRecord(_3412).y)) - abs(SourceLightRecord(_3412).x);
                        float _3551 = SourceLightRecord(_3412).y - _3550;
                        float _3558 = abs(max((1.0f - abs(_3550)) - abs(_3551), 0.00048828125f));
                        float3 _3562 = normalize(float3(_3550, _3551, (SourceLightRecord(_3412).x >= 0.0f) ? _3558 : (-_3558)));
                        float _3568 = lerp(SourceLightRecord(_3424).w, max(2.0f * SourceLightRecord(_3418).y, 0.100000001490116119384765625f), float(_3541));
                        float3 _3573 = SourceLightRecord(_3409).xyz - _608;
                        float3 _3574 = -_3562;
                        float3 _3579 = lerp(_3573, _3574 * dot(_3573, _3574), (float(_3541 && (SourceLightRecord(_3418).z > 0.5f)) * _3542).xxx);
                        float _3580 = dot(_3579, _3579);
                        float _3581 = rsqrt(_3580);
                        float3 _3582 = _3579 * _3581;
                        float3 _3615;
                        float _3616;
                        if (_3540)
                        {
                            float3 _3586 = (_3562 * SourceLightRecord(_3412).z) * 0.5f;
                            float3 _3587 = _3579 - _3586;
                            float3 _3588 = _3579 + _3586;
                            float _3589 = length(_3587);
                            float _3590 = length(_3588);
                            float3 _3599 = normalize(cross(cross(_3562, _3582), _3562));
                            _3615 = _3599;
                            _3616 = ((1.0f / ((((_3589 * _3590) + dot(_3587, _3588)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_3599, _3587) / _3589) + (dot(_3599, _3588) / _3590)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_3412).z * _3581, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _3615 = _3582;
                            _3616 = 1.0f;
                        }
                        float _3638;
                        if (_3568 < 0.0f)
                        {
                            float _3626 = _3580 * (SourceLightRecord(_3409).w * SourceLightRecord(_3409).w);
                            float _3629 = clamp(1.0f - (_3626 * _3626), 0.0f, 1.0f);
                            _3638 = lerp(1.0f / (_3580 + 1.0f), _3616, float(_3540)) * (_3629 * _3629);
                        }
                        else
                        {
                            float3 _3632 = _3579 * SourceLightRecord(_3409).w;
                            _3638 = _3616 * pow(1.0f - clamp(dot(_3632, _3632), 0.0f, 1.0f), _3568);
                        }
                        float _3643 = clamp((dot(_3615, _3574) - SourceLightRecord(_3412).z) * SourceLightRecord(_3412).w, 0.0f, 1.0f);
                        float _3646 = _3638 * lerp(1.0f, _3643 * _3643, _3542);
                        int _3648 = int(SourceLightRecord(_3427).w);
                        float _3752;
                        if ((!_3540) && (_3648 >= 0))
                        {
                            uint _3654 = uint(_3648);
                            float2 _3745;
                            [branch]
                            if (_3542 != 0.0f)
                            {
                                float4 _3666 = mul(_66_m1[_3654], float4(_608.x, _782, _608.z, 1.0f));
                                _3745 = _66_m0[_3654].xy + (clamp(_3666.xy / _3666.w.xx, 0.0f.xx, 1.0f.xx) * _66_m0[_3654].zw);
                            }
                            else
                            {
                                float3 _3686 = mul(float4(-_3579, 0.0f), _66_m1[_3654]).xyz;
                                float3 _523 = _3686;
                                float3 _522 = _3686;
                                float3 _521 = abs(_3686);
                                uint _3695 = uint(int(_521.y > _521.x));
                                uint _3701 = (_521.z > _521[_3695]) ? 2u : _3695;
                                uint _3707 = (_3701 * 2u) + uint(_522[_3701] < 0.0f);
                                float _3711 = abs(_523[_3707 / 2u]);
                                float _3731 = 0.5f - (0.000244140625f / _66_m0[_3654].w);
                                _3745 = _66_m0[_3654].xy + (clamp(float2((float(_3707) + ((((_523[uint(_489[_3707].x)] * _490[_3707].x) / _3711) * _3731) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_523[uint(_489[_3707].y)] * _490[_3707].y) / _3711) * _3731)), 0.0f.xx, 1.0f.xx) * _66_m0[_3654].zw);
                            }
                            _3752 = _3646 * _64.SampleLevel(_25, _3745, 0.0f).x;
                        }
                        else
                        {
                            _3752 = _3646;
                        }
                        float _3753 = _3752 * _3506;
                        float3 _4287;
                        do
                        {
                            float3 _4286;
                            [branch]
                            if (_3753 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_3541)
                                {
                                    _4287 = lerp(_3367, SourceLightRecord(_3406).xyz, (_3753 * (SourceLightRecord(_3418).x * ((1.0f - SourceLightRecord(_3418).w) + (smoothstep(-0.5f, 0.5f, dot(_707, _3615)) * SourceLightRecord(_3418).w)))).xxx);
                                    break;
                                }
                                float _3773 = dot(_2222, _3615);
                                float _3774 = clamp(_3773, 0.0f, 1.0f);
                                float _4173;
                                if (_3525 != 0u)
                                {
                                    bool _3780 = _3536 || ((_3431 & 2u) != 0u);
                                    int _3830;
                                    if (_3780)
                                    {
                                        _3830 = int(SourceLightRecord(_3415).x);
                                    }
                                    else
                                    {
                                        uint _3787 = asuint(SourceLightRecord(_3412).w);
                                        uint _3788 = asuint(SourceLightRecord(_3415).x);
                                        float3 _3789 = _608 - SourceLightRecord(_3409).xyz;
                                        float3 _3790 = abs(_3789);
                                        float _3791 = _3790.x;
                                        float _3792 = _3790.y;
                                        float _3794 = _3790.z;
                                        int _3827;
                                        if ((_3791 > _3792) && (_3791 > _3794))
                                        {
                                            _3827 = int((_3789.x > 0.0f) ? (_3787 & 1023u) : ((_3787 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _3826;
                                            if (_3792 > _3794)
                                            {
                                                _3826 = int((_3789.y > 0.0f) ? ((_3787 >> 20u) & 1023u) : (_3788 & 1023u));
                                            }
                                            else
                                            {
                                                _3826 = int((_3789.z > 0.0f) ? ((_3788 >> 10u) & 1023u) : ((_3788 >> 20u) & 1023u));
                                            }
                                            _3827 = _3826;
                                        }
                                        _3830 = (_3827 == 1023) ? (-1) : _3827;
                                    }
                                    bool _3831 = _3830 >= 0;
                                    float _4172;
                                    if (_3831)
                                    {
                                        float3 _3835 = _608 - SourceLightRecord(_3409).xyz;
                                        uint _3845 = asuint(_40_m11.x) + (uint(_3830) * 96u);
                                        uint _3847 = (_3845 + 64u) >> 2u;
                                        uint _3850 = _3847 + 1u;
                                        uint _3853 = _3847 + 2u;
                                        uint _3856 = _3847 + 3u;
                                        float4 _3860 = asfloat(uint4(_44.Load<uint>(_3847 * 4 + 0), _44.Load<uint>(_3850 * 4 + 0), _44.Load<uint>(_3853 * 4 + 0), _44.Load<uint>(_3856 * 4 + 0)));
                                        uint _3868 = _3845 >> 2u;
                                        uint _3883 = (_3845 + 16u) >> 2u;
                                        uint _3898 = (_3845 + 32u) >> 2u;
                                        uint _3913 = (_3845 + 48u) >> 2u;
                                        float4 _3933 = mul(transpose(float4x4(asfloat(uint4(_44.Load<uint>(_3868 * 4 + 0), _44.Load<uint>((_3868 + 1u) * 4 + 0), _44.Load<uint>((_3868 + 2u) * 4 + 0), _44.Load<uint>((_3868 + 3u) * 4 + 0))), asfloat(uint4(_44.Load<uint>(_3883 * 4 + 0), _44.Load<uint>((_3883 + 1u) * 4 + 0), _44.Load<uint>((_3883 + 2u) * 4 + 0), _44.Load<uint>((_3883 + 3u) * 4 + 0))), asfloat(uint4(_44.Load<uint>(_3898 * 4 + 0), _44.Load<uint>((_3898 + 1u) * 4 + 0), _44.Load<uint>((_3898 + 2u) * 4 + 0), _44.Load<uint>((_3898 + 3u) * 4 + 0))), asfloat(uint4(_44.Load<uint>(_3913 * 4 + 0), _44.Load<uint>((_3913 + 1u) * 4 + 0), _44.Load<uint>((_3913 + 2u) * 4 + 0), _44.Load<uint>((_3913 + 3u) * 4 + 0))))), float4((_608 - ((_3835 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_3835, _3835)))) * _3860.x)) + (_707 * (_3860.y * 5.0f)), 1.0f));
                                        float3 _3937 = _3933.xyz / _3933.w.xxx;
                                        uint _3939 = (_3845 + 80u) >> 2u;
                                        float4 _3952 = asfloat(uint4(_44.Load<uint>(_3939 * 4 + 0), _44.Load<uint>((_3939 + 1u) * 4 + 0), _44.Load<uint>((_3939 + 2u) * 4 + 0), _44.Load<uint>((_3939 + 3u) * 4 + 0)));
                                        float2 _3953 = _3937.xy;
                                        float2 _3955 = _3952.xy;
                                        float3 _3959 = _3937.xyz;
                                        bool3 _3960 = bool3(_3959.x <= 0.0f.xxx.x, _3959.y <= 0.0f.xxx.y, _3959.z <= 0.0f.xxx.z);
                                        bool3 _3961 = bool3(_3959.x >= 1.0f.xxx.x, _3959.y >= 1.0f.xxx.y, _3959.z >= 1.0f.xxx.z);
                                        float _3964 = _3937.z;
                                        float2 _3975 = ((_3953 * (_3952.zw - _3955)) + _3955).xy * _40_m10.zw;
                                        float2 _3977 = floor(_3975 + 0.5f.xx);
                                        float2 _3978 = _3975 - _3977;
                                        float _3979 = _3978.x;
                                        float _3980 = _3979 + 0.5f;
                                        float _3981 = _3980 * _3980;
                                        float _3984 = 1.0f - _3979;
                                        float _3985 = min(_3979, 0.0f);
                                        float _3988 = _3979 + 1.0f;
                                        float _3989 = max(_3979, 0.0f);
                                        float _4000 = _3978.y;
                                        float _4001 = _4000 + 0.5f;
                                        float _4002 = _4001 * _4001;
                                        float _4005 = 1.0f - _4000;
                                        float _4006 = min(_4000, 0.0f);
                                        float _4009 = _4000 + 1.0f;
                                        float _4010 = max(_4000, 0.0f);
                                        float3 _4022 = float3(0.1599999964237213134765625f * _3984, 0.1599999964237213134765625f * ((_3988 - (_3989 * _3989)) + 1.0f), _3981 * 0.07999999821186065673828125f);
                                        float3 _4023 = float3(0.1599999964237213134765625f * ((_3981 * 0.5f) - _3979), 0.1599999964237213134765625f * ((_3984 - (_3985 * _3985)) + 1.0f), 0.1599999964237213134765625f * _3988) + _4022;
                                        float3 _4025 = float3(0.1599999964237213134765625f * _4005, 0.1599999964237213134765625f * ((_4009 - (_4010 * _4010)) + 1.0f), _4002 * 0.07999999821186065673828125f);
                                        float3 _4026 = float3(0.1599999964237213134765625f * ((_4002 * 0.5f) - _4000), 0.1599999964237213134765625f * ((_4005 - (_4006 * _4006)) + 1.0f), 0.1599999964237213134765625f * _4009) + _4025;
                                        float3 _4032 = ((_4022 / _4023) + float3(-2.5f, -0.5f, 1.5f)) * _40_m10.xxx;
                                        float3 _4034 = ((_4025 / _4026) + float3(-2.5f, -0.5f, 1.5f)) * _40_m10.yyy;
                                        float2 _4036 = _3977 * _40_m10.xy;
                                        float _4037 = _4032.x;
                                        float _4038 = _4034.x;
                                        float _4041 = _4032.y;
                                        float _4044 = _4032.z;
                                        float _4047 = _4034.y;
                                        float _4054 = _4034.z;
                                        float _4061 = _4023.x;
                                        float _4062 = _4026.x;
                                        float _4064 = _4023.y;
                                        float _4066 = _4023.z;
                                        float _4068 = _4026.y;
                                        float _4072 = _4026.z;
                                        float _4130 = (((((((_4061 * _4062) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4037, _4038), _512).xy, _3964)) + ((_4064 * _4062) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4041, _4038), _512).xy, _3964))) + ((_4066 * _4062) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4044, _4038), _512).xy, _3964))) + ((_4061 * _4068) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4037, _4047), _512).xy, _3964))) + ((_4064 * _4068) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4041, _4047), _512).xy, _3964))) + ((_4066 * _4068) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4044, _4047), _512).xy, _3964))) + ((_4061 * _4072) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4037, _4054), _512).xy, _3964));
                                        float4 _4153 = asfloat(uint4(_44.Load<uint>(_3847 * 4 + 0), _44.Load<uint>(_3850 * 4 + 0), _44.Load<uint>(_3853 * 4 + 0), _44.Load<uint>(_3856 * 4 + 0)));
                                        float _4154 = _4153.w;
                                        float2 _4156 = min(_3953, 1.0f.xx - _3953);
                                        _4172 = _3831 ? lerp(1.0f, (any(bool3(_3960.x || _3961.x, _3960.y || _3961.y, _3960.z || _3961.z)) || ((asuint(_3964) & 2147483647u) > 2139095040u)) ? 1.0f : ((_4130 + ((_4064 * _4072) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4041, _4054), _512).xy, _3964))) + ((_4066 * _4072) * _42.SampleCmpLevelZero(_27, float3(_4036 + float2(_4044, _4054), _512).xy, _3964))), _3780 ? min(_4154, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_4153.z - _3933.w) * 0.25f, min(_4156.x, _4156.y)))) : _4154) : 1.0f;
                                    }
                                    else
                                    {
                                        _4172 = clamp(dot(_615, _3615) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _4173 = _4172;
                                }
                                else
                                {
                                    _4173 = 1.0f;
                                }
                                float _4235;
                                float3 _4236;
                                float _4237;
                                float3 _4238;
                                float3 _4239;
                                [branch]
                                if (_3525 == 0u)
                                {
                                    float3 _4179 = SourceLightRecord(_3406).xyz * _3753;
                                    _4235 = _3753;
                                    _4236 = (SourceLightRecord(_3406).xyz * ((1.0f - SourceLightRecord(_3418).y) + ((1.0f / max(1.0f, max(max(_4179.x, _4179.y), _4179.z) * lerp(0.75f, 0.5f, _3313))) * SourceLightRecord(_3418).y))) * lerp(0.25f * SourceLightRecord(_3418).x, 1.0f, clamp(_3773 + 0.5f, 0.0f, 1.0f));
                                    _4237 = _3774;
                                    _4238 = _3050.xyz;
                                    _4239 = _3050.xyz;
                                }
                                else
                                {
                                    float _4231;
                                    float _4232;
                                    float3 _4233;
                                    float3 _4234;
                                    if (_3525 == 3u)
                                    {
                                        _4231 = _3753 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_3418).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_3418).x), _3279) * _4173);
                                        _4232 = clamp(dot(_2222, -normalize(cross(_750, cross(_750, _3615)))), 0.0f, 1.0f);
                                        _4233 = lerp(0.5f.xxx, _2228, SourceLightRecord(_3418).y.xxx);
                                        _4234 = 0.0f.xxx;
                                    }
                                    else
                                    {
                                        bool _4217 = _3525 == 1u;
                                        float _4227;
                                        float3 _4228;
                                        if (_4217)
                                        {
                                            _4227 = clamp(clamp(_3773 + SourceLightRecord(_3418).x, -1.0f, 1.0f), 0.0f, 1.0f) * _4173;
                                            _4228 = _2232 * SourceLightRecord(_3418).y;
                                        }
                                        else
                                        {
                                            _4227 = _3774;
                                            _4228 = 0.0f.xxx;
                                        }
                                        bool3 _4229 = _4217.xxx;
                                        _4231 = _3753;
                                        _4232 = _4227;
                                        _4233 = float3(_4229.x ? _2228.x : 0.0f.xxx.x, _4229.y ? _2228.y : 0.0f.xxx.y, _4229.z ? _2228.z : 0.0f.xxx.z);
                                        _4234 = _4228;
                                    }
                                    _4235 = _4231;
                                    _4236 = SourceLightRecord(_3406).xyz;
                                    _4237 = _4232;
                                    _4238 = _4233;
                                    _4239 = _4234;
                                }
                                float3 _4276;
                                [branch]
                                if (_3525 != 3u)
                                {
                                    float3 _4244 = _3615 + _554;
                                    float _4249 = dot(_3072, _4244 * rsqrt(max(6.103515625e-05f, dot(_4244, _4244))));
                                    float3 _4257 = clamp(pow(max(sqrt(1.0f - (_4249 * _4249)), 9.9999997473787516355514526367188e-05f), 200.0f).xxx * _599, 0.0f.xxx, 1.0f.xxx);
                                    _4276 = (((((((_4257 * _59.SampleLevel(_25, float2(_4257.x, float(_4249 > 0.0f) * _3089), 0.0f).xyz) * _738) * _2231) * _56_m36) * 5.0f) * _2101) * 1.0f) * SourceLightRecord(_3427).z;
                                }
                                else
                                {
                                    _4276 = 0.0f.xxx;
                                }
                                float3 _4279 = _4236 * _4235;
                                _4286 = _3367 + (((_4279 * lerp(_4239, _4238, _4237.xxx)) * _3229) + ((_4279 * _4276) * _4237));
                            }
                            else
                            {
                                _4286 = _3367;
                            }
                            _4287 = _4286;
                            break;
                        } while(false);
                        _4288 = _4287;
                        break;
                    } while(false);
                    _4289 = _4288;
                }
                else
                {
                    _4289 = _3367;
                }
                _4290 = _4289;
                break;
            } while(false);
            _3393 = _4290;
        }
    }
    float3 _4330;
    [branch]
    if (_56_m12 > 0.5f)
    {
        _4330 = lerp(lerp(0.5f.xxx, lerp(dot(_3366, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _3366, _56_m14.xxx), _56_m15.xxx) * _56_m13, _56_m26.xyz, _56_m26.w.xxx) + ((_56_m27.xyz * smoothstep(1.0f - _56_m16, 1.0f, 1.0f - clamp(_3277, 0.0f, 1.0f))) * _56_m17);
    }
    else
    {
        _4330 = _3366;
    }
    float4 _4337 = float4(_4330 * _20_m20.y, _604);
    _4337.w = (_56_m8 == 1.0f) ? _604 : 1.0f;
    float4 _4729;
    [branch]
    if (_20_m94.w < 0.5f)
    {
        float3 _4346 = -_554;
        float _4362 = _782 * _20_m46.w;
        float _4367 = max(0.00999999977648258209228515625f, _4362 + _20_m47.w);
        float3 _4381 = exp(_20_m45.xyz * ((-max(0.0f, (_555 * _20_m44.w) - _20_m43.w)) * (((1.0f - exp(-_4367)) / _4367) * exp(_4362 + _20_m48.w))));
        float _4384 = dot(_4346, _20_m44.xyz);
        float _4390 = _20_m45.w * _20_m45.w;
        float _4394 = (1.0f + _4390) - ((2.0f * _20_m45.w) * _4384);
        float3 _4721;
        float _4722;
        if (_20_m55.z > 0.0f)
        {
            uint3 _4443 = (uint3(int3(int(_740.x), int(_740.y), int(_20_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _4444 = _4443.y;
            uint _4445 = _4443.z;
            uint _4448 = _4443.x + (_4444 * _4445);
            uint _4450 = _4444 + (_4445 * _4448);
            uint _4452 = _4445 + (_4448 * _4450);
            uint _4454 = _4448 + (_4450 * _4452);
            float _4479 = dot(_4346, -_18_m0[2].xyz);
            float3 _4486 = _608 - _18_m11.xyz;
            float _4488 = (_20_m55.w * ((_4479 > 5.9604644775390625e-08f) ? (1.0f / _4479) : 0.0f)) * (1.0f / _555);
            float _4489 = _4486.y;
            float _4490 = _4488 * _4489;
            float _4492 = _18_m11.y + _4490;
            float _4493 = _4489 - _4490;
            float _4495 = (1.0f - _4488) * _555;
            float _4509 = max(-127.0f, _20_m49.z * _4493);
            float _4533 = max(-127.0f, _20_m52.x * _4493);
            float _4544 = ((_20_m49.y * exp2(-max(-127.0f, _20_m49.z * (_4492 - _20_m49.x)))) * ((abs(_4509) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_4509)) / _4509) : (0.693147182464599609375f - (0.2402265071868896484375f * _4509)))) + ((_20_m52.y * exp2(-max(-127.0f, _20_m52.x * (_4492 - _20_m52.z)))) * ((abs(_4533) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_4533)) / _4533) : (0.693147182464599609375f - (0.2402265071868896484375f * _4533))));
            float _4566 = clamp((_555 * _20_m50.w) + _20_m50.z, 0.0f, 1.0f);
            float _4569 = clamp((max(clamp(exp2(-(_4544 * _4495)), 0.0f, 1.0f), _20_m51.w) + clamp((_555 * _20_m50.y) + _20_m50.x, 0.0f, 1.0f)) + _4566, 0.0f, 1.0f);
            float4 _4609 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _69.SampleLevel(_25, float3((_3341 + ((((float3(uint3(_4454, _4450 + (_4452 * _4454), _519) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _20_m59.w).xy) * _20_m57.xy, (log2((_535 * _20_m56.x) + _20_m56.y) * _20_m56.z) / _20_m55.z), 0.0f), clamp((_535 - _20_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _4721 = _4609.xyz + (((_20_m51.xyz * (1.0f - _4569)) + (((_20_m54.xyz * pow(clamp(dot(_554, _20_m53.xyz), 0.0f, 1.0f), _20_m54.w)) * (1.0f - clamp(exp2(-(_4544 * max(_4495 - _20_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _4566))) * _4609.w);
            _4722 = _4609.w * _4569;
        }
        else
        {
            float3 _4615 = _608 - _18_m11.xyz;
            float _4617 = _4615.y;
            float _4631 = max(-127.0f, _20_m49.z * _4617);
            float _4655 = max(-127.0f, _20_m52.x * _4617);
            float _4666 = ((_20_m49.y * exp2(-max(-127.0f, _20_m49.z * (_18_m11.y - _20_m49.x)))) * ((abs(_4631) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_4631)) / _4631) : (0.693147182464599609375f - (0.2402265071868896484375f * _4631)))) + ((_20_m52.y * exp2(-max(-127.0f, _20_m52.x * (_18_m11.y - _20_m52.z)))) * ((abs(_4655) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_4655)) / _4655) : (0.693147182464599609375f - (0.2402265071868896484375f * _4655))));
            float _4688 = clamp((_555 * _20_m50.w) + _20_m50.z, 0.0f, 1.0f);
            float _4691 = clamp((max(clamp(exp2(-(_4666 * _555)), 0.0f, 1.0f), _20_m51.w) + clamp((_555 * _20_m50.y) + _20_m50.x, 0.0f, 1.0f)) + _4688, 0.0f, 1.0f);
            _4721 = (_20_m51.xyz * (1.0f - _4691)) + (((_20_m54.xyz * pow(clamp(dot(_554, _20_m53.xyz), 0.0f, 1.0f), _20_m54.w)) * (1.0f - clamp(exp2(-(_4666 * max(_555 - _20_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _4688));
            _4722 = _4691;
        }
        float3 _4727 = (_4337.xyz * (_4381 * _4722)) + ((((clamp(((_20_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_4384 * _4384)))) + _20_m48.xyz) + (_20_m47.xyz * ((1.0f - _4390) / max((12.56637096405029296875f * _4394) * sqrt(_4394), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _4381)) * _4722) + _4721);
        _4729 = float4(_4727.x, _4727.y, _4727.z, _4337.w);
    }
    else
    {
        _4729 = _4337;
    }
    _15 = _4729;
    _16 = _2261;
}


float4 EvaluateSourceSurface(VertexOutput input, bool frontFace)
{
    const float4x4 sourceFromWorld = float4x4(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1);

    gl_FragCoord = input.position;
    gl_FragCoord.y = GetViewUniforms().viewportSize.y * 1 - gl_FragCoord.y;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    gl_FrontFacing = frontFace;
    _3 = input.uv;
    _4 = SourceRelativeReferencePosition(input.custom[0].xyz);
    _5 = input.custom[1].xyz;
    _6 = input.custom[2];
    _7 = mul(SourceRelativeToClip(false), float4(_4, 1)).xyw;
    _8 = mul(SourceRelativeToClip(false), float4(_4, 1)).xyw;
    _9 = input.custom[5].xyz;
    _10 = input.custom[6];
    _11 = input.custom[7].xyz;
    _13 = 0u;
    frag_main();
    return _15;
}
