// @domain Surface
#include "PortraitParameters.hlsli" // @parameters
#include "PortraitSpotParameters.hlsli" // @parameters
Texture2D NormalMap; // @group("Strands") @default(normal)
Texture2D StrandMasks; // @default(gray)
Texture2D ShadingMask; // @default(gray)
Texture2D CoverageMap; // @default(gray)
Texture2D StripeMasks; // @default(gray)
Texture2D StripePattern; // @default(gray)
Texture2D LayerMasks; // @default(black)
float4 SecondaryTransform = float4(1, 1, 0, 0); // @label("Secondary band scale and offset")
float3 StripeStrength = float3(1, 1, 1); // @label("Band, micro and secondary normal scale")
float3 BandProfile = float3(0.04, 0.1, 0.13); // @label("Band extent, softness and core")
float3 BandTint = float3(0.2, 0.2, 0.2); // @color
float3 SparkTint = float3(1, 1, 1); // @color
float SecondaryShift = -0.38; // @range(-1, 1)
float4 SparkProfile = float4(0.001, 0.01, 0.003, 0.03); // @label("Secondary extent and softness at low and high density")
float3 CombProfile = float3(0.1, 0.1, 0.3); // @label("Comb shift, extent and softness")
float3 CombTint = float3(1, 1, 1); // @color
float CombRoughness = 0.5; // @range(0.05, 1)
float SparkRoughness = 0.5; // @range(0.05, 1)
float4 FacingRange = float4(0.3, 0.8, 0.27, 0.9); // @label("Band and grazing thresholds")
float3 UndercoatTint = float3(1, 1, 1); // @color
float3 UndercoatProfile = float3(-1, 0.5, 0.8); // @label("Undercoat shift, normal blend and threshold")
float3 IndirectTint = float3(1, 1, 1); // @group("Indirect light") @color
float3 ProbeTint = float3(1, 1, 1); // @color
float3 HeadOrigin = float3(0, 0, 0); // @group("Fringe transmission") @label("Head origin (local metres)")
float3 HeadUp = float3(0, 1, 0);
float3 HeadForward = float3(0, 0, 1);
float3 FringeTint = float3(1, 1, 1); // @color
float FringeStrength = 0; // @range(0, 1)
float FringeSide = 0; // @range(-2, 0)
float FringeTransmission = 0; // @range(0, 1) @label("Fringe transmission in shade")
float HeadOffset = 0.1; // @label("Lock offset (m)")
float3 HeatTint = float3(1, 0.3564, 0); // @color
float NormalStrength = 0.85; // @range(0, 2)
float3 HighlightTint = float3(1, 0.92, 0.86); // @group("Hair highlights") @color
float4 StripeTransform = float4(1, 1, 0, 0); // @label("Band scale and offset")
float3 MicroStripes = float3(1, 1, 1); // @label("Direction, density and comb frequency")
float StrandAnisotropy = 0; // @range(0, 1)
float HighlightShift = 0.1; // @range(-1, 1)
float HighlightWidth = 0.22; // @range(0.01, 0.7)
float HighlightStrength = 0.38; // @range(0, 2)
float TipDissolve = 0; // @group("Strand coverage") @range(0, 1)
// @vertexAttribute("TEXCOORD_2")
float2 StrandUV = float2(0, 0);
Texture2D DitherMap; // @group("Strand coverage") @default(gray)
float2 FadeLength = float2(1.5, 1.73); // @label("Length scale by mask")
float2 FadePower = float2(6, 15); // @label("Power by mask")
Texture2D StreakGradient; // @default(black)
float3 StreakTint = float3(0, 0, 0); // @color
float HairExposure = 1; // @range(0, 4)
float MaskMipBias = -1.47; // @range(-3, 1)
// @vertexAttribute("CAPTURE_COLOR")
float4 StrandWeights = float4(1, 1, 0.5, 0.5);

#include "PortraitLighting.hlsli"
#include "PortraitIrradiance.hlsli"
#include "PortraitSpot.hlsli"

// Apply the same coverage in color, shadow and depth draws. Keep closed locks
// opaque and let the strand and layer masks select the dissolving tips.
float GetMaterialCoverage(VertexOutput Input)
{
    if (TipDissolve <= 0) { return 1; }
    float Group = CoverageMap.SampleBias(linearWrap, Input.uv, MaskMipBias).g;
    float Length = saturate(lerp(FadeLength.x, FadeLength.y, Group) * Input.StrandUV.y);
    float Fade = TipDissolve * pow(Length, max(0.01, lerp(FadePower.x, FadePower.y, Group)));
    uint Width, Height;
    DitherMap.GetDimensions(Width, Height);
    float Noise = DitherMap.SampleLevel(pointWrap, Input.position.xy / float2(Width, Height), 0).r;
    uint2 Pixel = uint2(Input.position.xy);
    float Threshold = (Noise + (Pixel.x + Pixel.y * 2u) % 5u) * 0.16665;
    float Coverage = Fade > 0.99 ? 0 : 1 + (Threshold - 1.499) * Fade;
    return Coverage - 0.3333;
}

void ShadowDepthPSMain(VertexOutput Input)
{
    clip(GetMaterialCoverage(Input));
}

float3 GetHairNormal(VertexOutput Input, bool bFrontFace)
{
    float2 XY = NormalMap.SampleBias(linearWrap, Input.uv, MaskMipBias).rg * 2 - 1;
    // Scale the XY slope after reconstructing Z, so high strengths keep
    // a positive normal component at the edges of the lock.
    float Z = sqrt(saturate(1 - dot(XY, XY)));
    float3 N = normalize(Input.normal);
    float3 T = NormalizePortraitVector(Input.tangent.xyz);
    float3 B = cross(N, T) * Input.tangent.w;
    return NormalizePortraitVector(N * Z + (T * XY.x + B * XY.y) * NormalStrength) * (bFrontFace ? 1 : -1);
}

float4 DepthNormalsPSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    // The hair GBuffer stores log pre-exposure in D.a (UNORM8).
    const float PreExposure = 1.0;
    float Encoded = saturate(0.5 + log2(PreExposure + 1.0 / 256) / 16);
    float MaterialTag = -(2 + round(Encoded * 255) / 256);
    return float4(GetHairNormal(Input, bFrontFace) * 0.5 + 0.5, MaterialTag);
}

// Kajiya-Kay distribution and the smooth band used for stylized reflections.
// A second pair of slopes offsets the glint independently of the main band.
float3 HairReflection(float3 Axis, float3 H, float Roughness)
{
    float TangentH = dot(NormalizePortraitVector(Axis), H);
    float Sin2 = saturate(1 - TangentH * TangentH);
    float Facing = saturate(1 + TangentH);
    float InvR2 = rcp(Roughness * Roughness);
    float Distribution = (InvR2 / 3.14159265) * Facing * pow(max(Sin2, 1e-7), InvR2 - 1);
    float Profile = Sin2 * sqrt(Sin2) * smoothstep(0, 1, Facing);
    return float3(Distribution, Profile, Sin2 * smoothstep(0, 1, Facing));
}

float3 HairBandAxis(float3 N, float3 T, float3 B, float2 UV, float4 Transform, float2 Strength, float Density, float Shift)
{
    float2 Band = StripeMasks.SampleBias(linearWrap, UV * Transform.xy + Transform.zw, MaskMipBias).ba;
    float2 Micro = StripeMasks.SampleBias(linearWrap, UV * float2(Density, 1), MaskMipBias).rg;
    float2 Slope = ((Band - 0.5) * Strength.x + (Micro - 0.5) * Strength.y) * StrandAnisotropy;
    float3 StripeNormal = NormalizePortraitVector(N + Slope.x * T + Slope.y * B);
    return cross(StripeNormal, T) * sign(dot(cross(N, T), B)) + N * Shift;
}

// The accent draw decodes the artist-authored octahedral normal from
// vertex BA. Projecting N and L into the view plane keeps this response
// distinct from the tangent-space shading of the main draw.
float3 HairAccent(VertexOutput Input, float3 Base, float3 L, float3 Irradiance, float Shadow, float Threshold)
{
    float2 XY = Input.StrandWeights.zw * 2 - 1;
    float Z = 1 - dot(abs(XY), float2(1, 1));
    XY -= sign(XY) * max(-Z, 0);
    float3 Oct = NormalizePortraitVector(float3(XY, Z));
    float3 B = cross(Input.normal, Input.tangent.xyz) * Input.tangent.w;
    float3 N = Oct.x * Input.tangent.xyz + Oct.y * B + Oct.z * Input.normal;
    float3x3 R = (float3x3)GetViewUniforms().worldToView;
    float Diffuse = 0.5 + 0.5 * dot(mul(R, N).xy, mul(R, L).xy);
    float Ramp = smoothstep(Threshold - 0.1, Threshold + 0.1, Diffuse) * Shadow;
    const float3 Luma = float3(0.3, 0.59, 0.11);
    float3 Energy = Irradiance * Shadow / 3.14159265;
    float3 Tint = lerp(Energy, dot(Energy, Luma).xxx, 0.5) * Ramp;
    float3 Albedo = Base * (1 - 0.3 * dot(Base, Luma));
    Albedo *= lerp(1, Tint / max(1, max(Tint.r, max(Tint.g, Tint.b))), 0.1);
    float Peak = max(Albedo.r, max(Albedo.g, Albedo.b));
    return Tint * lerp(0.35, 0.45, Ramp) * lerp(Peak.xxx, Albedo, 1.2);
}

float3 GetStrandDye(float Distance, float Group)
{
    float Along = pow(saturate(lerp(1.3, 1.5, Group) * Distance), lerp(2.5, 4, Group));
    return 1 + Along * (float3(-0.50, -0.70659, -0.98686) + Along * float3(-0.10, -0.052947, -0.01314));
}

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    float4 Albedo = BaseColorMap.SampleBias(linearWrap, Input.uv, MaskMipBias) * draw.baseColorFactor;
    float3 Base = Albedo.rgb;
    float3 GBufferBase = Albedo.rgb;
    float3 Flame = 0;
    float HeatMask = 0;
    if (TipDissolve > 0)
    {
        float4 Mask = CoverageMap.SampleBias(linearWrap, Input.uv, MaskMipBias);
        HeatMask = pow(saturate(Mask.r), 1.1 + 0.1 * sin(20.944 * GetViewUniforms().worldTimeSeconds));
        float Dist = saturate(Input.StrandUV.y);
        float Group = Mask.g;
        float Fade = pow(saturate(lerp(FadeLength.x, FadeLength.y, Group) * Dist), lerp(FadePower.x, FadePower.y, Group));
        float Heat = pow(saturate(lerp(1.5415, 1.9985, Group) * Dist), lerp(2, 1.4415, Group));
        float3 Warm = lerp(float3(5, 1.2308, 0), float3(1, 0.50935, 0), sqrt(saturate(1.5 * Dist)));
        float3 Hot = lerp(float3(2, 1.2589, 0.8), float3(2, 0.064717, 0), Heat);
        float3 Streak = StreakGradient.SampleBias(linearWrap, Input.uv, MaskMipBias).rgb;
        Flame = StreakTint * Streak * Mask.a + 0.5 * (Warm + Hot) * ((1.5 - Group) * Mask.b * Fade);
        float3 Dye = GetStrandDye(Dist, Group);
        GBufferBase *= Dye;
        Base *= lerp(1, Dye, TipDissolve);
    }
    float3 N = GetHairNormal(Input, bFrontFace);
    float3 V = GetPortraitView(Input);
    float4 Strands = StrandMasks.SampleBias(linearWrap, Input.uv, MaskMipBias);
    float4 Layers = LayerMasks.SampleBias(linearWrap, Input.uv, MaskMipBias);
    float2 Shading = ShadingMask.SampleBias(linearWrap, Input.uv, MaskMipBias).rg;
    float3 Geometric = normalize(Input.normal);
    float3 T = NormalizePortraitVector(Input.tangent.xyz);
    float3 Strand = cross(Geometric, T) * Input.tangent.w;
    float4x4 Model = GetDrawTransform(Input).localToWorld;
    float3 Origin = mul(Model, float4(HeadOrigin, 1)).xyz;
    float3 Up = normalize(mul((float3x3)Model, HeadUp));
    float3 Forward = normalize(mul((float3x3)Model, HeadForward));
    float3 Radial = NormalizePortraitVector(Input.worldPosition - Origin - HeadOffset * Up);
    float3 Volume = lerp(Geometric, Radial, saturate(Layers.g + Layers.b));
    float NoV = saturate(dot(Volume, V));
    float3 MidNormal = lerp(Geometric, N, 0.5);
    // The fringe transition follows the head in object space. The ray
    // distance term uses the original centimetre-scale falloff in metres.
    float Fringe = 0;
    float Opacity = 1;
    float Transmission = 0;
    if (FringeStrength > 0)
    {
        float3 Center = Origin + 0.03 * Up;
        float3 Local = NormalizePortraitVector(Input.worldPosition - Center);
        float Vertical = saturate(dot(Local, Up));
        float Mask = smoothstep(0.2, 1, saturate(dot(Local, Forward))) *
            smoothstep(-2, 1, Vertical) * smoothstep(FringeSide, 1, 1 - Vertical);
        float3 Eye = GetViewUniforms().cameraPosition.xyz;
        float3 ToEye = Eye - Center;
        float Along = dot(ToEye, V);
        float Radius2 = max(0, dot(ToEye, ToEye) - Along * Along);
        float Hit = sqrt(max(0.0004 - Radius2, 0)) + Along;
        float Coverage = (1 - smoothstep(0, 0.0121, Radius2)) * step(0, Hit) *
            smoothstep(0, 0.20, 0.095 + Hit - length(Eye - Input.worldPosition));
        float Weight = Mask * Coverage * (1 - smoothstep(0.10, 0.21, length(Input.worldPosition - Origin)));
        Fringe = smoothstep(0, 0.6, Weight) * FringeStrength;
        MidNormal = lerp(MidNormal, Local, Fringe);
        if (TipDissolve <= 0 && Input.StrandUV.y > 0)
        {
            float Group = CoverageMap.SampleBias(linearWrap, Input.uv, MaskMipBias).g;
            GBufferBase *= GetStrandDye(Input.StrandUV.y, Group);
        }
        GBufferBase = lerp(GBufferBase, FringeTint, 0.5 * Weight);
        Base = lerp(Base, FringeTint, 0.5 * Weight);
        float Alpha = lerp(Albedo.a, min(Albedo.a, 0.2), smoothstep(0, 1, Weight));
        Transmission = (1 - Alpha) * saturate(dot(NormalizePortraitVector(Input.worldPosition - Origin), V));
        Opacity -= Transmission * FringeTransmission;
    }
    float3 Ambient = SamplePortraitIrradiance(N) * ProbeTint * IndirectTint * AmbientStrength;
    const float3 Luma = float3(0.3, 0.59, 0.11);
    float3 Color = Base * Ambient;
    float Shadow = 1;
    float3 Accent = 0;
    if (GetViewUniforms().directionalLightCount > 0)
    {
        SceneLight Key = GetPortraitKeyLight();
        float3 L = Key.direction;
        float3 KeyEnergy = Key.color * Key.intensity;
        float3 Direct = KeyEnergy * DiffuseStrength;
        ViewUniforms View = GetViewUniforms();
        if (View.hasShadows && View.shadowLightIndex < View.directionalLightCount)
        {
            Shadow = lerp(1, SampleSceneShadow(Input.worldPosition, N, View.shadowLightIndex), ShadowInfluence);
        }
        float VoL = dot(V, L);
        float Threshold = (0.2 * saturate(VoL) - 0.1) * abs(VoL) + 0.5 + (1 - Shading.g);
        Accent = HairAccent(Input, Base, L, KeyEnergy, Shadow, Threshold);
        float HalfLambert = dot(MidNormal, L) * 0.5 + 0.5;
        float Ramp = smoothstep(Threshold - 0.1, Threshold + 0.1, HalfLambert);
        Opacity -= Transmission * Ramp * (0.5 - FringeTransmission);
        float KeyWeight = Ramp * Shadow * lerp(0.5 + 0.5 * Fringe, 1, smoothstep(0.64, 0.96, HalfLambert));
        float Back = pow(saturate(0.85 + 0.65 * dot(Geometric, L)), 1.5);
        Flame += HeatTint * HeatMask * pow(1 - Ramp, 10) * Back;

        // Diffuse branch. The normalized indirect hue also tints the
        // unlit side of the soft transition between light and shadow.
        float AmbientLuma = dot(Ambient, Luma);
        float KeyLuma = dot(KeyEnergy, Luma);
        float3 AmbientHue = Ambient / max(0.0001, max(Ambient.r, max(Ambient.g, Ambient.b)));
        float3 Wrapped = AmbientHue * min(KeyLuma, 0.5 * (AmbientLuma + KeyLuma)) * 0.5;
        float3 Diffuse = lerp(Wrapped, Direct * KeyWeight, KeyWeight);
        Color += Base * Diffuse * (1 - 0.185 * (1 - saturate(VoL))) / 3.14159265;

        // Reflections use independent light- and shadow-side colors.
        float3 F0 = saturate(KeyEnergy) / 3.14159265;
        float3 Indirect = Ambient + (lerp(F0, dot(F0, Luma).xxx, 0.8) - Ambient) *
            (0.05 * pow(saturate(1 - dot(Base, Luma)), 4));
        Indirect += dot(Indirect, Luma);
        float3 Lit = lerp(dot(Direct, float3(0.299, 0.578, 0.114)).xxx, Direct, 0.6);
        float3 Weights = float3(0.299, 0.587, 0.114);
        Lit *= max(1, dot(Indirect, Weights) / max(0.001, dot(Lit, Weights)));
        float3 Energy = lerp(Indirect, Lit, KeyWeight) * HighlightStrength;
        float3 HalfDir = V + L * (float3(0.5, 0.5, 0.3) - 0.2 * Layers.b);
        float3 H = NormalizePortraitVector(HalfDir - Up * min(dot(HalfDir, Up), 0));
        float3 MainAxis = HairBandAxis(Geometric, T, Strand, Input.uv, StripeTransform, StripeStrength.xy, MicroStripes.x, HighlightShift);
        float3 SparkAxis = HairBandAxis(Geometric, T, Strand, Input.uv, SecondaryTransform, float2(StripeStrength.z, 1), MicroStripes.y, SecondaryShift);
        float3 Main = HairReflection(MainAxis, H, 0.6);
        float3 Spark = HairReflection(SparkAxis, H, SparkRoughness);
        float3 Comb = HairReflection(Strand + CombProfile.x * Geometric, H, CombRoughness);
        float3 Undercoat = HairReflection(Strand + UndercoatProfile.x * lerp(Geometric, N, UndercoatProfile.y), H, 1);
        float CombMask = StripePattern.SampleBias(linearWrap, Input.uv * float2(MicroStripes.z, 1), MaskMipBias).r;
        float Facing = smoothstep(FacingRange.x, FacingRange.y, NoV);
        float Falloff = max(0.001, lerp(1, smoothstep(0, 0.98, NoV), Layers.b));
        float Width = (1 + 9 * Layers.a) * Falloff;
        float Band = smoothstep(0, 1, (Main.y - 1 + BandProfile.x * Width) / max(0.001, BandProfile.y * Width));
        float Core = smoothstep(0, 1, (Main.y - 1 + BandProfile.z * BandProfile.x * Width * Falloff) / (max(0.001, HighlightWidth) * Falloff));
        float2 SparkShape = lerp(SparkProfile.xz, SparkProfile.yw, Layers.a);
        float Bright = smoothstep(0, 1, (Spark.y - 1 + SparkShape.x) / max(0.001, SparkShape.y));
        float2 Tooth = CombProfile.yz * (0.1 + 0.9 * Layers.a);
        float Teeth = smoothstep(0, 1, (Comb.z - 1 + Tooth.x) / max(0.001, Tooth.y));
        float KeyBoost = dot(saturate(Direct / 3.14159265), Luma) * KeyWeight;
        float MainMask = Band * Facing * Layers.r * lerp(0.7, 1, Core + (1 - Core) * KeyBoost);
        float ToothMask = Teeth * Facing * Layers.r * Layers.r * CombMask * (0.5 + 0.5 * KeyBoost);
        Color *= lerp(1, UndercoatTint, smoothstep(UndercoatProfile.z, 1.3, Undercoat.z) * Strands.g * Facing);
        Color = lerp(Color, lerp(BandTint, HighlightTint, Core) * Main.x * Energy, saturate(MainMask));
        Color = lerp(Color, SparkTint * Spark.x * Energy, Bright * Strands.b * Facing);
        Color = lerp(Color, CombTint * Comb.x * ToothMask * Energy, ToothMask);
        Color *= 1 + smoothstep(0.5, 1, dot(lerp(Volume, N, 0.9), V)) * Strands.r * (0.1 + 0.4 * KeyWeight);
    }
    float Grazing = smoothstep(FacingRange.z, FacingRange.w, saturate(dot(lerp(Volume, N, 0.1), V)));
    Color = lerp(Color * lerp(0.7, 1, Grazing) * lerp(0.5, 1, Strands.a) * lerp(0.9, 1, Strands.r), Color, Fringe);

    // Project contours and rim lighting run on the live scene depth.
    if (scenePass.sceneShadingMaskTextureIndex != 0xffffffffu)
    {
        Texture2D<float2> Mask = ResourceDescriptorHeap[scenePass.sceneShadingMaskTextureIndex];
        float2 Visibility = lerp(1, Mask.Load(int3(Input.position.xy, 0)), ContourInfluence);
        Color *= Visibility.x * Visibility.y;
    }
    if (scenePass.sceneLightingTextureIndex != 0xffffffffu)
    {
        Texture2D<float4> Lighting = ResourceDescriptorHeap[scenePass.sceneLightingTextureIndex];
        float4 Boundary = Lighting.SampleLevel(linearClamp, Input.position.xy * GetViewUniforms().viewportSize.zw, 0);
        Color *= lerp(1, saturate(Boundary.a), CastContact);
        Color += EdgeLight * Boundary.rgb;
    }
    Color += Accent;
    Color += HairExposure * Flame * TipDissolve;
    // Reconstruct the anisotropy pass before evaluating local lights.
    // Its tangent is the mesh tangent projected onto the perturbed normal plane.
    float3 GNormal = bFrontFace ? N : -N;
    float3 GTangent = NormalizePortraitVector(cross(cross(GNormal, T), GNormal));
    float3 GVolume = lerp(Input.normal, Radial, Layers.g + Layers.b);
    float FacingMask = smoothstep(FacingRange.x, FacingRange.y, saturate(dot(GVolume, V)));
    float Anisotropy = min(FacingMask * Layers.r, 0.75);
    float4 GBufferF = round(saturate(float4(GTangent, Anisotropy) * 0.5 + 0.5) * 255) / 255;
    float3 SpotTangent = NormalizePortraitVector(GBufferF.rgb * 2 - 1);
    const float3 GBufferB = float3(0, 16.0 / 255, 1);
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.type != 2) { continue; }
        float Visibility = SampleSceneShadow(Input.worldPosition, GNormal, Index);
        Color += EvaluatePortraitSpot(Input, Light, GNormal, V, saturate(GBufferBase),
            GBufferB.r, GBufferB.b, SpotTangent, GBufferF.a * 2 - 1, 2u, GBufferB.g, Visibility);
    }
    return SurfaceOutput(Color, saturate(Opacity));
}
