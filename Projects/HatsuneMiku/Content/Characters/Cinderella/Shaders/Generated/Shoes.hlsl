// @domain Surface
// @gbuffer Layer
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCaster.hlsli"
// DXIL E4566 G-buffer, E10205 color. E2315 supplies depth coverage.
Texture2D NormalMap; // @default(normal)
Texture2D BaseColorMap;
Texture2D FacetMasks; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D CausticPattern; // @default(black)
Texture2D FacetPattern; // @default(black)
Texture2D FacetColor; // @default(black)
Texture2D SurfaceMasks; // @default(black)
Texture2D ReflectionMatCap; // @default(black)
Texture2D DitherNoise; // @default(black)
float3 ActorPivot = float3(0, 0, 0); // @label("Local actor pivot (m)")
// @vertexAttribute("MATERIAL_NORMAL")
float4 ModelNormal = float4(0, 0, 0, 0);
float3 NoiseOrigin = float3(0, 0, 0); // @label("Reference origin (cm)")
float3 ProbeCenter = float3(0, 0, 0); // @label("Local probe center (m)")
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 1, 1);
// @vertexAttribute("MATERIAL_DATA")
float4 ModelData = float4(0, 0, 0, 0);
#include "../../../../Shaders/Surfaces/Portrait/PortraitSpotParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
#include "Lighting/SurfaceView.hlsli"
#include "Lighting/Portrait/PortraitSpot.hlsli"
#include "Lighting/Portrait/PortraitProbe.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitSurfaceInputs.hlsli"

// E10205 t9 uses bilinear clamp at LOD 0. Convert the live reversed-Z depth to the source projection.
float4 ShoeDeviceDepth(float2 UV)
{
    if (scenePass.sceneDepthTextureIndex == 0xffffffffu) { return 0; }
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    float Z = Depth.SampleLevel(linearClamp, UV, 0);
    return Z > 0 ? (0.02 / max(1e-6, SurfaceViewDepth(Z))).xxxx : 0;
}

FPortraitInputs GetShoeInputs(VertexOutput Input, bool FrontFace)
{
    FPortraitInputs P = GetSurfaceGeometry(Input, FrontFace);
    // VS 1609310 sends the bind-pose position and normal through TEXCOORD1..3.
    P.Model2 = Input.ModelNormal;
    P.Model3 = P.Model1.zxyz;
    // PS t5 rows 19 and 21 are the primitive center and actor position, in reference cm.
    float3 Pivot = mul(GetDrawTransform(Input).localToWorld, float4(ActorPivot, 1)).xyz;
    P.Environment.xyz = mul((float3x3)GetViewUniforms().worldToReference, Pivot) * 100 + NoiseOrigin;
    P.Center.xyz += NoiseOrigin;
    P.Camera.xyz += NoiseOrigin;
    return P;
}

FSurfaceChannels EvaluateChannels(FPortraitInputs P)
{
    FSurfaceChannels G = (FSurfaceChannels)0;
    float _54 = ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w;
    float _58 = ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w;
    float _62 = ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w;
    float _63 = P.Screen.x * 0.0f;
    float _65 = P.Screen.y * 0.0f;
    float _66 = _65 + _63;
    float _67 = P.Screen.z * 0.0f;
    float _68 = _67 + _66;
    float _73 = P.RelativePosition.x + _68;
    float _75 = _68 + P.RelativePosition.y;
    float _77 = _68 + P.RelativePosition.z;
    float _78 = _68 + 1.0f;
    float _80 = _73 / _78;
    float _81 = _75 / _78;
    float _82 = _77 / _78;
    float _83 = (-0.0f) - _80;
    float _85 = (-0.0f) - _81;
    float _86 = (-0.0f) - _82;
    float _92 = rsqrt(dot(float3(_83, _85, _86), float3(_83, _85, _86)));
    float _93 = _92 * _83;
    float _94 = _92 * _85;
    float _95 = _92 * _86;
    float4 _105 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _108 = _105.x;
    float _109 = _105.y;
    float _112 = (_108 * 2.0f) + (-1.0f);
    float _115 = (_109 * 2.0f) + (-1.0f);
    float _122 = sqrt(min(max(1.0f - dot(float2(_112, _115), float2(_112, _115)), 0.0f), 1.0f));
    float _125 = (_108 * 4.0f) + (-2.0f);
    float _128 = (_109 * 4.0f) + (-2.0f);
    float _132 = rsqrt(dot(float3(_125, _128, _122), float3(_125, _128, _122)));
    float _133 = _132 * _125;
    float _134 = _132 * _128;
    float _135 = _132 * _122;
    float _139 = rsqrt(dot(float3(_133, _134, _135), float3(_133, _134, _135)));
    float _140 = _139 * _133;
    float _141 = _139 * _134;
    float _142 = _139 * _135;
    float _145 = mad(_142, P.Normal.x, mad(_141, _54, _140 * P.Tangent.x));
    float _148 = mad(_142, P.Normal.y, mad(_141, _58, _140 * P.Tangent.y));
    float _151 = mad(_142, P.Normal.z, mad(_141, _62, _140 * P.Tangent.z));
    float _155 = rsqrt(dot(float3(_145, _148, _151), float3(_145, _148, _151)));
    float _156 = _155 * _145;
    float _157 = _155 * _148;
    float _158 = _155 * _151;
    float4 _165 = BaseColorMap.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _167 = _165.x;
    float _168 = _165.y;
    float _169 = _165.z;
    float _172 = mad(P.Tangent.z, _95, mad(P.Tangent.y, _94, _93 * P.Tangent.x));
    float _175 = mad(_62, _95, mad(_58, _94, _93 * _54));
    float _178 = (P.UVPair.x * 3.24359703f) + 0.143999994f;
    float _182 = (P.UVPair.y * 2.62416196f) + 0.519999981f;
    float4 _188 = FacetMasks.SampleBias(anisotropicWrap, float2(_178, _182), MaterialMipBias());
    float _190 = _188.x;
    float _194 = (_172 * 0.100000001f) * _190;
    float _196 = (_175 * 0.100000001f) * _190;
    float _213 = min(max(dot(float3(((_156 - P.Normal.x) * 0.5f) + P.Normal.x, ((_157 - P.Normal.y) * 0.5f) + P.Normal.y, ((_158 - P.Normal.z) * 0.5f) + P.Normal.z), float3(_93, _94, _95)) * 0.833333313f, 0.0f), 1.0f);
    float _218 = (_213 * _213) * (3.0f - (_213 * 2.0f));
    float4 _226 = RegionMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _229 = _226.y;
    float _230 = _226.z;
    float _238 = ((_188.y + (-0.5f)) + ((1.0f - (_226.x * _218)) * 1.29999995f)) * 1.29999995f;
    float _239 = _238 * _172;
    float _240 = _238 * _175;
    float4 _256 = CausticPattern.SampleBias(anisotropicWrap, float2(((P.UVPair.x * 20.0f) - _194) + _239, ((P.UVPair.y * 15.0f) - _196) + _240), MaterialMipBias());
    float _258 = _256.x;
    float _259 = _258 * _258;
    float _266 = ((_258 * 0.333333015f) + 0.155506f) + (_259 * 0.412203014f);
    float _273 = ((_258 * 0.112360999f) + 0.0280450005f) + (_259 * 0.101502001f);
    float _276 = (_258 * 0.0324040018f) + 0.003241f;
    float _282 = abs(P.Model1.w);
    float _287 = abs(P.Model2.x);
    float _289 = abs(P.Model2.y);
    bool _291 = _282 >= _287;
    bool _292 = _282 >= _289;
    float _294 = float(_291 && _292);
    float _299 = (!(_287 >= _289)) ? 0.0f : float(!(_291 && _292));
    float _300 = 1.0f - _294;
    float4 _332 = FacetPattern.SampleBias(anisotropicWrap, float2((((_300 * P.Model1.x) + (_294 * P.Model1.y)) * 0.099999994f) + (-0.0367229991f), (((((-0.0f) - (_294 * P.Model1.z)) - (P.Model1.z * _299)) + ((P.Model1.y * (_300 - _299)) * (((((P.Model1.y + 37.3171082f) * 0.035937611f) + (-1.0f)) >= 0.0f) ? 1.0f : (-1.0f)))) * 0.099999994f) + (-0.128000006f)), MaterialMipBias());
    float _334 = _332.x;
    float _335 = _332.y;
    float _337 = (_334 * 2.0f) + (-1.0f);
    float _339 = (_335 * 2.0f) + (-1.0f);
    float _346 = sqrt(min(max(1.0f - dot(float2(_337, _339), float2(_337, _339)), 0.0f), 1.0f));
    float _348 = (_334 * 3.0f) + (-1.5f);
    float _351 = (_335 * 3.0f) + (-1.5f);
    float _355 = rsqrt(dot(float3(_348, _351, _346), float3(_348, _351, _346)));
    float _357 = (_355 * _348) + _133;
    float _359 = (_355 * _351) + _134;
    float _361 = (_355 * _346) + _135;
    float _365 = rsqrt(dot(float3(_357, _359, _361), float3(_357, _359, _361)));
    float4 _386 = FacetColor.SampleBias(anisotropicWrap, float2(((_178 - _194) + _239) + (((((_357 * _365) - _133) * _230) + _133) * 0.400000006f), ((_182 - _196) + _240) + (((((_359 * _365) - _134) * _230) + _134) * 0.400000006f)), MaterialMipBias());
    float _388 = _386.x;
    float _389 = _386.y;
    float _390 = _386.z;
    float _391 = 1.0f - _218;
    float4 _429 = SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _435 = min(max((((_266 - _167) + (((_388 - _266) + ((0.145833001f - _388) * _391)) * _230)) * _229) + _167, 0.0f), 1.0f);
    float _437 = min(max((((_273 - _168) + (((_389 - _273) + ((0.0415120013f - _389) * _391)) * _230)) * _229) + _168, 0.0f), 1.0f);
    float _439 = min(max((((_276 - _169) + (((_390 - _276) + ((0.0159510002f - _390) * _391)) * _230)) * _229) + _169, 0.0f), 1.0f);
    float _443 = min(max(min(max(_429.x, 0.0f), 1.0f), 0.0f), 1.0f);
    float _445 = min(max(_429.z, 0.0f), 1.0f);
    float _457 = dot(float3((_443 * (_435 + (-0.0799999982f))) + 0.0799999982f, (_443 * (_437 + (-0.0799999982f))) + 0.0799999982f, (_443 * (_439 + (-0.0799999982f))) + 0.0799999982f), float3(0.300000012f, 0.589999974f, 0.109999999f));
    G.NormalBloom.x = (_156 * 0.5f) + 0.5f;
    G.NormalBloom.y = (_157 * 0.5f) + 0.5f;
    G.NormalBloom.z = (_158 * 0.5f) + 0.5f;
    G.NormalBloom.w = 0.500351548f;
    G.Material.x = _443;
    G.Material.y = 0.125f;
    G.Material.z = min(max(max(_429.y, 0.00700000022f), 0.0f), 1.0f);
    G.Material.w = 0.0470588244f;
    G.Albedo.x = _435;
    G.Albedo.y = _437;
    G.Albedo.z = _439;
    G.Albedo.w = max(_445, (((_457 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_457 * 4.79510021f)) + (((_457 * 2.04040003f) + (-0.332399994f)) * _445)) * _445)) * _445);
    return G;
}

float3 EvaluateBody(FPortraitInputs P)
{
    float4 Result = 0;
    float _58 = 1.0f / P.Screen.w;
    float _60 = P.Tangent.z * P.Normal.y;
    float _61 = P.Tangent.y * P.Normal.z;
    float _62 = _60 - _61;
    float _63 = P.Normal.w * _62;
    float _64 = P.Tangent.x * P.Normal.z;
    float _65 = P.Tangent.z * P.Normal.x;
    float _66 = _64 - _65;
    float _67 = P.Normal.w * _66;
    float _68 = P.Tangent.y * P.Normal.x;
    float _69 = P.Tangent.x * P.Normal.y;
    float _70 = _68 - _69;
    float _71 = _70 * P.Normal.w;
    float _85 = P.Screen.x * 0.0f;
    float _87 = P.Screen.y * 0.0f;
    float _88 = _87 + _85;
    float _89 = P.Screen.z * 0.0f;
    float _90 = _89 + _88;
    float _95 = _90 + P.RelativePosition.x;
    float _97 = _90 + P.RelativePosition.y;
    float _99 = _90 + P.RelativePosition.z;
    float _100 = _90 + 1.0f;
    float _101 = _95 / _100;
    float _102 = _97 / _100;
    float _103 = _99 / _100;
    float _116 = (-0.0f) - _101;
    float _118 = (-0.0f) - _102;
    float _119 = (-0.0f) - _103;
    float _125 = rsqrt(dot(float3(_116, _118, _119), float3(_116, _118, _119)));
    float _130 = P.Projection.w * 0.0f;
    bool _132 = _130 >= 1.0f;
    float _145;
    float _146;
    float _147;
    if (_132)
    {
        float _137 = (-0.0f) - P.ViewForward.x;
        float _139 = (-0.0f) - P.ViewForward.y;
        float _141 = (-0.0f) - P.ViewForward.z;
        _145 = _139;
        _146 = _137;
        _147 = _141;
    }
    else
    {
        float _142 = _125 * _116;
        float _143 = _125 * _118;
        float _144 = _125 * _119;
        _145 = _143;
        _146 = _142;
        _147 = _144;
    }
    float4 _157 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _162 = _157.x * 2.0f;
    float _164 = _162 + (-1.0f);
    float _166 = _157.y * 2.0f;
    float _167 = _166 + (-1.0f);
    float _171 = 1.0f - dot(float2(_164, _167), float2(_164, _167));
    float _174 = sqrt(min(max(_171, 0.0f), 1.0f));
    float _175 = _164 * 2.0f;
    float _176 = _167 * 2.0f;
    float _180 = rsqrt(dot(float3(_175, _176, _174), float3(_175, _176, _174)));
    float _181 = _175 * _180;
    float _182 = _176 * _180;
    float _183 = _174 * _180;
    float _187 = rsqrt(dot(float3(_181, _182, _183), float3(_181, _182, _183)));
    float _188 = _181 * _187;
    float _189 = _182 * _187;
    float _190 = _183 * _187;
    float _191 = P.Tangent.x * _188;
    float _192 = _189 * _63;
    float _193 = _192 + _191;
    float _194 = _190 * P.Normal.x;
    float _195 = _194 + _193;
    float _196 = P.Tangent.y * _188;
    float _197 = _189 * _67;
    float _198 = _197 + _196;
    float _199 = _190 * P.Normal.y;
    float _200 = _199 + _198;
    float _201 = P.Tangent.z * _188;
    float _202 = _189 * _71;
    float _203 = _202 + _201;
    float _204 = _190 * P.Normal.z;
    float _205 = _204 + _203;
    float _209 = rsqrt(dot(float3(_195, _200, _205), float3(_195, _200, _205)));
    float _210 = _195 * _209;
    float _211 = _200 * _209;
    float _212 = _205 * _209;
    float4 _219 = BaseColorMap.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _221 = _219.x;
    float _222 = _219.y;
    float _223 = _219.z;
    float _227 = mad(P.Tangent.z, _147, mad(P.Tangent.y, _145, _146 * P.Tangent.x));
    float _230 = mad(_71, _147, mad(_67, _145, _146 * _63));
    float _233 = (P.UVPair.x * 3.24359703f) + 0.143999994f;
    float _237 = (P.UVPair.y * 2.62416196f) + 0.519999981f;
    float4 _243 = FacetMasks.SampleBias(anisotropicWrap, float2(_233, _237), MaterialMipBias());
    float _245 = _243.x;
    float _249 = (_227 * 0.100000001f) * _245;
    float _251 = (_230 * 0.100000001f) * _245;
    float _268 = min(max(dot(float3(((_210 - P.Normal.x) * 0.5f) + P.Normal.x, ((_211 - P.Normal.y) * 0.5f) + P.Normal.y, ((_212 - P.Normal.z) * 0.5f) + P.Normal.z), float3(_146, _145, _147)) * 0.833333313f, 0.0f), 1.0f);
    float _273 = (_268 * _268) * (3.0f - (_268 * 2.0f));
    float4 _281 = RegionMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _284 = _281.y;
    float _285 = _281.z;
    float _288 = 1.0f - (_281.x * _273);
    float _289 = _288 * 1.29999995f;
    float _294 = ((_243.y + (-0.5f)) + _289) * 1.29999995f;
    float _295 = _294 * _227;
    float _296 = _294 * _230;
    float4 _312 = CausticPattern.SampleBias(anisotropicWrap, float2(((P.UVPair.x * 20.0f) - _249) + _295, ((P.UVPair.y * 15.0f) - _251) + _296), MaterialMipBias());
    float _314 = _312.x;
    float _315 = _314 * _314;
    float _322 = ((_314 * 0.333333015f) + 0.155506f) + (_315 * 0.412203014f);
    float _329 = ((_314 * 0.112360999f) + 0.0280450005f) + (_315 * 0.101502001f);
    float _332 = (_314 * 0.0324040018f) + 0.003241f;
    float _338 = abs(P.Model1.w);
    float _343 = abs(P.Model2.x);
    float _345 = abs(P.Model2.y);
    bool _346 = _338 >= _343;
    bool _347 = _338 >= _345;
    float _349 = float(_346 && _347);
    float _354 = (!(_343 >= _345)) ? 0.0f : float(!(_346 && _347));
    float _355 = 1.0f - _349;
    float4 _387 = FacetPattern.SampleBias(anisotropicWrap, float2((((_355 * P.Model1.x) + (_349 * P.Model1.y)) * 0.099999994f) + (-0.0367229991f), (((((-0.0f) - (_349 * P.Model1.z)) - (P.Model1.z * _354)) + ((P.Model1.y * (_355 - _354)) * (((((P.Model1.y + 37.3171082f) * 0.035937611f) + (-1.0f)) >= 0.0f) ? 1.0f : (-1.0f)))) * 0.099999994f) + (-0.128000006f)), MaterialMipBias());
    float _389 = _387.x;
    float _390 = _387.y;
    float _392 = (_389 * 2.0f) + (-1.0f);
    float _394 = (_390 * 2.0f) + (-1.0f);
    float _401 = sqrt(min(max(1.0f - dot(float2(_392, _394), float2(_392, _394)), 0.0f), 1.0f));
    float _403 = (_389 * 3.0f) + (-1.5f);
    float _406 = (_390 * 3.0f) + (-1.5f);
    float _410 = rsqrt(dot(float3(_403, _406, _401), float3(_403, _406, _401)));
    float _412 = (_410 * _403) + _181;
    float _414 = (_410 * _406) + _182;
    float _416 = (_410 * _401) + _183;
    float _420 = rsqrt(dot(float3(_412, _414, _416), float3(_412, _414, _416)));
    float _424 = (((_412 * _420) - _181) * _285) + _181;
    float _430 = (((_414 * _420) - _182) * _285) + _182;
    float4 _441 = FacetColor.SampleBias(anisotropicWrap, float2(((_233 - _249) + _295) + (_424 * 0.400000006f), ((_237 - _251) + _296) + (_430 * 0.400000006f)), MaterialMipBias());
    float _443 = _441.x;
    float _444 = _441.y;
    float _445 = _441.z;
    float _446 = 1.0f - _273;
    float _456 = (((_322 - _221) + (((_443 - _322) + ((0.145833001f - _443) * _446)) * _285)) * _284) + _221;
    float _466 = (((_329 - _222) + (((_444 - _329) + ((0.0415120013f - _444) * _446)) * _285)) * _284) + _222;
    float _476 = (((_332 - _223) + (((_445 - _332) + ((0.0159510002f - _445) * _446)) * _285)) * _284) + _223;
    float4 _483 = SurfaceMasks.SampleLevel(anisotropicWrap, float2(P.UVPair.xy), -1.0f);
    float _488 = max(_483.y, 0.00700000022f);
    float _495 = P.Visibility.z * P.Visibility.z;
    float _496 = P.Visibility.x * P.Visibility.x;
    bool _500 = dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f;
    // The engine resolves the source t4 key and b2 fallback from live directional components.
    float _517 = P.KeyEnergy.x;
    float _518 = P.KeyEnergy.y;
    float _519 = P.KeyEnergy.z;
    float _523 = _500 ? ((_496 - 1) * P.KeyDirection.w) + 1 : _496;
    float _525 = _500 ? 2 : 1;
    float _530 = 0;
    float3 LightDirection = _500 ? normalize(normalize(P.KeyDirection.xyz)) : 0;
    float _559 = LightDirection.x;
    float _560 = LightDirection.y;
    float _561 = LightDirection.z;
    float _562 = dot(float3(_146, _145, _147), float3(_559, _560, _561));
    float _567 = min(max(_562, 0.0f), 1.0f) * 0.200000018f;
    float _569 = _567 + 0.400000006f;
    float _570 = _569 + (-0.5f);
    float _572 = abs(_562) * _570;
    float _573 = _572 + 0.5f;
    float _577 = dot(float3(_559, _560, _561), float3(_210, _211, _212)) * 0.5f;
    float _584 = min(max(((_577 - _572) + 0.230000019f) * 2.173913f, 0.0f), 1.0f);
    float _588 = (_584 * _584) * (3.0f - (_584 * 2.0f));
    float _591 = (_530 * (1.0f - _495)) + _495;
    float _592 = min(_523, _495);
    float _593 = _592 * _517;
    float _594 = _592 * _518;
    float _595 = _592 * _519;
    float _596 = _210 * _211;
    float _597 = _211 * _212;
    float _598 = _212 * _212;
    float _599 = _212 * _210;
    float _602 = (_210 * _210) - (_211 * _211);
    float _617 = _602 * 0.0175211839f;
    float _622 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_596, _597, _598, _599)) + _617) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_210, _211, _212, 1.0f))) * 1.10589826f;
    float _639 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_596, _597, _598, _599)) + _617) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_210, _211, _212, 1.0f))) * 1.20000005f;
    float _658 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_596, _597, _598, _599)) + (_602 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_210, _211, _212, 1.0f))) * 1.07552326f;
    float _666 = 1.0f - dot(float3(_221, _222, _223), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _670 = ((_666 * _666) * 0.449999988f) + 0.550000012f;
    float _672 = _670 * _639;
    float _673 = _670 * _622;
    float _674 = _670 * _658;
    float _676 = max(_672, max(_673, _674));
    float _681;
    float _682;
    float _683;
    if (_676 > 0.0f)
    {
        _681 = _673 / _676;
        _682 = _672 / _676;
        _683 = _674 / _676;
    }
    else
    {
        _681 = _673;
        _682 = _672;
        _683 = _674;
    }
    float _684 = _682 * _682;
    float _685 = _681 * _681;
    float _686 = _683 * _683;
    float _693;
    if (_132)
    {
        _693 = 1.0f / (((P.Screen.z * 0.5f) * _58) + 9.99999994e-09f);
    }
    else
    {
        _693 = _58;
    }
    float _705 = min(_483.z, (min(max((_693 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f);
    float _709 = (((_705 * _705) + (-1.0f)) * 0.5f) + 1.0f;
    float _753;
    float _754;
    float _755;
    if (_709 < 1.0f)
    {
        _753 = max(_709, (((_684 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_684 * 4.79510021f)) + (_709 * ((_684 * 2.04040003f) + (-0.332399994f)))) * _709)) * _709);
        _754 = max(_709, (((_685 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_685 * 4.79510021f)) + (_709 * ((_685 * 2.04040003f) + (-0.332399994f)))) * _709)) * _709);
        _755 = max(_709, (((_686 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_686 * 4.79510021f)) + (_709 * ((_686 * 2.04040003f) + (-0.332399994f)))) * _709)) * _709);
    }
    else
    {
        _753 = _709;
        _754 = _709;
        _755 = _709;
    }
    float _756 = _753 * _672;
    float _757 = _754 * _673;
    float _758 = _755 * _674;
    float _761 = ((_756 - _593) * _530) + _593;
    float _764 = ((_757 - _594) * _530) + _594;
    float _767 = ((_758 - _595) * _530) + _595;
    float _771 = 0.730000019f - _572;
    float _776 = (_588 * _591) * min(max(((_577 + 0.730000019f) - _573) / _771, 0.0f), 1.0f);
    float _777 = dot(float3(_761, _764, _767), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _780 = _776 * 0.318309993f;
    float _793 = (_530 * (1.0f - _525)) + _525;
    float _794 = _639 * _793;
    float _795 = _622 * _793;
    float _796 = _658 * _793;
    float _797 = dot(float3(((_756 - _517) * _530) + _517, ((_757 - _518) * _530) + _518, ((_758 - _519) * _530) + _519), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _801 = max(_794, max(_795, _796));
    float _806;
    float _807;
    float _808;
    if (_801 > 0.0f)
    {
        _806 = _795 / _801;
        _807 = _794 / _801;
        _808 = _796 / _801;
    }
    else
    {
        _806 = _795;
        _807 = _794;
        _808 = _796;
    }
    float _818 = min(max(((dot(float3(_794, _795, _796), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _797)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _797;
    float _823 = (((_456 * 0.0795774981f) * _705) * _807) * _818;
    float _827 = (((_466 * 0.0795774981f) * _705) * _806) * _818;
    float _831 = (((_476 * 0.0795774981f) * _705) * _808) * _818;
    float _834 = (_530 * (1.0f - _523)) + _523;
    float _835 = min(_834, _776);
    float _853 = (((min(max(((_572 + 0.230000019f) * 2.0f) + 0.5f, 0.0f), 1.0f) * 0.25f) + (-0.25f)) * min(1.0f - min(max(dot(float3(_559, _560, _561), float3(_146, _145, _147)), 0.0f), 1.0f), 1.0f)) + 1.0f;
    float _857 = min(max(min(max(_483.x, 0.0f), 1.0f), 0.0f), 1.0f);
    float _870 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_794, _795, _796)) / max(dot(float3(_761, _764, _767), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _871 = min(_834, _591);
    float _872 = _871 * _588;
    float _876 = (_872 * ((_870 * _761) - _794)) + _794;
    float _880 = (_872 * ((_870 * _764) - _795)) + _795;
    float _884 = (_872 * ((_870 * _767) - _796)) + _796;
    float _888 = (_857 * (_222 + (-0.0799999982f))) + 0.0799999982f;
    float _890 = dot(float3(_210, _211, _212), float3(_146, _145, _147));
    float _894 = min(max(_890, 0.0f), 1.0f);
    float _895 = max(_488, 0.0199999996f);
    float _901 = min(max(abs(_890) + 9.99999975e-06f, 0.0f), 1.0f);
    float _902 = _146 * 2.0f;
    float _903 = _145 * 2.0f;
    float _904 = _147 * 2.0f;
    float _908 = rsqrt(dot(float3(_902, _903, _904), float3(_902, _903, _904)));
    float _909 = _908 * _902;
    float _910 = _908 * _903;
    float _911 = _908 * _904;
    float _916 = min(max(dot(float3(_210, _211, _212), float3(_909, _910, _911)), 0.0f), 1.0f);
    float _917 = _895 * _895;
    float _918 = _917 * _917;
    float _922 = (((_916 * _918) - _916) * _916) + 1.0f;
    float _924 = sqrt(max(9.99999975e-06f, _918));
    float _925 = 1.0f - _924;
    float _931 = 1.0f - min(max(dot(float3(_146, _145, _147), float3(_909, _910, _911)), 0.0f), 1.0f);
    float _932 = _931 * _931;
    float _934 = (_932 * _932) * _931;
    float _939 = _934 * min(max(_888 * 50.0f, 0.0f), 1.0f);
    float _940 = 1.0f - _934;
    float _953 = (_918 / ((_922 * _922) * 3.14159274f)) * (0.5f / ((((_925 * _901) + _924) * _894) + (((_925 * _894) + _924) * _901)));
    float _957 = P.Model2.z * 0.423999995f;
    float _960 = P.Model2.w * 0.423999995f;
    float _965 = P.Model3.x * 0.423999995f;
    float _966 = floor(_957);
    float _967 = floor(_960);
    float _968 = floor(_965);
    float _973 = frac((_966 * 0.103100002f) + 0.0187644009f);
    float _977 = frac((_967 * 0.103f) + 0.0187644009f);
    float _981 = frac((_968 * 0.0973000005f) + 0.0187644009f);
    float _986 = dot(float3(_973, _977, _981), float3(_977 + 33.3300018f, _973 + 33.3300018f, _981 + 33.3300018f));
    float _989 = _986 + _973;
    float _990 = _986 + _977;
    float _991 = _989 + _990;
    float _994 = frac(_991 * (_986 + _981));
    float _997 = frac((_989 * 2.0f) * _990);
    float _999 = frac(_991 * _989);
    float _1005 = ((_957 + (-0.5f)) - _966) + ((_997 + (-0.5f)) * 0.159999996f);
    float _1010 = ((_960 + (-0.5f)) - _967) + ((_999 + (-0.5f)) * 0.159999996f);
    float _1015 = ((_965 + (-0.5f)) - _968) + ((_994 + (-0.5f)) * 0.159999996f);
    float _1017 = (_994 * 2.0f) + (-1.0f);
    float _1019 = (_997 * 2.0f) + (-1.0f);
    float _1021 = (_999 * 2.0f) + (-1.0f);
    float _1030 = (dot(float3(_1005, _1010, _1015), float3(_1017, _1019, _1021)) * 2.0f) / max(dot(float3(_1017, _1019, _1021), float3(_1017, _1019, _1021)), 9.99999975e-05f);
    float _1032 = _1005 - (_1030 * _1017);
    float _1034 = _1010 - (_1030 * _1019);
    float _1036 = _1015 - (_1030 * _1021);
    float _1037 = abs(_1032);
    float _1038 = abs(_1034);
    float _1039 = abs(_1036);
    float _1060 = ((((_1038 < _1039) ? 0.0f : 2.0f) + ((_1037 < _1038) ? 0.0f : 1.0f)) + ((_1037 < _1039) ? 0.0f : 4.0f)) + (dot(float3((_1032 < 0.0f) ? 0.0f : 1.0f, (_1034 < 0.0f) ? 0.0f : 1.0f, (_1036 < 0.0f) ? 0.0f : 1.0f), float3(1.0f, 2.0f, 4.0f)) * 8.0f);
    float _1064 = frac((_1060 * 0.134567007f) + _994);
    float _1068 = frac((_1060 * 0.271827996f) + _997);
    float _1072 = frac((_1060 * 0.414213985f) + _999);
    float _1074 = (_1064 * 2.0f) + (-1.0f);
    float _1076 = (_1068 * 2.0f) + (-1.0f);
    float _1078 = (_1072 * 2.0f) + (-1.0f);
    float _1082 = rsqrt(dot(float3(_1074, _1076, _1078), float3(_1074, _1076, _1078)));
    float _1083 = _559 + _146;
    float _1084 = _560 + _145;
    float _1085 = _561 + _147;
    float _1089 = rsqrt(dot(float3(_1083, _1084, _1085), float3(_1083, _1084, _1085)));
    float _1094 = P.Center.x - P.Camera.x;
    float _1096 = P.Center.y - P.Camera.y;
    float _1098 = P.Center.z - P.Camera.z;
    float _1104 = sqrt(((_1096 * _1096) + (_1094 * _1094)) + (_1098 * _1098));
    float _1108 = frac((_1104 * 0.0120000001f) + _1064);
    float _1153 = frac(((frac((dot(float3(_1082 * _1074, _1082 * _1076, _1082 * _1078), float3(_1089 * _1083, _1089 * _1084, _1089 * _1085)) * 4.5f) + _1064) + _1108) + frac(_1064)) + ((frac(((rsqrt(dot(float3(_1064, _1068, _1072), float3(_1064, _1068, _1072))) * 0.100000001f) * (((_1072 * (((P.Environment.z - P.Center.z) * 0.5f) + (P.Environment.z * 0.100000001f))) + (_1064 * (((P.Environment.x - P.Center.x) * 0.5f) + (P.Environment.x * 0.100000001f)))) + (_1068 * (((P.Environment.y - P.Center.y) * 0.5f) + (P.Environment.y * 0.100000001f))))) + _1064) - _1108) * 0.5f));
    float _1155 = abs(_1153 + (-0.5f));
    float _1160 = max(1.0f - ((_1155 * _1155) * 2.97280002f), 0.00499999989f);
    float _1163 = (_1160 * _1160) * 3.14159203f;
    float _1169 = ((_1072 > 0.881600022f) ? 0.0f : 0.256799996f) / _1163;
    float _1172 = ((_1064 > 0.881600022f) ? 0.0f : 0.256799996f) / _1163;
    float _1175 = ((_1068 > 0.881600022f) ? 0.0f : 0.256799996f) / _1163;
    float _1181 = dot(float3(_1169, _1172, _1175), float3(_1169, _1172, _1175)) * ((_872 * 0.5f) + 0.5f);
    float _1182 = 1.0f - _289;
    float _1187 = (((_876 * 0.318309963f) - _794) * _872) + _794;
    float _1191 = (((_880 * 0.318309963f) - _795) * _872) + _795;
    float _1195 = (((_884 * 0.318309963f) - _796) * _872) + _796;
    float _1196 = (-0.0f) - _146;
    float _1197 = (-0.0f) - _145;
    float _1198 = (-0.0f) - _147;
    float _1206 = (P.ViewUp.y * _1198) - (P.ViewUp.z * _1197);
    float _1210 = (P.ViewUp.z * _1196) - (P.ViewUp.x * _1198);
    float _1213 = (P.ViewUp.x * _1197) - (P.ViewUp.y * _1196);
    float _1217 = rsqrt(dot(float3(_1206, _1210, _1213), float3(_1206, _1210, _1213)));
    float _1218 = _1217 * _1206;
    float _1219 = _1217 * _1210;
    float _1220 = _1213 * _1217;
    float _1223 = (_1220 * _1197) - (_1219 * _1198);
    float _1226 = (_1218 * _1198) - (_1220 * _1196);
    float _1229 = (_1219 * _1196) - (_1218 * _1197);
    float _1233 = rsqrt(dot(float3(_1223, _1226, _1229), float3(_1223, _1226, _1229)));
    float _1234 = dot(float3(_1218, _1219, _1220), float3(_210, _211, _212));
    float _1240 = dot(float3(_1223 * _1233, _1226 * _1233, _1229 * _1233), float3(_210, _211, _212));
    float _1243 = dot(float3(_1196, _1197, _1198), float3(_210, _211, _212));
    float _1249 = rsqrt(dot(float3(_1234, _1240, _1243), float3(_1234, _1240, _1243)));
    float _1260 = (_288 * 0.649999976f) + 0.5f;
    float4 _1272 = ReflectionMatCap.SampleLevel(anisotropicWrap, float2((_1260 + (_424 * 0.320000023f)) + ((_1234 * 1.1996485f) * _1249), (_1260 + (_430 * 0.320000023f)) - ((_1240 * 1.15764654f) * _1249)), (_488 * 9.0f) + (MaterialMipBias()));
    float _1277 = max(0.449999988f, _285);
    float _1280 = dot(float3(_1187, _1191, _1195), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1286 = P.KeyEnergy.x;
    float _1288 = P.KeyEnergy.y;
    float _1290 = P.KeyEnergy.z;
    float _1293 = 0;
    float _1296 = P.KeyDirection.x;
    float _1298 = P.KeyDirection.y;
    float _1300 = P.KeyDirection.z;
    float _1305 = P.Visibility.x * P.Visibility.x;
    float _1311;
    if (_500)
    {
        _1311 = ((_1305 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _1311 = _1305;
    }
    float _1347;
    float _1348;
    float _1349;
    if (_1293 > 0.00100000005f)
    {
        float _1313 = 0.230000004f - _573;
        float _1318 = dot(float3(_210, _211, _212), float3(_1296, _1298, _1300)) * 0.5f;
        float _1319 = _1318 + 0.5f;
        float _1320 = _1313 + _1319;
        float _1321 = _1320 / 0.460000008f;
        float _1324 = min(max(_1321, 0.0f), 1.0f);
        float _1326 = _1324 * P.Visibility.z;
        float _1327 = _1326 * _1326;
        float _1335 = (_1327 * (3.0f - (_1324 * 2.0f))) * min(max(_1320 / max(_771, 9.99999975e-05f), 0.0f), 1.0f);
        float _1337 = (_1293 * 0.318309993f) * _1311;
        _1347 = ((_1286 * _456) * _1337) * _1335;
        _1348 = ((_1288 * _466) * _1337) * _1335;
        _1349 = ((_1290 * _476) * _1337) * _1335;
    }
    else
    {
        _1347 = 0.0f;
        _1348 = 0.0f;
        _1349 = 0.0f;
    }
    bool _1351;
    if (!(_1293 >= 0.00100000005f))
    {
        _1351 = false;
    }
    else
    {
        _1351 = abs(_1293 + (-0.00100000005f)) > 9.99999975e-06f;
    }
    float _1384 = ((_872 * 0.300000012f) + 0.5f) * _281.w;
    float _1454 = P.Model3.w * 0.00999999978f;
    float _1462 = min(max((min(max(_1454 + (-0.25f), 0.0f), 1.0f) + (-0.25f)) * 1.33333337f, 0.0f), 1.0f);
    float _1468 = (((_1462 * _1462) * 0.5f) * (3.0f - (_1462 * 2.0f))) + 0.5f;
    float _1469 = _761 * 0.318319261f;
    float _1471 = _764 * 0.318319261f;
    float _1472 = _767 * 0.318319261f;
    float _1473 = dot(float3(_1469, _1471, _1472), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1476 = 1.0f - _872;
    float _1477 = _1476 * _1476;
    float _1480 = (1.0f - (_1477 * _1477)) * _871;
    float _1484 = (-0.0f) - P.ViewForward.x;
    float _1486 = (-0.0f) - P.ViewForward.y;
    float _1488 = (-0.0f) - P.ViewForward.z;
    float _1492 = rsqrt(dot(float3(_1484, _1486, _1488), float3(_1484, _1486, _1488)));
    float _1493 = _1492 * _1484;
    float _1494 = _1492 * _1486;
    float _1495 = _1492 * _1488;
    float _1503 = min(max((dot(float3(_1493, _1494, _1495), float3(_559, _560, _561)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _1507 = (_1503 * _1503) * (3.0f - (_1503 * 2.0f));
    float _1515 = (((((2.0f - _1507) * 0.699999988f) + (-0.699999988f)) * _1480) + 0.699999988f) * 0.200000003f;
    float _1518 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _1520 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _1526 = 1.0f - dot(1.0f.xx, float2(abs(_1518), abs(_1520)));
    float _1528 = max((-0.0f) - _1526, 0.0f);
    float _1529 = (-0.0f) - _1528;
    float _1532 = ((_1518 >= 0.0f) ? _1529 : _1528) + _1518;
    float _1535 = ((_1520 >= 0.0f) ? _1529 : _1528) + _1520;
    float _1539 = rsqrt(dot(float3(_1532, _1535, _1526), float3(_1532, _1535, _1526)));
    float _1540 = _1532 * _1539;
    float _1541 = _1535 * _1539;
    float _1542 = _1539 * _1526;
    float _1545 = mad(_1542, P.Normal.x, mad(_1541, _63, _1540 * P.Tangent.x));
    float _1548 = mad(_1542, P.Normal.y, mad(_1541, _67, _1540 * P.Tangent.y));
    float _1551 = mad(_1542, P.Normal.z, mad(_1541, _71, _1540 * P.Tangent.z));
    float _1580 = (((((P.Projection.z / _693) * _1515) * mad(_1551, P.ViewRight.z, mad(_1548, P.ViewRight.y, P.ViewRight.x * _1545))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float _1602 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias()).x;
    float _1603 = _1602 * 0.166649997f;
    float _1653 = (1.0f / ((ShoeDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_1580 * 0.300000012f)) + ((_1580 * 1.29999995f) * _1603), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _693) * _1515) * (0.300000012f - (_1602 * 0.216644987f))) * mad(_1551, P.ViewUp.z, mad(_1548, P.ViewUp.y, P.ViewUp.x * _1545))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _693;
    float _1657 = max((_1653 < 1.5f) ? 0.0f : 1.0f, _1507);
    float _1667 = min(max((min(max(_1454 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _1675 = ((((_1667 * _1667) * (1.0f - _1657)) * (3.0f - (_1667 * 2.0f))) + _1657) * _1480;
    bool _1676 = _466 < _476;
    float _1677 = _1676 ? _476 : _466;
    float _1678 = _1676 ? _466 : _476;
    bool _1679 = _456 < _1677;
    float _1680 = _1679 ? _1677 : _456;
    float _1681 = _1679 ? _456 : _1677;
    float _1683 = _1680 - min(_1681, _1678);
    float _1687 = (_1683 / (_1680 + 1.00000001e-10f)) * 0.699999988f;
    float _1698 = min(max((min(max(1.0f - dot(float3(_210, _211, _212), float3(_146, _145, _147)), 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _1734 = (((((_1675 * (0.399999976f - (_1507 * 0.400000006f))) + 1.0f) * (((_1680 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_1698 * _1698) * 0.800000012f) * (3.0f - (_1698 * 2.0f)), (_1653 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_1507 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_1493, _1494, _1495)) * 0.5f) + 0.5f)))) * (1.0f - min(max((_1104 * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _1747 = abs(((_1681 - _1678) / ((_1683 * 6.0f) + 1.00000001e-10f)) + (_1679 ? (_1676 ? 0.666666687f : (-0.333333343f)) : (_1676 ? (-1.0f) : 0.0f))) * 6.0f;
    float _1782 = (_872 * (-0.200000048f)) + 1.20000005f;
    float _1789 = ((((((((_876 * _894) * _953) * ((_940 * ((_857 * (_221 + (-0.0799999982f))) + 0.0799999982f)) + _939)) + (_853 * ((_823 + ((((2.0f - _776) * _456) * _780) * (((_777 - _761) * 0.5f) + _761))) - (_823 * _835)))) + (((_1384 * _1272.x) * _1277) * (((_1280 - _1187) * 0.300000012f) + _1187))) + (_1351 ? _1347 : 0.0f)) + (max(((_285 * 2.44638562f) * _1182) * _1181, 0.0f) * _1187)) + (((((_1675 * ((_1469 - _794) + ((_1473 - _1469) * 0.200000003f))) + _794) * _1468) * _1734) * (((min(max(abs(_1747 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _1687) + 1.0f))) + ((_794 * _456) * _1782);
    float _1820 = ((((((((_880 * _894) * _953) * ((_940 * _888) + _939)) + (_853 * ((_827 + (((_466 * _780) * (1.68916404f - (_776 * 0.689164042f))) * (((_777 - _764) * 0.5f) + _764))) - (_827 * _835)))) + (((_1384 * _1272.y) * _1277) * (((_1280 - _1191) * 0.300000012f) + _1191))) + (_1351 ? _1348 : 0.0f)) + (max(((_285 * 1.57429421f) * _1182) * _1181, 0.0f) * _1191)) + ((((_1468 * 0.533334017f) * ((_1675 * ((_1471 - _795) + ((_1473 - _1471) * 0.200000003f))) + _795)) * _1734) * (((min(max(2.0f - abs(_1747 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _1687) + 1.0f))) + ((_795 * _466) * _1782);
    float _1850 = ((((((((_884 * _894) * _953) * ((_940 * ((_857 * (_223 + (-0.0799999982f))) + 0.0799999982f)) + _939)) + (_853 * ((_831 + (((_476 * _780) * (1.39732003f - (_776 * 0.397320032f))) * (((_777 - _767) * 0.5f) + _767))) - (_831 * _835)))) + (((_1384 * _1272.z) * _1277) * (((_1280 - _1195) * 0.300000012f) + _1195))) + (_1351 ? _1349 : 0.0f)) + (max(((_285 * 0.840945601f) * _1182) * _1181, 0.0f) * _1195)) + ((((_1468 * 0.199999988f) * ((_1675 * ((_1472 - _796) + ((_1473 - _1472) * 0.200000003f))) + _796)) * _1734) * (((min(max(2.0f - abs(_1747 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _1687) + 1.0f))) + ((_796 * _476) * _1782);
    Result.x = min(max(_1789, 0.0f), 32256.0f);
    Result.y = min(max(_1820, 0.0f), 32256.0f);
    Result.z = min(max(_1850, 0.0f), 32256.0f);
    Result.w = 0.0f;
    return Result.rgb;
}

float GetMaterialCoverage(VertexOutput Input)
{
    // The shadow maps use the full mesh, independent of camera coverage.
    if (GetViewUniforms().shadowDepthPass) { return 1; }
    float Alpha = BaseColorMap.SampleLevel(anisotropicWrap, Input.uv, -1).a;
    return PortraitDitherCoverage(Input, Alpha);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    FSurfaceChannels Channels = EvaluateChannels(GetShoeInputs(Input, FrontFace));
    SurfaceMask = PortraitSurfaceMask(Channels.Material.r);
    return EncodeSurfaceProfile(Channels);
}

GBufferOutput GBufferPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace)
{
    FPortraitInputs P = GetShoeInputs(Input, FrontFace);
    return EncodePortraitSurface(Input, EvaluateChannels(P), float4(P.Tangent.xyz * 0.5 + 0.5, 0.5));
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    FPortraitInputs P = GetShoeInputs(Input, FrontFace);
    SetPortraitLighting(P, Input, 1);
    float3 Color = EvaluateBody(P);
    // The shoe geometry has no anisotropy pass. A packed value of 0.5 denotes zero strength.
    if (scenePass.cartoonPass != CartoonBasePass)
    {
        Color += EvaluateSurfaceLighting(Input, EvaluateChannels(P), float4(P.Tangent.xyz * 0.5 + 0.5, 0.5));
    }
    return SurfaceOutput(ApplySurfaceFog(Input, Color), 1);
}
