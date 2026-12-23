// @domain Surface
// @gbuffer Layer
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "../../../../Shaders/Surfaces/Portrait/PortraitCaster.hlsli"
// Generated from DXIL. See the material program manifest for stage and resource bindings.
Texture2D BaseColorMap;
Texture2D SurfaceMasks; // @default(black)
Texture2D DetailNoise; // @default(black)
Texture2D RegionMasks; // @default(black)
Texture2D ShadingMask; // @default(black)
Texture2D NormalMap; // @default(normal)
Texture2D DitherNoise; // @default(black)
Texture2D LayerMask; // @default(black)
Texture2D DetailMask; // @default(black)
Texture2D ColorNoise; // @default(black)
Texture2D FineDetailMask; // @default(black)
float PhaseSeconds = 0; // @group("Animation") @label("Playback offset (s)")
float3 NoiseOrigin = float3(0, 0, 0); // @group("Animation") @label("Noise origin (cm)")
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

float GetMaterialCoverage(VertexOutput Input)
{
    return PortraitCasterCoverage(Input, BaseColorMap);
}

// GetMaterialCoverage supplies the directional alpha test on its own.
void ShadowDepthPSMain(VertexOutput Input)
{
    if (!IsPortraitDirectionalCaster()) { SampleSurface(Input, BaseColorMap); }
}

FSurfaceChannels EvaluateChannels(FPortraitInputs P)
{
    FSurfaceChannels G = (FSurfaceChannels)0;
    float _48 = P.Screen.x * 0.0f;
    float _50 = P.Screen.y * 0.0f;
    float _51 = _50 + _48;
    float _52 = P.Screen.z * 0.0f;
    float _53 = _52 + _51;
    float _58 = P.RelativePosition.x + _53;
    float _60 = _53 + P.RelativePosition.y;
    float _62 = _53 + P.RelativePosition.z;
    float _63 = _53 + 1.0f;
    float _65 = _58 / _63;
    float _66 = _60 / _63;
    float _67 = _62 / _63;
    float _72 = _65 + P.Camera.x;
    float _74 = _66 + P.Camera.y;
    float _76 = _67 + P.Camera.z;
    float4 _92 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _99 = (_92.x * 2.0f) + (-1.0f);
    float _102 = (_92.y * 2.0f) + (-1.0f);
    float _110 = sqrt(min(max(1.0f - dot(float2(_99, _102), float2(_99, _102)), 0.0f), 1.0f));
    float _115 = rsqrt(dot(float3(_99, _102, _110), float3(_99, _102, _110)));
    float _116 = _115 * _99;
    float _117 = _115 * _102;
    float _118 = _115 * _110;
    float _125 = mad(_118, P.Normal.x, mad(_117, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _116 * P.Tangent.x));
    float _132 = mad(_118, P.Normal.y, mad(_117, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _116 * P.Tangent.y));
    float _139 = mad(_118, P.Normal.z, mad(_117, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _116 * P.Tangent.z));
    float _143 = rsqrt(dot(float3(_125, _132, _139), float3(_125, _132, _139)));
    float4 _151 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float4 _163 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _173 = min(max(min(max(_163.x, 0.0f), 1.0f), 0.0f), 1.0f);
    float _175 = min(max(_151.x, 0.0f), 1.0f);
    float _177 = min(max(_151.y, 0.0f), 1.0f);
    float _179 = min(max(_151.z, 0.0f), 1.0f);
    float _181 = min(max(_163.z, 0.0f), 1.0f);
    float4 _189 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _195 = P.Center.x - P.Camera.x;
    float _197 = P.Center.y - P.Camera.y;
    float _199 = P.Center.z - P.Camera.z;
    float4 _207 = DetailMask.SampleLevel(anisotropicClamp, float2(P.UVPair.xy), -1.0f);
    float _209 = _207.x;
    float _210 = P.UVPair.x * 150.0f;
    float _212 = _210 + 0.0f;
    float _213 = P.UVPair.y * 150.0f;
    float _214 = _213 + (-12.2384005f);
    float _216 = _209 * 0.25f;
    float _218 = P.Camera.x - _72;
    float _219 = P.Camera.y - _74;
    float _220 = P.Camera.z - _76;
    float _224 = rsqrt(dot(float3(_218, _219, _220), float3(_218, _219, _220)));
    float _311;
    if (!(_216 <= 0.0f))
    {
        float _227 = floor(_212);
        float _228 = floor(_214);
        float _229 = frac(_212);
        float _230 = frac(_214);
        float _240 = ((P.Camera.x + NoiseOrigin.x) * 0.00499999989f) + ((_218 * 1.57079995f) * _224);
        float _244 = ((P.Camera.y + NoiseOrigin.y) * 0.00499999989f) + ((_219 * 1.57079995f) * _224);
        float _248 = ((P.Camera.z + NoiseOrigin.z) * 0.00499999989f) + ((_220 * 1.57079995f) * _224);
        float _251 = (_229 < 0.5f) ? (-1.0f) : 1.0f;
        float _253 = (_230 < 0.5f) ? (-1.0f) : 1.0f;
        float _254 = _227 * 123.449997f;
        float _256 = frac(_254);
        float _257 = _228 * 345.559998f;
        float _259 = frac(_257);
        float _260 = _256 + 44.5600014f;
        float _262 = _259 + 44.5600014f;
        float _263 = dot(float2(_256, _259), float2(_260, _262));
        float _266 = _256 + _263;
        float _267 = _259 + _263;
        float _268 = _266 * _267;
        float _269 = frac(_268);
        float _270 = _227 + _251;
        float _271 = _270 * 123.449997f;
        float _272 = frac(_271);
        float _273 = _272 + 44.5600014f;
        float _274 = dot(float2(_272, _259), float2(_273, _262));
        float _277 = _272 + _274;
        float _278 = _259 + _274;
        float _279 = _277 * _278;
        float _280 = frac(_279);
        float _281 = _228 + _253;
        float _282 = _281 * 345.559998f;
        float _283 = frac(_282);
        float _284 = _283 + 44.5600014f;
        float _285 = dot(float2(_256, _283), float2(_260, _284));
        float _288 = _256 + _285;
        float _289 = _283 + _285;
        float _290 = _288 * _289;
        float _291 = frac(_290);
        float _292 = dot(float2(_272, _283), float2(_273, _284));
        float _295 = _272 + _292;
        float _296 = _283 + _292;
        float _297 = _295 * _296;
        float _298 = frac(_297);
        float _299 = _216 + 0.150000006f;
        float _301 = _299 * _299;
        float _302 = _229 - _269;
        float _303 = _269 * 123.0f;
        float _306 = _230 - frac(_303);
        float _307 = dot(float2(_302, _306), float2(_302, _306));
        float _417;
        if (_307 > _301)
        {
            _417 = 0.0f;
        }
        else
        {
            float _428 = _269 * 0.103100002f;
            float _430 = frac(_428);
            float _431 = _430 + 33.3300018f;
            float _433 = _430 * _431;
            float _434 = _433 * _433;
            float _436 = frac(_434 * 2.0f);
            float _441 = frac((_436 * 17.1299992f) + 0.709999979f);
            float _446 = frac((_441 * 13.1899996f) + 0.529999971f);
            float _455 = min(max((((-0.150000006f) - (_269 * _216)) + sqrt(_307)) * (-3.33333325f), 0.0f), 1.0f);
            _417 = ((((_455 * _455) * _269) * (3.0f - (_455 * 2.0f))) * ((frac((_446 * 23.1700001f) + 0.370000005f) < 0.0f) ? 0.0f : 1.0f)) * min(max(sin(dot(float3(_240, _244, _248), float3((_436 * 2.0f) + (-1.0f), (_441 * 2.0f) + (-1.0f), (_446 * 2.0f) + (-1.0f))) + ((P.Animation.z * 1.57079995f) * _269)), 0.0f), 1.0f);
        }
        float _419 = _229 - _251;
        float _420 = _419 - _280;
        float _421 = _280 * 123.0f;
        float _423 = _230 - frac(_421);
        float _424 = dot(float2(_420, _423), float2(_420, _423));
        float _484;
        if (_424 > _301)
        {
            _484 = 0.0f;
        }
        else
        {
            float _495 = _280 * 0.103100002f;
            float _496 = frac(_495);
            float _497 = _496 + 33.3300018f;
            float _498 = _496 * _497;
            float _499 = _498 * _498;
            float _501 = frac(_499 * 2.0f);
            float _504 = frac((_501 * 17.1299992f) + 0.709999979f);
            float _507 = frac((_504 * 13.1899996f) + 0.529999971f);
            float _514 = min(max((((-0.150000006f) - (_280 * _216)) + sqrt(_424)) * (-3.33333325f), 0.0f), 1.0f);
            _484 = ((((_514 * _514) * _280) * (3.0f - (_514 * 2.0f))) * ((frac((_507 * 23.1700001f) + 0.370000005f) < 0.0f) ? 0.0f : 1.0f)) * min(max(sin(dot(float3(_240, _244, _248), float3((_501 * 2.0f) + (-1.0f), (_504 * 2.0f) + (-1.0f), (_507 * 2.0f) + (-1.0f))) + ((P.Animation.z * 1.57079995f) * _280)), 0.0f), 1.0f);
        }
        float _486 = _229 - _291;
        float _487 = _230 - _253;
        float _488 = _291 * 123.0f;
        float _490 = _487 - frac(_488);
        float _491 = dot(float2(_486, _490), float2(_486, _490));
        float _541;
        if (_491 > _301)
        {
            _541 = 0.0f;
        }
        else
        {
            float _551 = _291 * 0.103100002f;
            float _552 = frac(_551);
            float _553 = _552 + 33.3300018f;
            float _554 = _552 * _553;
            float _555 = _554 * _554;
            float _557 = frac(_555 * 2.0f);
            float _560 = frac((_557 * 17.1299992f) + 0.709999979f);
            float _563 = frac((_560 * 13.1899996f) + 0.529999971f);
            float _570 = min(max((((-0.150000006f) - (_291 * _216)) + sqrt(_491)) * (-3.33333325f), 0.0f), 1.0f);
            _541 = ((((_570 * _570) * _291) * (3.0f - (_570 * 2.0f))) * ((frac((_563 * 23.1700001f) + 0.370000005f) < 0.0f) ? 0.0f : 1.0f)) * min(max(sin(dot(float3(_240, _244, _248), float3((_557 * 2.0f) + (-1.0f), (_560 * 2.0f) + (-1.0f), (_563 * 2.0f) + (-1.0f))) + ((P.Animation.z * 1.57079995f) * _291)), 0.0f), 1.0f);
        }
        float _543 = _419 - _298;
        float _544 = _298 * 123.0f;
        float _546 = _487 - frac(_544);
        float _547 = dot(float2(_543, _546), float2(_543, _546));
        float _597;
        if (_547 > _301)
        {
            _597 = 0.0f;
        }
        else
        {
            float _603 = _298 * 0.103100002f;
            float _604 = frac(_603);
            float _605 = _604 + 33.3300018f;
            float _606 = _604 * _605;
            float _607 = _606 * _606;
            float _609 = frac(_607 * 2.0f);
            float _612 = frac((_609 * 17.1299992f) + 0.709999979f);
            float _615 = frac((_612 * 13.1899996f) + 0.529999971f);
            float _622 = min(max((((-0.150000006f) - (_298 * _216)) + sqrt(_547)) * (-3.33333325f), 0.0f), 1.0f);
            _597 = ((((_622 * _622) * _298) * (3.0f - (_622 * 2.0f))) * ((frac((_615 * 23.1700001f) + 0.370000005f) < 0.0f) ? 0.0f : 1.0f)) * min(max(sin(dot(float3(_240, _244, _248), float3((_609 * 2.0f) + (-1.0f), (_612 * 2.0f) + (-1.0f), (_615 * 2.0f) + (-1.0f))) + ((P.Animation.z * 1.57079995f) * _298)), 0.0f), 1.0f);
        }
        _311 = min(max(((_484 + _417) + _541) + _597, 0.0f), 1.0f);
    }
    else
    {
        _311 = 0.0f;
    }
    float _320 = ((min(max(0.00124999997f / P.Screen.w, 0.0f), 1.0f) * 3.0f) + 1.0f) * _189.w;
    float _327 = min(max(((_311 * _209) + (-0.800000012f)) * 5.00000048f, 0.0f), 1.0f);
    float _339 = dot(float3(((_175 + (-0.0399999991f)) * _173) + 0.0399999991f, ((_177 + (-0.0399999991f)) * _173) + 0.0399999991f, ((_179 + (-0.0399999991f)) * _173) + 0.0399999991f), float3(0.300000012f, 0.589999974f, 0.109999999f));
    G.NormalBloom.x = ((_125 * 0.5f) * _143) + 0.5f;
    G.NormalBloom.y = ((_132 * 0.5f) * _143) + 0.5f;
    G.NormalBloom.z = ((_139 * 0.5f) * _143) + 0.5f;
    G.NormalBloom.w = (log2((_320 + 1.00390625f) - ((((_327 * _327) * _320) * (3.0f - (_327 * 2.0f))) * ((min(max((sqrt(((_197 * _197) + (_195 * _195)) + (_199 * _199)) * 0.000500000024f) + (-0.100000001f), 0.0f), 1.0f) * 9.0f) + 1.0f))) * 0.0625f) + 0.5f;
    G.Material.x = _173;
    G.Material.y = 0.0625f;
    G.Material.z = min(max(max(_163.y, 0.00700000022f), 0.0f), 1.0f);
    G.Material.w = 0.109803922f;
    G.Albedo.x = _175;
    G.Albedo.y = _177;
    G.Albedo.z = _179;
    G.Albedo.w = max(_181, (((_339 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_339 * 4.79510021f)) + (((_339 * 2.04040003f) + (-0.332399994f)) * _181)) * _181)) * _181);
    return G;
}

float4 EvaluateAnisotropy(FPortraitInputs P)
{
    float4 Result = 0;
    float4 _46 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _53 = (_46.x * 2.0f) + (-1.0f);
    float _56 = (_46.y * 2.0f) + (-1.0f);
    float _65 = sqrt(min(max(1.0f - dot(float2(_53, _56), float2(_53, _56)), 0.0f), 1.0f));
    float _70 = rsqrt(dot(float3(_53, _56, _65), float3(_53, _56, _65)));
    float _71 = _70 * _53;
    float _72 = _70 * _56;
    float _73 = _70 * _65;
    float _80 = mad(_73, P.Normal.x, mad(_72, ((P.Normal.y * P.Tangent.z) - (P.Normal.z * P.Tangent.y)) * P.Normal.w, _71 * P.Tangent.x));
    float _87 = mad(_73, P.Normal.y, mad(_72, ((P.Normal.z * P.Tangent.x) - (P.Normal.x * P.Tangent.z)) * P.Normal.w, _71 * P.Tangent.y));
    float _94 = mad(_73, P.Normal.z, mad(_72, ((P.Normal.x * P.Tangent.y) - (P.Normal.y * P.Tangent.x)) * P.Normal.w, _71 * P.Tangent.z));
    float _98 = rsqrt(dot(float3(_80, _87, _94), float3(_80, _87, _94)));
    float _99 = _98 * _80;
    float _100 = _98 * _87;
    float _101 = _98 * _94;
    float4 _109 = LayerMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _116 = rsqrt(dot(float3(P.Tangent.xyz), float3(P.Tangent.xyz)));
    float _117 = _116 * P.Tangent.x;
    float _118 = _116 * P.Tangent.y;
    float _119 = _116 * P.Tangent.z;
    float _122 = (_119 * _100) - (_118 * _101);
    float _125 = (_117 * _101) - (_119 * _99);
    float _128 = (_118 * _99) - (_117 * _100);
    float _131 = (_125 * _101) - (_128 * _100);
    float _134 = (_128 * _99) - (_122 * _101);
    float _137 = (_122 * _100) - (_125 * _99);
    float _142 = rsqrt(dot(float3(_131, _134, _137), float3(_131, _134, _137))) * 0.5f;
    Result.x = (_131 * _142) + 0.5f;
    Result.y = (_134 * _142) + 0.5f;
    Result.z = (_137 * _142) + 0.5f;
    Result.w = (min(max((0.5f - _109.y) * _109.x, -1.0f), 1.0f) * 0.5f) + 0.5f;
    return Result;
}

float3 EvaluateBody(FPortraitInputs P)
{
    float4 Result = 0;
    float _57 = 1.0f / P.Screen.w;
    float _59 = P.Tangent.z * P.Normal.y;
    float _60 = P.Tangent.y * P.Normal.z;
    float _61 = _59 - _60;
    float _62 = P.Normal.w * _61;
    float _63 = P.Tangent.x * P.Normal.z;
    float _64 = P.Tangent.z * P.Normal.x;
    float _65 = _63 - _64;
    float _66 = P.Normal.w * _65;
    float _67 = P.Tangent.y * P.Normal.x;
    float _68 = P.Tangent.x * P.Normal.y;
    float _69 = _67 - _68;
    float _70 = _69 * P.Normal.w;
    float _84 = P.Screen.x * 0.0f;
    float _86 = P.Screen.y * 0.0f;
    float _87 = _86 + _84;
    float _88 = P.Screen.z * 0.0f;
    float _89 = _88 + _87;
    float _94 = _89 + P.RelativePosition.x;
    float _96 = _89 + P.RelativePosition.y;
    float _98 = _89 + P.RelativePosition.z;
    float _99 = _89 + 1.0f;
    float _100 = _94 / _99;
    float _101 = _96 / _99;
    float _102 = _98 / _99;
    float _107 = _100 + P.Camera.x;
    float _109 = _101 + P.Camera.y;
    float _111 = _102 + P.Camera.z;
    float _118 = (-0.0f) - _100;
    float _120 = (-0.0f) - _101;
    float _121 = (-0.0f) - _102;
    float _127 = rsqrt(dot(float3(_118, _120, _121), float3(_118, _120, _121)));
    float _132 = P.Projection.w * 0.0f;
    bool _134 = _132 >= 1.0f;
    float _147;
    float _148;
    float _149;
    if (_134)
    {
        float _139 = (-0.0f) - P.ViewForward.x;
        float _141 = (-0.0f) - P.ViewForward.y;
        float _143 = (-0.0f) - P.ViewForward.z;
        _147 = _141;
        _148 = _139;
        _149 = _143;
    }
    else
    {
        float _144 = _127 * _118;
        float _145 = _127 * _120;
        float _146 = _127 * _121;
        _147 = _145;
        _148 = _144;
        _149 = _146;
    }
    float4 _159 = NormalMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _164 = _159.x * 2.0f;
    float _166 = _164 + (-1.0f);
    float _168 = _159.y * 2.0f;
    float _169 = _168 + (-1.0f);
    float _173 = 1.0f - dot(float2(_166, _169), float2(_166, _169));
    float _176 = sqrt(min(max(_173, 0.0f), 1.0f));
    float _180 = rsqrt(dot(float3(_166, _169, _176), float3(_166, _169, _176)));
    float _181 = _166 * _180;
    float _182 = _169 * _180;
    float _183 = _176 * _180;
    float _184 = P.Tangent.x * _181;
    float _185 = _182 * _62;
    float _186 = _185 + _184;
    float _187 = _183 * P.Normal.x;
    float _188 = _187 + _186;
    float _189 = P.Tangent.y * _181;
    float _190 = _182 * _66;
    float _191 = _190 + _189;
    float _192 = _183 * P.Normal.y;
    float _193 = _192 + _191;
    float _194 = P.Tangent.z * _181;
    float _195 = _182 * _70;
    float _196 = _195 + _194;
    float _197 = _183 * P.Normal.z;
    float _198 = _197 + _196;
    float _202 = rsqrt(dot(float3(_188, _193, _198), float3(_188, _193, _198)));
    float _203 = _188 * _202;
    float _204 = _193 * _202;
    float _205 = _198 * _202;
    float _210 = P.Model1.z * 0.00999999978f;
    float _220 = min(max((min(max(_210 + (-0.25f), 0.0f), 1.0f) + (-0.25f)) * 1.33333337f, 0.0f), 1.0f);
    float _221 = _203 * _204;
    float _222 = _204 * _205;
    float _223 = _205 * _205;
    float _224 = _205 * _203;
    float _227 = (_203 * _203) - (_204 * _204);
    float _242 = _227 * 0.0175211839f;
    float _247 = max(0.0f, (dot(float4(0.0134451333f, -0.0262067579f, 0.0113478582f, 0.0342088193f), float4(_221, _222, _223, _224)) + _242) + dot(float4(0.0155272847f, -0.0542759113f, 0.10902898f, 0.222802296f), float4(_203, _204, _205, 1.0f))) * 1.10589826f;
    float _264 = max(0.0f, (dot(float4(0.0134534687f, -0.0261900853f, 0.0118170762f, 0.0342088193f), float4(_221, _222, _223, _224)) + _242) + dot(float4(0.0155173447f, -0.0542759113f, 0.1062456f, 0.224987492f), float4(_203, _204, _205, 1.0f))) * 1.20000005f;
    float _283 = max(0.0f, (dot(float4(0.013436798f, -0.0262067579f, 0.0117448894f, 0.0342088193f), float4(_221, _222, _223, _224)) + (_227 * 0.0175378546f)) + dot(float4(0.0155571066f, -0.0543156751f, 0.106643222f, 0.22473608f), float4(_203, _204, _205, 1.0f))) * 1.07552326f;
    float4 _292 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _294 = _292.x;
    float _295 = _292.y;
    float _296 = _292.z;
    float4 _305 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _310 = max(_305.y, 0.00700000022f);
    float _313 = min(max(_305.x, 0.0f), 1.0f);
    float _315 = min(max(_313, 0.0f), 1.0f);
    float _316 = 1.0f - _315;
    float _317 = _316 * _294;
    float _318 = _316 * _295;
    float _319 = _316 * _296;
    float _320 = _317 * 0.959999979f;
    float _322 = _318 * 0.959999979f;
    float _323 = _319 * 0.959999979f;
    float _329 = P.Visibility.z * P.Visibility.z;
    float _330 = P.Visibility.x * P.Visibility.x;
    bool _334 = dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f;
    float _341;
    float _343;
    float _344;
    float _345;
    float _347;
    float _349;
    float _351;
    float _352;
    float _353;
    if (_334)
    {
        float _336 = _330 + (-1.0f);
        float _337 = P.KeyDirection.w * _336;
        float _338 = _337 + 1.0f;
        float _339 = P.KeyDirection.w * 0.0f;
        float _340 = _339 + 1.0f;
        _341 = P.KeyEnergy.x;
        _343 = P.KeyEnergy.y;
        _344 = P.KeyEnergy.z;
        _345 = P.KeyDirection.x;
        _347 = P.KeyDirection.y;
        _349 = P.KeyDirection.z;
        _351 = _338;
        _352 = _340;
        _353 = 2.0f;
    }
    else
    {
        _341 = 3.5f;
        _343 = 3.5f;
        _344 = 3.5f;
        _345 = -0.383022219f;
        _347 = -0.178606197f;
        _349 = 0.906307817f;
        _351 = _330;
        _352 = 1.0f;
        _353 = 1.0f;
    }
    float _354 = 1.0f - _352;
    float _358 = max(min(max(_354, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _366;
    if (_134)
    {
        _366 = 1.0f / (((P.Screen.z * 0.5f) * _57) + 9.99999994e-09f);
    }
    else
    {
        _366 = _57;
    }
    float _378 = (_358 * (1.0f - _353)) + _353;
    float _379 = _378 * _264;
    float _380 = _378 * _247;
    float _381 = _378 * _283;
    float _382 = min(_351, _329);
    float _383 = _382 * _341;
    float _384 = _382 * _343;
    float _385 = _382 * _344;
    float _392 = 1.0f - dot(float3(_320, _322, _323), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _396 = ((_392 * _392) * 0.449999988f) + 0.550000012f;
    float _398 = _396 * _264;
    float _399 = _396 * _247;
    float _400 = _396 * _283;
    float _402 = max(_398, max(_399, _400));
    float _407;
    float _408;
    float _409;
    if (_402 > 0.0f)
    {
        _407 = _399 / _402;
        _408 = _398 / _402;
        _409 = _400 / _402;
    }
    else
    {
        _407 = _399;
        _408 = _398;
        _409 = _400;
    }
    float _410 = _408 * _408;
    float _411 = _407 * _407;
    float _412 = _409 * _409;
    float _415 = min(min(_305.z, (min(max((_366 * 0.00999999978f) * P.Projection.x, 0.5f), 1.0f) * (P.Visibility.w + (-1.0f))) + 1.0f), 1.0f);
    float _419 = (((_415 * _415) + (-1.0f)) * 0.5f) + 1.0f;
    float _463;
    float _464;
    float _465;
    if (_419 < 1.0f)
    {
        _463 = max(_419, (((_410 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_410 * 4.79510021f)) + (_419 * ((_410 * 2.04040003f) + (-0.332399994f)))) * _419)) * _419);
        _464 = max(_419, (((_411 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_411 * 4.79510021f)) + (_419 * ((_411 * 2.04040003f) + (-0.332399994f)))) * _419)) * _419);
        _465 = max(_419, (((_412 * 2.75519991f) + 0.690299988f) + (((0.641700029f - (_412 * 4.79510021f)) + (_419 * ((_412 * 2.04040003f) + (-0.332399994f)))) * _419)) * _419);
    }
    else
    {
        _463 = _419;
        _464 = _419;
        _465 = _419;
    }
    float _466 = _463 * _398;
    float _467 = _464 * _399;
    float _468 = _465 * _400;
    float _471 = ((_466 - _383) * _358) + _383;
    float _474 = ((_467 - _384) * _358) + _384;
    float _477 = ((_468 - _385) * _358) + _385;
    float _478 = _471 * 0.318319261f;
    float _480 = _474 * 0.318319261f;
    float _481 = _477 * 0.318319261f;
    float _482 = dot(float3(_478, _480, _481), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _488 = P.ViewForward.x * (-0.707106769f);
    float _490 = _488 - _345;
    float _491 = _358 * _490;
    float _492 = _345 + _491;
    float _494 = P.ViewForward.y * (-0.707106769f);
    float _495 = _494 - _347;
    float _496 = _358 * _495;
    float _497 = _347 + _496;
    float _498 = 0.707106769f - _349;
    float _500 = _498 * _358;
    float _501 = _349 + _500;
    float _505 = rsqrt(dot(float3(_492, _497, _501), float3(_492, _497, _501)));
    float _506 = _505 * _492;
    float _507 = _505 * _497;
    float _508 = _501 * _505;
    float _512 = rsqrt(dot(float3(_506, _507, _508), float3(_506, _507, _508)));
    float _513 = _512 * _506;
    float _514 = _512 * _507;
    float _515 = _508 * _512;
    float _516 = dot(float3(_148, _147, _149), float3(_513, _514, _515));
    float4 _526 = ShadingMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _529 = _526.y;
    float _532 = min(max(_516, 0.0f), 1.0f) * 0.200000018f;
    float _534 = _532 + 0.400000006f;
    float _536 = _534 + (-0.5f);
    float _539 = abs(_516) * _536;
    float _540 = _539 + 0.5f;
    float _541 = 1.0f - _529;
    float _542 = _541 + _540;
    float _544 = (P.Weights.z + (-0.5f)) * 2.0f;
    float _546 = (P.Weights.w + (-0.5f)) * 2.0f;
    float _550 = dot(float3(_513, _514, _515), float3(_203, _204, _205)) * 0.5f;
    float _551 = _550 + 0.5f;
    float _552 = 0.100000001f - _542;
    float _554 = _551 + _552;
    float _555 = _554 / 0.200000003f;
    float _558 = min(max(_555, 0.0f), 1.0f);
    float _559 = _558 * _558;
    float _560 = _558 * 2.0f;
    float _561 = 3.0f - _560;
    float _563 = _559 * _561;
    float _566 = (_358 * (1.0f - _329)) + _329;
    float _570 = min(max(_529 * 5.0f, 0.0f), 1.0f);
    float _574 = (_570 * _570) * (3.0f - (_570 * 2.0f));
    float _576 = (_563 * _566) * _574;
    float _577 = 1.0f - _576;
    float _578 = _577 * _577;
    float _579 = 1.0f - _351;
    float _580 = _579 * _358;
    float _581 = _351 + _580;
    float _582 = min(_581, _566);
    float _585 = (1.0f - (_578 * _578)) * _582;
    float _589 = (-0.0f) - P.ViewForward.x;
    float _591 = (-0.0f) - P.ViewForward.y;
    float _593 = (-0.0f) - P.ViewForward.z;
    float _597 = rsqrt(dot(float3(_589, _591, _593), float3(_589, _591, _593)));
    float _598 = _597 * _589;
    float _599 = _597 * _591;
    float _600 = _597 * _593;
    float _608 = min(max((dot(float3(_598, _599, _600), float3(_513, _514, _515)) * 1.25f) + 1.0f, 0.0f), 1.0f);
    float _612 = (_608 * _608) * (3.0f - (_608 * 2.0f));
    float _620 = (((((2.0f - _612) * 0.699999988f) + (-0.699999988f)) * _585) + 0.699999988f) * 0.200000003f;
    float _626 = 1.0f - dot(1.0f.xx, float2(abs(_544), abs(_546)));
    float _628 = max((-0.0f) - _626, 0.0f);
    float _629 = (-0.0f) - _628;
    float _632 = ((_544 >= 0.0f) ? _629 : _628) + _544;
    float _635 = ((_546 >= 0.0f) ? _629 : _628) + _546;
    float _639 = rsqrt(dot(float3(_632, _635, _626), float3(_632, _635, _626)));
    float _640 = _632 * _639;
    float _641 = _635 * _639;
    float _642 = _639 * _626;
    float _645 = mad(_642, P.Normal.x, mad(_641, _62, _640 * P.Tangent.x));
    float _648 = mad(_642, P.Normal.y, mad(_641, _66, _640 * P.Tangent.y));
    float _651 = mad(_642, P.Normal.z, mad(_641, _70, _640 * P.Tangent.z));
    float _680 = (((((P.Projection.z / _366) * _620) * mad(_651, P.ViewRight.z, mad(_648, P.ViewRight.y, P.ViewRight.x * _645))) * P.Viewport.x) * P.Viewport.z) * min(max((min(P.Screen.x, P.Viewport.x - P.Screen.x) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f);
    float4 _688 = DitherNoise.SampleBias(anisotropicWrap, float2(P.Screen.x * 0.015625f, P.Screen.y * 0.015625f), MaterialMipBias());
    float _704 = float(((uint(P.Animation.x + P.Screen.y) << 1u) + uint(P.Animation.x + P.Screen.x)) % 5u) + _688.x;
    float _705 = _704 * 0.166649997f;
    float _758 = (1.0f / ((PortraitDeviceDepth(float2(((P.Viewport.z * P.Screen.x) - (_680 * 0.300000012f)) + ((_680 * 1.29999995f) * _705), (P.Viewport.w * P.Screen.y) + (((((((P.Projection.w / _366) * _620) * (0.300000012f - (_704 * 0.216644987f))) * mad(_651, P.ViewUp.z, mad(_648, P.ViewUp.y, P.ViewUp.x * _645))) * P.Viewport.y) * P.Viewport.w) * min(max((min(P.Screen.y, P.Viewport.y - P.Screen.y) + (-0.5f)) * 0.00999999978f, 0.0f), 1.0f)))).x * 0.5f) + 9.99999994e-09f)) - _366;
    float _762 = max((_758 < 1.5f) ? 0.0f : 1.0f, _612);
    float _772 = min(max((min(max(_210 + (-0.800000012f), 0.0f), 1.0f) + (-0.600000024f)) * 2.50000024f, 0.0f), 1.0f);
    float _780 = ((((_772 * _772) * (1.0f - _762)) * (3.0f - (_772 * 2.0f))) + _762) * _585;
    bool _781 = _295 < _296;
    float _782 = _781 ? _296 : _295;
    float _783 = _781 ? _295 : _296;
    bool _784 = _294 < _782;
    float _785 = _784 ? _782 : _294;
    float _786 = _784 ? _294 : _782;
    float _788 = _785 - min(_786, _783);
    float _792 = (_788 / (_785 + 1.00000001e-10f)) * 0.699999988f;
    float _793 = dot(float3(_203, _204, _205), float3(_148, _147, _149));
    float _803 = min(max((min(max(1.0f - _793, 0.0f), 1.0f) + (-0.5f)) * 1.66666663f, 0.0f), 1.0f);
    float _807 = P.Center.x - P.Camera.x;
    float _809 = P.Center.y - P.Camera.y;
    float _811 = P.Center.z - P.Camera.z;
    float _854 = (((((_780 * (0.399999976f - (_612 * 0.400000006f))) + 1.0f) * (((_785 + (-1.0f)) * 0.5f) + 1.0f)) * max(((_803 * _803) * 0.800000012f) * (3.0f - (_803 * 2.0f)), (_758 < 4.0f) ? 0.0f : 1.0f)) * (1.0f - ((_612 * 0.399999976f) * ((dot(float3(0.0f, 1.0f, 0.0f), float3(_598, _599, _600)) * 0.5f) + 0.5f)))) * (1.0f - min(max((sqrt(((_809 * _809) + (_807 * _807)) + (_811 * _811)) * 0.000500000024f) + (-0.300000012f), 0.0f), 1.0f));
    float _867 = abs(((_786 - _783) / ((_788 * 6.0f) + 1.00000001e-10f)) + (_784 ? (_781 ? 0.666666687f : (-0.333333343f)) : (_781 ? (-1.0f) : 0.0f))) * 6.0f;
    float _874 = _526.x * ((((_220 * _220) * 0.5f) * (3.0f - (_220 * 2.0f))) + 0.5f);
    float _884 = dot(float3(((_466 - _341) * _358) + _341, ((_467 - _343) * _358) + _343, ((_468 - _344) * _358) + _344), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _888 = max(_379, max(_380, _381));
    float _893;
    float _894;
    float _895;
    if (_888 > 0.0f)
    {
        _893 = _380 / _888;
        _894 = _379 / _888;
        _895 = _381 / _888;
    }
    else
    {
        _893 = _380;
        _894 = _379;
        _895 = _381;
    }
    float _905 = min(max(((dot(float3(_379, _380, _381), float3(0.300000012f, 0.589999974f, 0.109999999f)) / max(0.00999999978f, _884)) * 0.5f) + 0.5f, 0.0f), 1.0f) * _884;
    float _908 = (_415 * 0.125f) + 0.125f;
    float _910 = (_894 * _908) * _905;
    float _912 = (_893 * _908) * _905;
    float _914 = (_895 * _908) * _905;
    float _918 = 1.10000002f - _542;
    float _924 = min(_581, min(max(((_550 + 0.600000024f) - _542) / _918, 0.0f), 1.0f) * _576);
    float _942 = (((min(max(((_542 + (-0.400000006f)) * 2.0f) + 0.5f, 0.0f), 1.0f) * 0.25f) + (-0.25f)) * min(1.0f - min(max(dot(float3(_513, _514, _515), float3(_148, _147, _149)), 0.0f), 1.0f), 1.0f)) + 1.0f;
    float _943 = _166 + 0.0f;
    float _944 = 0.0f - _166;
    float _945 = _944 * 0.0f;
    float _946 = _943 + _945;
    float _947 = _169 + 0.0f;
    float _948 = 0.0f - _169;
    float _949 = _948 * 0.0f;
    float _950 = _947 + _949;
    float _951 = _176 + 0.0f;
    float _952 = 1.0f - _176;
    float _953 = _952 * 0.0f;
    float _954 = _951 + _953;
    float _958 = rsqrt(dot(float3(_946, _950, _954), float3(_946, _950, _954)));
    float _959 = _946 * _958;
    float _960 = _950 * _958;
    float _961 = _954 * _958;
    float _962 = P.Tangent.x * _959;
    float _963 = _960 * _62;
    float _964 = _963 + _962;
    float _965 = _961 * P.Normal.x;
    float _966 = _965 + _964;
    float _967 = P.Tangent.y * _959;
    float _968 = _960 * _66;
    float _969 = _968 + _967;
    float _970 = _961 * P.Normal.y;
    float _971 = _970 + _969;
    float _972 = P.Tangent.z * _959;
    float _973 = _960 * _70;
    float _974 = _973 + _972;
    float _975 = _961 * P.Normal.z;
    float _976 = _975 + _974;
    float _980 = rsqrt(dot(float3(_966, _971, _976), float3(_966, _971, _976)));
    float _981 = _966 * _980;
    float _982 = _971 * _980;
    float _983 = _976 * _980;
    float4 _991 = LayerMask.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _993 = _991.x;
    float _994 = _991.y;
    float _995 = _148 + _513;
    float _996 = _147 + _514;
    float _997 = _149 + _515;
    float _1001 = rsqrt(dot(float3(_995, _996, _997), float3(_995, _996, _997)));
    float _1002 = _995 * _1001;
    float _1003 = _996 * _1001;
    float _1004 = _997 * _1001;
    float _1009 = min(max(dot(float3(_148, _147, _149), float3(_1002, _1003, _1004)), -1.0f), 1.0f);
    float _1010 = _148 * _1009;
    float _1011 = _1002 - _1010;
    float _1012 = _147 * _1009;
    float _1013 = _1003 - _1012;
    float _1014 = _149 * _1009;
    float _1015 = _1004 - _1014;
    float _1021 = rsqrt(max(dot(float3(_1011, _1013, _1015), float3(_1011, _1013, _1015)), 9.99999997e-07f));
    float _1022 = _581 * _563;
    float _1024 = _1022 * acos(_1009);
    float _1025 = sin(_1024);
    float _1026 = cos(_1024);
    float _1027 = _148 * _1026;
    float _1028 = _1011 * _1021;
    float _1029 = _1028 * _1025;
    float _1030 = _1029 + _1027;
    float _1031 = _147 * _1026;
    float _1032 = _1013 * _1021;
    float _1033 = _1032 * _1025;
    float _1034 = _1033 + _1031;
    float _1035 = _149 * _1026;
    float _1036 = _1015 * _1021;
    float _1037 = _1036 * _1025;
    float _1038 = _1037 + _1035;
    float _1042 = rsqrt(dot(float3(_1030, _1034, _1038), float3(_1030, _1034, _1038)));
    float _1043 = _1030 * _1042;
    float _1044 = _1034 * _1042;
    float _1045 = _1038 * _1042;
    float _1049 = rsqrt(dot(float3(_1043, _1044, _1045), float3(_1043, _1044, _1045)));
    float _1050 = _1049 * _1043;
    float _1051 = _1049 * _1044;
    float _1052 = _1049 * _1045;
    float _1054 = (_310 * _310) * 2.14159203f;
    float _1056 = _379 * _1054;
    float _1057 = _380 * _1054;
    float _1058 = _381 * _1054;
    float _1059 = dot(float3(_294, _295, _296), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1064 = (_1056 + _379) - (_1059 * _1056);
    float _1067 = (_1057 + _380) - (_1059 * _1057);
    float _1070 = (_1058 + _381) - (_1059 * _1058);
    float _1073 = min(max(_471, 0.0f), 1.0f) * 0.318309963f;
    float _1077 = min(max(_474, 0.0f), 1.0f) * 0.318309963f;
    float _1080 = min(max(_477, 0.0f), 1.0f) * 0.318309963f;
    float _1081 = dot(float3(_1073, _1077, _1080), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1084 = 1.0f - _1059;
    float _1087 = (_310 * 0.150000006f) * _1084;
    float _1093 = (((_1073 - _1064) + ((_1081 - _1073) * 0.800000012f)) * _1087) + _1064;
    float _1099 = (((_1077 - _1067) + ((_1081 - _1077) * 0.800000012f)) * _1087) + _1067;
    float _1105 = (((_1080 - _1070) + ((_1081 - _1080) * 0.800000012f)) * _1087) + _1070;
    float _1109 = ((_310 * 1.07079601f) * _358) + 1.0f;
    float _1110 = _471 * _1109;
    float _1111 = _474 * _1109;
    float _1112 = _477 * _1109;
    float _1125 = max(dot(float3(0.298999995f, 0.587000012f, 0.114f), float3(_379, _380, _381)) / max(dot(float3(_1110, _1111, _1112), float3(0.298999995f, 0.587000012f, 0.114f)), 0.00100000005f), 1.0f);
    float _1126 = _1125 * _1110;
    float _1127 = _1125 * _1111;
    float _1128 = _1125 * _1112;
    float _1130 = (_563 * _582) * _574;
    float _1131 = _295 + (-0.0399999991f);
    float _1134 = (_315 * _1131) + 0.0399999991f;
    float _1140 = min(max(dot(float3(_981, _982, _983), float3(_1050, _1051, _1052)), 0.0f), 1.0f);
    float _1141 = max(_310, 0.0199999996f);
    float _1150 = min(max(abs(dot(float3(_981, _982, _983), float3(_148, _147, _149))) + 9.99999975e-06f, 0.0f), 1.0f);
    float _1151 = _1050 + _148;
    float _1152 = _1051 + _147;
    float _1153 = _1052 + _149;
    float _1157 = rsqrt(dot(float3(_1151, _1152, _1153), float3(_1151, _1152, _1153)));
    float _1158 = _1157 * _1151;
    float _1159 = _1157 * _1152;
    float _1160 = _1157 * _1153;
    float _1165 = min(max(dot(float3(_981, _982, _983), float3(_1158, _1159, _1160)), 0.0f), 1.0f);
    float _1166 = _1141 * _1141;
    float _1167 = _1166 * _1166;
    float _1171 = (((_1165 * _1167) - _1165) * _1165) + 1.0f;
    float _1173 = sqrt(max(9.99999975e-06f, _1167));
    float _1174 = 1.0f - _1173;
    float _1180 = 1.0f - min(max(dot(float3(_148, _147, _149), float3(_1158, _1159, _1160)), 0.0f), 1.0f);
    float _1181 = _1180 * _1180;
    float _1183 = (_1181 * _1181) * _1180;
    float _1188 = _1183 * min(max(_1134 * 50.0f, 0.0f), 1.0f);
    float _1189 = 1.0f - _1183;
    float _1202 = (_1167 / ((_1171 * _1171) * 3.14159274f)) * (0.5f / ((((_1174 * _1150) + _1173) * _1140) + (((_1174 * _1140) + _1173) * _1150)));
    float _1211 = _294 + (-0.0399999991f);
    float _1216 = ((((((_379 - _1093) + ((_1126 - _379) * _1130)) * _1130) + _1093) * _1140) * _1202) * ((_1189 * ((_315 * _1211) + 0.0399999991f)) + _1188);
    float _1227 = ((((((_380 - _1099) + ((_1127 - _380) * _1130)) * _1130) + _1099) * _1140) * _1202) * ((_1189 * _1134) + _1188);
    float _1236 = _296 + (-0.0399999991f);
    float _1241 = ((((((_381 - _1105) + ((_1128 - _381) * _1130)) * _1130) + _1105) * _1140) * _1202) * ((_1189 * ((_315 * _1236) + 0.0399999991f)) + _1188);
    bool _1244 = ((_993 < 0.00100000005f) ? 0.0f : 1.0f) != 0.0f;
    float _1366;
    float _1367;
    float _1368;
    float _1369;
    float _1370;
    float _1371;
    float _1372;
    float _1373;
    float _1374;
    float _1375;
    float _1376;
    float _1377;
    float _1378;
    float _1379;
    float _1380;
    if (_1244)
    {
        float _1245 = _959 * 5.0f;
        float _1246 = (-0.0f) - _1245;
        float _1247 = _960 * 5.0f;
        float _1248 = (-0.0f) - _1247;
        float _1252 = rsqrt(dot(float3(1.0f, 0.0f, _1246), float3(1.0f, 0.0f, _1246)));
        float _1253 = _1252 * _1246;
        float _1257 = rsqrt(dot(float3(0.0f, 1.0f, _1248), float3(0.0f, 1.0f, _1248)));
        float _1258 = _1257 * _1248;
        float _1259 = P.Tangent.x * _1252;
        float _1260 = _1253 * P.Normal.x;
        float _1261 = _1260 + _1259;
        float _1262 = P.Tangent.y * _1252;
        float _1263 = _1253 * P.Normal.y;
        float _1264 = _1263 + _1262;
        float _1265 = P.Tangent.z * _1252;
        float _1266 = _1253 * P.Normal.z;
        float _1267 = _1266 + _1265;
        float _1268 = _1257 * _62;
        float _1269 = _1268 + 0.0f;
        float _1270 = _1258 * P.Normal.x;
        float _1271 = _1270 + _1269;
        float _1272 = _1257 * _66;
        float _1273 = _1272 + 0.0f;
        float _1274 = _1258 * P.Normal.y;
        float _1275 = _1274 + _1273;
        float _1276 = _1257 * _70;
        float _1277 = _1276 + 0.0f;
        float _1278 = _1258 * P.Normal.z;
        float _1279 = _1278 + _1277;
        float _1280 = _148 + _1043;
        float _1281 = _147 + _1044;
        float _1282 = _149 + _1045;
        float _1286 = rsqrt(dot(float3(_1280, _1281, _1282), float3(_1280, _1281, _1282)));
        float _1287 = _1280 * _1286;
        float _1288 = _1281 * _1286;
        float _1289 = _1282 * _1286;
        float _1294 = min(max(dot(float3(_1287, _1288, _1289), float3(_981, _982, _983)), 0.0f), 1.0f);
        float _1299 = min(max(dot(float3(_148, _147, _149), float3(_1287, _1288, _1289)), 0.0f), 1.0f);
        float _1300 = _994 * 2.0f;
        float _1301 = _1300 * 0.5f;
        float _1302 = 0.5f - _1301;
        float _1305 = ((_294 + (-1.0f)) * 0.5f) + 1.0f;
        float _1309 = ((_295 + (-0.837125003f)) * 0.5f) + 0.837125003f;
        float _1314 = ((_296 + (-0.762162983f)) * 0.5f) + 0.762162983f;
        float _1316 = _1302 + 1.0f;
        float _1317 = _1316 * 0.5625f;
        float _1319 = max(_1317, 0.00100000005f);
        float _1320 = 1.0f - _1302;
        float _1321 = _1320 * 0.5625f;
        float _1322 = max(_1321, 0.00100000005f);
        float _1323 = dot(float3(_1261, _1264, _1267), float3(_1287, _1288, _1289));
        float _1326 = dot(float3(_1271, _1275, _1279), float3(_1287, _1288, _1289));
        float _1329 = _1323 * _1323;
        float _1330 = _1319 * _1319;
        float _1331 = _1329 / _1330;
        float _1332 = _1294 * _1294;
        float _1333 = _1332 + _1331;
        float _1334 = _1326 * _1326;
        float _1335 = _1322 * _1322;
        float _1336 = _1334 / _1335;
        float _1337 = _1333 + _1336;
        float _1338 = _1299 * _1337;
        float _1339 = _1338 * _1338;
        // A folded panel can turn the half vector below the shaded surface.
        // Its clamped N.H and both fiber projections then approach zero.
        // Fade both cloth lobes at the horizon and bound their peak response.
        float fiberVisibility = smoothstep(0.0f, 0.12f, _1294);
        float _1343 = fiberVisibility * 0.0253299996f / max((_1319 * 1.25f) * _1322 * _1339, 0.005f);
        float _1346 = max(max(_1305, _1309), _1314);
        float _1348 = 1.0f / max(_1346, 0.00100000005f);
        float _1350 = (_1346 < 0.00100000005f) ? 0.0f : 1.0f;
        _1366 = ((((_1348 * _1305) + (-1.0f)) * _1350) + 1.0f) * _1343;
        _1367 = ((((_1348 * _1309) + (-1.0f)) * _1350) + 1.0f) * _1343;
        _1368 = ((((_1348 * _1314) + (-1.0f)) * _1350) + 1.0f) * _1343;
        _1369 = _1287;
        _1370 = _1288;
        _1371 = _1289;
        _1372 = _1294;
        _1373 = _1299;
        _1374 = _1302;
        _1375 = _1261;
        _1376 = _1264;
        _1377 = _1267;
        _1378 = _1271;
        _1379 = _1275;
        _1380 = _1279;
    }
    else
    {
        _1366 = 0.0f;
        _1367 = 0.0f;
        _1368 = 0.0f;
        _1369 = 0.0f;
        _1370 = 0.0f;
        _1371 = 0.0f;
        _1372 = 0.0f;
        _1373 = 0.0f;
        _1374 = 0.0f;
        _1375 = 0.0f;
        _1376 = 0.0f;
        _1377 = 0.0f;
        _1378 = 0.0f;
        _1379 = 0.0f;
        _1380 = 0.0f;
    }
    float _1476;
    float _1477;
    float _1478;
    if (_1244)
    {
        float _1381 = _981 * 0.0500000007f;
        float _1383 = _982 * 0.0500000007f;
        float _1384 = _983 * 0.0500000007f;
        float _1385 = _1381 + _1375;
        float _1386 = _1383 + _1376;
        float _1387 = _1384 + _1377;
        float _1391 = rsqrt(dot(float3(_1385, _1386, _1387), float3(_1385, _1386, _1387)));
        float _1392 = _1381 + _1378;
        float _1393 = _1383 + _1379;
        float _1394 = _1384 + _1380;
        float _1398 = rsqrt(dot(float3(_1392, _1393, _1394), float3(_1392, _1393, _1394)));
        float _1399 = _994 * 2.0f;
        float _1400 = _1399 * 0.400000006f;
        float _1401 = _1400 + (-0.400000006f);
        float _1405 = ((_294 + (-0.904661f)) * 0.5f) + 0.904661f;
        float _1410 = ((_295 + (-0.714403987f)) * 0.5f) + 0.714403987f;
        float _1415 = ((_296 + (-0.683699012f)) * 0.5f) + 0.683699012f;
        float _1417 = _1401 + 1.0f;
        float _1418 = _1417 * 0.360000014f;
        float _1420 = max(_1418, 0.00100000005f);
        float _1421 = 1.0f - _1401;
        float _1422 = _1421 * 0.360000014f;
        float _1423 = max(_1422, 0.00100000005f);
        float _1424 = _1385 * _1391;
        float _1425 = _1386 * _1391;
        float _1426 = _1387 * _1391;
        float _1427 = dot(float3(_1424, _1425, _1426), float3(_1369, _1370, _1371));
        float _1430 = _1392 * _1398;
        float _1431 = _1393 * _1398;
        float _1432 = _1394 * _1398;
        float _1433 = dot(float3(_1430, _1431, _1432), float3(_1369, _1370, _1371));
        float _1436 = _1427 * _1427;
        float _1437 = _1420 * _1420;
        float _1438 = _1436 / _1437;
        float _1439 = _1372 * _1372;
        float _1440 = _1439 + _1438;
        float _1441 = _1433 * _1433;
        float _1442 = _1423 * _1423;
        float _1443 = _1441 / _1442;
        float _1444 = _1440 + _1443;
        float _1445 = _1373 * _1444;
        float _1446 = _1445 * _1445;
        float _1450 = smoothstep(0.0f, 0.12f, _1372) * 0.0253302958f /
                      max((_1420 * 1.10000002f) * _1423 * _1446, 0.005f);
        float _1453 = max(max(_1405, _1410), _1415);
        float _1455 = 1.0f / max(_1453, 0.00100000005f);
        float _1457 = (_1453 < 0.00100000005f) ? 0.0f : 1.0f;
        float _1473 = (_1450 * ((((_1455 * _1405) + (-1.0f)) * _1457) + 1.0f)) * 1.5f;
        float _1474 = (_1450 * ((((_1455 * _1410) + (-1.0f)) * _1457) + 1.0f)) * 1.5f;
        float _1475 = (_1450 * ((((_1455 * _1415) + (-1.0f)) * _1457) + 1.0f)) * 1.5f;
        _1476 = _1473;
        _1477 = _1474;
        _1478 = _1475;
    }
    else
    {
        _1476 = 0.0f;
        _1477 = 0.0f;
        _1478 = 0.0f;
    }
    float _1485 = (abs(_1374) * 2.0f) - (_1374 * _1374);
    float _1488 = (_1485 * (-1.28495526f)) + 2.76681352f;
    float _1490 = _1488 * _379;
    float _1491 = _1488 * _380;
    float _1492 = _1488 * _381;
    float _1495 = ((_379 - _1490) * _1059) + _1490;
    float _1498 = ((_380 - _1491) * _1059) + _1491;
    float _1501 = ((_381 - _1492) * _1059) + _1492;
    float _1504 = min(max(_1126, 0.0f), 1.0f) * 0.318309963f;
    float _1507 = min(max(_1127, 0.0f), 1.0f) * 0.318309963f;
    float _1510 = min(max(_1128, 0.0f), 1.0f) * 0.318309963f;
    float _1511 = dot(float3(_1504, _1507, _1510), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _1520 = (_1084 * 0.150000006f) * ((1.0f - _1485) + ((_1485 + (-0.4375f)) * 0.400000006f));
    float _1526 = (((((_1511 - _1504) * 0.800000012f) + _1504) - _1495) * _1520) + _1495;
    float _1532 = (((((_1511 - _1507) * 0.800000012f) + _1507) - _1498) * _1520) + _1498;
    float _1538 = (((((_1511 - _1510) * 0.800000012f) + _1510) - _1501) * _1520) + _1501;
    float _1541 = (_1130 * 0.199999988f) + 0.800000012f;
    float4 _1549 = DetailMask.SampleLevel(anisotropicClamp, float2(P.UVPair.xy), -1.0f);
    float _1551 = _1549.x;
    float _1552 = P.UVPair.x * 150.0f;
    float _1554 = _1552 + 0.0f;
    float _1555 = P.UVPair.y * 150.0f;
    float _1556 = _1555 + (-12.2384005f);
    float _1558 = _1551 * 0.25f;
    float _1562 = P.Camera.x - _107;
    float _1564 = P.Camera.y - _109;
    float _1566 = P.Camera.z - _111;
    float _1570 = rsqrt(dot(float3(_1562, _1564, _1566), float3(_1562, _1564, _1566)));
    float _1653;
    float _1655;
    float _1657;
    if (!(_1558 <= 0.0f))
    {
        float _1572 = floor(_1554);
        float _1573 = floor(_1556);
        float _1574 = frac(_1554);
        float _1575 = frac(_1556);
        float _1584 = ((P.Camera.x + NoiseOrigin.x) * 0.00499999989f) + ((_1562 * 1.57079995f) * _1570);
        float _1588 = ((P.Camera.y + NoiseOrigin.y) * 0.00499999989f) + ((_1564 * 1.57079995f) * _1570);
        float _1592 = ((P.Camera.z + NoiseOrigin.z) * 0.00499999989f) + ((_1566 * 1.57079995f) * _1570);
        float _1594 = (_1574 < 0.5f) ? (-1.0f) : 1.0f;
        float _1596 = (_1575 < 0.5f) ? (-1.0f) : 1.0f;
        float _1597 = _1572 * 123.449997f;
        float _1599 = frac(_1597);
        float _1600 = _1573 * 345.559998f;
        float _1602 = frac(_1600);
        float _1603 = _1599 + 44.5600014f;
        float _1605 = _1602 + 44.5600014f;
        float _1606 = dot(float2(_1599, _1602), float2(_1603, _1605));
        float _1609 = _1599 + _1606;
        float _1610 = _1602 + _1606;
        float _1611 = _1609 * _1610;
        float _1612 = frac(_1611);
        float _1613 = _1572 + _1594;
        float _1614 = _1613 * 123.449997f;
        float _1615 = frac(_1614);
        float _1616 = _1615 + 44.5600014f;
        float _1617 = dot(float2(_1615, _1602), float2(_1616, _1605));
        float _1620 = _1615 + _1617;
        float _1621 = _1602 + _1617;
        float _1622 = _1620 * _1621;
        float _1623 = frac(_1622);
        float _1624 = _1573 + _1596;
        float _1625 = _1624 * 345.559998f;
        float _1626 = frac(_1625);
        float _1627 = _1626 + 44.5600014f;
        float _1628 = dot(float2(_1599, _1626), float2(_1603, _1627));
        float _1631 = _1599 + _1628;
        float _1632 = _1626 + _1628;
        float _1633 = _1631 * _1632;
        float _1634 = frac(_1633);
        float _1635 = dot(float2(_1615, _1626), float2(_1616, _1627));
        float _1638 = _1615 + _1635;
        float _1639 = _1626 + _1635;
        float _1640 = _1638 * _1639;
        float _1641 = frac(_1640);
        float _1642 = _1558 + 0.150000006f;
        float _1643 = _1642 * _1642;
        float _1644 = _1574 - _1612;
        float _1645 = _1612 * 123.0f;
        float _1648 = _1575 - frac(_1645);
        float _1649 = dot(float2(_1644, _1648), float2(_1644, _1648));
        float _1671;
        float _1673;
        float _1675;
        if (_1649 > _1643)
        {
            _1671 = 0.0f;
            _1673 = 0.0f;
            _1675 = 0.0f;
        }
        else
        {
            float _1686 = _1612 * 0.103100002f;
            float _1688 = frac(_1686);
            float _1689 = _1688 + 33.3300018f;
            float _1691 = _1688 * _1689;
            float _1692 = _1691 * _1691;
            float _1694 = frac(_1692 * 2.0f);
            float _1699 = frac((_1694 * 17.1299992f) + 0.709999979f);
            float _1704 = frac((_1699 * 13.1899996f) + 0.529999971f);
            float _1709 = frac((_1704 * 23.1700001f) + 0.370000005f);
            float _1713 = frac((_1709 * 7.30999994f) + 0.589999974f);
            float _1718 = frac((_1713 * 29.1299992f) + 0.409999996f);
            float _1727 = min(max((((-0.150000006f) - (_1612 * _1558)) + sqrt(_1649)) * (-3.33333325f), 0.0f), 1.0f);
            float _1750 = (((_1727 * _1727) * ((_1709 < 0.0f) ? 0.0f : 1.0f)) * (3.0f - (_1727 * 2.0f))) * min(max(sin(dot(float3(_1584, _1588, _1592), float3((_1694 * 2.0f) + (-1.0f), (_1699 * 2.0f) + (-1.0f), (_1704 * 2.0f) + (-1.0f))) + ((P.Animation.z * 1.57079995f) * _1612)), 0.0f), 1.0f);
            float _1751 = _1713 + (-0.5f);
            float _1752 = _1718 * _1718;
            float _1763 = (((_1752 * _1752) * 10.0f) + 0.800000012f) + (frac((_1718 * 11.71f) + 0.829999983f) * 0.200000003f);
            _1671 = (_1750 * max((_1751 * 0.0330483019f) + 0.385417014f, 0.0f)) * _1763;
            _1673 = (max(0.110160999f - (_1751 * 0.0578125529f), 0.0f) * _1750) * _1763;
            _1675 = (_1763 * _1750) * max(_1751 * 0.0991009548f, 0.0f);
        }
        float _1677 = _1574 - _1594;
        float _1678 = _1677 - _1623;
        float _1679 = _1623 * 123.0f;
        float _1681 = _1575 - frac(_1679);
        float _1682 = dot(float2(_1678, _1681), float2(_1678, _1681));
        float _1787;
        float _1789;
        float _1791;
        if (_1682 > _1643)
        {
            _1787 = 0.0f;
            _1789 = 0.0f;
            _1791 = 0.0f;
        }
        else
        {
            float _1802 = _1623 * 0.103100002f;
            float _1803 = frac(_1802);
            float _1804 = _1803 + 33.3300018f;
            float _1805 = _1803 * _1804;
            float _1806 = _1805 * _1805;
            float _1808 = frac(_1806 * 2.0f);
            float _1811 = frac((_1808 * 17.1299992f) + 0.709999979f);
            float _1814 = frac((_1811 * 13.1899996f) + 0.529999971f);
            float _1817 = frac((_1814 * 23.1700001f) + 0.370000005f);
            float _1820 = frac((_1817 * 7.30999994f) + 0.589999974f);
            float _1823 = frac((_1820 * 29.1299992f) + 0.409999996f);
            float _1830 = min(max((((-0.150000006f) - (_1623 * _1558)) + sqrt(_1682)) * (-3.33333325f), 0.0f), 1.0f);
            float _1853 = (((_1830 * _1830) * ((_1817 < 0.0f) ? 0.0f : 1.0f)) * (3.0f - (_1830 * 2.0f))) * min(max(sin(dot(float3(_1584, _1588, _1592), float3((_1808 * 2.0f) + (-1.0f), (_1811 * 2.0f) + (-1.0f), (_1814 * 2.0f) + (-1.0f))) + ((P.Animation.z * 1.57079995f) * _1623)), 0.0f), 1.0f);
            float _1854 = _1820 + (-0.5f);
            float _1855 = _1823 * _1823;
            float _1863 = (((_1855 * _1855) * 10.0f) + 0.800000012f) + (frac((_1823 * 11.71f) + 0.829999983f) * 0.200000003f);
            _1787 = (_1853 * max((_1854 * 0.0330483019f) + 0.385417014f, 0.0f)) * _1863;
            _1789 = (max(0.110160999f - (_1854 * 0.0578125529f), 0.0f) * _1853) * _1863;
            _1791 = (_1863 * _1853) * max(_1854 * 0.0991009548f, 0.0f);
        }
        float _1793 = _1574 - _1634;
        float _1794 = _1575 - _1596;
        float _1795 = _1634 * 123.0f;
        float _1797 = _1794 - frac(_1795);
        float _1798 = dot(float2(_1793, _1797), float2(_1793, _1797));
        float _2431;
        float _2433;
        float _2435;
        if (_1798 > _1643)
        {
            _2431 = 0.0f;
            _2433 = 0.0f;
            _2435 = 0.0f;
        }
        else
        {
            float _2445 = _1634 * 0.103100002f;
            float _2446 = frac(_2445);
            float _2447 = _2446 + 33.3300018f;
            float _2448 = _2446 * _2447;
            float _2449 = _2448 * _2448;
            float _2451 = frac(_2449 * 2.0f);
            float _2454 = frac((_2451 * 17.1299992f) + 0.709999979f);
            float _2457 = frac((_2454 * 13.1899996f) + 0.529999971f);
            float _2460 = frac((_2457 * 23.1700001f) + 0.370000005f);
            float _2463 = frac((_2460 * 7.30999994f) + 0.589999974f);
            float _2466 = frac((_2463 * 29.1299992f) + 0.409999996f);
            float _2473 = min(max((((-0.150000006f) - (_1634 * _1558)) + sqrt(_1798)) * (-3.33333325f), 0.0f), 1.0f);
            float _2496 = (((_2473 * _2473) * ((_2460 < 0.0f) ? 0.0f : 1.0f)) * (3.0f - (_2473 * 2.0f))) * min(max(sin(dot(float3(_1584, _1588, _1592), float3((_2451 * 2.0f) + (-1.0f), (_2454 * 2.0f) + (-1.0f), (_2457 * 2.0f) + (-1.0f))) + ((P.Animation.z * 1.57079995f) * _1634)), 0.0f), 1.0f);
            float _2497 = _2463 + (-0.5f);
            float _2498 = _2466 * _2466;
            float _2506 = (((_2498 * _2498) * 10.0f) + 0.800000012f) + (frac((_2466 * 11.71f) + 0.829999983f) * 0.200000003f);
            _2431 = (_2496 * max((_2497 * 0.0330483019f) + 0.385417014f, 0.0f)) * _2506;
            _2433 = (max(0.110160999f - (_2497 * 0.0578125529f), 0.0f) * _2496) * _2506;
            _2435 = (_2506 * _2496) * max(_2497 * 0.0991009548f, 0.0f);
        }
        float _2437 = _1677 - _1641;
        float _2438 = _1641 * 123.0f;
        float _2440 = _1794 - frac(_2438);
        float _2441 = dot(float2(_2437, _2440), float2(_2437, _2440));
        float _2615;
        float _2617;
        float _2619;
        if (_2441 > _1643)
        {
            _2615 = 0.0f;
            _2617 = 0.0f;
            _2619 = 0.0f;
        }
        else
        {
            float _2627 = _1641 * 0.103100002f;
            float _2628 = frac(_2627);
            float _2629 = _2628 + 33.3300018f;
            float _2630 = _2628 * _2629;
            float _2631 = _2630 * _2630;
            float _2633 = frac(_2631 * 2.0f);
            float _2636 = frac((_2633 * 17.1299992f) + 0.709999979f);
            float _2639 = frac((_2636 * 13.1899996f) + 0.529999971f);
            float _2642 = frac((_2639 * 23.1700001f) + 0.370000005f);
            float _2645 = frac((_2642 * 7.30999994f) + 0.589999974f);
            float _2648 = frac((_2645 * 29.1299992f) + 0.409999996f);
            float _2655 = min(max((((-0.150000006f) - (_1641 * _1558)) + sqrt(_2441)) * (-3.33333325f), 0.0f), 1.0f);
            float _2678 = (((_2655 * _2655) * ((_2642 < 0.0f) ? 0.0f : 1.0f)) * (3.0f - (_2655 * 2.0f))) * min(max(sin(dot(float3(_1584, _1588, _1592), float3((_2633 * 2.0f) + (-1.0f), (_2636 * 2.0f) + (-1.0f), (_2639 * 2.0f) + (-1.0f))) + ((P.Animation.z * 1.57079995f) * _1641)), 0.0f), 1.0f);
            float _2679 = _2645 + (-0.5f);
            float _2680 = _2648 * _2648;
            float _2688 = (((_2680 * _2680) * 10.0f) + 0.800000012f) + (frac((_2648 * 11.71f) + 0.829999983f) * 0.200000003f);
            _2615 = (_2678 * max((_2679 * 0.0330483019f) + 0.385417014f, 0.0f)) * _2688;
            _2617 = (max(0.110160999f - (_2679 * 0.0578125529f), 0.0f) * _2678) * _2688;
            _2619 = (_2688 * _2678) * max(_2679 * 0.0991009548f, 0.0f);
        }
        _1653 = ((_1787 + _1671) + _2431) + _2615;
        _1655 = ((_1789 + _1673) + _2433) + _2617;
        _1657 = ((_1791 + _1675) + _2435) + _2619;
    }
    else
    {
        _1653 = 0.0f;
        _1655 = 0.0f;
        _1657 = 0.0f;
    }
    float _1659 = _334 ? P.KeyEnergy.x : 3.5f;
    float _1660 = _334 ? P.KeyEnergy.y : 3.5f;
    float _1661 = _334 ? P.KeyEnergy.z : 3.5f;
    float _1662 = _358 * 0.0f;
    float _1663 = max(0.0f, _1662);
    float _1664 = _334 ? P.KeyDirection.x : (-0.383022219f);
    float _1665 = _334 ? P.KeyDirection.y : (-0.178606197f);
    float _1666 = _334 ? P.KeyDirection.z : 0.906307817f;
    float _1670 = P.Visibility.x * P.Visibility.x;
    float _1783;
    if (_334)
    {
        _1783 = ((_1670 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
    }
    else
    {
        _1783 = _1670;
    }
    float _1785 = P.Visibility.z * P.Visibility.z;
    float _2163;
    float _2164;
    float _2165;
    float _2166;
    float _2167;
    float _2168;
    if (_1663 > 0.00100000005f)
    {
        float _1875 = dot(float3(_203, _204, _205), float3(_1664, _1665, _1666));
        float _1880 = _552 + ((_1875 * 0.5f) + 0.5f);
        float _1883 = min(max(_1880 * 5.0f, 0.0f), 1.0f);
        float _1887 = (_1883 * _1883) * (3.0f - (_1883 * 2.0f));
        float _1889 = _1887 * min(_1783, _1785);
        float _1895 = (_1887 * _1785) * min(max(_1880 / max(_918, 9.99999975e-05f), 0.0f), 1.0f);
        float _1898 = (_1663 * 0.318309993f) * _1783;
        float _1902 = dot(float3(_148, _147, _149), float3(_1664, _1665, _1666)) + 1.0f;
        float _1905 = min(max(_1902, 0.0f), 1.0f) * 5.0f;
        float _1907 = min(max(_1905, 0.0f), 1.0f);
        float _1908 = _1907 * _1907;
        float _1909 = _1907 * 2.0f;
        float _1910 = 3.0f - _1909;
        float _1911 = _1908 * _1910;
        float _1912 = _1911 * 0.25f;
        float _1922 = _1889 * _1659;
        float _1926 = min(max(_1875, 0.0f), 1.0f);
        float _1927 = _1664 + _148;
        float _1928 = _1665 + _147;
        float _1929 = _1666 + _149;
        float _1930 = dot(float3(_1927, _1928, _1929), float3(_1927, _1928, _1929));
        float _1934 = min(max(_993, 0.0f), 1.0f);
        float _1936 = rsqrt(max(_1930, 9.99999975e-05f));
        float _1940 = min(max(abs(_793) + 9.99999975e-05f, 0.0f), 1.0f);
        float _1942 = (_793 + _1875) * _1936;
        float _1945 = min(max(_1902 * _1936, 0.0f), 1.0f);
        float _1947 = (_313 * _1131) + 0.0399999991f;
        float _1949 = min(max(_1942, 0.0f), 1.0f);
        float _1953 = (((_1167 * _1949) - _1949) * _1949) + 1.0f;
        float _1955 = sqrt(max(_1167, 9.99999975e-06f));
        float _1956 = 1.0f - _1955;
        float _1968 = (_1167 / ((_1953 * _1953) * 3.14159274f)) * (0.5f / ((((_1956 * _1940) + _1955) * _1926) + (((_1956 * _1926) + _1955) * _1940)));
        float _1969 = 1.0f - _1945;
        float _1970 = _1969 * _1969;
        float _1972 = (_1970 * _1970) * _1969;
        float _1976 = min(max(_1947 * 50.0f, 0.0f), 1.0f) * _1972;
        float _1977 = 1.0f - _1972;
        float _1978 = _1926 * _1889;
        float _1979 = _993 * 10.0f;
        float _1981 = min(max(_1979, 0.0f), 1.0f);
        float _1982 = _1981 * _1981;
        float _1983 = _994 * 2.0f;
        float _1984 = _1983 + (-1.0f);
        float _1985 = _1984 * (-0.5f);
        float _1986 = _1985 * _1982;
        float _1987 = _1981 * 2.0f;
        float _1988 = 3.0f - _1987;
        float _1989 = _1986 * _1988;
        float _1993 = dot(float3(P.Tangent.xyz), float3(_203, _204, _205)) * 5.0f;
        float _1994 = _1993 * _1993;
        float _1995 = _1994 + 1.0f;
        float _1996 = rsqrt(_1995);
        float _1997 = P.Normal.x * _1993;
        float _1998 = P.Tangent.x - _1997;
        float _1999 = _1996 * _1998;
        float _2000 = P.Normal.y * _1993;
        float _2001 = P.Tangent.y - _2000;
        float _2002 = _1996 * _2001;
        float _2003 = P.Normal.z * _1993;
        float _2004 = P.Tangent.z - _2003;
        float _2005 = _1996 * _2004;
        float _2006 = _204 * _2005;
        float _2007 = _205 * _2002;
        float _2008 = _2006 - _2007;
        float _2009 = _205 * _1999;
        float _2010 = _203 * _2005;
        float _2011 = _2009 - _2010;
        float _2012 = _203 * _2002;
        float _2013 = _204 * _1999;
        float _2014 = _2012 - _2013;
        float _2019 = rsqrt(max(dot(float3(_2008, _2011, _2014), float3(_2008, _2011, _2014)), 9.99999975e-05f));
        float _2020 = _2019 * _2008;
        float _2021 = _2019 * _2011;
        float _2022 = _2019 * _2014;
        float _2023 = dot(float3(_1999, _2002, _2005), float3(_148, _147, _149));
        float _2026 = dot(float3(_1999, _2002, _2005), float3(_1664, _1665, _1666));
        float _2029 = dot(float3(_2020, _2021, _2022), float3(_148, _147, _149));
        float _2032 = dot(float3(_2020, _2021, _2022), float3(_1664, _1665, _1666));
        float _2037 = max((_1989 + 1.0f) * 0.5625f, 0.00100000005f);
        float _2038 = 1.0f - _1989;
        float _2039 = _2038 * 0.5625f;
        float _2040 = max(_2039, 0.00100000005f);
        float _2041 = 1.0f / _2037;
        float _2044 = ((_2026 + _2023) * _1936) * _2041;
        float _2045 = 1.0f / _2040;
        float _2048 = ((_2032 + _2029) * _1936) * _2045;
        float _2055 = 1.0f / max(((_2044 * _2044) + (_1942 * _1942)) + (_2048 * _2048), 9.99999975e-05f);
        float _2056 = _2037 * _2023;
        float _2057 = _2029 * _2040;
        float _2058 = _2057 * _2057;
        float _2059 = _2037 * _2026;
        float _2060 = _2032 * _2040;
        float _2061 = _2060 * _2060;
        float _2064 = ((_294 + (-1.0f)) * 0.5f) + 1.0f;
        float _2067 = ((_295 + (-0.837125003f)) * 0.5f) + 0.837125003f;
        float _2070 = ((_296 + (-0.762162983f)) * 0.5f) + 0.762162983f;
        float _2074 = 1.0f / max(max(max(_2064, _2067), _2070), 0.00100000005f);
        float _2077 = min((_1936 * _1936) * _1930, 1.0f);
        float _2115 = (((_2077 * _2077) * (((_1889 * 0.112499997f) + 0.450000018f) * _1912)) * rsqrt((0.671875f / (_1945 + 0.00100000005f)) + 0.31640625f)) * min(((_2055 * _2055) * ((_2041 * 0.318309873f) * _2045)) * (0.5f / max((sqrt(((_2056 * _2056) + (_1940 * _1940)) + _2058) * _1926) + (sqrt(((_2059 * _2059) + (_1926 * _1926)) + _2061) * _1940), 9.99999975e-05f)), 4096.0f);
        float _2116 = 1.0f - _1934;
        float _2131 = _1889 * _1889;
        _2163 = ((_1661 * _323) * _1898) * _1895;
        _2164 = ((_1660 * _322) * _1898) * _1895;
        _2165 = ((_1659 * _320) * _1898) * _1895;
        _2166 = (_1922 * _1663) * ((((_1934 * _2064) * _2074) * _2115) + (((_2116 * _1978) * _1968) * (_1976 + (_1977 * ((_313 * _1211) + 0.0399999991f)))));
        _2167 = (((((((_2131 * (_1660 - _1659)) + _1922) * _2067) * _1934) * _2074) * _2115) + (((((_1889 * _1660) * _1978) * _2116) * _1968) * (_1976 + (_1977 * _1947)))) * _1663;
        _2168 = (((((((_2131 * (_1661 - _1659)) + _1922) * _2070) * _1934) * _2074) * _2115) + (((((_1889 * _1661) * _1978) * _2116) * _1968) * (_1976 + (_1977 * ((_313 * _1236) + 0.0399999991f))))) * _1663;
    }
    else
    {
        _2163 = 0.0f;
        _2164 = 0.0f;
        _2165 = 0.0f;
        _2166 = 0.0f;
        _2167 = 0.0f;
        _2168 = 0.0f;
    }
    float _2252 = (P.UVPair.x * 6.0f) + (-0.5f);
    float _2254 = (P.UVPair.y * 4.0f) + (-0.5f);
    float _2258 = P.Animation.z * 1.3888889e-05f;
    float _2261 = frac(abs(_2258));
    float _2262 = P.Animation.z * 8.33333343e-06f;
    float _2264 = P.Animation.z * 2.08333349e-05f;
    float _2267 = frac(abs(_2262));
    float _2269 = frac(abs(_2264));
    float4 _2288 = ColorNoise.SampleBias(anisotropicWrap, float2((P.UVPair.x * 4.0f) + (((_2262 >= ((-0.0f) - _2262)) ? _2267 : ((-0.0f) - _2267)) * 7200.0f), (P.UVPair.y * 2.0f) + (((_2264 >= ((-0.0f) - _2264)) ? _2269 : ((-0.0f) - _2269)) * 7200.0f)), MaterialMipBias());
    float _2302 = (((_2258 >= ((-0.0f) - _2258)) ? _2261 : ((-0.0f) - _2261)) * 7200.0f) + 0.5f;
    float _2304 = (_2302 + dot(float2(_2252, _2254), float2(1.0f, 0.0f))) + ((_2288.x + (-0.5f)) * 0.100000001f);
    float _2311 = (_2302 + dot(float2(_2252, _2254), float2(0.0f, 1.0f))) + ((_2288.z + (-0.5f)) * 0.5f);
    float _2315 = P.Animation.z * 1.3888889e-05f;
    float _2317 = frac(abs(_2315));
    float _2322 = ((_2315 >= ((-0.0f) - _2315)) ? _2317 : ((-0.0f) - _2317)) * 7200.0f;
    float _2324 = mad(-1.0f, _2322, mad(0.5f, _2311, _2304));
    float _2327 = mad(0.5f, _2322, mad(-1.0f, _2311, _2304 * 1.5f));
    float _2330 = (_2311 + (_2304 * 0.5f)) + _2322;
    float _2333 = mad(-0.800000012f, _2330, mad(0.400000006f, _2327, _2324 * 0.800000012f));
    float _2336 = mad(0.400000006f, _2330, mad(-0.800000012f, _2327, _2324 * 1.20000005f));
    float _2339 = mad(0.800000012f, _2330, mad(0.800000012f, _2327, _2324 * 0.400000006f));
    float _2341 = frac(_2333) + (-0.5f);
    float _2343 = frac(_2336) + (-0.5f);
    float _2345 = frac(_2339) + (-0.5f);
    float _2347 = frac(_2324) + (-0.5f);
    float _2349 = frac(_2327) + (-0.5f);
    float _2351 = frac(_2330) + (-0.5f);
    float _2356 = frac(mad(-0.600000024f, _2339, mad(0.300000012f, _2336, _2333 * 0.600000024f))) + (-0.5f);
    float _2362 = frac(mad(0.300000012f, _2339, mad(-0.600000024f, _2336, _2333 * 0.900000036f))) + (-0.5f);
    float _2367 = frac(mad(0.600000024f, _2339, mad(0.600000024f, _2336, _2333 * 0.300000012f))) + (-0.5f);
    float _2391 = min(max((0.600000024f - min(min(sqrt(((_2349 * _2349) + (_2347 * _2347)) + (_2351 * _2351)), sqrt(((_2343 * _2343) + (_2341 * _2341)) + (_2345 * _2345))), sqrt(((_2362 * _2362) + (_2356 * _2356)) + (_2367 * _2367)))) * 1.66666663f, 0.0f), 1.0f);
    float _2395 = (_2391 * _2391) * (3.0f - (_2391 * 2.0f));
    float _2396 = _2395 * 0.631583989f;
    float _2400 = _2395 * 0.0919319987f;
    float _2406 = (_2395 * 0.0100529995f) + 0.00439100014f;
    float _2408 = _2395 * _2395;
    float _2409 = _2408 * _2408;
    float _2410 = _1130 + 2.0f;
    float4 _2418 = FineDetailMask.SampleBias(anisotropicClamp, float2(P.UVPair.xy), MaterialMipBias());
    float _2420 = _2418.x;
    float _2548 = max(((((((((((_317 * 0.305577576f) * ((_924 * (_471 - _910)) + _910)) * _942) + ((_379 * _320) * _415)) + _1216) + ((((_1541 * (_1476 + _1366)) * (((_1126 - _1526) * _1130) + _1526)) - _1216) * _993)) + (((((_1130 * ((_471 * 0.318309963f) - _379)) + _379) * 5.0f) * _1551) * _1653)) + _2165) + _2166) + ((((_2396 + 0.191202f) + (_2409 * (7.80879784f - _2396))) * _2410) * _2420)) + (((((_780 * ((_478 - _379) + ((_482 - _478) * 0.200000003f))) + _379) * _874) * _854) * (((min(max(abs(_867 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _792) + 1.0f)), 0.0f);
    float _2578 = max(((((((((((_318 * 0.305577576f) * ((_924 * (_474 - _912)) + _912)) * _942) + ((_380 * _322) * _415)) + _1227) + ((((_1541 * (_1477 + _1367)) * (((_1127 - _1532) * _1130) + _1532)) - _1227) * _993)) + (((((_1130 * ((_474 * 0.318309963f) - _380)) + _380) * 5.0f) * _1551) * _1655)) + _2164) + _2167) + ((((_2400 + 0.0382039994f) + (_2409 * (1.46179605f - _2400))) * _2410) * _2420)) + ((((_874 * 0.533334017f) * ((_780 * ((_480 - _380) + ((_482 - _480) * 0.200000003f))) + _380)) * _854) * (((min(max(2.0f - abs(_867 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _792) + 1.0f)), 0.0f);
    float _2605 = max(((((((((((_319 * 0.305577576f) * ((_924 * (_477 - _914)) + _914)) * _942) + ((_381 * _323) * _415)) + _1241) + ((((_1541 * (_1478 + _1368)) * (((_1128 - _1538) * _1130) + _1538)) - _1241) * _993)) + (((((_1130 * ((_477 * 0.318309963f) - _381)) + _381) * 5.0f) * _1551) * _1657)) + _2163) + _2168) + (((_2406 - (_2406 * _2409)) * _2410) * _2420)) + ((((_874 * 0.199999988f) * ((_780 * ((_481 - _381) + ((_482 - _481) * 0.200000003f))) + _381)) * _854) * (((min(max(2.0f - abs(_867 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _792) + 1.0f)), 0.0f);
    Result.x = min(_2548, 32256.0f);
    Result.y = min(_2578, 32256.0f);
    Result.z = min(_2605, 32256.0f);
    Result.w = 0.0f;
    return Result.rgb;
}

float4 DepthNormalsPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    FSurfaceChannels Channels = EvaluateChannels(GetSurfaceGeometry(Input, FrontFace, PhaseSeconds));
    SurfaceMask = PortraitSurfaceMask(Channels.Material.r);
    return EncodeSurfaceProfile(Channels);
}

GBufferOutput GBufferPSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace)
{
    FPortraitInputs P = GetSurfaceGeometry(Input, FrontFace, PhaseSeconds);
    return EncodePortraitSurface(Input, EvaluateChannels(P), EvaluateAnisotropy(P));
}

float4 PSMain(VertexOutput Input, bool FrontFace : SV_IsFrontFace) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, false);
    P.Animation.z += PhaseSeconds;
    float3 Color = EvaluateBody(P);
    if (scenePass.cartoonPass != CartoonBasePass)
    {
        Color += EvaluateSurfaceLighting(Input, EvaluateChannels(P), EvaluateAnisotropy(P));
    }
    return SurfaceOutput(ApplySurfaceFog(Input, Color), 1);
}
