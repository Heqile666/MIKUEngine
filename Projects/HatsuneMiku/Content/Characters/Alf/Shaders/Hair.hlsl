// @domain Surface
float4 HeadPosition = float4(0, 0, 0, 0); // @primitiveData
float3 HeadOrigin = float3(0, 0, 0);
float3 HeadUp = float3(0, 1, 0);
float3 HeadForward = float3(0, 0, 1);
float HairFront = 0; // @label("Front hair program")
float2 HairBounds = float2(0, 1);
float2 ExtraCorrection = float2(0, 0); // @label("Lower strand range / correction")
float ExtraSmooth = 0.01;
float3 ExtraOffset = float3(0, 0, 0);
float ScatterOpacity = 1;
float3 ScatterPosition = float3(3, 0, 0);
float ScatterRadius = 2;
float3 ScatterMasks = float3(0.2, -2, -2);
float ScatterFlatten = 0.4;
float BaseNormalDetail = 0.5;
float BaseBlend = 1;
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
Texture2D BaseColorMap; // @srgb
Texture2D NormalMap; // @default(normal)
Texture2D LightingMask;
Texture2D HighlightMask; // @default(black)
Texture2D WetMask; // @default(black)
Texture2D HairMask; // @default(black)
Texture2D HairShadow;
Texture2D StripeMasks; // @default(gray)
Texture2D StrandLines; // @default(black)
float NormalStrength = 1; // @group("Surface") @range(0, 2)
float Wetness = 0; // @range(0, 1)
float StrandStrength = 1; // @group("Highlights") @range(0, 3)
float2 FacingRange = float2(0.6, 0.5); // @label("Fresnel width / smoothness")
float EdgeSmooth = 0.6;
float StrandShade = 0.3;
float3 HighlightTint = float3(1, 1, 1); // @color
float3 StrandEdge = float3(1, 1, 1); // @color
float3 StrandTint = float3(1, 1, 1); // @color
float StrandShift1 = 0; // @range(-1, 1)
float StrandShift2 = -0.5; // @range(-1, 1)
float StrandRoughness1 = 0.6; // @range(0, 1)
float StrandRoughness2 = 0.5; // @range(0, 1)
float2 Band1 = float2(0.4, 4); // @label("Primary width / softness")
float2 BandInner = float2(0.3, 5); // @label("Inner width / softness")
float2 Band2 = float2(0.2, 1); // @label("Secondary width / softness")
float2 StrandCorrection = float2(0, 0); // @label("Primary / secondary normal correction")
float2 StrandBrighten = float2(0, 0); // @label("Center brightness in light / shade")
float2 StrandDetail = float2(1, 1); // @label("Center / edge normal detail")
float4 BaseLobe = float4(0, 1, 0, 1); // @label("Base shift / roughness / width / softness")
float3 BaseHighlightTint = float3(0, 0, 0); // @color
float4 JitterUV11 = float4(1, 1, 0, 0); // @group("Primary strand jitter")
float4 JitterUV12 = float4(1, 1, 0, 0);
float2 JitterStrength1 = float2(0, 0);
float4 JitterUV21 = float4(1, 1, 0, 0); // @group("Secondary strand jitter")
float4 JitterUV22 = float4(1, 1, 0, 0);
float2 JitterStrength2 = float2(0, 0);
float2 LineScale = float2(30, 1); // @group("Strand lines")
float3 LineTint = float3(1, 1, 1); // @color
float3 LineBand = float3(0, 0.15, 1); // @label("Shift / width / softness")
float RimWidth = 0.5; // @group("Backlight") @range(0, 1)
float ScatterStrength = 0; // @range(0, 2)
float3 ScatterTint = float3(1, 1, 1); // @color
float2 BrowTransmission = float2(0, 0); // @group("Front hair") @label("Transmission in light / shade")
#include "../../../Shaders/Surfaces/Client/PortraitLightingParameters.hlsli" // @parameters
#include "Lighting/BoneTransform.hlsli"
#include "../../../Shaders/Surfaces/Portrait/PortraitLighting.hlsli"

// Both translations use the same scene inputs. The source primitive data
// used centimetres, Z-up and a signed tangent frame.
struct FAlfHairInputs
{
    float2 uv;
    float3 N;
    float3 T;
    float3 B;
    float3 normal;
    float3 position;
    float3 camera;
    float3 up;
    float3 forward;
    float3 right;
    float height;
    float3 V;
    float3 L;
    float3 albedo;
    float alpha;
    float3 light;
    float3 key;
    float shadow;
    float occlusion;
};
#include "Generated/Hair.hlsli"

float3 HairNormal(VertexOutput input)
{
    float2 xy = NormalMap.Sample(anisotropicWrap, input.uv).rg;
    float3 N = input.normal;
    float3 T = input.tangent.xyz;
    float3 B = cross(N, T) * input.tangent.w;
    if (HairFront > 0.5) { return DecodeFrontHairNormal(xy, N, T, B); }
    return DecodeRearHairNormal(xy, N, T, B);
}

float4 DepthNormalsPSMain(VertexOutput input, out float4 surfaceMask : SV_Target1) : SV_Target0
{
    SampleSurface(input, BaseColorMap);
    surfaceMask = PortraitSurfaceMask(0);
    return float4(HairNormal(input) * 0.5 + 0.5, -(2.0 + 128.0 / 256.0));
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 surface = SampleSurface(input, BaseColorMap);
    float3 normal = HairNormal(input);
    FAlfHairInputs p;
    p.uv = input.uv;
    p.N = input.normal.xzy;
    p.T = input.tangent.xzy;
    // xzy reverses handedness. Use the same signed frame as the prepass.
    p.B = -cross(p.N, p.T) * input.tangent.w;
    p.normal = normal.xzy;
    p.V = GetPortraitView(input).xzy;

    DrawTransform model = GetDrawTransform(input);
    float3x3 basis = (float3x3)model.normalToWorld;
    float3 joint = HeadPosition.w > 0 ? HeadPosition.xyz : HeadOrigin;
    float3 center = mul(model.localToWorld, float4(joint, 1)).xyz;
    ViewUniforms view = GetViewUniforms();
    p.position = (input.worldPosition - center).xzy * 100;
    p.camera = (view.cameraPosition.xyz - center).xzy * 100;
    p.up = normalize(mul(basis, RotateByBone(HeadUp, HeadRotation))).xzy;
    p.forward = normalize(mul(basis, RotateByBone(HeadForward, HeadRotation))).xzy;
    p.right = normalize(cross(p.up, p.forward));
    float height = dot(input.worldPosition - center, p.up.xzy);
    p.height = saturate((height - HairBounds.x) / max(HairBounds.y - HairBounds.x, 1e-5));

    SceneLight key = GetPortraitKeyLight();
    float3 direction;
    float attenuation;
    EvaluateLight(key, input.worldPosition, direction, attenuation);
    p.L = direction.xzy;
    p.key = key.color * key.intensity * attenuation;
    p.shadow = view.hasShadows ? SampleSceneShadow(input.worldPosition, normal, view.shadowLightIndex) : 1;
    p.occlusion = HairShadow.Sample(anisotropicWrap, input.uv).r;
    float wet = WetMask.Sample(anisotropicWrap, input.uv).r * Wetness;
    float shading = LightingMask.Sample(anisotropicWrap, input.uv).r;
    p.albedo = surface.rgb * (1 - wet * 0.25) * lerp(1, p.occlusion, shading);
    p.alpha = surface.a;
    FPortraitLighting stage = EvaluatePortraitLighting(input, normal, 48, 0.06);
    p.light = stage.Diffuse;

    // Bangs and BangsTransmission share the A02 pixel program. Their
    // stencil and blend states select where the computed alpha is used.
    float4 result;
    [branch] if (HairFront > 0.5) { result = EvaluateFrontHair(p); }
    else { result = EvaluateRearHair(p); }
    return SurfaceOutput(result.rgb + stage.Rim, result.a * draw.baseColorFactor.a);
}
