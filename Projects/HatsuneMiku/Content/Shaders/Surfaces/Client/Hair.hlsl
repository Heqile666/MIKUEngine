// @domain Surface
float4 HeadRotation = float4(0, 0, 0, 1); // @primitiveData
Texture2D BaseColorMap; // @srgb
Texture2D NormalMap; // @default(normal)
Texture2D LightingMask;
Texture2D HighlightMask; // @default(black)
Texture2D WetMask; // @default(black)
Texture2D HairMask; // @default(black)
Texture2D HairShadow;
Texture2D StrandNoise; // @default(gray)
Texture2D StrandNoise2; // @default(gray)
Texture2D StrandLines; // @default(black)
float NormalStrength = 1; // @group("Surface") @range(0, 2)
float Wetness = 0; // @range(0, 1)
float StrandStrength = 1; // @group("Highlights") @range(0, 3)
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
#include "PortraitLightingParameters.hlsli" // @parameters
#include "Lighting/BoneTransform.hlsli"
#include "../Portrait/PortraitLighting.hlsli"

float4 DepthNormalsPSMain(VertexOutput input, out float4 surfaceMask : SV_Target1) : SV_Target0
{
    SampleSurface(input, BaseColorMap);
    surfaceMask = PortraitSurfaceMask(0);
    return DefaultDepthNormals(input);
}

// Each lobe uses independent tiling and weights for both pairs of normal
// channels. The client export carries those pairs as two normal maps.
float3 JitteredStrand(VertexOutput input, float3 bitangent, float4 uv1, float4 uv2, float2 strength,
                      float3 up, float correction)
{
    float2 a = StrandNoise.Sample(linearWrap, input.uv * uv1.xy + uv1.zw).rg * 2 - 1;
    float2 b = StrandNoise2.Sample(linearWrap, input.uv * uv2.xy + uv2.zw).rg * 2 - 1;
    float2 jitter = (a * strength.x + b * strength.y) * 0.5;
    float3 n = input.normal + input.tangent.xyz * jitter.x - bitangent * jitter.y;
    float3 fiber = NormalizePortraitVector(cross(n, input.tangent.xyz)) * input.tangent.w;
    float3 radialTangent = cross(input.normal, up);
    float3 radialStrand = cross(radialTangent, input.normal);
    float3 radialNormal = NormalizePortraitVector(input.normal + radialTangent * jitter.x + radialStrand * jitter.y);
    float3 corrected = cross(radialNormal, radialTangent);
    corrected *= dot(corrected, fiber) < 0 ? -1 : 1;
    return NormalizePortraitVector(lerp(fiber + jitter.x * 0.18 * input.normal, corrected, correction));
}

// Return the normalized Kajiya lobe and the smooth directional mask separately.
float2 StrandLobe(float3 strand, float3 normal, float3 halfVector, float shift, float roughness)
{
    float cosine = dot(NormalizePortraitVector(strand + normal * shift), halfVector);
    float sine2 = saturate(1 - cosine * cosine);
    float alpha = max(roughness * roughness, 0.01);
    // The layered hair program uses 2 / roughness^2 - 2. At roughness
    // 0.6 the compiled lobe has amplitude 0.884194 and power 1.777778.
    float exponent = max(0, 2 / (BaseLobe.z > 0 ? alpha : alpha * alpha) - 2);
    float facing = saturate(cosine + 1);
    float lobe = (0.31830989 / alpha) * facing * pow(max(sine2, 0.000001), 0.5 * exponent);
    return float2(lobe, smoothstep(0, 1, facing) * sine2 * sqrt(sine2));
}

float BandMask(float shape, float2 band)
{
    float softness = max(0.001, band.x / max(0.01, band.y));
    return smoothstep(1 - band.x, 1 - band.x + softness, shape);
}

float BrowVisibility(VertexOutput input)
{
    // Bit 7 marks the face and pupils in the portrait custom-depth pass.
    // Reject unrelated faces behind the current lock of hair.
    if (scenePass.customStencilTextureIndex == 0xffffffffu ||
        scenePass.customDepthTextureIndex == 0xffffffffu) { return 0; }
    Texture2D<uint2> stencil = ResourceDescriptorHeap[scenePass.customStencilTextureIndex];
    Texture2D<float> depth = ResourceDescriptorHeap[scenePass.customDepthTextureIndex];
    int3 pixel = int3(input.position.xy, 0);
    if ((stencil.Load(pixel).y & 128u) == 0) { return 0; }
    float delta = SurfaceViewDepth(depth.Load(pixel)) - SurfaceViewDepth(input.position.z);
    return 1 - smoothstep(0.02, 0.06, abs(delta));
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    // In the front-hair pass the diffuse alpha modulates brow transmission.
    float4 surface = SampleSurface(input, BaseColorMap);
    float3 tangent = input.tangent.xyz;
    float3 strand = cross(input.normal, tangent) * input.tangent.w;
    float2 perturbation = (NormalMap.Sample(linearWrap, input.uv).rg * 2 - 1) * NormalStrength;
    float3 normal = normalize(input.normal + tangent * perturbation.x - strand * perturbation.y);
    float3 view = GetPortraitView(input);
    float4 highlights = HighlightMask.Sample(linearWrap, input.uv);
    float wet = WetMask.Sample(linearWrap, input.uv).r * Wetness;
    float mask = LightingMask.Sample(linearWrap, input.uv).r;
    float tone = HairMask.Sample(linearWrap, input.uv).r;
    float occlusion = HairShadow.Sample(linearWrap, input.uv).r;
    float lines = StrandLines.Sample(linearWrap, input.uv * LineScale).r;
    float3 albedo = surface.rgb * (1 - wet * 0.25);
    float3 edgeNormal = NormalizePortraitVector(lerp(input.normal, normal, StrandDetail.y));
    float rim = 1 - smoothstep(0, max(0.01, RimWidth), abs(dot(edgeNormal, view)));
    FPortraitLighting stage = EvaluatePortraitLighting(input, normal, 48, 0.06);
    SceneLight key = GetPortraitKeyLight();
    float3 direction;
    float attenuation;
    EvaluateLight(key, input.worldPosition, direction, attenuation);
    float3 halfVector = NormalizePortraitVector(view + direction);
    float3x3 modelNormal = (float3x3)GetDrawTransform(input).normalToWorld;
    float3 up = normalize(mul(modelNormal, RotateByBone(float3(0, 1, 0), HeadRotation)));
    float3 centerNormal = NormalizePortraitVector(lerp(input.normal, normal, StrandDetail.x));
    float2 correction = StrandCorrection * highlights.b;
    float3 primary = JitteredStrand(input, strand, JitterUV11, JitterUV12, JitterStrength1, up, correction.x);
    float3 secondary = JitteredStrand(input, strand, JitterUV21, JitterUV22, JitterStrength2, up, correction.y);
    float2 a = StrandLobe(primary, centerNormal, halfVector, StrandShift1, StrandRoughness1);
    float2 b = StrandLobe(secondary, centerNormal, halfVector, StrandShift2, StrandRoughness2);
    // MIT_NewHair scales the width of the first lobe with the alpha of
    // the anisotropic mask. Its blue channel controls normal correction.
    float spread = BaseLobe.z > 0 ? lerp(0.1, 1, highlights.a) : 1;
    float3 lobe = lerp(StrandEdge, HighlightTint, BandMask(a.y, float2(BandInner.x * spread, BandInner.y)));
    float3 sheen = a.x * BandMask(a.y, float2(Band1.x * spread, Band1.y)) * highlights.r * lobe;
    sheen += b.x * BandMask(b.y, Band2) * highlights.g * StrandTint * 0.32;
    float lineShape = StrandLobe(strand, normal, halfVector, LineBand.x, 1).y;
    float lineWeight = lines * BandMask(lineShape, LineBand.yz);
    float3 dye = albedo * lerp(0.70, 1.0, mask) * lerp(0.7, 1, occlusion);
    dye *= lerp(1, LineTint, lineWeight * 0.28 * (BaseLobe.z > 0 ? highlights.r * highlights.r : 1));
    float3 color = dye * stage.Diffuse;
    float lit = smoothstep(0, 0.65, dot(normal, direction));
    float2 base = StrandLobe(strand, centerNormal, halfVector, BaseLobe.x, BaseLobe.y);
    float center = saturate(dot(centerNormal, view));
    float bright = lerp(StrandBrighten.y, StrandBrighten.x, lit) * center * center;
    float crown = smoothstep(-0.15, 0.7, dot(edgeNormal, up));
    float lift = bright * tone * crown;
    color += stage.Diffuse * (lift * dye + base.x * BandMask(base.y, BaseLobe.zw) * mask * BaseHighlightTint);
    color += sheen * stage.Diffuse * StrandStrength * highlights.a * (0.68 + wet * 0.2 + tone * 0.25) * lit;
    // Let the upper locks carry the key highlight. Lower locks receive
    // warm scattered light through the outer layer of the hair.
    if (BaseLobe.z > 0)
    {
        float scatter = saturate(ScatterStrength * (1 - crown));
        color *= lerp(1, ScatterTint, scatter);
        // A broad grazing highlight follows the crown as the head turns.
        color += BaseHighlightTint * stage.Diffuse * crown * crown * bright * highlights.r;
    }
    color += stage.Specular * (0.07 * highlights.r);
    color += stage.Rim * (lerp(1, albedo, 0.34) + ScatterTint * ScatterStrength * rim);
    // The geometric strand silhouette stays stable as the tiled normal
    // maps move through the specular bands.
    float edge = 1 - smoothstep(0, max(0.001, LineBand.y * 2), abs(dot(edgeNormal, view)));
    color = lerp(color, LineTint * stage.Diffuse, edge * StrandBrighten.x);
    // MIT_NewHair_FrontHair combines two opacity values then gates the
    // transmission by the head's forward axis. Rear views stay fully opaque.
    float alpha = 1;
    if (draw.blendAlpha)
    {
        // The front hair draws after the opaque face, so the lower locks
        // have no screen-space contact term. Darken the incident light
        // at the tips before adding the transmitted face contribution.
        float tips = 1 - smoothstep(0, 0.2, tone);
        float contact = lerp(saturate(tips * ScatterStrength), 1, (1 - smoothstep(0, 0.45, surface.a)) * StrandBrighten.x);
        contact = max(contact, (1 - crown) * (1 - crown) * ScatterStrength * 0.42);
        color *= lerp(1, StrandEdge, contact);
        float3 forward = normalize(mul(modelNormal, RotateByBone(float3(0, 0, 1), HeadRotation)));
        ViewUniforms uniforms = GetViewUniforms();
        float visibility = uniforms.hasShadows ? SampleSceneShadow(input.worldPosition, normal, uniforms.shadowLightIndex) : 1;
        float2 opacity = 1 + (surface.a - 1) * BrowTransmission;
        float transmission = lerp(opacity.y, opacity.x, min(lit, visibility * visibility));
        alpha = lerp(1, saturate(transmission), saturate(dot(view, forward)) * BrowVisibility(input));
    }
    // Keep the overlapping lobes below the bright shoulder of the film
    // response without shifting the hue of the darker strands.
    color /= 1 + max(color - BaseHighlightTint, 0) * StrandBrighten.x;
    return SurfaceOutput(color, alpha * draw.baseColorFactor.a);
}
