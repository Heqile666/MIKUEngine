// @domain Surface
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
Texture2D BaseColorMap; // @srgb
Texture2D EyeHighlights; // @default(black) @label("Glints / caustics")
Texture2D CorneaMap; // @srgb @default(black)
Texture2D FaceShadow;
float ShadowSoftness = 0.1; // @group("Lighting") @range(0.01, 1)
float3 CausticTint = float3(1, 1, 1); // @group("Iris") @color
float CausticStrength = 0; // @range(0, 3)
float CausticLight = 1; // @range(0, 4)
float CausticShade = 0; // @range(0, 4)
float ParallaxStrength = 0; // @range(0, 1)
float ParallaxRadius = 0.4; // @range(0.01, 1)
float ParallaxHardness = 0.4; // @range(0, 1)
float CausticNormal = 1; // @range(0, 4)
float LightRoughness = 0.35; // @range(0, 1)
float ShadeRoughness = 0.45; // @range(0, 1)
float3 ReflectionTint = float3(1, 1, 1); // @group("Cornea") @color
float ReflectionStrength = 0; // @range(0, 5)
float ReflectionShade = 0; // @range(0, 5)
float Cornea = 0; // @range(0, 1)
float Opacity = 1; // @range(0, 1)

#include "FaceShadow.hlsli"
#include "../Portrait/PortraitKeyLight.hlsli"

float2 EyeOffset(float3 view, FaceShadowData face)
{
    return float2(dot(view, face.right), -dot(view, face.up));
}

float2 IrisUV(VertexOutput input, float3 view, FaceShadowData face)
{
    // The two apertures share one mirrored pupil atlas. The transparent
    // lens uses the original coordinates and offsets only its reflection.
    float radial = saturate((1 - length(input.uv - 0.5) / max(0.001, ParallaxRadius)) /
                            max(0.001, 1 - ParallaxHardness));
    float2 offset = EyeOffset(view, face);
    offset.x *= input.uv1.x >= 0.5 ? 1 : -1;
    return input.uv - offset * (ParallaxStrength * radial * (1 - Cornea));
}

float4 DepthNormalsPSMain(VertexOutput input, out float4 surfaceMask : SV_Target1) : SV_Target0
{
    float2 uv = IrisUV(input, GetSurfaceViewDirection(input.worldPosition), ReadFaceShadow(input));
    ApplySurfaceTint(BaseColorMap.SampleLevel(anisotropicClamp, uv, 0));
    surfaceMask = PortraitSurfaceMask(0);
    return DefaultDepthNormals(input);
}

float3 IrisCaustic(float2 uv, float side, FaceShadowData face, float3 view,
                   float3 direction, float visibility, float3 pigment)
{
    // MIT_Eye builds a concave normal from the aperture, then evaluates a
    // GGX lobe with the key redirected toward the lower part of the iris.
    float2 p = 2 * uv - 1;
    p *= 0.1 * saturate(4 * (1 - dot(p, p)));
    float3 N = normalize(face.forward - face.right * (side * p.x * CausticNormal) - face.up * p.y);
    float3 ray = direction + 2 * (view - face.up + face.forward);
    float3 L = ray * rsqrt(max(1e-8, dot(ray, ray)));
    float3 H = (L + view) * rsqrt(max(1e-8, dot(L + view, L + view)));
    float NoL = saturate(dot(N, L));
    float NoV = min(1, abs(dot(N, view)) + 1e-5);
    float NoH = saturate(dot(N, H));
    float VoH = saturate(dot(view, H));
    float roughness = lerp(ShadeRoughness, LightRoughness, visibility);
    float alpha = max(roughness * roughness, 0.0032);
    float a2 = alpha * alpha;
    float d = (NoH * a2 - NoH) * NoH + 1;
    float distribution = a2 / (3.141593 * d * d);
    float masking = 0.5 / (NoV * lerp(NoL, 1, alpha) + NoL * lerp(NoV, 1, alpha));
    float3 fresnel = lerp(pigment, saturate(pigment.g * 50), pow(1 - VoH, 5));
    return fresnel * (NoL * distribution * masking);
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float3 view = GetSurfaceViewDirection(input.worldPosition);
    float3 normal = normalize(input.normal);
    FaceShadowData face = ReadFaceShadow(input);
    float2 uv = IrisUV(input, view, face);
    float4 surface = ApplySurfaceTint(BaseColorMap.SampleLevel(anisotropicClamp, uv, 0));
    float2 detail = EyeHighlights.SampleBias(linearClamp, uv, MaterialMipBias()).rg;
    float3 direct = 0;
    float visibility = 0;
    for (uint i = 0; i < scenePass.lightCount; ++i)
    {
        SceneLight light = GetSceneLight(i);
        float3 direction;
        float attenuation;
        EvaluateLight(light, input.worldPosition, direction, attenuation);
        if (attenuation <= 0) continue;
        float shadow = lerp(1, SampleSceneShadow(input.worldPosition, normal, i), 0.42);
        float facing = smoothstep(-0.3, 0.7, dot(normal, direction)) * FaceVisibility(face, direction);
        float amount = facing * shadow * attenuation * light.intensity * light.diffuseScale;
        visibility = max(visibility, saturate(amount));
        direct += light.color * amount;
    }

    float3 lightColor = direct / 3.141593;
    float3 ambient = 0.65;
    float3 illumination = lerp(ambient, lightColor, visibility);
    float3 color = surface.rgb * (ambient + illumination * lerp(0.75, 1, saturate(dot(view, normal))));
    float3 glintLight = lerp(2 * ambient, dot(lightColor, float3(0.30, 0.59, 0.11)), visibility);
    if (Cornea > 0.5)
    {
        float2 capUV = input.uv + EyeOffset(view, face) * ParallaxStrength;
        float4 cap = CorneaMap.SampleBias(linearClamp, capUV, MaterialMipBias());
        float3 lighting = lerp(illumination, dot(illumination, float3(0.30, 0.59, 0.11)), 0.5);
        float3 reflection = cap.rgb * ReflectionTint * lerp(ReflectionShade, ReflectionStrength, visibility) * lighting;
        // MIT_Eye's cornea uses inverse iris alpha as its opaque region.
        // The matcap controls transparency elsewhere, including full-alpha pupils.
        color += glintLight * CausticTint * lerp(detail.r, 1, CausticStrength);
        return SurfaceOutput(lerp(color, reflection, surface.a), lerp(1, cap.a * Opacity, surface.a));
    }

    float side = input.uv1.x >= 0.5 ? 1 : -1;
    float3 caustic = IrisCaustic(uv, side, face, view, GetPortraitKeyLight().direction, visibility, surface.rgb);
    color += caustic * detail.g * CausticTint * CausticStrength * lerp(CausticShade, CausticLight, visibility);
    color += detail.r * glintLight;
    return SurfaceOutput(color, surface.a);
}
