#ifndef PORTRAIT_LIGHTING_INCLUDED
#define PORTRAIT_LIGHTING_INCLUDED
#include "PortraitKeyLight.hlsli"

float3 NormalizePortraitVector(float3 Value)
{
    return Value * rsqrt(max(1e-16, dot(Value, Value)));
}

struct FPortraitLighting
{
    float3 Diffuse;
    float3 Specular;
    float3 Rim;
};

float3 GetPortraitView(VertexOutput Input)
{
    return GetSurfaceViewDirection(Input.worldPosition);
}

float3 GetPortraitNormal(VertexOutput Input, float2 Encoded, float Strength, bool bFrontFace)
{
    float3 N = normalize(Input.normal);
    float3 T = NormalizePortraitVector(Input.tangent.xyz - N * dot(Input.tangent.xyz, N));
    float3 B = cross(N, T) * Input.tangent.w;
    float2 XY = (Encoded * 2 - 1) * Strength;
    float3 Perturbed = T * XY.x + B * XY.y + N * sqrt(saturate(1 - dot(XY, XY)));
    return NormalizePortraitVector(Perturbed) * (bFrontFace ? 1 : -1);
}

float4 SamplePortraitBase(VertexOutput Input)
{
    return BaseColorMap.SampleBias(linearWrap, Input.uv, -1.13) * draw.baseColorFactor;
}

// Use the same view and shadow atlas as other project surfaces. The wrap
// accounts for scattered light but never turns a back light into the key.
FPortraitLighting EvaluatePortraitLighting(VertexOutput Input, float3 N, float Gloss, float Wrap)
{
    float3 V = GetPortraitView(Input);
    float Edge = pow(saturate(1.0 - abs(dot(N, V))), 2.2);
    FPortraitLighting Result;
    float3 Ambient = AmbientStrength * ShadeTint;
    Result.Diffuse = 0;
    Result.Specular = 0;
    Result.Rim = 0;
    for (uint Index = 0; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        float3 L;
        float Attenuation;
        EvaluateLight(Light, Input.worldPosition, L, Attenuation);
        if (Attenuation <= 0.0) { continue; }

        float Visibility = lerp(1, SampleSceneShadow(Input.worldPosition, N, Index), ShadowInfluence);
        // Tint only the indirect term under the key. Fill lights still reach
        // surfaces behind the fringe and between folded layers of cloth.
        if (GetViewUniforms().hasShadows && Index == GetViewUniforms().shadowLightIndex)
        {
            Ambient *= lerp(1, ShadeTint, AmbientOcclusionByKey * (1 - Visibility));
        }
        float3 Radiance = Light.color * Light.intensity * Attenuation;
        float NoL = dot(N, L);
        float Soft = smoothstep(-0.16 - Wrap, 0.24, NoL);
        float Diffuse = lerp(saturate((NoL + Wrap) / (1 + Wrap)), Soft, 0.48);
        Result.Diffuse += Radiance * DiffuseStrength * Light.diffuseScale * Diffuse * Visibility;
        float3 H = NormalizePortraitVector(V + L);
        float Highlight = pow(saturate(dot(N, H)), Gloss) * saturate(NoL * 4);
        Result.Specular += Radiance * Light.specularScale * Highlight * Visibility;
        float Back = saturate(0.5 - 0.5 * dot(L, V));
        Result.Rim += Radiance * Edge * saturate(NoL + 0.32) * Back * RimStrength;
    }
    Result.Diffuse += Ambient;
    if (scenePass.sceneShadingMaskTextureIndex != 0xffffffffu)
    {
        Texture2D<float2> Mask = ResourceDescriptorHeap[scenePass.sceneShadingMaskTextureIndex];
        float2 Visibility = lerp(1, Mask.Load(int3(Input.position.xy, 0)), ContourInfluence);
        float3 Ink = lerp(float3(1, 0.90, 0.87), 1, Visibility.r);
        Result.Diffuse *= Ink * Visibility.r * Visibility.g;
        Result.Specular *= Visibility.r;
        Result.Rim *= lerp(0.38, 1, Visibility.r);
    }
    if (scenePass.sceneLightingTextureIndex != 0xffffffffu && (EdgeLight > 0 || CastContact > 0))
    {
        Texture2D<float4> Lighting = ResourceDescriptorHeap[scenePass.sceneLightingTextureIndex];
        float4 Boundary = Lighting.SampleLevel(linearClamp, Input.position.xy * GetViewUniforms().viewportSize.zw, 0);
        Result.Rim += EdgeLight * Boundary.rgb;
        Result.Diffuse *= lerp(1, saturate(Boundary.a), CastContact);
    }
    return Result;
}
#endif
