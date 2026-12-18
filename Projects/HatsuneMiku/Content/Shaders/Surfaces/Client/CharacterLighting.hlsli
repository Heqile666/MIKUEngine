#include "../Portrait/PortraitLighting.hlsli"
#include "Lighting/Portrait/PortraitProbe.hlsli"
#include "Lighting/ContactShadows/DirectionalShadow.hlsli"

float3 GetClientNormal(VertexOutput input, bool frontFace, bool useMeshTangentSign, out float3 tangentNormal)
{
    tangentNormal = float3(0, 0, 1);
    bool lining = !frontFace && UseBackMaterial > 0.5;
    if (useMeshTangentSign)
    {
        // PC SM6 9C1C84D, D38415D and 07D2327 share this decode with the
        // depth pass. The weave is separate from the base surface normal.
        float2 xy = lining ? BackNormalMap.Sample(anisotropicWrap, input.uv).rg
                           : NormalMap.Sample(anisotropicWrap, input.uv).rg;
        xy = xy * 2 - 1;
        float z = sqrt(saturate(1 - dot(xy, xy)));
        tangentNormal = float3(xy * NormalStrength, z);
        float3 ts = NormalizePortraitVector(tangentNormal);
        float3 B = cross(input.normal, input.tangent.xyz) * input.tangent.w;
        float3 world = mad(ts.z, input.normal, mad(ts.y, B, ts.x * input.tangent.xyz));
        return NormalizePortraitVector(world) * (frontFace ? 1 : -1);
    }

    float2 normalXY = lining ? BackNormalMap.Sample(linearWrap, input.uv).rg : NormalMap.Sample(linearWrap, input.uv).rg;
    float2 perturbation = (normalXY * 2 - 1) * NormalStrength;
    if (DetailStrength > 0)
    {
        float2 detailUV = input.uv * DetailScale;
        float2 weave = DetailNormal.Sample(linearWrap, detailUV).rg * 2 - 1;
        if (SilkStrength > 0)
        {
            // A fine weave aliases on silhouettes when the source has no mip chain.
            uint width, height;
            DetailNormal.GetDimensions(width, height);
            float2 footprint = fwidth(detailUV) * float2(width, height);
            weave *= 1 - smoothstep(0.6, 1.8, max(footprint.x, footprint.y));
        }
        perturbation += weave * DetailStrength;
    }
    // Legacy client meshes use a fixed tangent-space Y correction.
    return GetPortraitNormal(input, 0.5 + perturbation * float2(0.5, -0.5), 1, frontFace);
}

float3 GetClientNormal(VertexOutput input, bool frontFace, bool useMeshTangentSign = false)
{
    float3 tangentNormal;
    return GetClientNormal(input, frontFace, useMeshTangentSign, tangentNormal);
}

float4 SampleClientSurface(VertexOutput input, bool lining)
{
    if (lining) { return SampleSurface(input, BackColorMap); }
    return SampleSurface(input, BaseColorMap);
}

float4 ClientDepthNormals(VertexOutput input, bool frontFace, out float4 surfaceMask,
                          bool useMeshTangentSign = false)
{
    SampleClientSurface(input, !frontFace && UseBackMaterial >= 0.5);
    float suppression = 1 - LightingMask.Sample(linearWrap, input.uv).r;
    surfaceMask = PortraitSurfaceMask(suppression);
    return float4(GetClientNormal(input, frontFace, useMeshTangentSign) * 0.5 + 0.5, 1);
}

float4 ShadeCharacter(VertexOutput input, bool frontFace, bool useMeshTangentSign = false)
{
    bool lining = !frontFace && UseBackMaterial > 0.5;
    float4 surface = SampleClientSurface(input, lining);
    float3 tangentNormal;
    float3 normal = GetClientNormal(input, frontFace, useMeshTangentSign, tangentNormal);
    float3 view = normalize(GetViewUniforms().cameraPosition.xyz - input.worldPosition);
    float3 packed = lining ? BackMaterialMap.Sample(linearWrap, input.uv).rgb
                           : MaterialMap.Sample(linearWrap, input.uv).rgb;
    float3 mra = lerp(float3(0, Roughness, 1), packed, UseMaterialMap);
    float roughness = clamp(mra.g, 0.06, 1);
    if (Wetness > 0)
    {
        float2 dripUV = input.uv * DripScale - float2(0, GetViewUniforms().worldTimeSeconds * 0.18);
        float drip = Drips.Sample(linearWrap, dripUV).r;
        float wet = saturate(Wetness * WetMask.Sample(linearWrap, input.uv).r * (1 + drip));
        roughness = lerp(roughness, WetRoughness, wet);
        surface.rgb *= 1 - wet * 0.18;
    }
    float mask = LightingMask.Sample(linearWrap, input.uv).r;
    float4 highlights = HighlightMask.Sample(linearWrap, input.uv);
    // Use the portrait key, local lights, contour mask and contact shadows.
    // MRA and the anisotropy mask are per material, independent of the stage.
    float metal = mra.r;
    float cavity = lerp(1, mra.b, 0.75);
    float edge = 1 - saturate(dot(normal, view));
    float gloss = lerp(128, 6, sqrt(roughness));
    FPortraitLighting light = EvaluatePortraitLighting(input, normal, gloss, lerp(0.10, 0.42, SoftLighting));
    float3 ambient = AmbientStrength * ShadeTint;
    float response = lerp(0.65, 1, LightIntensity) * lerp(0.82, 1, mask);
    float3 diffuse = lerp(ambient, light.Diffuse, response);
    float3 fill = lerp(float3(0.52, 0.47, 0.62), float3(0.78, 0.57, 0.53), SoftLighting);
    diffuse = lerp(max(fill, diffuse), diffuse, saturate(ShadowStrength + 0.28));
    float3 color = surface.rgb * diffuse * cavity * (1 - 0.56 * metal);
    float3 f0 = lerp(0.08 * Specular, surface.rgb, metal);
    float3 accent = highlights.r * HighlightTint;
#ifdef MATERIAL_ANISOTROPY
    SceneLight direct = GetPortraitKeyLight();
    float3 T = input.tangent.xyz;
    float3 B = cross(input.normal, T) * input.tangent.w;
    float3 lobes = EvaluateAnisotropy(highlights.rg, surface.rgb, NormalizePortraitVector(tangentNormal),
        input.normal, T, B, normal, direct.direction, view);
    float shadow = GetViewUniforms().hasShadows ? PortraitDirectionalMask(input, direct) : 1;
    color += direct.color * (direct.intensity * direct.specularScale * shadow * shadow * highlights.r)
             * lobes * lerp(ShadowStrength, LightIntensity, saturate(dot(normal, direct.direction)));
    accent = 0;
#else
    if (AnisotropyIntensity > 0 && highlights.r > 0.001)
    {
        // Two tangent-space highlights. R masks coverage, G offsets the
        // second band, and B/A shape the horizontal and vertical spread.
        float3 halfVector = NormalizePortraitVector(view + GetPortraitKeyLight().direction);
        float3 T = NormalizePortraitVector(input.tangent.xyz - normal * dot(input.tangent.xyz, normal));
        float3 B = cross(normal, T) * input.tangent.w;
        float2 local = float2(dot(T, halfVector), dot(B, halfVector));
        float2 shape = 1 - highlights.zw * AnisotropyDirection;
        float2 projection = local * shape + float2(0, (2 * highlights.g - 1) * AnisotropyOffset);
        float2 bands = pow(saturate(1 - projection * projection), lerp(80, 5, saturate(AnisotropyRoughness)));
        float3 tint = lerp(HighlightTint, surface.rgb, HighlightBaseBlend);
        accent = highlights.r * (bands.x * tint + bands.y * HighlightTint2 * AnisotropyIntensity);
    }
#endif
    if (SoftLighting > 0 && any(SkinEdgeStrength > 0))
    {
        float facing = dot(normal, GetPortraitKeyLight().direction) * 0.5 + 0.5;
        float width = max(SkinTransition.y, 0.001);
        float lit = smoothstep(SkinTransition.x - width, SkinTransition.x + width, facing);
        float2 soft = max(SkinEdgeSmooth, 0.001);
        float2 rim = smoothstep(1 - SkinEdgeWidth - soft, 1 - SkinEdgeWidth + soft, edge) * SkinEdgeStrength;
        color *= lerp(1, SkinTerminator, 0.32 * (4 * lit * (1 - lit)));
        color += surface.rgb * lerp(SkinEdgeShade * rim.y, SkinEdgeLight * rim.x, lit) * 0.35;
    }
    float sheen = SilkStrength * smoothstep(1 - 0.7 * SilkWidth, 1, edge);
    // The polished metal lobe below takes over the key highlight on the barrel.
    float3 broadSpecular = f0 * lerp(1.5, 0.24, roughness) * (1 - saturate(metal * MetalHighlight));
    color += light.Specular * (broadSpecular + accent * 0.22) * cavity;
    if (MetalHighlight > 0 && metal > 0)
    {
        // Resolve the key light on the polished parts without whitening the
        // leather stock. Broaden subpixel highlights with the normal footprint.
        SceneLight key = GetPortraitKeyLight();
        float3 h = NormalizePortraitVector(view + key.direction);
        float nh = saturate(dot(normal, h));
        float nh2 = nh * nh;
        float variance = dot(ddx(normal), ddx(normal)) + dot(ddy(normal), ddy(normal));
        float a2 = max(0.0025, pow(roughness, 4) + min(0.18, 0.15 * variance));
        float denom = nh2 * (a2 - 1) + 1;
        float distribution = a2 / (3.14159265 * denom * denom);
        float3 fresnel = lerp(f0, 1, pow(1 - saturate(dot(view, h)), 5));
        float nl = saturate(dot(normal, key.direction));
        float nv = saturate(dot(normal, view));
        float visibility = 0.5 / max(0.001, nl * lerp(nv, 1, sqrt(a2)) + nv * lerp(nl, 1, sqrt(a2)));
        color += key.color * (key.intensity * key.specularScale * metal * cavity * MetalHighlight) *
                 fresnel * min(4, nl * visibility * distribution);
    }
    color += light.Diffuse * SilkTint * sheen * 0.20;
    color += light.Rim * (0.16 + 0.76 * surface.rgb + 0.22 * metal);
    if (ProbeStrength > 0)
    {
        float3 reflected = EvaluatePortraitProbe(input, normal, surface.rgb, roughness,
            metal, input.tangent.xyz, highlights.r * 0.5, cavity);
        color += reflected * ProbeStrength;
    }
    float2 matcapUV = 0.5 + normalize(input.viewNormal).xy * float2(0.5, -0.5);
    float4 cap = MatcapMap.Sample(linearClamp, matcapUV);
    color += cap.rgb * (cap.a * MatcapStrength * CoatMask.Sample(linearWrap, input.uv).r);
    color += EmissiveMap.Sample(linearWrap, input.uv).rgb * EmissionTint * EmissionStrength;
    float alpha = surface.a * Opacity;
    if (FogStrength > 0) { color = lerp(color, ApplySurfaceFog(input, color), FogStrength); }
    return float4(color, alpha);
}
