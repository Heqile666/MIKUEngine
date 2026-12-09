#define _31 DataBinding0_17
#define _43 DataBinding0_52
#define _41 SourceSceneTexture(8u)
#define _44 SourceSceneTexture(3u)
#define _56 TextureBinding1_3
#define _57 TextureBinding1_1
#define _58 TextureBinding0_45
#define _59 TextureBinding0_42
#define _60 TextureBinding0_40
#define _61 TextureBinding1_5
#define _62 TextureBinding1_2
#define _63 TextureBinding1_4
#define _65 TextureBinding0_46
#define _66 TextureBinding0_28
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

static float _538;
static float3 _539;
static float _541;
static uint _542;

static const float2 _493[16] = { float2(-0.94201624393463134765625f, -0.39906215667724609375f), float2(0.94558608531951904296875f, -0.768907248973846435546875f), float2(-0.094184100627899169921875f, -0.929388701915740966796875f), float2(0.34495937824249267578125f, 0.29387760162353515625f), float2(-0.91588580608367919921875f, 0.4577143192291259765625f), float2(-0.8154423236846923828125f, -0.87912464141845703125f), float2(-0.38277542591094970703125f, 0.2767684459686279296875f), float2(0.9748439788818359375f, 0.7564837932586669921875f), float2(0.4432332515716552734375f, -0.9751155376434326171875f), float2(0.5374298095703125f, -0.473734200000762939453125f), float2(-0.2649691104888916015625f, -0.418930232524871826171875f), float2(0.79197514057159423828125f, 0.19090187549591064453125f), float2(-0.24188840389251708984375f, 0.997065067291259765625f), float2(-0.8140995502471923828125f, 0.91437590122222900390625f), float2(0.1998412609100341796875f, 0.786413669586181640625f), float2(0.14383161067962646484375f, -0.141007900238037109375f) };
static const float2 _494[16] = { float2(-0.3996559083461761474609375f, 0.91666519641876220703125f), float2(0.12451229989528656005859375f, -0.992218077182769775390625f), float2(0.8523542881011962890625f, 0.5229647159576416015625f), float2(-0.22931249439716339111328125f, 0.973352909088134765625f), float2(-0.772406101226806640625f, 0.63512897491455078125f), float2(0.7927525043487548828125f, -0.60954368114471435546875f), float2(-0.578049719333648681640625f, 0.816001594066619873046875f), float2(-0.831129610538482666015625f, -0.55607879161834716796875f), float2(0.8077948093414306640625f, 0.589463770389556884765625f), float2(0.47141540050506591796875f, 0.88191127777099609375f), float2(-0.3139738142490386962890625f, -0.949431717395782470703125f), float2(-0.94500672817230224609375f, -0.3270510137081146240234375f), float2(-0.1850374042987823486328125f, -0.982731521129608154296875f), float2(-0.9337558746337890625f, 0.35791051387786865234375f), float2(-0.997614085674285888671875f, 0.069036297500133514404296875f), float2(0.3061277866363525390625f, 0.951990425586700439453125f) };
static const int2 _495[6] = { int2(2, 1), int2(2, 1), int2(0, 2), int2(0, 2), int2(0, 1), int2(0, 1) };
static const float2 _496[6] = { float2(-1.0f, 1.0f), 1.0f.xx, float2(1.0f, -1.0f), 1.0f.xx, 1.0f.xx, float2(-1.0f, 1.0f) };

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
static const _21 _22_m0_Element0 = {float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x447a0000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000034u)), float4(asfloat(0x0007fcc3u), asfloat(0x0007f72cu), asfloat(0x00000102u), asfloat(0x3f800000u)), float4x4(asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0xb4d67750u), asfloat(0x43960000u), asfloat(0x00000000u), asfloat(0x34d67750u), asfloat(0x3f800000u), asfloat(0xc3960000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u)), float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000004u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)), float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))};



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

// Captured constant buffer _38_39 (6320 bytes).
static const float4x4 _39_m0[5] = {
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
static const float4 _39_m1_Element0 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _39_m1_Element1 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _39_m1_Element2 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _39_m1_Element3 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _39_m3[4] = {
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u)),
float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u))
};
static const float4 _39_m4 = float4(asfloat(0x39800000u), asfloat(0x39800000u), asfloat(0x45800000u), asfloat(0x45800000u));
static const float4 _39_m5 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _39_m6 = float4(asfloat(0x3f800000u), asfloat(0x40000000u), asfloat(0x39e38e39u), asfloat(0x45c80000u));
static const float4 _39_m7 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _39_m8 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));

static const float4 _39_m10 = float4(asfloat(0x392aaaabu), asfloat(0x39800000u), asfloat(0x45c00000u), asfloat(0x45800000u));
static const float4 _39_m11 = float4(asfloat(0x000d27b0u), asfloat(0x000e8fb0u), asfloat(0x00000000u), asfloat(0x00000000u));





static const float4 _39_m17 = float4(asfloat(0x39800000u), asfloat(0x3a000000u), asfloat(0x45800000u), asfloat(0x45000000u));
static const float4 _39_m18 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x40a00000u), asfloat(0x00000000u));

static const float4x4 _39_m20 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4x4 _39_m21 = float4x4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _39_m22 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _39_m23 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
#define _39_m24 (SourceShadowAtlasSize())
static const float4 _39_m25[128] = {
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


// Captured constant buffer _54_55 (336 bytes).
static const float _55_m0 = asfloat(0x00000000u);
static const float _55_m1 = asfloat(0x00000000u);
static const float _55_m2 = asfloat(0x00000000u);
static const float _55_m3 = asfloat(0x3f800000u);
static const float _55_m4 = asfloat(0x00000000u);
static const float _55_m5 = asfloat(0x00000000u);
static const float _55_m6 = asfloat(0x00000000u);
static const float _55_m7 = asfloat(0x00000000u);
static const float _55_m8 = asfloat(0x3f800000u);
static const float _55_m9 = asfloat(0x00000000u);
static const float _55_m10 = asfloat(0x00000000u);
static const float _55_m11 = asfloat(0x00000000u);
static const float _55_m12 = asfloat(0x3f800000u);
static const float _55_m13 = asfloat(0x3f800000u);
static const float _55_m14 = asfloat(0x3f800000u);
static const float _55_m15 = asfloat(0x3f800000u);
static const float _55_m16 = asfloat(0x3f43d70au);
static const float _55_m17 = asfloat(0x401f5c29u);
static const float _55_m18 = asfloat(0x3f000000u);
static const float _55_m19 = asfloat(0x3f800000u);
static const float _55_m20 = asfloat(0x00000000u);
static const float _55_m21 = asfloat(0x00000000u);
static const float _55_m22 = asfloat(0x00000000u);
static const float _55_m23 = asfloat(0x00000000u);
static const float4 _55_m24 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u));
static const float4 _55_m25 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _55_m26 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u));
static const float4 _55_m27 = float4(asfloat(0x3e4804edu), asfloat(0x3c952845u), asfloat(0x3c952845u), asfloat(0x3f800000u));
static const float4 _55_m28 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _55_m29 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _55_m30 = asfloat(0x00000000u);
static const float _55_m31 = asfloat(0x00000000u);
static const float _55_m32 = asfloat(0x00000000u);
static const float _55_m33 = asfloat(0x00000000u);
static const float4 _55_m34 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _55_m35 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _55_m36 = float4(asfloat(0x3f800000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _55_m37 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float4 _55_m38 = float4(asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x00000000u), asfloat(0x3f800000u));
static const float4 _55_m39 = float4(asfloat(0x00000000u), asfloat(0x3f800000u), asfloat(0x00000000u), asfloat(0x00000000u));
static const float _55_m40 = asfloat(0x00000000u);
static const float _55_m41 = asfloat(0x00000000u);
static const float _55_m42 = asfloat(0x00000000u);
static const float _55_m43 = asfloat(0x00000000u);
static const float _55_m44 = asfloat(0x00000000u);
static const float _55_m45 = asfloat(0x00000000u);
static const float _55_m46 = asfloat(0x00000000u);
static const float _55_m47 = asfloat(0x00000000u);

// Captured constant buffer _67_68 (2560 bytes).
static const float4 _68_m0[32] = {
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
static const float4x4 _68_m1[32] = {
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




Texture2D<float4> _40 : register(t8, space0);


Texture2D<float4> _45 : register(t7, space0);
Texture2D<float4> _46 : register(t10, space0);
Texture3D<float4> _48 : register(t36, space0);
Texture3D<float4> _49 : register(t33, space0);
Texture3D<float4> _50 : register(t35, space0);
Texture3D<float4> _51 : register(t32, space0);
Texture3D<float4> _52 : register(t34, space0);
Texture3D<float4> _53 : register(t31, space0);










Texture3D<float4> _71 : register(t37, space0);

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
    float _557 = 1.0f / gl_FragCoord.w;
    float3 _572 = lerp(-_4, float3(_17_m0[2u].x, _17_m0[2u].y, _17_m0[2u].z), _19_m4.w.xxx);
    float _573 = dot(_572, _572);
    float _575 = rsqrt(max(_573, 9.9999999392252902907785028219223e-09f));
    float3 _576 = _572 * _575;
    float _577 = _573 * _575;
    uint _580 = asuint(_22_m0_Element0._m2.x);
    bool _585 = (asuint(_22_m0_Element0._m1.w) & 16u) != 0u;
    float4 _598;
    float4 _599;
    if (_585)
    {
        _598 = _31.Load<float4>((_580 + 2u) * 16 + 0);
        _599 = _31.Load<float4>(_580 * 16 + 0);
    }
    else
    {
        _598 = _22_m0_Element0._m0[2];
        _599 = _22_m0_Element0._m0[0];
    }
    float4 _605 = _61.SampleBias(_25, _3, _19_m16);
    float3 _610 = _605.xyz * _55_m24.xyz;
    float4 _614 = _62.SampleBias(_25, _3, _19_m16);
    float _615 = _614.x;
    float _617 = _614.z;
    float _619 = 1.0f - _614.w;
    float _623 = _605.w * _55_m24.w;
    float3 _627 = _4 + _17_m11.xyz;
    float3 _631 = _627 - float3(_599.w, _541, _598.w);
    _631.y = 6.103515625e-05f;
    float3 _634 = normalize(_631);
    float4 _647 = _63.SampleBias(_25, _3, _19_m16);
    _647.w = _647.w * _647.x;
    float2 _656 = (_647.wy * 2.0f) - 1.0f.xx;
    float3 _657 = float3(_656.x, _656.y, _539.z);
    float2 _658 = _656.xy;
    _657.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_658, _658), 0.0f, 1.0f)));
    float2 _666 = _657.xy * _55_m3;
    float3 _672 = _610 * _55_m18;
    float3 _676 = lerp(dot(_672, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _672, _55_m19.xxx);
    float3 _677 = mul(float3(_666.x, _666.y, _657.z), float3x3(_6.xyz * 1.0f, (cross(_5, _6.xyz) * _6.w) * 1.0f, _5 * 1.0f));
    float _686 = gl_FrontFacing ? 1.0f : ((-1.0f) + (2.0f * _55_m5));
    float3 _687 = (_677 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_677, _677)))) * _686;
    float3 _688 = normalize(_5) * _686;
    uint2 _690 = uint2(gl_FragCoord.xy);
    float3 _700 = mul(float3x3(_17_m1[0].xyz, _17_m1[1].xyz, _17_m1[2].xyz), float3(0.0f, 0.0f, 1.0f));
    uint _709 = asuint((_19_m92.x > 0.5f) ? _19_m92.y : _22_m0_Element0._m7.x);
    float4 _722 = float4(float(_709 & 255u), float((_709 >> 8u) & 255u), float((_709 >> 16u) & 255u), float((_709 >> 24u) & 255u)) * 0.0039215688593685626983642578125f.xxxx;
    float _723 = _722.x;
    float _726 = _722.w;
    float _732 = _627.y;
    float _735 = smoothstep(-0.20000000298023223876953125f, 0.1500000059604644775390625f, lerp(_22_m0_Element0._m7.y, _19_m92.w, _19_m92.x) - _732) * _722.y;
    float _736 = max(_722.z, _735);
    float _745 = lerp(_19_m22.x, 1.0f, _19_m94.w) * _19_m20.x;
    float4 _1240;
    float3 _1241;
    float3 _1242;
    float _1243;
    if (_19_m83.y < 0.5f)
    {
        float3 _760 = _627 - (_19_m108.xyz + (_700 * (-_19_m110.w)));
        float _775 = max(min(max((max(abs(_760.x), abs(_760.z)) - 464.0f) * 0.03125f, 0.0f), 1.0f), clamp((abs(_760.y) - 208.0f) * 0.03125f, 0.0f, 1.0f));
        float4 _1077;
        float4 _1078;
        float4 _1079;
        float _1080;
        float _1081;
        if ((_19_m108.w != 0.0f) && (_775 < 1.0f))
        {
            float3 _788 = _627 - (_19_m108.xyz + (_700 * (-_19_m110.y)));
            float _802 = max(clamp((max(abs(_788.x), abs(_788.z)) - 29.0f) * 0.5f, 0.0f, 1.0f), clamp((abs(_788.y) - 13.0f) * 0.5f, 0.0f, 1.0f));
            float _878;
            float4 _879;
            float4 _880;
            float4 _881;
            if (_802 < 1.0f)
            {
                float3 _811 = ((_627 * 2.0f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _813 = _811 - floor(_811);
                float4 _817 = _48.SampleLevel(_25, _813, 0.0f);
                float _818 = 1.0f - _802;
                float _822 = _19_m109.y * 0.5f;
                float _827 = _813.x;
                float _828 = clamp(_813.y, _822, 1.0f - _822) * 0.3333333432674407958984375f;
                float _829 = _813.z;
                float4 _832 = _49.SampleLevel(_24, float3(_827, _828, _829), 0.0f);
                float _848 = _817.x;
                float _858 = _817.y;
                float _868 = _817.z;
                _878 = _775 + (_832.w * _818);
                _879 = float4(((_49.SampleLevel(_24, float3(_827, _828 + 0.666666686534881591796875f, _829), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _868, _868) * _818;
                _880 = float4(((_49.SampleLevel(_24, float3(_827, _828 + 0.3333333432674407958984375f, _829), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _858, _858) * _818;
                _881 = float4(((_832.xyz * 4.0f) - 2.0f.xxx) * _848, _848) * _818;
            }
            else
            {
                _878 = _775;
                _879 = 0.0f.xxxx;
                _880 = 0.0f.xxxx;
                _881 = 0.0f.xxxx;
            }
            float3 _887 = _627 - (_19_m108.xyz + (_700 * (-_19_m110.z)));
            float _901 = max(clamp((max(abs(_887.x), abs(_887.z)) - 116.0f) * 0.125f, 0.0f, 1.0f), clamp((abs(_887.y) - 52.0f) * 0.125f, 0.0f, 1.0f));
            float _981;
            float4 _982;
            float4 _983;
            float4 _984;
            if (_901 < 1.0f)
            {
                float3 _910 = ((_627 * 0.5f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _912 = _910 - floor(_910);
                float4 _916 = _50.SampleLevel(_25, _912, 0.0f);
                float _918 = _802 * (1.0f - _901);
                float _922 = _19_m109.y * 0.5f;
                float _927 = _912.x;
                float _928 = clamp(_912.y, _922, 1.0f - _922) * 0.3333333432674407958984375f;
                float _929 = _912.z;
                float4 _932 = _51.SampleLevel(_24, float3(_927, _928, _929), 0.0f);
                float _948 = _916.x;
                float _959 = _916.y;
                float _970 = _916.z;
                _981 = _878 + (_932.w * _918);
                _982 = _879 + (float4(((_51.SampleLevel(_24, float3(_927, _928 + 0.666666686534881591796875f, _929), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _970, _970) * _918);
                _983 = _880 + (float4(((_51.SampleLevel(_24, float3(_927, _928 + 0.3333333432674407958984375f, _929), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _959, _959) * _918);
                _984 = _881 + (float4(((_932.xyz * 4.0f) - 2.0f.xxx) * _948, _948) * _918);
            }
            else
            {
                _981 = _878;
                _982 = _879;
                _983 = _880;
                _984 = _881;
            }
            float4 _1067;
            float4 _1068;
            float4 _1069;
            float _1070;
            if (_901 > 0.0f)
            {
                float3 _993 = ((_627 * 0.125f) + 0.5f.xxx) * _19_m109.xyz;
                float3 _996 = _19_m109.xyz * 0.5f;
                float3 _998 = clamp(_993 - floor(_993), _996, 1.0f.xxx - _996);
                float4 _1002 = _52.SampleLevel(_25, _998, 0.0f);
                float _1004 = _901 * (1.0f - _775);
                float _1008 = _19_m109.y * 0.5f;
                float _1013 = _998.x;
                float _1014 = clamp(_998.y, _1008, 1.0f - _1008) * 0.3333333432674407958984375f;
                float _1015 = _998.z;
                float4 _1018 = _53.SampleLevel(_24, float3(_1013, _1014, _1015), 0.0f);
                float _1034 = _1002.x;
                float _1045 = _1002.y;
                float _1056 = _1002.z;
                _1067 = _982 + (float4(((_53.SampleLevel(_24, float3(_1013, _1014 + 0.666666686534881591796875f, _1015), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _1056, _1056) * _1004);
                _1068 = _983 + (float4(((_53.SampleLevel(_24, float3(_1013, _1014 + 0.3333333432674407958984375f, _1015), 0.0f).xyz * 4.0f) - 2.0f.xxx) * _1045, _1045) * _1004);
                _1069 = _984 + (float4(((_1018.xyz * 4.0f) - 2.0f.xxx) * _1034, _1034) * _1004);
                _1070 = _981 + (_1018.w * _1004);
            }
            else
            {
                _1067 = _982;
                _1068 = _983;
                _1069 = _984;
                _1070 = _981;
            }
            float _1073 = clamp((_1070 * 2.0f) - 1.0f, 0.0f, 1.0f);
            _1077 = _1067;
            _1078 = _1068;
            _1079 = _1069;
            _1080 = _1073 - _775;
            _1081 = (_1073 + _775) * 0.5f;
        }
        else
        {
            _1077 = 0.0f.xxxx;
            _1078 = 0.0f.xxxx;
            _1079 = 0.0f.xxxx;
            _1080 = 0.0f;
            _1081 = 1.0f;
        }
        float4 _1101 = _1079 + float4(_19_m111.x * _1081, (_19_m111.y * _1081) + ((_19_m111.w * _1080) * 0.5f), _19_m111.z * _1081, (_19_m111.w * _1081) + ((_19_m111.y * _1080) * 0.375f));
        float4 _1121 = _1078 + float4(_19_m112.x * _1081, (_19_m112.y * _1081) + ((_19_m112.w * _1080) * 0.5f), _19_m112.z * _1081, (_19_m112.w * _1081) + ((_19_m112.y * _1080) * 0.375f));
        float4 _1141 = _1077 + float4(_19_m113.x * _1081, (_19_m113.y * _1081) + ((_19_m113.w * _1080) * 0.5f), _19_m113.z * _1081, (_19_m113.w * _1081) + ((_19_m113.y * _1080) * 0.375f));
        float4 _1145 = float4(_687, 1.0f);
        float3 _1151 = max(float3(dot(_1101, _1145), dot(_1121, _1145), dot(_1141, _1145)), 0.0f.xxx) * _745;
        float3 _1159 = ((_1101.xyz * 0.2125999927520751953125f) + (_1121.xyz * 0.715200006961822509765625f)) + (_1141.xyz * 0.072200000286102294921875f);
        float3 _1163 = _1159 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1159, _1159)));
        float _1165 = abs(_1163.y);
        float3 _1166 = _1163;
        _1166.y = _1165;
        float4 _1167 = float4(_1166.x, _1166.y, _1166.z, 0.0f.xxxx.w);
        _1167.w = 1.0f;
        float4 _1171 = float4(_1163.x, _1165, _1163.z, 1.0f);
        float3 _1176 = max(float3(dot(_1101, _1171), dot(_1121, _1171), dot(_1141, _1171)), 0.0f.xxx);
        float _1184 = _1151.z;
        float _1185 = _1151.y;
        float4 _1190 = lerp(float4(_1184, _1185, -1.0f, 0.666666686534881591796875f), float4(_1185, _1184, 0.0f, -0.3333333432674407958984375f), step(_1184, _1185).xxxx);
        float _1191 = _1151.x;
        float _1192 = _1190.x;
        float4 _1200 = lerp(float4(_1192, _1190.yw, _1191), float4(_1191, _1190.yz, _1192), step(_1192, _1191).xxxx);
        float _1201 = _1200.x;
        float _1202 = _1200.w;
        float _1203 = _1200.y;
        float _1205 = _1201 - min(_1202, _1203);
        float _1215 = frac(abs(_1200.z + ((_1202 - _1203) / ((6.0f * _1205) + 9.9999997473787516355514526367188e-05f))));
        float _1222 = min(_1205 / (_1201 + 9.9999997473787516355514526367188e-05f), lerp(0.699999988079071044921875f, 0.3499999940395355224609375f, smoothstep(0.449999988079071044921875f, 0.3499999940395355224609375f, abs(_1215 - 0.5f))) * clamp(_1201, 0.0f, 1.0f));
        float _1224 = 2.0f / (2.0f - _1222);
        _1240 = _1167;
        _1241 = _1151;
        _1242 = lerp(1.0f.xxx, clamp(abs((frac(float3(_1215, _1222, _1224).xxx + float3(1.0f, 0.666666686534881591796875f, 0.3333333432674407958984375f)) * 6.0f) - 3.0f.xxx) - 1.0f.xxx, 0.0f.xxx, 1.0f.xxx), _1222.xxx) * _1224;
        _1243 = max(max(max(_1176.x, _1176.y), _1176.z), 0.0f) * _745;
    }
    else
    {
        _1240 = 0.0f.xxxx;
        _1241 = 1.0f.xxx;
        _1242 = _19_m84.xyz;
        _1243 = _745;
    }
    float3 _1963;
    float _1964;
    float _1965;
    float _1966;
    float _1967;
    float3 _1968;
    float3 _1969;
    [branch]
    if ((clamp(_723 + _736, 0.0f, 1.0f) - _55_m20) > 0.00999999977648258209228515625f)
    {
        float _1271 = 1.0f - _615;
        float _1274 = smoothstep(0.3499999940395355224609375f, 0.100000001490116119384765625f, dot(_610 * _1271, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)));
        bool3 _1277 = _585.xxx;
        float3 _1279 = _10.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1283 = float3(_1277.x ? _1279.x : _10.x, _1277.y ? _1279.y : _10.y, _1277.z ? _1279.z : _10.z) * _19_m92.z;
        float3 _1285 = float3(_1277.x ? _9.xzy.x : _9.x, _1277.y ? _9.xzy.y : _9.y, _1277.z ? _9.xzy.z : _9.z);
        float3 _1287 = abs(_1285) - 0.20000000298023223876953125f.xxx;
        float3 _1290 = max((_1287 * _1287) * _1287, 6.103515625e-05f.xxx);
        float3 _1293 = _1290 / dot(_1290, 1.0f.xxx).xxx;
        float2 _1301 = _1283.xy;
        float2 _1306 = _1283.zy;
        float4 _1316 = ((_58.SampleBias(_25, _1283.xz, _19_m16) * _1293.y) + (_58.SampleBias(_25, _1301, _19_m16) * _1293.z)) + (_58.SampleBias(_25, _1306, _19_m16) * _1293.x);
        float _1317 = _1316.w;
        float _1319 = 1.10000002384185791015625f - _1317;
        float _1328 = max(smoothstep(0.800000011920928955078125f - _1317, _1319, clamp((_723 * _1271) + (_687.y * 0.20000000298023223876953125f), 0.0f, 1.0f)), smoothstep(0.449999988079071044921875f - _1317, _1319, clamp(_735 * _1271, 0.0f, 1.0f)));
        float _1335 = smoothstep(0.5f, 0.75f, _615);
        float _1337 = smoothstep(0.800000011920928955078125f, 0.60000002384185791015625f, _619) * _1274;
        float _1340 = clamp(_1337 + _1335, 0.0f, 1.0f) * max(_723, _736);
        bool _1344 = !((step(_723, 0.00999999977648258209228515625f) * step(0.00999999977648258209228515625f, _736)) != 0.0f);
        bool2 _1345 = _1344.xx;
        float2 _1347 = (1.0f - _736).xx;
        float2 _1348 = float2(_1345.x ? float2(3.0f, 4.345600128173828125f).x : _1347.x, _1345.y ? float2(3.0f, 4.345600128173828125f).y : _1347.y);
        float _1349 = 1.0f - _1340;
        float _1352 = _1344 ? _19_m10.x : 1.0f;
        float _1354 = _1352 * _1348.x;
        float _1356 = _1352 * _1348.y;
        float3 _1357 = _1283 * 20.0f;
        float3 _1358 = _1283 * 34.345600128173828125f;
        float3 _1360 = pow(max(_1287, 0.0f.xxx), 10.0f.xxx);
        float3 _1364 = _1360 / max(dot(_1360, 1.0f.xxx), 6.103515625e-05f).xxx;
        float _1366 = _1364.y;
        float2 _1367 = _1357.xz * 1.0f;
        float2 _1368 = floor(_1367);
        float2 _1371 = frac(_1368 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1375 = _1371 + dot(_1371, _1371 + 34.345001220703125f.xx).xx;
        float _1376 = _1375.x;
        float _1377 = _1375.y;
        float2 _1381 = frac(float2(_1376 * _1377, _1376 + _1377));
        float2 _1384 = frac((_1368 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1388 = _1384 + dot(_1384, _1384 + 34.345001220703125f.xx).xx;
        float _1389 = _1388.x;
        float _1390 = _1388.y;
        float2 _1394 = frac(float2(_1389 * _1390, _1389 + _1390));
        float _1400 = _1381.x;
        float _1402 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1400);
        float2 _1403 = ((_1367 - _1368) + ((((_1394 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1406 = _1403.y;
        float2 _1410 = float2(_1403.x * 1.25f, _1406 * ((_1406 < 0.0f) ? 1.25f : 0.75f));
        float _1413 = _1354 + _1400;
        float _1417 = _1344 ? frac(_1413) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1413, 0.0f, 1.0f));
        float _1429 = _1381.y;
        float _1432 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1417) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1417)) * step(0.001000000047497451305389404296875f, smoothstep(_1402, 0.0f, length(_1410)))) * step(_1349, _1429 - 0.100000001490116119384765625f);
        float _1435 = _1432 * _1366;
        float _1443 = _1364.z;
        float2 _1444 = _1357.xy * 1.0f;
        float2 _1445 = floor(_1444);
        float2 _1448 = frac(_1445 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1452 = _1448 + dot(_1448, _1448 + 34.345001220703125f.xx).xx;
        float _1453 = _1452.x;
        float _1454 = _1452.y;
        float2 _1458 = frac(float2(_1453 * _1454, _1453 + _1454));
        float2 _1461 = frac((_1445 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1465 = _1461 + dot(_1461, _1461 + 34.345001220703125f.xx).xx;
        float _1466 = _1465.x;
        float _1467 = _1465.y;
        float2 _1471 = frac(float2(_1466 * _1467, _1466 + _1467));
        float _1477 = _1458.x;
        float _1479 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1477);
        float2 _1480 = ((_1444 - _1445) + ((((_1471 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1483 = _1480.y;
        float2 _1487 = float2(_1480.x * 1.25f, _1483 * ((_1483 < 0.0f) ? 1.25f : 0.75f));
        float _1490 = _1354 + _1477;
        float _1494 = _1344 ? frac(_1490) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1490, 0.0f, 1.0f));
        float _1506 = _1458.y;
        float _1509 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1494) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1494)) * step(0.001000000047497451305389404296875f, smoothstep(_1479, 0.0f, length(_1487)))) * step(_1349, _1506 - 0.100000001490116119384765625f);
        float _1512 = _1509 * _1443;
        float _1520 = _1364.x;
        float2 _1521 = _1357.zy * 1.0f;
        float2 _1522 = floor(_1521);
        float2 _1525 = frac(_1522 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1529 = _1525 + dot(_1525, _1525 + 34.345001220703125f.xx).xx;
        float _1530 = _1529.x;
        float _1531 = _1529.y;
        float2 _1535 = frac(float2(_1530 * _1531, _1530 + _1531));
        float2 _1538 = frac((_1522 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1542 = _1538 + dot(_1538, _1538 + 34.345001220703125f.xx).xx;
        float _1543 = _1542.x;
        float _1544 = _1542.y;
        float2 _1548 = frac(float2(_1543 * _1544, _1543 + _1544));
        float _1554 = _1535.x;
        float _1556 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1554);
        float2 _1557 = ((_1521 - _1522) + ((((_1548 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1560 = _1557.y;
        float2 _1564 = float2(_1557.x * 1.25f, _1560 * ((_1560 < 0.0f) ? 1.25f : 0.75f));
        float _1567 = _1354 + _1554;
        float _1571 = _1344 ? frac(_1567) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1567, 0.0f, 1.0f));
        float _1583 = _1535.y;
        float _1586 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1571) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1571)) * step(0.001000000047497451305389404296875f, smoothstep(_1556, 0.0f, length(_1564)))) * step(_1349, _1583 - 0.100000001490116119384765625f);
        float _1589 = _1586 * _1520;
        float2 _1602 = (float4(((clamp(_1410 / _1402.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1394.x)) * _1432) * _1366, _1435, _1429).xy + float4(((clamp(_1487 / _1479.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1471.x)) * _1509) * _1443, _1512, _1506).xy) + float4(((clamp(_1564 / _1556.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1548.x)) * _1586) * _1520, _1589, _1583).xy;
        float _1604 = max(_1589, max(_1435, _1512));
        float4 _1607 = float4(_1602, _1604, 0.0f);
        float2 _1609 = _1358.xz * 1.0f;
        float2 _1610 = floor(_1609);
        float2 _1613 = frac(_1610 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1617 = _1613 + dot(_1613, _1613 + 34.345001220703125f.xx).xx;
        float _1618 = _1617.x;
        float _1619 = _1617.y;
        float2 _1623 = frac(float2(_1618 * _1619, _1618 + _1619));
        float2 _1626 = frac((_1610 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1630 = _1626 + dot(_1626, _1626 + 34.345001220703125f.xx).xx;
        float _1631 = _1630.x;
        float _1632 = _1630.y;
        float2 _1636 = frac(float2(_1631 * _1632, _1631 + _1632));
        float _1642 = _1623.x;
        float _1644 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1642);
        float2 _1645 = ((_1609 - _1610) + ((((_1636 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1648 = _1645.y;
        float2 _1652 = float2(_1645.x * 1.25f, _1648 * ((_1648 < 0.0f) ? 1.25f : 0.75f));
        float _1655 = _1356 + _1642;
        float _1659 = _1344 ? frac(_1655) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1655, 0.0f, 1.0f));
        float _1671 = _1623.y;
        float _1674 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1659) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1659)) * step(0.001000000047497451305389404296875f, smoothstep(_1644, 0.0f, length(_1652)))) * step(_1349, _1671 - 0.100000001490116119384765625f);
        float _1677 = _1674 * _1366;
        float2 _1682 = _1358.xy * 1.0f;
        float2 _1683 = floor(_1682);
        float2 _1686 = frac(_1683 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1690 = _1686 + dot(_1686, _1686 + 34.345001220703125f.xx).xx;
        float _1691 = _1690.x;
        float _1692 = _1690.y;
        float2 _1696 = frac(float2(_1691 * _1692, _1691 + _1692));
        float2 _1699 = frac((_1683 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1703 = _1699 + dot(_1699, _1699 + 34.345001220703125f.xx).xx;
        float _1704 = _1703.x;
        float _1705 = _1703.y;
        float2 _1709 = frac(float2(_1704 * _1705, _1704 + _1705));
        float _1715 = _1696.x;
        float _1717 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1715);
        float2 _1718 = ((_1682 - _1683) + ((((_1709 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1721 = _1718.y;
        float2 _1725 = float2(_1718.x * 1.25f, _1721 * ((_1721 < 0.0f) ? 1.25f : 0.75f));
        float _1728 = _1356 + _1715;
        float _1732 = _1344 ? frac(_1728) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1728, 0.0f, 1.0f));
        float _1744 = _1696.y;
        float _1747 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1732) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1732)) * step(0.001000000047497451305389404296875f, smoothstep(_1717, 0.0f, length(_1725)))) * step(_1349, _1744 - 0.100000001490116119384765625f);
        float _1750 = _1747 * _1443;
        float2 _1755 = _1358.zy * 1.0f;
        float2 _1756 = floor(_1755);
        float2 _1759 = frac(_1756 * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1763 = _1759 + dot(_1759, _1759 + 34.345001220703125f.xx).xx;
        float _1764 = _1763.x;
        float _1765 = _1763.y;
        float2 _1769 = frac(float2(_1764 * _1765, _1764 + _1765));
        float2 _1772 = frac((_1756 + 114.51399993896484375f.xx) * float2(123.339996337890625f, 456.209991455078125f));
        float2 _1776 = _1772 + dot(_1772, _1772 + 34.345001220703125f.xx).xx;
        float _1777 = _1776.x;
        float _1778 = _1776.y;
        float2 _1782 = frac(float2(_1777 * _1778, _1777 + _1778));
        float _1788 = _1769.x;
        float _1790 = 0.25f * lerp(0.60000002384185791015625f, 1.0f, _1788);
        float2 _1791 = ((_1755 - _1756) + ((((_1782 * 2.0f) - 1.0f.xx) * 0.25f) * 1.0f)) - 0.5f.xx;
        float _1794 = _1791.y;
        float2 _1798 = float2(_1791.x * 1.25f, _1794 * ((_1794 < 0.0f) ? 1.25f : 0.75f));
        float _1801 = _1356 + _1788;
        float _1805 = _1344 ? frac(_1801) : lerp(0.2199999988079071044921875f, 0.85000002384185791015625f, clamp(_1801, 0.0f, 1.0f));
        float _1817 = _1769.y;
        float _1820 = ((smoothstep(0.20000000298023223876953125f, 0.2199999988079071044921875f, _1805) * smoothstep(0.85000002384185791015625f, 0.550000011920928955078125f, _1805)) * step(0.001000000047497451305389404296875f, smoothstep(_1790, 0.0f, length(_1798)))) * step(_1349, _1817 - 0.100000001490116119384765625f);
        float _1823 = _1820 * _1520;
        float2 _1831 = (float4(((clamp(_1652 / _1644.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1636.x)) * _1674) * _1366, _1677, _1671).xy + float4(((clamp(_1725 / _1717.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1709.x)) * _1747) * _1443, _1750, _1744).xy) + float4(((clamp(_1798 / _1790.xx, (-1.0f).xx, 1.0f.xx) * lerp(0.25f, 0.5f, _1782.x)) * _1820) * _1520, _1823, _1817).xy;
        float4 _1836 = float4(_1831, max(_1823, max(_1677, _1750)), 0.0f);
        float _1838 = step(max(float2(_1402 * _1432, _541) * _1366, max(float2(_1479 * _1509, _541) * _1443, float2(_1556 * _1586, _541) * _1520)).x, 0.00999999977648258209228515625f);
        float2 _1842 = _1607.xy + (_1836.xy * _1838);
        float3 _1851 = float3((_1316.xy * 2.0f) - 1.0f.xx, 0.0f) + float3(_1842.x, _1842.y, 0.0f.xxx.z);
        float2 _1855 = float2(0.0f, (_19_m10.x * _19_m92.z) * 0.75f);
        float3 _1858 = float3(_1285.x, 0.0f, _1285.z);
        float3 _1864 = abs(_1858 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_1858, _1858)))) - 0.20000000298023223876953125f.xxx;
        float3 _1867 = max((_1864 * _1864) * _1864, 6.103515625e-05f.xxx);
        float3 _1870 = _1867 / dot(_1867, 1.0f.xxx).xxx;
        float _1889 = _1870.z;
        float _1891 = _1870.x;
        float4 _1893 = (_59.SampleBias(_25, _1301, _19_m16) * _1889) + (_59.SampleBias(_25, _1306, _19_m16) * _1891);
        float2 _1905 = _1851.xy + ((((_1893.xy * 2.0f) - 1.0f.xx) * ((_59.SampleBias(_25, _1301 + _1855, _19_m16).w * _1889) + (_59.SampleBias(_25, _1306 + _1855, _19_m16).w * _1891))) * _1340);
        float3 _1906 = float3(_1905.x, _1905.y, _1851.z);
        float _1907 = _1893.z;
        float _1912 = max(max(max(_1607.zw * step(0.00999999977648258209228515625f, _1604), _1836.zw * _1838).x, step(1.0099999904632568359375f - _1340, _1316.z)), smoothstep(1.0f - _1907, 1.10000002384185791015625f - _1907, _1340) * _1340);
        float2 _1913 = _1905.xy;
        _1906.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_1913, _1913), 0.0f, 1.0f)));
        float3 _1920 = normalize(_1906);
        float3 _1921 = cross(_687, float3(0.0f, 1.0f, 0.0f));
        bool3 _1924 = (dot(_1921, _1921) > 6.103515625e-05f).xxx;
        float3 _1925 = normalize(_1921);
        float3 _1926 = float3(_1924.x ? _1925.x : float3(1.0f, 0.0f, 0.0f).x, _1924.y ? _1925.y : float3(1.0f, 0.0f, 0.0f).y, _1924.z ? _1925.z : float3(1.0f, 0.0f, 0.0f).z);
        float _1937 = min(_619, 0.0500000007450580596923828125f);
        float _1938 = lerp(_619, _1937, _1912);
        float _1955 = lerp(1.0f, 0.5f, (_1328 * (1.0f - _1274)) * (1.0f - _1337));
        _1963 = normalize(lerp(_687, normalize(((_1926 * _1920.x) + (cross(_1926, _687) * _1920.y)) + (_687 * _1920.z)), _1912.xxx));
        _1964 = _1912;
        _1965 = _1937;
        _1966 = _1912;
        _1967 = max(_1938 - ((0.20000000298023223876953125f * _1274) * _1328), min(0.20000000298023223876953125f, _1938));
        _1968 = _676 * _1955;
        _1969 = lerp(_610, _610 * ((smoothstep(0.699999988079071044921875f, 0.300000011920928955078125f, dot(_610, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f))) * 0.5f) + 1.0f).xxx, (_1912 * _1335).xxx) * _1955;
    }
    else
    {
        _1963 = _687;
        _1964 = 0.0f;
        _1965 = 0.00999999977648258209228515625f;
        _1966 = 0.0f;
        _1967 = _619;
        _1968 = _676;
        _1969 = _610;
    }
    float3 _2099;
    float _2100;
    float3 _2101;
    float3 _2102;
    float _2103;
    [branch]
    if ((_726 - _55_m20) > 0.00999999977648258209228515625f)
    {
        bool3 _1974 = _585.xxx;
        float3 _1976 = _10.xzy * float3(1.0f, 1.0f, -1.0f);
        float3 _1977 = float3(_1974.x ? _1976.x : _10.x, _1974.y ? _1976.y : _10.y, _1974.z ? _1976.z : _10.z);
        float3 _1980 = _1977 * _19_m92.z;
        float3 _1982 = float3(_1974.x ? _9.xzy.x : _9.x, _1974.y ? _9.xzy.y : _9.y, _1974.z ? _9.xzy.z : _9.z);
        float3 _1984 = abs(_1982) - 0.20000000298023223876953125f.xxx;
        float3 _1987 = max((_1984 * _1984) * _1984, 6.103515625e-05f.xxx);
        float3 _1990 = _1987 / dot(_1987, 1.0f.xxx).xxx;
        float4 _2013 = ((_60.SampleBias(_25, _1980.xz, _19_m16) * _1990.y) + (_60.SampleBias(_25, _1980.xy, _19_m16) * _1990.z)) + (_60.SampleBias(_25, _1980.zy, _19_m16) * _1990.x);
        float _2014 = _1982.y;
        float _2021 = clamp(_726 + (smoothstep(0.3499999940395355224609375f, 0.20000000298023223876953125f, _1977.y) * clamp(_726 * 3.0f, 0.0f, 1.0f)), 0.0f, 1.0f);
        float _2027 = _2021 * (2.0f - _2021);
        float _2034 = smoothstep(2.0f - _2027, 2.349999904632568359375f - _2027, ((_2014 * 0.64999997615814208984375f) + 0.3499999940395355224609375f) + _2013.z) * ((_617 * _617) * float(gl_FrontFacing));
        float _2046 = lerp(1.0f, 0.5f, ((_2021 * (1.0f - smoothstep(0.3499999940395355224609375f, 0.100000001490116119384765625f, dot(_1969 * (1.0f - _615), float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f))))) * _2013.w) * ((_2014 * 0.25f) + 0.75f));
        float3 _2048 = _2034.xxx;
        float2 _2054 = (_2013.xy * 2.0f) - 1.0f.xx;
        float3 _2055 = float3(_2054.x, _2054.y, _539.z);
        float2 _2056 = _2054.xy;
        _2055.z = max(1.000000016862383526387164645044e-16f, sqrt(1.0f - clamp(dot(_2056, _2056), 0.0f, 1.0f)));
        float2 _2064 = _2055.xy * 2.0f;
        float3 _2066 = lerp(float3(0.0f, 0.0f, 1.0f), float3(_2064.x, _2064.y, _2055.z), _2048);
        float3 _2070 = _2066 * rsqrt(max(6.103515625e-05f, dot(_2066, _2066)));
        float _2071 = _687.y;
        float _2074 = step(0.00999999977648258209228515625f, 1.0f - (_2071 * _2071));
        float _2078 = lerp(_687.z, _2071, _2074);
        float3 _2085 = (float3(0.0f, _2074, 1.0f - _2074) - (_687 * _2078)) * rsqrt(max(9.9999997473787516355514526367188e-05f, 1.0f - (_2078 * _2078)));
        _2099 = ((cross(_2085, _687) * _2070.x) + (_2085 * _2070.y)) + (_687 * _2070.z);
        _2100 = lerp(_1967, 0.89999997615814208984375f, clamp(_2034 * 4.0f, 0.0f, 1.0f));
        _2101 = lerp(_1968 * _2046, 0.3079999983310699462890625f.xxx, _2048);
        _2102 = lerp(_1969 * _2046, 0.87999999523162841796875f.xxx, _2048);
        _2103 = lerp(_615, 0.0f, _2034);
    }
    else
    {
        _2099 = _687;
        _2100 = _1967;
        _2101 = _1968;
        _2102 = _1969;
        _2103 = _615;
    }
    float _2105 = 0.959999978542327880859375f - (_2103 * 0.959999978542327880859375f);
    float3 _2106 = _2102 * _2105;
    float3 _2109 = lerp(0.039999999105930328369140625f.xxx * _614.y, _2102, _2103.xxx);
    float3 _2110 = _2101 * _2105;
    float _2112 = max(_2100 * _2100, 0.0078125f);
    float _2113 = _2112 * _2112;
    float2 _2126 = (_7.xy / max(_7.z, 9.9999999392252902907785028219223e-09f).xx) - (_8.xy / max(_8.z, 9.9999999392252902907785028219223e-09f).xx);
    _2126.y = -_2126.y;
    float2 _2139 = ((sqrt(sqrt(abs(_2126 * 0.5f))) * float2(int2(sign(_2126)))) * 0.5f) + 0.5f.xx;
    float4 _2142 = float4(_2139.x, _2139.y, 0.0f.xxxx.z, 0.0f.xxxx.w);
    _2142.z = 1.0f;
    _2142.w = (_1966 > 0.100000001490116119384765625f) ? 0.699999988079071044921875f : 0.4000000059604644775390625f;
    float3 _2155 = lerp(-_33_m0.xyz, _19_m93.xyz, _19_m83.w.xxx);
    float3 _2159 = normalize(float3(_2155.x, 6.103515625e-05f, _2155.z));
    float3 _2169 = lerp(_33_m3.xyz, _19_m87.xyz, _19_m94.y.xxx);
    float3 _2175 = _2169 * lerp(_33_m3.w, _19_m87.w, _19_m94.w);
    float _2302;
    do
    {
        float _2184 = log2(float(asuint(_22_m0_Element0._m2.z))) - 8.0f;
        float _2301;
        if ((_2184 >= 0.0f) && (_2184 < _39_m18.z))
        {
            int _2192 = int(_2184);
            float _2198 = 1.0f - clamp(dot(_688, SourcePrimaryShadowDirection(_2192).xyz), 0.0f, 0.89999997615814208984375f);
            float4 _2215 = mul(SourcePrimaryShadowTransform(_2192), float4((_627 - (SourcePrimaryShadowDirection(_2192).xyz * (_2198 * SourcePrimaryShadowBias(_2192).x))) + (_688 * (_2198 * SourcePrimaryShadowBias(_2192).y)), 1.0f));
            float _2217 = max(_2215.z, 0.00999999977648258209228515625f);
            float4 _2218 = _2215;
            _2218.z = _2217;
            bool3 _2220 = bool3(_2218.xyz.x <= 0.0f.xxx.x, _2218.xyz.y <= 0.0f.xxx.y, _2218.xyz.z <= 0.0f.xxx.z);
            bool3 _2221 = bool3(_2218.xyz.x >= 1.0f.xxx.x, _2218.xyz.y >= 1.0f.xxx.y, _2218.xyz.z >= 1.0f.xxx.z);
            if (any(bool3(_2220.x || _2221.x, _2220.y || _2221.y, _2220.z || _2221.z)) || ((asuint(_2217) & 2147483647u) > 2139095040u))
            {
                _2302 = 1.0f;
                break;
            }
            float _2242 = 4.0f * _39_m17.x;
            float2 _2243 = (SourcePrimaryShadowRect(_2192).xy + (_2218.xy * SourcePrimaryShadowRect(_2192).zw)).xy;
            int2 _2245 = int2(_690 % uint2(4u, 4u));
            int _2249 = (_2245.x * 4) + _2245.y;
            float2x2 _2256 = float2x2(_494[_2249], float2(-_494[_2249].y, _494[_2249].x));
            float _2258;
            float _2261;
            _2258 = 0.0f;
            _2261 = 0.0f;
            for (uint _2263 = 0u; _2263 < 16u; )
            {
                float4 _2275 = _44.GatherRed(_24, _2243 + (mul(_493[_2263], _2256) * _2242)) - _2217.xxxx;
                float4 _2276 = step(0.0f.xxxx, _2275);
                _2258 += dot(_2275, _2276);
                _2261 += dot(_2276, 1.0f.xxxx);
                _2263++;
                continue;
            }
            float _2287 = (2.0f * clamp(_2261 * 0.015625f, 0.0f, 1.0f)) - 1.0f;
            float _2290 = float(int(sign(_2287)));
            float _2292 = 1.0f - (_2290 * _2287);
            _2301 = min(1.0f, 0.5f - (0.5f * ((1.0f - lerp((_2292 * _2292) * _2292, _2292, clamp((_2258 * (1.0f / _2261)) * (1.0f / _2217), 0.0f, 1.0f))) * _2290)));
        }
        else
        {
            _2301 = 1.0f;
        }
        _2302 = _2301;
        break;
    } while(false);
    float2 _2801;
    do
    {
        if (_39_m7.w >= 0.9900000095367431640625f)
        {
            _2801 = float2(_39_m7.z, 1.0f);
            break;
        }
        int _2315 = int(_39_m7.x);
        bool3 _2317 = (_2315 == 2).xxx;
        float3 _2322 = _627 - float3(_2317.x ? _39_m1_Element0.xyz.x : _17_m11.xyz.x, _2317.y ? _39_m1_Element0.xyz.y : _17_m11.xyz.y, _2317.z ? _39_m1_Element0.xyz.z : _17_m11.xyz.z);
        float _2333 = max(clamp((_39_m6.w - dot(_2322, _2322)) * _39_m6.z, 0.0f, 1.0f), _39_m8.x);
        float _2521;
        bool _2522;
        if (_2333 > 0.0f)
        {
            float _2519;
            bool _2520;
            if (_2315 > 0)
            {
                float3 _2340 = _627 - _39_m1_Element0.xyz;
                float3 _2344 = _627 - _39_m1_Element1.xyz;
                float3 _2348 = _627 - _39_m1_Element2.xyz;
                float3 _2352 = _627 - _39_m1_Element3.xyz;
                float4 _2357 = float4(dot(_2340, _2340), dot(_2344, _2344), dot(_2348, _2348), dot(_2352, _2352));
                float4 _2366 = float4(_39_m1_Element0.w, _39_m1_Element1.w, _39_m1_Element2.w, _39_m1_Element3.w);
                float4 _2368 = float4(bool4(_2357.x < _2366.x, _2357.y < _2366.y, _2357.z < _2366.z, _2357.w < _2366.w));
                float3 _2372 = clamp(_2368.yzw - _2368.xyz, 0.0f.xxx, 1.0f.xxx);
                float _2379 = max(clamp(4.0f - dot(float4(_2368.x, _2372.x, _2372.y, _2372.z), float4(4.0f, 3.0f, 2.0f, 1.0f)), 0.0f, 3.0f), _39_m6.y);
                float4 _2386 = mul(_39_m0[uint(_2379)], float4(_627.x, _732, _627.z, 1.0f));
                float _2389 = _2386.z;
                float4 _2390 = float4(_2386.xy, _2389, _2379);
                float3 _2391 = _2390.xyz;
                bool3 _2392 = bool3(_2391.x <= 0.0f.xxx.x, _2391.y <= 0.0f.xxx.y, _2391.z <= 0.0f.xxx.z);
                bool3 _2393 = bool3(_2391.x >= 1.0f.xxx.x, _2391.y >= 1.0f.xxx.y, _2391.z >= 1.0f.xxx.z);
                bool _2399 = any(bool3(_2392.x || _2393.x, _2392.y || _2393.y, _2392.z || _2393.z)) || ((asuint(_2389) & 2147483647u) > 2139095040u);
                int _2400 = int(_2379);
                float2 _2417 = float4(_39_m3[_2400].xy + (_2390.xy * _39_m3[_2400].zw), _2389, _2379).xy * _39_m4.zw;
                float2 _2419 = floor(_2417 + 0.5f.xx);
                float2 _2420 = _2417 - _2419;
                float _2421 = _2420.x;
                float _2422 = _2421 + 0.5f;
                float _2424 = (_2422 * _2422) * 0.5f;
                float _2427 = min(_2421, 0.0f);
                float _2431 = max(_2421, 0.0f);
                float4 _2435 = float4(_2424 - _2421, (1.0f - _2421) - (_2427 * _2427), (_2421 + 1.0f) - (_2431 * _2431), _2424) * 0.44444000720977783203125f;
                float _2436 = _2420.y;
                float _2437 = _2436 + 0.5f;
                float _2439 = (_2437 * _2437) * 0.5f;
                float _2442 = min(_2436, 0.0f);
                float _2446 = max(_2436, 0.0f);
                float4 _2450 = float4(_2439 - _2436, (1.0f - _2436) - (_2442 * _2442), (_2436 + 1.0f) - (_2446 * _2446), _2439) * 0.44444000720977783203125f;
                float2 _2452 = _2435.yw;
                float2 _2453 = _2435.xz + _2452;
                float2 _2455 = _2450.yw;
                float2 _2456 = _2450.xz + _2455;
                float2 _2462 = ((_2452 / _2453) + float2(-1.5f, 0.5f)) * _39_m4.xx;
                float2 _2464 = ((_2455 / _2456) + float2(-1.5f, 0.5f)) * _39_m4.yy;
                float2 _2466 = _2419 * _39_m4.xy;
                float _2467 = _2462.x;
                float _2468 = _2464.x;
                float _2471 = _2462.y;
                float _2474 = _2464.y;
                float _2479 = _2453.x;
                float _2480 = _2456.x;
                float _2482 = _2453.y;
                float _2484 = _2456.y;
                _2519 = _2399 ? 1.0f : (((((_2479 * _2480) * _40.SampleCmpLevelZero(_26, float3(_2466 + float2(_2467, _2468), _538).xy, _2389)) + ((_2482 * _2480) * _40.SampleCmpLevelZero(_26, float3(_2466 + float2(_2471, _2468), _538).xy, _2389))) + ((_2479 * _2484) * _40.SampleCmpLevelZero(_26, float3(_2466 + float2(_2467, _2474), _538).xy, _2389))) + ((_2482 * _2484) * _40.SampleCmpLevelZero(_26, float3(_2466 + float2(_2471, _2474), _538).xy, _2389)));
                _2520 = _2399;
            }
            else
            {
                _2519 = 1.0f;
                _2520 = false;
            }
            _2521 = _2519;
            _2522 = _2520;
        }
        else
        {
            _2521 = 1.0f;
            _2522 = false;
        }
        float _2719;
        float _2720;
        if ((_2333 < 1.0f) || (_39_m8.x > 0.5f))
        {
            float _2530 = 1.0f - clamp(dot(_688, _33_m0.xyz), 0.0f, 0.89999997615814208984375f);
            float4 _2547 = float4((_627 - (_33_m0.xyz * (_2530 * _39_m22.x))) + (_688 * (_2530 * _39_m22.y)), 1.0f);
            float4 _2548 = mul(_39_m21, _2547);
            float2 _2549 = _2548.xy;
            float _2717;
            if (all(bool2(_2549.x > 0.0f.xx.x, _2549.y > 0.0f.xx.y)) && all(bool2(_2549.x < 1.0f.xx.x, _2549.y < 1.0f.xx.y)))
            {
                uint _2568 = clamp(uint((floor(_2548.y * _39_m23.z) + _2548.x) * _39_m23.y), 0u, 127u);
                uint _2572 = asuint(_39_m25[_2568].x);
                float2 _2573 = spvUnpackHalf2x16(_2572);
                float _2574 = _2573.x;
                float _2716;
                if (_2574 >= 0.0f)
                {
                    float4x4 _2583 = _39_m20;
                    _2583[0].w = _39_m25[_2568].y;
                    _2583[1].w = _39_m25[_2568].z;
                    _2583[2].w = _39_m25[_2568].w;
                    float4 _2590 = mul(_2583, _2547);
                    float3 _2591 = _2590.xyz;
                    float _2715;
                    if (all(bool3(_2591.x > 0.0f.xxx.x, _2591.y > 0.0f.xxx.y, _2591.z > 0.0f.xxx.z)) && all(bool3(_2591.x < 1.0f.xxx.x, _2591.y < 1.0f.xxx.y, _2591.z < 1.0f.xxx.z)))
                    {
                        float2 _2603 = (_2590.xy * _39_m22.zw) + float2(_2574, spvUnpackHalf2x16(_2572 >> 16u).x);
                        float _2608 = _2590.z;
                        float2 _2614 = float4(_2603, _2608, 1.0f).xy * _39_m24.zw;
                        float2 _2616 = floor(_2614 + 0.5f.xx);
                        float2 _2617 = _2614 - _2616;
                        float _2618 = _2617.x;
                        float _2619 = _2618 + 0.5f;
                        float _2621 = (_2619 * _2619) * 0.5f;
                        float _2624 = min(_2618, 0.0f);
                        float _2628 = max(_2618, 0.0f);
                        float4 _2632 = float4(_2621 - _2618, (1.0f - _2618) - (_2624 * _2624), (_2618 + 1.0f) - (_2628 * _2628), _2621) * 0.44444000720977783203125f;
                        float _2633 = _2617.y;
                        float _2634 = _2633 + 0.5f;
                        float _2636 = (_2634 * _2634) * 0.5f;
                        float _2639 = min(_2633, 0.0f);
                        float _2643 = max(_2633, 0.0f);
                        float4 _2647 = float4(_2636 - _2633, (1.0f - _2633) - (_2639 * _2639), (_2633 + 1.0f) - (_2643 * _2643), _2636) * 0.44444000720977783203125f;
                        float2 _2649 = _2632.yw;
                        float2 _2650 = _2632.xz + _2649;
                        float2 _2652 = _2647.yw;
                        float2 _2653 = _2647.xz + _2652;
                        float2 _2659 = ((_2649 / _2650) + float2(-1.5f, 0.5f)) * _39_m24.xx;
                        float2 _2661 = ((_2652 / _2653) + float2(-1.5f, 0.5f)) * _39_m24.yy;
                        float2 _2663 = _2616 * _39_m24.xy;
                        float _2664 = _2659.x;
                        float _2665 = _2661.x;
                        float _2668 = _2659.y;
                        float _2671 = _2661.y;
                        _2715 = ((((_2650.x * _2653.x) * _46.SampleCmpLevelZero(_26, float3(_2663 + float2(_2664, _2665), _538).xy, _2608)) + ((_2650.y * _2653.x) * _46.SampleCmpLevelZero(_26, float3(_2663 + float2(_2668, _2665), _538).xy, _2608))) + ((_2650.x * _2653.y) * _46.SampleCmpLevelZero(_26, float3(_2663 + float2(_2664, _2671), _538).xy, _2608))) + ((_2650.y * _2653.y) * _46.SampleCmpLevelZero(_26, float3(_2663 + float2(_2668, _2671), _538).xy, _2608));
                    }
                    else
                    {
                        _2715 = 1.0f;
                    }
                    _2716 = _2715;
                }
                else
                {
                    _2716 = 1.0f;
                }
                _2717 = _2716;
            }
            else
            {
                _2717 = 1.0f;
            }
            _2719 = _2522 ? _2717 : _2521;
            _2720 = _2717;
        }
        else
        {
            _2719 = _2521;
            _2720 = 1.0f;
        }
        float _2723 = lerp(lerp(_2720, _2719, _2333), min(_2720, _2719), _39_m8.x);
        float _2796;
        if (_2723 > 0.001000000047497451305389404296875f)
        {
            float3 _2758 = _627 - _19_m65.xyz;
            float2 _2763 = (_2758 + (_19_m68.xyz * _2758.y)).xz * _19_m66.z;
            float2 _2764 = _19_m67.xy * _19_m77.w;
            float3 _2771 = _627 - _19_m69.xyz;
            float2 _2779 = _19_m69.w.xx;
            float4 _2786 = _45.SampleLevel(_25, lerp(_2763 * _19_m67.w, (_2771 + (_19_m68.xyz * _2771.y)).xz * _19_m70.x, _2779) + lerp(_2764, _19_m70.yz * _19_m77.w, _2779), 0.0f);
            _2796 = _2723 * lerp(1.0f, lerp(_45.SampleLevel(_25, _2763 + _2764, 0.0f).x, lerp(_2786.x, _2786.y, _19_m69.w), smoothstep(_19_m66.x, _19_m66.y, length(_2758.xz))), _19_m67.z);
        }
        else
        {
            _2796 = _2723;
        }
        _2801 = float2(lerp(_2796, _39_m7.z, _39_m7.w), _2796);
        break;
    } while(false);
    float _2805 = lerp(1.0f, _2302, _39_m6.x);
    float _2809 = lerp(lerp(1.0f, _2801.x, _39_m6.x), 1.0f, _19_m83.z);
    float _2810 = dot(_2099, _2155);
    float3 _2817 = _2110 * _19_m82.z;
    float3 _2818 = _2817 * 0.64999997615814208984375f;
    float _2822 = dot(_2106, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _2835 = clamp(-dot(_2159.xz, normalize(_700.xz)), 0.0f, 1.0f);
    float _2839 = 1.0f - _19_m94.x;
    float4 _2853 = _56.SampleLevel(_24, float2((clamp(lerp(_2810, ((-_2810) * ((_2810 * 0.5f) - 1.0f)) + 0.5f, (_2835 * smoothstep(0.25f, 0.75f, 1.0f - abs(_700.y))) * _2839) + (_19_m93.w * _19_m94.x), -1.0f, 1.0f) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2854 = _2853.w;
    float _2856 = _2853.x;
    float _2857 = _2853.y;
    float _2858 = _2853.z;
    float _2863 = max(max(_2856, _2857), _2858) - min(min(_2856, _2857), _2858);
    float4 _2871 = _56.SampleLevel(_24, float2((dot(_2099, _700) * 0.5f) + 0.5f, 0.5f), 0.0f);
    float _2872 = _2871.w;
    float _2873 = _617 * _2805;
    float _2880 = min(min(_2805, _617), _2854);
    float _2881 = _2872 * _2873;
    float3 _2885 = ((clamp(dot(_687, _19_m88.xyz) + _19_m89.x, 0.0f, 1.0f) * _19_m89.y) + _19_m89.z).xxx * lerp(_1242, 1.0f.xxx, (_19_m83.y * _2880).xxx);
    float3 _2887 = _2880.xxx;
    float3 _2910 = _2809.xxx;
    float3 _2911 = lerp((_2885 * lerp(min(lerp(0.64999997615814208984375f, 1.0f, _1243), 1.5f), clamp(_1243, 1.25f, 1.75f), _19_m83.x)) * _19_m82.w, (lerp(dot(_2175, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2175, _2887) + ((_2885 * clamp(_1243, 0.0f, 1.5f)) * ((1.0f - _19_m94.y).xxx + (_2169 * _19_m94.y)))) * _19_m82.y, _2910);
    float3 _2912 = lerp(lerp(lerp(dot(_2818, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _2818, 1.2000000476837158203125f.xxx), _2817, clamp((_2873 * _2872) + _2854, 0.0f, 1.0f).xxx), _2106, _2887);
    float3 _2918 = _2912 * ((1.0f - _2863).xxx + (_2853.xyz * _2863));
    float3 _2927 = lerp(lerp(_2817, lerp(_2822.xxx, _2106, 1.2000000476837158203125f.xxx), _2881.xxx), _2918 * clamp(dot(_2912, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)) * (1.0f / max(dot(_2918, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)), 0.001000000047497451305389404296875f)), 0.0f, 1.5f), _2910);
    float4 _2931 = float4(_2927, _2809);
    float _2933 = lerp(_2881, _2880, _2809);
    float _2936 = lerp(_19_m82.z, 1.0f, _2933);
    float3 _2944 = float3(_700.x, lerp(0.5f, _2155.y, _2809), _700.z);
    float _2957 = clamp(dot(_1963, _576), 0.0f, 1.0f);
    float _2958 = dot(_1963, normalize(((_2155 * _2809) + ((_2944 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_2944, _2944)))) * 2.0f)) + (_576 * (2.0f + _2809))));
    float _2962 = (((_2958 * _2113) - _2958) * _2958) + 1.0f;
    float _2963 = _2962 * _2962;
    float _2966 = (_2113 != _2963) ? (_2113 / _2963) : 1.0f;
    float _2967 = 2.0f * _2957;
    float _2969 = (1.0f + _2957) - _2957;
    float _2978 = _2957 * _2957;
    float3 _2990 = _2109 * _57.SampleLevel(_24, float2(lerp(_2966 / min(1.0f / (_2113 + 9.9999997473787516355514526367188e-05f), 65504.0f), _2978, _55_m4), _2100 * (1.0f - _2103)), 0.0f).xyz;
    float3 _2992 = lerp(_2109, _2990, _55_m4.xxx);
    float _3005 = (1.0f - _55_m6) + (_623 * _55_m6);
    float3 _3007 = ((_2911 * _2927) * _3005) + (((_2990 * clamp((_2966 * (0.5f / ((_2967 + (_2112 * _2969)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * ((_2911 * (((_2933 * 0.5f) + 0.5f) * _2936)) * 1.0f)) * _19_m95.w);
    float _3008 = dot(_3007, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f));
    float _3011 = clamp(_3008 - 0.5f, 0.0f, 0.5f);
    float3 _3047 = normalize(cross(_700, lerp(float3(_19_m91.xy, 0.0f), (float3(_17_m0[0].x, _17_m0[0].y, _17_m0[0].z) * _19_m91.x) + (float3(_17_m0[1].x, _17_m0[1].y, _17_m0[1].z) * _19_m91.y), _19_m97.w.xxx)));
    float _3053 = dot(_576, _2099);
    float _3055 = 1.0f - abs(_3053);
    float _3077 = dot(_2159, _2099);
    float _3089 = 1.0f - _2809;
    float _3116 = lerp(_2100, _1965, _1964);
    float _3117 = _3116 * _3116;
    float _3118 = _2978 * _2957;
    float2 _3119 = float2(1.0f, _2957);
    float2 _3122 = float2(1.0f, _3117);
    float3 _3125 = float3(1.0f, _3117, (_3117 * _3117) * _3117);
    float _3130 = dot(mul(_3119, float2x2(float2(0.0365463010966777801513671875f, 9.0631999969482421875f), float2(3.3270699977874755859375f, -9.0475597381591796875f))), _3122) / dot(mul(float3(1.0f, _2978, _3118), float3x3(float3(1.0f, 9.044010162353515625f, 5.565889835357666015625f), float3(3.596849918365478515625f, -16.3173999786376953125f, 19.788600921630859375f), float3(-1.36772000789642333984375f, 9.2294902801513671875f, -20.212299346923828125f))), _3125);
    float _3135 = dot(mul(_3119, float2x2(float2(0.99044001102447509765625f, 1.29677999019622802734375f), float2(-1.28514003753662109375f, -0.755906999111175537109375f))), _3122) / dot(mul(float3(1.0f, _2957, _3118), float3x3(float3(1.0f, 20.3225002288818359375f, 121.5630035400390625f), float3(2.9233798980712890625f, -27.0301990509033203125f, 626.1300048828125f), float3(59.41880035400390625f, 222.5919952392578125f, 316.62701416015625f))), _3125);
    float3 _3138 = (_2992 * _3130) + _3135.xxx;
    float _3139 = _3130 + _3135;
    float3 _3145 = -_576;
    float3 _3146 = reflect(_3145, _1963);
    float _3151 = _3146.x;
    float _3153 = _3146.z;
    float3 _3156 = _3146;
    _3156.x = (_3151 * _19_m98.y) + (_3153 * _19_m98.x);
    _3156.z = (_3153 * _19_m98.y) - (_3151 * _19_m98.x);
    float3 _3177 = lerp(_3008.xxx, _3007, ((_3011 * _3011) + 1.0f).xxx) + (((((_19_m90.xyz * smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, _19_m91.w), lerp(0.89999997615814208984375f, 0.5f, _19_m91.w), _3055)) * _19_m90.w) * min(min(clamp(dot(_634, _3047) + 1.0f, 0.0f, 1.0f), _617), _2805)) * (lerp(0.25f.xxx, _2106, _19_m91.z.xxx) * clamp(dot(_3047, _2099), 0.0f, 1.0f))) + ((((((lerp(_1241 * (1.0f / max(max(max(_1241.x, _1241.y), _1241.z) * 0.5f, 1.0f)), _2175, _2910) * clamp(lerp(dot(_1240.xyz, _2099) * _1240.w, ((-_3077) * ((_3077 * 0.5f) - 1.0f)) + 0.5f, _2809), 0.0f, 1.0f)) * ((_3089 + (_2835 * _2809)) * _2839)) * smoothstep(0.60000002384185791015625f, 0.800000011920928955078125f, _3055)) * min(_617, _2805)) * (_3089 + (smoothstep(0.100000001490116119384765625f, 0.039999999105930328369140625f, _2822) * _2809))) * max(0.1500000059604644775390625f.xxx, _2106)));
    float2 _3179 = float2(_690);
    float2 _3181 = floor(_3179 * 0.03125f);
    int _3189 = int((_3181.x + (_3181.y * _35_m9)) * 8.0f);
    float _3196 = floor(_557 - (_19_m3.y * _35_m15));
    float _3200 = clamp(_3196, 0.0f, _35_m11 - 1.0f);
    int _3202 = int(_3200 * 8.0f);
    float3 _3204;
    _3204 = _3177 + (((_65.SampleLevel(_24, _3156, (1.2000000476837158203125f * log2(max(_3116, 0.001000000047497451305389404296875f))) + 5.0f).xyz * ((_3138 + ((_2992 * ((1.0f - _3139) / _3139)) * _3138)) * 1.0f)) * ((clamp(_1243, 0.5f, 1.5f) * _19_m82.w) * _2936)) * _1242);
    float3 _3205;
    [loop]
    for (int _3207 = 0; _3207 < int(SourceLightWordCount()); _3204 = _3205, _3207++)
    {
        uint _3228 = SourceLightMask(uint(_3207));
        uint _3229 = uint(_3207);
        _3205 = _3204;
        uint _3234;
        float3 _3231;
        [loop]
        for (uint _3233 = _3228; _3233 != 0u; _3205 = _3231, _3233 = _3234)
        {
            uint _3238 = firstbitlow(_3233);
            _3234 = _3233 ^ (1u << (_3238 & 31u));
            int _3244 = int((32u * _3229) + _3238) * 8;
            int _3247 = _3244 + 1;
            int _3250 = _3244 + 2;
            int _3253 = _3244 + 3;
            int _3256 = _3244 + 4;
            int _3259 = _3244 + 5;
            int _3262 = _3244 + 6;
            int _3265 = _3244 + 7;
            uint _3269 = uint(SourceLightRecord(_3259).w);
            float _3344;
            if ((_3269 & 1u) == 1u)
            {
                uint _3275 = asuint(SourceLightRecord(_3259).x);
                uint _3282 = asuint(SourceLightRecord(_3259).y);
                uint _3289 = asuint(SourceLightRecord(_3259).z);
                uint _3296 = asuint(SourceLightRecord(_3262).x);
                uint _3303 = asuint(SourceLightRecord(_3262).y);
                uint _3310 = asuint(SourceLightRecord(_3262).z);
                float3 _3329 = abs(mul(float4(_627 - SourceLightRecord(_3247).xyz, 1.0f), float4x4(float4(spvUnpackHalf2x16(_3275).x, spvUnpackHalf2x16(_3289).x, spvUnpackHalf2x16(_3303).x, 0.0f), float4(spvUnpackHalf2x16(_3275 >> 16u).x, spvUnpackHalf2x16(_3289 >> 16u).x, spvUnpackHalf2x16(_3303 >> 16u).x, 0.0f), float4(spvUnpackHalf2x16(_3282).x, spvUnpackHalf2x16(_3296).x, spvUnpackHalf2x16(_3310).x, 0.0f), float4(spvUnpackHalf2x16(_3282 >> 16u).x, spvUnpackHalf2x16(_3296 >> 16u).x, spvUnpackHalf2x16(_3310 >> 16u).x, 0.0f))).xyz);
                float _3336 = SourceLightRecord(_3265).x * 0.5f;
                float _3342 = 1.0f - clamp((max(max(_3329.x, _3329.y), _3329.z) - (_3336 + 0.5f)) / (0.5f - _3336), 0.0f, 1.0f);
                _3344 = _3342 * _3342;
            }
            else
            {
                _3344 = 1.0f;
            }
            if (false || (_3344 < 0.001000000047497451305389404296875f))
            {
                _3231 = _3205;
                continue;
            }
            float3 _4139;
            do
            {
                uint _3352 = uint(SourceLightRecord(_3244).w);
                [branch]
                if (_3352 >= 4u)
                {
                    _4139 = _3205;
                    break;
                }
                float3 _4138;
                if (SourceLightRecord(_3244).w < 1.5f)
                {
                    float3 _4137;
                    do
                    {
                        uint _3363 = asuint(SourceLightRecord(_3253).w);
                        if ((_3363 == 16u) || ((SourceLightRecord(_3253).z + _19_m94.z) < 0.5f))
                        {
                            _4137 = _3205;
                            break;
                        }
                        bool _3374 = (_3352 & 1u) == 0u;
                        bool _3378 = (!_3374) && (SourceLightRecord(_3250).z > 0.0f);
                        bool _3379 = _3363 == 4u;
                        float _3380 = float(_3374);
                        float _3388 = (0.5f + (0.5f * SourceLightRecord(_3250).y)) - abs(SourceLightRecord(_3250).x);
                        float _3389 = SourceLightRecord(_3250).y - _3388;
                        float _3396 = abs(max((1.0f - abs(_3388)) - abs(_3389), 0.00048828125f));
                        float3 _3400 = normalize(float3(_3388, _3389, (SourceLightRecord(_3250).x >= 0.0f) ? _3396 : (-_3396)));
                        float _3406 = lerp(SourceLightRecord(_3262).w, max(2.0f * SourceLightRecord(_3256).y, 0.100000001490116119384765625f), float(_3379));
                        float3 _3411 = SourceLightRecord(_3247).xyz - _627;
                        float3 _3412 = -_3400;
                        float3 _3417 = lerp(_3411, _3412 * dot(_3411, _3412), (float(_3379 && (SourceLightRecord(_3256).z > 0.5f)) * _3380).xxx);
                        float _3418 = dot(_3417, _3417);
                        float _3419 = rsqrt(_3418);
                        float3 _3420 = _3417 * _3419;
                        float3 _3453;
                        float _3454;
                        if (_3378)
                        {
                            float3 _3424 = (_3400 * SourceLightRecord(_3250).z) * 0.5f;
                            float3 _3425 = _3417 - _3424;
                            float3 _3426 = _3417 + _3424;
                            float _3427 = length(_3425);
                            float _3428 = length(_3426);
                            float3 _3437 = normalize(cross(cross(_3400, _3420), _3400));
                            _3453 = _3437;
                            _3454 = ((1.0f / ((((_3427 * _3428) + dot(_3425, _3426)) * 0.5f) + 1.0f)) * clamp(0.5f * ((dot(_3437, _3425) / _3427) + (dot(_3437, _3426) / _3428)), 0.0f, 1.0f)) * (1.0f / clamp(1.0f + (0.5f * clamp(SourceLightRecord(_3250).z * _3419, 0.0f, 1.0f)), 0.0f, 1.0f));
                        }
                        else
                        {
                            _3453 = _3420;
                            _3454 = 1.0f;
                        }
                        float _3476;
                        if (_3406 < 0.0f)
                        {
                            float _3464 = _3418 * (SourceLightRecord(_3247).w * SourceLightRecord(_3247).w);
                            float _3467 = clamp(1.0f - (_3464 * _3464), 0.0f, 1.0f);
                            _3476 = lerp(1.0f / (_3418 + 1.0f), _3454, float(_3378)) * (_3467 * _3467);
                        }
                        else
                        {
                            float3 _3470 = _3417 * SourceLightRecord(_3247).w;
                            _3476 = _3454 * pow(1.0f - clamp(dot(_3470, _3470), 0.0f, 1.0f), _3406);
                        }
                        float _3481 = clamp((dot(_3453, _3412) - SourceLightRecord(_3250).z) * SourceLightRecord(_3250).w, 0.0f, 1.0f);
                        float _3484 = _3476 * lerp(1.0f, _3481 * _3481, _3380);
                        int _3486 = int(SourceLightRecord(_3265).w);
                        float _3590;
                        if ((!_3378) && (_3486 >= 0))
                        {
                            uint _3492 = uint(_3486);
                            float2 _3583;
                            [branch]
                            if (_3380 != 0.0f)
                            {
                                float4 _3504 = mul(_68_m1[_3492], float4(_627.x, _732, _627.z, 1.0f));
                                _3583 = _68_m0[_3492].xy + (clamp(_3504.xy / _3504.w.xx, 0.0f.xx, 1.0f.xx) * _68_m0[_3492].zw);
                            }
                            else
                            {
                                float3 _3524 = mul(float4(-_3417, 0.0f), _68_m1[_3492]).xyz;
                                float3 _546 = _3524;
                                float3 _545 = _3524;
                                float3 _544 = abs(_3524);
                                uint _3533 = uint(int(_544.y > _544.x));
                                uint _3539 = (_544.z > _544[_3533]) ? 2u : _3533;
                                uint _3545 = (_3539 * 2u) + uint(_545[_3539] < 0.0f);
                                float _3549 = abs(_546[_3545 / 2u]);
                                float _3569 = 0.5f - (0.000244140625f / _68_m0[_3492].w);
                                _3583 = _68_m0[_3492].xy + (clamp(float2((float(_3545) + ((((_546[uint(_495[_3545].x)] * _496[_3545].x) / _3549) * _3569) + 0.5f)) * 0.16666667163372039794921875f, 0.5f - (((_546[uint(_495[_3545].y)] * _496[_3545].y) / _3549) * _3569)), 0.0f.xx, 1.0f.xx) * _68_m0[_3492].zw);
                            }
                            _3590 = _3484 * _66.SampleLevel(_24, _3583, 0.0f).x;
                        }
                        else
                        {
                            _3590 = _3484;
                        }
                        float _3591 = _3590 * _3344;
                        float3 _4136;
                        do
                        {
                            float3 _4135;
                            [branch]
                            if (_3591 > 9.9999997473787516355514526367188e-05f)
                            {
                                [branch]
                                if (_3379)
                                {
                                    _4136 = lerp(_3205, SourceLightRecord(_3244).xyz, (_3591 * (SourceLightRecord(_3256).x * ((1.0f - SourceLightRecord(_3256).w) + (smoothstep(-0.5f, 0.5f, dot(_688, _3453)) * SourceLightRecord(_3256).w)))).xxx);
                                    break;
                                }
                                float _3611 = dot(_2099, _3453);
                                float _3612 = clamp(_3611, 0.0f, 1.0f);
                                float _4011;
                                if (_3363 != 0u)
                                {
                                    bool _3618 = _3374 || ((_3269 & 2u) != 0u);
                                    int _3668;
                                    if (_3618)
                                    {
                                        _3668 = int(SourceLightRecord(_3253).x);
                                    }
                                    else
                                    {
                                        uint _3625 = asuint(SourceLightRecord(_3250).w);
                                        uint _3626 = asuint(SourceLightRecord(_3253).x);
                                        float3 _3627 = _627 - SourceLightRecord(_3247).xyz;
                                        float3 _3628 = abs(_3627);
                                        float _3629 = _3628.x;
                                        float _3630 = _3628.y;
                                        float _3632 = _3628.z;
                                        int _3665;
                                        if ((_3629 > _3630) && (_3629 > _3632))
                                        {
                                            _3665 = int((_3627.x > 0.0f) ? (_3625 & 1023u) : ((_3625 >> 10u) & 1023u));
                                        }
                                        else
                                        {
                                            int _3664;
                                            if (_3630 > _3632)
                                            {
                                                _3664 = int((_3627.y > 0.0f) ? ((_3625 >> 20u) & 1023u) : (_3626 & 1023u));
                                            }
                                            else
                                            {
                                                _3664 = int((_3627.z > 0.0f) ? ((_3626 >> 10u) & 1023u) : ((_3626 >> 20u) & 1023u));
                                            }
                                            _3665 = _3664;
                                        }
                                        _3668 = (_3665 == 1023) ? (-1) : _3665;
                                    }
                                    bool _3669 = _3668 >= 0;
                                    float _4010;
                                    if (_3669)
                                    {
                                        float3 _3673 = _627 - SourceLightRecord(_3247).xyz;
                                        uint _3683 = asuint(_39_m11.x) + (uint(_3668) * 96u);
                                        uint _3685 = (_3683 + 64u) >> 2u;
                                        uint _3688 = _3685 + 1u;
                                        uint _3691 = _3685 + 2u;
                                        uint _3694 = _3685 + 3u;
                                        float4 _3698 = asfloat(uint4(_43.Load<uint>(_3685 * 4 + 0), _43.Load<uint>(_3688 * 4 + 0), _43.Load<uint>(_3691 * 4 + 0), _43.Load<uint>(_3694 * 4 + 0)));
                                        uint _3706 = _3683 >> 2u;
                                        uint _3721 = (_3683 + 16u) >> 2u;
                                        uint _3736 = (_3683 + 32u) >> 2u;
                                        uint _3751 = (_3683 + 48u) >> 2u;
                                        float4 _3771 = mul(transpose(float4x4(asfloat(uint4(_43.Load<uint>(_3706 * 4 + 0), _43.Load<uint>((_3706 + 1u) * 4 + 0), _43.Load<uint>((_3706 + 2u) * 4 + 0), _43.Load<uint>((_3706 + 3u) * 4 + 0))), asfloat(uint4(_43.Load<uint>(_3721 * 4 + 0), _43.Load<uint>((_3721 + 1u) * 4 + 0), _43.Load<uint>((_3721 + 2u) * 4 + 0), _43.Load<uint>((_3721 + 3u) * 4 + 0))), asfloat(uint4(_43.Load<uint>(_3736 * 4 + 0), _43.Load<uint>((_3736 + 1u) * 4 + 0), _43.Load<uint>((_3736 + 2u) * 4 + 0), _43.Load<uint>((_3736 + 3u) * 4 + 0))), asfloat(uint4(_43.Load<uint>(_3751 * 4 + 0), _43.Load<uint>((_3751 + 1u) * 4 + 0), _43.Load<uint>((_3751 + 2u) * 4 + 0), _43.Load<uint>((_3751 + 3u) * 4 + 0))))), float4((_627 - ((_3673 * rsqrt(max(1.1754943508222875079687365372222e-38f, dot(_3673, _3673)))) * _3698.x)) + (_688 * (_3698.y * 5.0f)), 1.0f));
                                        float3 _3775 = _3771.xyz / _3771.w.xxx;
                                        uint _3777 = (_3683 + 80u) >> 2u;
                                        float4 _3790 = asfloat(uint4(_43.Load<uint>(_3777 * 4 + 0), _43.Load<uint>((_3777 + 1u) * 4 + 0), _43.Load<uint>((_3777 + 2u) * 4 + 0), _43.Load<uint>((_3777 + 3u) * 4 + 0)));
                                        float2 _3791 = _3775.xy;
                                        float2 _3793 = _3790.xy;
                                        float3 _3797 = _3775.xyz;
                                        bool3 _3798 = bool3(_3797.x <= 0.0f.xxx.x, _3797.y <= 0.0f.xxx.y, _3797.z <= 0.0f.xxx.z);
                                        bool3 _3799 = bool3(_3797.x >= 1.0f.xxx.x, _3797.y >= 1.0f.xxx.y, _3797.z >= 1.0f.xxx.z);
                                        float _3802 = _3775.z;
                                        float2 _3813 = ((_3791 * (_3790.zw - _3793)) + _3793).xy * _39_m10.zw;
                                        float2 _3815 = floor(_3813 + 0.5f.xx);
                                        float2 _3816 = _3813 - _3815;
                                        float _3817 = _3816.x;
                                        float _3818 = _3817 + 0.5f;
                                        float _3819 = _3818 * _3818;
                                        float _3822 = 1.0f - _3817;
                                        float _3823 = min(_3817, 0.0f);
                                        float _3826 = _3817 + 1.0f;
                                        float _3827 = max(_3817, 0.0f);
                                        float _3838 = _3816.y;
                                        float _3839 = _3838 + 0.5f;
                                        float _3840 = _3839 * _3839;
                                        float _3843 = 1.0f - _3838;
                                        float _3844 = min(_3838, 0.0f);
                                        float _3847 = _3838 + 1.0f;
                                        float _3848 = max(_3838, 0.0f);
                                        float3 _3860 = float3(0.1599999964237213134765625f * _3822, 0.1599999964237213134765625f * ((_3826 - (_3827 * _3827)) + 1.0f), _3819 * 0.07999999821186065673828125f);
                                        float3 _3861 = float3(0.1599999964237213134765625f * ((_3819 * 0.5f) - _3817), 0.1599999964237213134765625f * ((_3822 - (_3823 * _3823)) + 1.0f), 0.1599999964237213134765625f * _3826) + _3860;
                                        float3 _3863 = float3(0.1599999964237213134765625f * _3843, 0.1599999964237213134765625f * ((_3847 - (_3848 * _3848)) + 1.0f), _3840 * 0.07999999821186065673828125f);
                                        float3 _3864 = float3(0.1599999964237213134765625f * ((_3840 * 0.5f) - _3838), 0.1599999964237213134765625f * ((_3843 - (_3844 * _3844)) + 1.0f), 0.1599999964237213134765625f * _3847) + _3863;
                                        float3 _3870 = ((_3860 / _3861) + float3(-2.5f, -0.5f, 1.5f)) * _39_m10.xxx;
                                        float3 _3872 = ((_3863 / _3864) + float3(-2.5f, -0.5f, 1.5f)) * _39_m10.yyy;
                                        float2 _3874 = _3815 * _39_m10.xy;
                                        float _3875 = _3870.x;
                                        float _3876 = _3872.x;
                                        float _3879 = _3870.y;
                                        float _3882 = _3870.z;
                                        float _3885 = _3872.y;
                                        float _3892 = _3872.z;
                                        float _3899 = _3861.x;
                                        float _3900 = _3864.x;
                                        float _3902 = _3861.y;
                                        float _3904 = _3861.z;
                                        float _3906 = _3864.y;
                                        float _3910 = _3864.z;
                                        float _3968 = (((((((_3899 * _3900) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3875, _3876), _538).xy, _3802)) + ((_3902 * _3900) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3879, _3876), _538).xy, _3802))) + ((_3904 * _3900) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3882, _3876), _538).xy, _3802))) + ((_3899 * _3906) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3875, _3885), _538).xy, _3802))) + ((_3902 * _3906) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3879, _3885), _538).xy, _3802))) + ((_3904 * _3906) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3882, _3885), _538).xy, _3802))) + ((_3899 * _3910) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3875, _3892), _538).xy, _3802));
                                        float4 _3991 = asfloat(uint4(_43.Load<uint>(_3685 * 4 + 0), _43.Load<uint>(_3688 * 4 + 0), _43.Load<uint>(_3691 * 4 + 0), _43.Load<uint>(_3694 * 4 + 0)));
                                        float _3992 = _3991.w;
                                        float2 _3994 = min(_3791, 1.0f.xx - _3791);
                                        _4010 = _3669 ? lerp(1.0f, (any(bool3(_3798.x || _3799.x, _3798.y || _3799.y, _3798.z || _3799.z)) || ((asuint(_3802) & 2147483647u) > 2139095040u)) ? 1.0f : ((_3968 + ((_3902 * _3910) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3879, _3892), _538).xy, _3802))) + ((_3904 * _3910) * _41.SampleCmpLevelZero(_26, float3(_3874 + float2(_3882, _3892), _538).xy, _3802))), _3618 ? min(_3992, smoothstep(0.0f, 0.0500000007450580596923828125f, min((_3991.z - _3771.w) * 0.25f, min(_3994.x, _3994.y)))) : _3992) : 1.0f;
                                    }
                                    else
                                    {
                                        _4010 = clamp(dot(_634, _3453) + 1.0f, 0.0f, 1.0f);
                                    }
                                    _4011 = _4010;
                                }
                                else
                                {
                                    _4011 = 1.0f;
                                }
                                float _4091;
                                float3 _4092;
                                float _4093;
                                float3 _4094;
                                float3 _4095;
                                float _4096;
                                float _4097;
                                [branch]
                                if (_3363 == 0u)
                                {
                                    float3 _4017 = SourceLightRecord(_3244).xyz * _3591;
                                    _4091 = _3591;
                                    _4092 = (SourceLightRecord(_3244).xyz * ((1.0f - SourceLightRecord(_3256).y) + ((1.0f / max(1.0f, max(max(_4017.x, _4017.y), _4017.z) * lerp(0.75f, 0.5f, _3089))) * SourceLightRecord(_3256).y))) * lerp(0.25f * SourceLightRecord(_3256).x, 1.0f, clamp(_3611 + 0.5f, 0.0f, 1.0f));
                                    _4093 = _3612;
                                    _4094 = _2931.xyz;
                                    _4095 = _2931.xyz;
                                    _4096 = 1.0f;
                                    _4097 = 0.0f;
                                }
                                else
                                {
                                    float _4085;
                                    float _4086;
                                    float3 _4087;
                                    float3 _4088;
                                    float _4089;
                                    float _4090;
                                    if (_3363 == 3u)
                                    {
                                        _4085 = _3591 * (smoothstep(lerp(0.800000011920928955078125f, 0.20000000298023223876953125f, SourceLightRecord(_3256).x), lerp(0.89999997615814208984375f, 0.5f, SourceLightRecord(_3256).x), _3055) * _4011);
                                        _4086 = clamp(dot(_2099, -normalize(cross(_700, cross(_700, _3453)))), 0.0f, 1.0f);
                                        _4087 = lerp(0.5f.xxx, _2106, SourceLightRecord(_3256).y.xxx);
                                        _4088 = 0.0f.xxx;
                                        _4089 = 1.0f;
                                        _4090 = 0.0f;
                                    }
                                    else
                                    {
                                        bool _4055 = _3363 == 1u;
                                        float _4079;
                                        float3 _4080;
                                        float _4081;
                                        float _4082;
                                        if (_4055)
                                        {
                                            _4079 = clamp(clamp(_3611 + SourceLightRecord(_3256).x, -1.0f, 1.0f), 0.0f, 1.0f) * _4011;
                                            _4080 = _2110 * SourceLightRecord(_3256).y;
                                            _4081 = 1.0f;
                                            _4082 = 0.0f;
                                        }
                                        else
                                        {
                                            bool _4065 = _3363 == 2u;
                                            float _4077;
                                            if (_4065)
                                            {
                                                _4077 = smoothstep(SourceLightRecord(_3256).x + 0.0500000007450580596923828125f, SourceLightRecord(_3256).x - 0.0500000007450580596923828125f, _2100) * ((1.0f - SourceLightRecord(_3256).z) + (step(0.5f, _2103) * SourceLightRecord(_3256).z));
                                            }
                                            else
                                            {
                                                _4077 = 1.0f;
                                            }
                                            _4079 = _3612;
                                            _4080 = 0.0f.xxx;
                                            _4081 = _4077;
                                            _4082 = _4065 ? SourceLightRecord(_3256).y : 0.0f;
                                        }
                                        bool3 _4083 = _4055.xxx;
                                        _4085 = _3591;
                                        _4086 = _4079;
                                        _4087 = float3(_4083.x ? _2106.x : 0.0f.xxx.x, _4083.y ? _2106.y : 0.0f.xxx.y, _4083.z ? _2106.z : 0.0f.xxx.z);
                                        _4088 = _4080;
                                        _4089 = _4081;
                                        _4090 = _4082;
                                    }
                                    _4091 = _4085;
                                    _4092 = SourceLightRecord(_3244).xyz;
                                    _4093 = _4086;
                                    _4094 = _4087;
                                    _4095 = _4088;
                                    _4096 = _4089;
                                    _4097 = _4090;
                                }
                                float3 _4125;
                                [branch]
                                if (_3363 != 3u)
                                {
                                    float _4102 = lerp(_2112, 0.00999999977648258209228515625f, _4097);
                                    float _4105 = dot(_1963, normalize(_3453 + _576));
                                    float _4106 = _4102 * _4102;
                                    float _4110 = (((_4105 * _4106) - _4105) * _4105) + 1.0f;
                                    float _4111 = _4110 * _4110;
                                    _4125 = ((_2990 * clamp((((_4106 != _4111) ? (_4106 / _4111) : 1.0f) * (0.5f / ((_2967 + (_4102 * _2969)) + 9.9999997473787516355514526367188e-05f))) - 6.103515625e-05f, 0.0f, 20.0f)) * _4096) * SourceLightRecord(_3265).z;
                                }
                                else
                                {
                                    _4125 = 0.0f.xxx;
                                }
                                float3 _4128 = _4092 * _4091;
                                _4135 = _3205 + (((_4128 * lerp(_4095, _4094, _4093.xxx)) * _3005) + ((_4128 * _4125) * _4093));
                            }
                            else
                            {
                                _4135 = _3205;
                            }
                            _4136 = _4135;
                            break;
                        } while(false);
                        _4137 = _4136;
                        break;
                    } while(false);
                    _4138 = _4137;
                }
                else
                {
                    _4138 = _3205;
                }
                _4139 = _4138;
                break;
            } while(false);
            _3231 = _4139;
        }
    }
    float3 _4179;
    [branch]
    if (_55_m12 > 0.5f)
    {
        _4179 = lerp(lerp(0.5f.xxx, lerp(dot(_3204, float3(0.21267290413379669189453125f, 0.715152204036712646484375f, 0.072175003588199615478515625f)).xxx, _3204, _55_m14.xxx), _55_m15.xxx) * _55_m13, _55_m26.xyz, _55_m26.w.xxx) + ((_55_m27.xyz * smoothstep(1.0f - _55_m16, 1.0f, 1.0f - clamp(_3053, 0.0f, 1.0f))) * _55_m17);
    }
    else
    {
        _4179 = _3204;
    }
    float4 _4186 = float4(_4179 * _19_m20.y, _623);
    _4186.w = (_55_m8 == 1.0f) ? _623 : 1.0f;
    float4 _4577;
    [branch]
    if (_19_m94.w < 0.5f)
    {
        float _4210 = _732 * _19_m46.w;
        float _4215 = max(0.00999999977648258209228515625f, _4210 + _19_m47.w);
        float3 _4229 = exp(_19_m45.xyz * ((-max(0.0f, (_577 * _19_m44.w) - _19_m43.w)) * (((1.0f - exp(-_4215)) / _4215) * exp(_4210 + _19_m48.w))));
        float _4232 = dot(_3145, _19_m44.xyz);
        float _4238 = _19_m45.w * _19_m45.w;
        float _4242 = (1.0f + _4238) - ((2.0f * _19_m45.w) * _4232);
        float3 _4569;
        float _4570;
        if (_19_m55.z > 0.0f)
        {
            uint3 _4291 = (uint3(int3(int(_690.x), int(_690.y), int(_19_m19 & 7u))) * uint3(1664525u, 1664525u, 1664525u)) + uint3(1013904223u, 1013904223u, 1013904223u);
            uint _4292 = _4291.y;
            uint _4293 = _4291.z;
            uint _4296 = _4291.x + (_4292 * _4293);
            uint _4298 = _4292 + (_4293 * _4296);
            uint _4300 = _4293 + (_4296 * _4298);
            uint _4302 = _4296 + (_4298 * _4300);
            float _4327 = dot(_3145, -_17_m0[2].xyz);
            float3 _4334 = _627 - _17_m11.xyz;
            float _4336 = (_19_m55.w * ((_4327 > 5.9604644775390625e-08f) ? (1.0f / _4327) : 0.0f)) * (1.0f / _577);
            float _4337 = _4334.y;
            float _4338 = _4336 * _4337;
            float _4340 = _17_m11.y + _4338;
            float _4341 = _4337 - _4338;
            float _4343 = (1.0f - _4336) * _577;
            float _4357 = max(-127.0f, _19_m49.z * _4341);
            float _4381 = max(-127.0f, _19_m52.x * _4341);
            float _4392 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_4340 - _19_m49.x)))) * ((abs(_4357) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_4357)) / _4357) : (0.693147182464599609375f - (0.2402265071868896484375f * _4357)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_4340 - _19_m52.z)))) * ((abs(_4381) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_4381)) / _4381) : (0.693147182464599609375f - (0.2402265071868896484375f * _4381))));
            float _4414 = clamp((_577 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _4417 = clamp((max(clamp(exp2(-(_4392 * _4343)), 0.0f, 1.0f), _19_m51.w) + clamp((_577 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _4414, 0.0f, 1.0f);
            float4 _4457 = lerp(float4(0.0f, 0.0f, 0.0f, 1.0f), _71.SampleLevel(_24, float3((_3179 + ((((float3(uint3(_4302, _4298 + (_4300 * _4302), _542) >> uint3(16u, 16u, 16u)) * 1.525902189314365386962890625e-05f.xxx) * 2.0f) - 1.0f.xxx) * _19_m59.w).xy) * _19_m57.xy, (log2((_557 * _19_m56.x) + _19_m56.y) * _19_m56.z) / _19_m55.z), 0.0f), clamp((_557 - _19_m58.z) * 1000000.0f, 0.0f, 1.0f).xxxx);
            _4569 = _4457.xyz + (((_19_m51.xyz * (1.0f - _4417)) + (((_19_m54.xyz * pow(clamp(dot(_576, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_4392 * max(_4343 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _4414))) * _4457.w);
            _4570 = _4457.w * _4417;
        }
        else
        {
            float3 _4463 = _627 - _17_m11.xyz;
            float _4465 = _4463.y;
            float _4479 = max(-127.0f, _19_m49.z * _4465);
            float _4503 = max(-127.0f, _19_m52.x * _4465);
            float _4514 = ((_19_m49.y * exp2(-max(-127.0f, _19_m49.z * (_17_m11.y - _19_m49.x)))) * ((abs(_4479) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_4479)) / _4479) : (0.693147182464599609375f - (0.2402265071868896484375f * _4479)))) + ((_19_m52.y * exp2(-max(-127.0f, _19_m52.x * (_17_m11.y - _19_m52.z)))) * ((abs(_4503) > 5.9604644775390625e-08f) ? ((1.0f - exp2(-_4503)) / _4503) : (0.693147182464599609375f - (0.2402265071868896484375f * _4503))));
            float _4536 = clamp((_577 * _19_m50.w) + _19_m50.z, 0.0f, 1.0f);
            float _4539 = clamp((max(clamp(exp2(-(_4514 * _577)), 0.0f, 1.0f), _19_m51.w) + clamp((_577 * _19_m50.y) + _19_m50.x, 0.0f, 1.0f)) + _4536, 0.0f, 1.0f);
            _4569 = (_19_m51.xyz * (1.0f - _4539)) + (((_19_m54.xyz * pow(clamp(dot(_576, _19_m53.xyz), 0.0f, 1.0f), _19_m54.w)) * (1.0f - clamp(exp2(-(_4514 * max(_577 - _19_m53.w, 0.0f))), 0.0f, 1.0f))) * (1.0f - _4536));
            _4570 = _4539;
        }
        float3 _4575 = (_4186.xyz * (_4229 * _4570)) + ((((clamp(((_19_m46.xyz * (0.0596831031143665313720703125f * (1.0f + (_4232 * _4232)))) + _19_m48.xyz) + (_19_m47.xyz * ((1.0f - _4238) / max((12.56637096405029296875f * _4242) * sqrt(_4242), 0.001000000047497451305389404296875f))), 0.0f.xxx, 1.0f.xxx) * 255.0f) * (1.0f.xxx - _4229)) * _4570) + _4569);
        _4577 = float4(_4575.x, _4575.y, _4575.z, _4186.w);
    }
    else
    {
        _4577 = _4186;
    }
    _14 = _4577;
    _15 = _2142;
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
