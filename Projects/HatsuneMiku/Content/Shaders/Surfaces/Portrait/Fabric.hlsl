// @domain Surface
// @vertexModifier ModifySurfaceVertex
float2 CastBias = float2(0, 0); // @group("Directional shadow") @label("Constant and slope bias")
#include "PortraitCaster.hlsli"
#include "PortraitParameters.hlsli" // @parameters
Texture2D NormalMap; // @group("Surface") @default(normal)
Texture2D SurfaceMasks; // @default(gray)
Texture2D RegionMasks; // @default(gray)
Texture2D HighlightMatCap; // @default(black)
Texture2D DetailNormal; // @default(normal)
float Relief = 0; // @range(0, 2) @label("Embossed detail")
float3 LiningTint = float3(1, 1, 1); // @color
float NapContrast = 0; // @range(0, 1) @label("Directional cloth response")
float MetalDiffuse = 1; // @range(0, 1) @label("Metal diffuse retention")
float NormalStrength = 0.85; // @range(0, 1)
float Gloss = 42.0; // @range(4, 180)
float SpecularStrength = 0.18; // @range(0, 3)
float ReflectionStrength = 0.18; // @range(0, 2)
float TrimReflection = 0.34; // @range(0, 2)
float ClothSheen = 0; // @range(0, 1) @label("Fiber sheen")
float TrimStrength = 0; // @range(0, 1)
float3 TrimTint = float3(1, 1, 1); // @color
float3 BounceTint = float3(0.014, 0.011, 0.017); // @color
float OcclusionStrength = 0.18; // @range(0, 1)
float3 FabricTint = float3(1, 1, 1); // @color
// @vertexAttribute("CAPTURE_COLOR")
float4 ClothWeights = float4(1, 1, 0.5, 0.5);

#include "PortraitLighting.hlsli"

float GetMaterialCoverage(VertexOutput Input)
{
    return SamplePortraitBase(Input).a - draw.alphaThreshold;
}

float3 GetFabricNormal(VertexOutput Input, bool bFrontFace)
{
    float2 Base = (NormalMap.SampleBias(linearWrap, Input.uv, -0.4).rg - 0.5) * NormalStrength;
    if (Relief > 0) { Base += (DetailNormal.SampleBias(linearWrap, Input.uv, -0.55).rg - 0.5) * Relief; }
    return GetPortraitNormal(Input, Base + 0.5, 1, bFrontFace);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace, out float4 SurfaceMask : SV_Target1) : SV_Target0
{
    SurfaceMask = PortraitSurfaceMask(SurfaceMasks.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()).r);
    return float4(GetFabricNormal(Input, bFrontFace) * 0.5 + 0.5, 1);
}

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    float4 Base = SamplePortraitBase(Input);
    float3 N = GetFabricNormal(Input, bFrontFace);
    float4 Masks = SurfaceMasks.Sample(linearWrap, Input.uv);
    float3 Regions = RegionMasks.Sample(linearWrap, Input.uv).rgb;
    float Occlusion = lerp(1, saturate(Input.ClothWeights.r), OcclusionStrength);
    float GlossMask = saturate(0.53 * Masks.r + 0.47 * Regions.g);
    float Trim = TrimStrength * smoothstep(0.3, 0.78, Masks.r);
    FPortraitLighting Light = EvaluatePortraitLighting(Input, N, Gloss * (0.55 + GlossMask), 0.12);
    float Cavity = lerp(1, Masks.b, OcclusionStrength);
    float3 Dye = lerp(FabricTint, TrimTint, Trim);
    float3 Color = Base.rgb * Dye * Light.Diffuse * Occlusion * Cavity;
    float3 ViewN = mul((float3x3)GetViewUniforms().worldToView, N);
    float2 MatCapUV = ViewN.xy * float2(0.5, -0.5) + 0.5;
    float3 Reflection = HighlightMatCap.Sample(linearClamp, MatCapUV).rgb;
    float3 Sheen = Light.Specular * SpecularStrength + Reflection * ReflectionStrength * Light.Diffuse;
    // Reflected fill keeps the dark folds legible without raising the albedo.
    Color += Light.Diffuse * BounceTint * (1 - Base.rgb);
    float Facing = saturate(dot(N, GetPortraitView(Input)));
    float Fresnel = pow(1 - Facing, 3);
    float Weave = lerp(0.2, 1, saturate(1 - Masks.g));
    Color += Light.Diffuse * ClothSheen * Weave * (1 - Trim) * (1 - Facing) * Cavity;
    Color += Sheen * (0.23 + GlossMask * 0.77) * (0.63 + Weave + Fresnel);
    Color += Light.Rim * (0.18 + 0.82 * Base.rgb);
    Color += TrimTint * (Reflection * Light.Diffuse + Light.Specular) * Trim * TrimReflection;
    // Use the original vertex normal to distinguish the inside of folds even
    // on a double-sided draw. Normal mapping affects the specular lobe only here.
    float Orientation = dot(normalize(Input.normal), GetPortraitView(Input));
    float Nap = smoothstep(0.07, 0.97, Orientation);
    float3 Lining = lerp(LiningTint, 1, smoothstep(-0.32, 0.2, Orientation));
    Color *= Lining * exp2(NapContrast * (Nap - 0.67) * 1.65);
    Color *= lerp(1, MetalDiffuse, smoothstep(0.5, 0.83, Masks.r));
    return SurfaceOutput(Color, Base.a);
}
