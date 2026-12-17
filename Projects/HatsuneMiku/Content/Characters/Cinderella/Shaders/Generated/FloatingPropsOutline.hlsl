// @domain Surface
// @vertexModifier ModifySurfaceVertex
// Generated from DXIL. See the material program manifest for stage and resource bindings.
float3 OutlineSettings = float3(10, 0.04, 0.5); // @group("Outline")
Texture2D BaseColorMap; // @default(baseColor)
Texture2D SurfaceMasks; // @default(black)
Texture2D NormalMap; // @default(normal)
Texture2D DitherNoise; // @default(black)
Texture2D BlackMask; // @default(black)
float3 ProbeCenter = float3(0, 0, 0); // @label("Local probe center (m)")
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 1, 1);
// @vertexAttribute("MATERIAL_DATA")
float4 ModelData = float4(0, 0, 0, 0);
#include "../../../../Shaders/Surfaces/Portrait/PortraitSpotParameters.hlsli" // @parameters
#include "../../../../Shaders/Surfaces/Portrait/PortraitProbeParameters.hlsli" // @parameters
#include "../../../../Shaders/Common/Surface/SurfaceView.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitSpot.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitProbe.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitSurfaceInputs.hlsli"
#include "../../../../Shaders/Surfaces/Portrait/PortraitOutline.hlsli"

// Only the depth draw tests coverage. Color uses the resulting equal depth.
float4 DepthNormalsPSMain(VertexOutput Input, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    clip(PortraitDitherCoverage(Input, BaseColorMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()).a));
    SurfaceMask = float4(1, 1, 1, 1);
    return 0;
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    FPortraitInputs P = GetPortraitInputs(Input, false, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, false);
    float4 Result = 0;
    float _54 = P.Tangent.z * P.Normal.y;
    float _55 = P.Tangent.y * P.Normal.z;
    float _56 = _54 - _55;
    float _57 = P.Normal.w * _56;
    float _58 = P.Tangent.x * P.Normal.z;
    float _59 = P.Tangent.z * P.Normal.x;
    float _60 = _58 - _59;
    float _61 = P.Normal.w * _60;
    float _62 = P.Tangent.y * P.Normal.x;
    float _63 = P.Tangent.x * P.Normal.y;
    float _64 = _62 - _63;
    float _65 = P.Normal.w * _64;
    float3 Expanded = GetOutlineRelativePosition(Input);
    float _92 = Expanded.x;
    float _93 = Expanded.y;
    float _94 = Expanded.z;
    float _95 = (-0.0f) - _92;
    float _97 = (-0.0f) - _93;
    float _98 = (-0.0f) - _94;
    float _104 = rsqrt(dot(float3(_95, _97, _98), float3(_95, _97, _98)));
    float _109 = P.Projection.w * 0.0f;
    float4 _121 = BaseColorMap.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _124 = _121.x;
    float4 _134 = SurfaceMasks.SampleBias(anisotropicWrap, float2(P.UVPair.xy), MaterialMipBias());
    float _145 = dot(float3(_124, _121.yz), float3(0.300000012f, 0.589999974f, 0.109999999f)) * (-0.300000012f);
    float _151 = (_145 + 1.0f) + (((-0.819999993f) - _145) * min(max(_134.x, 0.0f), 1.0f));
    float _152 = _151 * _124;
    float _153 = _151 * _121.y;
    float _154 = _151 * _121.z;
    float _160 = P.Visibility.z * P.Visibility.z;
    float _161 = P.Visibility.x * P.Visibility.x;
    float _176;
    float _178;
    float _179;
    float _180;
    float _182;
    float _184;
    float _186;
    float _187;
    if (dot(float3(P.KeyDirection.xyz), float3(P.KeyDirection.xyz)) > 9.99999975e-05f)
    {
        float _174 = P.KeyDirection.w * 0.0f;
        float _175 = _174 + 1.0f;
        _176 = P.KeyEnergy.x;
        _178 = P.KeyEnergy.y;
        _179 = P.KeyEnergy.z;
        _180 = P.KeyDirection.x;
        _182 = P.KeyDirection.y;
        _184 = P.KeyDirection.z;
        _186 = ((_161 + (-1.0f)) * P.KeyDirection.w) + 1.0f;
        _187 = _175;
    }
    else
    {
        _176 = 3.5f;
        _178 = 3.5f;
        _179 = 3.5f;
        _180 = -0.383022219f;
        _182 = -0.178606197f;
        _184 = 0.906307817f;
        _186 = _161;
        _187 = 1.0f;
    }
    float _188 = 1.0f - _187;
    float _192 = max(min(max(_188, 0.0f), 1.0f), 0.0f) * 0.0f;
    float _193 = min(_186, _160);
    float _194 = _193 * _176;
    float _195 = _193 * _178;
    float _196 = _193 * _179;
    float _199 = (_194 - (_194 * _192)) * 0.318309993f;
    float _203 = (_195 - (_195 * _192)) * 0.318309993f;
    float _206 = (_196 - (_196 * _192)) * 0.318309993f;
    float _207 = dot(float3(_199, _203, _206), float3(0.300000012f, 0.589999974f, 0.109999999f));
    float _214 = P.ViewForward.x * (-0.707106769f);
    float _216 = _214 - _180;
    float _217 = _192 * _216;
    float _218 = _180 + _217;
    float _220 = P.ViewForward.y * (-0.707106769f);
    float _221 = _220 - _182;
    float _222 = _192 * _221;
    float _223 = _182 + _222;
    float _224 = 0.707106769f - _184;
    float _226 = _224 * _192;
    float _227 = _184 + _226;
    float _231 = rsqrt(dot(float3(_218, _223, _227), float3(_218, _223, _227)));
    float _232 = _231 * _218;
    float _233 = _231 * _223;
    float _234 = _227 * _231;
    float _238 = rsqrt(dot(float3(_232, _233, _234), float3(_232, _233, _234)));
    float _239 = _238 * _232;
    float _240 = _238 * _233;
    float _241 = _234 * _238;
    float _249;
    float _250;
    float _251;
    if (!(_109 >= 1.0f))
    {
        float _242 = _104 * _95;
        float _243 = _104 * _97;
        float _244 = _104 * _98;
        _249 = _243;
        _250 = _242;
        _251 = _244;
    }
    else
    {
        float _245 = (-0.0f) - P.ViewForward.x;
        float _246 = (-0.0f) - P.ViewForward.y;
        float _248 = (-0.0f) - P.ViewForward.z;
        _249 = _246;
        _250 = _245;
        _251 = _248;
    }
    float _252 = dot(float3(_250, _249, _251), float3(_239, _240, _241));
    float _255 = P.Weights.z + (-0.5f);
    float _257 = _255 * 2.0f;
    float _259 = P.Weights.w + (-0.5f);
    float _260 = _259 * 2.0f;
    float _266 = 1.0f - dot(1.0f.xx, float2(abs(_257), abs(_260)));
    float _267 = (-0.0f) - _266;
    float _268 = max(_267, 0.0f);
    float _269 = (-0.0f) - _268;
    float _272 = _257 + ((_257 >= 0.0f) ? _269 : _268);
    float _275 = _260 + ((_260 >= 0.0f) ? _269 : _268);
    float _279 = rsqrt(dot(float3(_272, _275, _266), float3(_272, _275, _266)));
    float _280 = _272 * _279;
    float _281 = _275 * _279;
    float _282 = _266 * _279;
    float _283 = P.Tangent.x * _280;
    float _284 = _281 * _57;
    float _285 = _284 + _283;
    float _286 = _282 * P.Normal.x;
    float _287 = _286 + _285;
    float _288 = P.Tangent.y * _280;
    float _289 = _281 * _61;
    float _290 = _289 + _288;
    float _291 = _282 * P.Normal.y;
    float _292 = _291 + _290;
    float _293 = P.Tangent.z * _280;
    float _294 = _281 * _65;
    float _295 = _294 + _293;
    float _296 = _282 * P.Normal.z;
    float _297 = _296 + _295;
    float _302 = _287 * P.ViewRight.x;
    float _304 = _292 * P.ViewRight.y;
    float _305 = _304 + _302;
    float _307 = _297 * P.ViewRight.z;
    float _308 = _307 + _305;
    float _313 = _287 * P.ViewUp.x;
    float _315 = _292 * P.ViewUp.y;
    float _316 = _315 + _313;
    float _318 = _297 * P.ViewUp.z;
    float _319 = _318 + _316;
    float _320 = _308 * P.ViewRight.x;
    float _321 = _319 * P.ViewUp.x;
    float _322 = _321 + _320;
    float _323 = _308 * P.ViewRight.y;
    float _324 = _319 * P.ViewUp.y;
    float _325 = _324 + _323;
    float _326 = _308 * P.ViewRight.z;
    float _327 = _319 * P.ViewUp.z;
    float _328 = _327 + _326;
    float _329 = dot(float3(_239, _240, _241), float3(_322, _325, _328));
    float _333 = min(max(_329, 0.0f), 1.0f);
    float _336 = min(max(_252, 0.0f), 1.0f) * 0.200000018f;
    float _338 = _336 + 0.400000006f;
    float _340 = _338 + (-0.5f);
    float _342 = abs(_252) * _340;
    float _343 = (-1.5f) - _342;
    float _345 = _343 + 1.0f;
    float _346 = _345 + 0.100000001f;
    float _348 = _333 + _346;
    float _349 = _329 * 0.5f;
    float _351 = _349 + 0.5f;
    float _352 = _351 - _333;
    float _353 = float(P.FaceSign.x > 0.0f) * _352;
    float _354 = _353 + _348;
    float _355 = _354 / 0.200000003f;
    float _358 = min(max(_355, 0.0f), 1.0f);
    float _361 = (_192 * (1.0f - _186)) + _186;
    float _362 = _358 * _358;
    float _372 = min((_362 * min(_361, (_192 * (1.0f - _160)) + _160)) * (3.0f - (_358 * 2.0f)), _361);
    float _376 = _372 * (((_207 - _199) * 0.5f) + _199);
    float _380 = _372 * (((_207 - _203) * 0.5f) + _203);
    float _384 = _372 * (((_207 - _206) * 0.5f) + _206);
    float _386 = max(_376, max(_380, _384));
    float _389 = 0.5f - (_361 * 0.400000006f);
    float _393;
    float _394;
    float _395;
    if (_386 > 1.0f)
    {
        _393 = _380 / _386;
        _394 = _376 / _386;
        _395 = _384 / _386;
    }
    else
    {
        _393 = _380;
        _394 = _376;
        _395 = _384;
    }
    float _396 = _152 * _394;
    float _397 = _153 * _393;
    float _398 = _396 - _152;
    float _399 = _397 - _153;
    float _400 = _389 * _398;
    float _401 = _389 * _399;
    float _402 = _152 + _400;
    float _403 = _153 + _401;
    float _407 = (((_395 * _154) - _154) * _389) + _154;
    bool _408 = _403 < _407;
    float _409 = _408 ? _407 : _403;
    float _410 = _408 ? _403 : _407;
    bool _411 = _402 < _409;
    float _412 = _411 ? _409 : _402;
    float _413 = _411 ? _402 : _409;
    float _415 = _412 - min(_413, _410);
    float _419 = (_415 / (_412 + 1.00000001e-10f)) * 1.20000005f;
    float _425 = _412 * ((_372 * 0.099999994f) + 0.349999994f);
    float _438 = abs((_411 ? (_408 ? 0.666666687f : (-0.333333343f)) : (_408 ? (-1.0f) : 0.0f)) + ((_413 - _410) / ((_415 * 6.0f) + 1.00000001e-10f))) * 6.0f;
    Result.x = (_425 * _376) * (((min(max(abs(_438 + (-3.0f)) + (-1.0f), 0.0f), 1.0f) + (-1.0f)) * _419) + 1.0f);
    Result.y = (_425 * _380) * (((min(max(2.0f - abs(_438 + (-2.0f)), 0.0f), 1.0f) + (-1.0f)) * _419) + 1.0f);
    Result.z = (_425 * _384) * (((min(max(2.0f - abs(_438 + (-4.0f)), 0.0f), 1.0f) + (-1.0f)) * _419) + 1.0f);
    Result.w = 0.0f;
    return SurfaceOutput(Result.rgb, 1);
}
