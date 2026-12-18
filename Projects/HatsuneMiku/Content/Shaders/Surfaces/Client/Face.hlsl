// @domain Surface
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
Texture2D BaseColorMap; // @srgb
Texture2D LightingMask;
Texture2D FaceShadow;
Texture2D FaceSpecular; // @default(black)
Texture2D FaceOcclusion; // @default(black)
Texture2D ExpressionMask; // @default(black)
float ShadowSoftness = 0.1; // @group("Lighting") @range(0.01, 1)
float3 TerminatorTint = float3(1, 1, 1); // @color
float3 ScatterTint = float3(1, 1, 1); // @color
float ScatterStrength = 0; // @range(0, 1)
float CenterFade = 0; // @range(0, 1)
float CenterRange = 0.5; // @range(0.01, 1)
float SpecularStrength = 0.4; // @range(0, 2)
float ShadedSpecular = 0.3; // @range(0, 1)
float LipPivot = 0.68; // @group("Lip highlight") @range(0, 1)
float2 LipScale = float2(1, 1);
float2 LipRange = float2(0.5, 0.5);
float2 LipStrength = float2(0, 0); // @label("Shade / light")
float3 ExpressionWeights = float3(0, 0, 0); // @group("Expressions") @range(0, 1)
float3 ExpressionTint1 = float3(1, 1, 1); // @color
float3 ExpressionTint2 = float3(1, 1, 1); // @color
float3 ExpressionTint3 = float3(1, 1, 1); // @color

#include "PortraitLightingParameters.hlsli" // @parameters
#include "../Portrait/PortraitLighting.hlsli"
#include "FaceShadow.hlsli"

float4 DepthNormalsPSMain(VertexOutput input, out float4 surfaceMask : SV_Target1) : SV_Target0
{
    ApplySurfaceTint(BaseColorMap.SampleLevel(anisotropicClamp, input.uv, 0));
    surfaceMask = PortraitSurfaceMask(0);
    return DefaultDepthNormals(input);
}

float LipHighlight(float2 uv, float side, float visibility)
{
    // The blue channel contains a small lip highlight on the same atlas as the SDF.
    float2 fade = smoothstep(float2(0.005, 0.02), float2(0.1, 0.2), abs(2 * uv.x - 1));
    float2 pivot = float2(0.5, LipPivot);
    uv.x += 0.05 * clamp(side, -LipRange.x, LipRange.y);
    uv = pivot + (uv - pivot) * lerp(1, LipScale, fade);
    return FaceShadow.Sample(linearClamp, uv).b * lerp(LipStrength.x, LipStrength.y, visibility);
}

float NoseHighlight(VertexOutput input, FaceShadowData face, float3 view, float3 direction)
{
    float side = dot(face.right, direction);
    float2 uv = float2(side >= 0 ? input.uv.x : 1 - input.uv.x, input.uv.y);
    float spec = FaceSpecular.SampleLevel(linearClamp, uv, 0).r;
    // This map encodes a moving contour, rather than a specular weight.
    float front = min(saturate(dot(view, face.forward)), 1 - abs(dot(view, face.up)));
    float limit = max(0.01, 1 - min(0.5 + 0.5 * saturate(dot(direction, face.forward)), front * front));
    float width = max(fwidth(spec), 0.01);
    return smoothstep(limit - width, limit + width, spec) * smoothstep(0, 0.1, abs(side));
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 surface = ApplySurfaceTint(BaseColorMap.SampleLevel(anisotropicClamp, input.uv, 0));
    float3 expression = ExpressionMask.Sample(linearWrap, input.uv).rgb * saturate(ExpressionWeights);
    float3 tint = lerp(1, ExpressionTint1, expression.r);
    tint = lerp(tint, ExpressionTint2, expression.g);
    tint = lerp(tint, ExpressionTint3, expression.b);
    float4 ao = FaceOcclusion.Sample(linearWrap, input.uv);
    float3 normal = normalize(input.normal);
    float3 view = GetSurfaceViewDirection(input.worldPosition);
    float mask = LightingMask.Sample(linearWrap, input.uv).g;
    FaceShadowData face = ReadFaceShadow(input);
    // The lower face uses the authored SDF. Let real cast shadows fade
    // across the cheeks instead of projecting a hard fringe over the nose.
    float radius = length(input.uv1 - float2(0.5, 1)) / max(CenterRange, 0.01);
    float center = CenterFade * (1 - smoothstep(1, 1.5, radius));
    FPortraitLighting stage = EvaluatePortraitLighting(input, NormalizePortraitVector(lerp(normal, face.forward, center)), 36, 0.34);
    SceneLight key = GetPortraitKeyLight();
    float3 direction = NormalizePortraitVector(key.direction);
    float visibility = key.intensity > 0 ? FaceVisibility(face, direction) : 1;
    float3 keyRadiance = key.color * (key.intensity * key.diffuseScale);
    float3 clear = AmbientStrength * ShadeTint + keyRadiance * DiffuseStrength * visibility;
    stage.Diffuse = lerp(stage.Diffuse, max(stage.Diffuse, clear), center);
    float front = saturate(dot(face.forward, view));
    float occlusion = lerp(ao.r, ao.b, 1 - front);
    float3 albedo = surface.rgb * tint * (1 - 0.24 * occlusion);
    float3 tintByLight = lerp(TerminatorTint, 1, visibility);
    float3 diffuse = stage.Diffuse * lerp(1, tintByLight * 0.82 + 0.18 * visibility, 0.6 * mask);
    float scatter = saturate(1 - dot(normal, view)) * (1 - visibility) * ScatterStrength;
    diffuse *= lerp(1, ScatterTint, scatter);
    float specular = NoseHighlight(input, face, view, direction) * lerp(ShadedSpecular, SpecularStrength, visibility);
    float distanceToFace = length(GetViewUniforms().cameraPosition.xyz - input.worldPosition);
    float indirect = 0.2 + clamp(distanceToFace - 0.4, 0, 0.3);
    float3 color = albedo * (diffuse + stage.Rim);
    color += lerp(AmbientStrength * ShadeTint * indirect, keyRadiance * 0.429718465, visibility) * specular;
    color += LipHighlight(input.uv1, dot(view, face.right), visibility) * stage.Diffuse * 0.32;
    return SurfaceOutput(color, surface.a);
}
