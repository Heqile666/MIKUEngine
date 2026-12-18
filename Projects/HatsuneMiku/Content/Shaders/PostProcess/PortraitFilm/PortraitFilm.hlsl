// @domain PostProcess
// @localExposure true
// @alignLightWrapMask pixelOffsets
// @convolutionBloom BloomSpectrum
Texture2D BloomSpectrum; // @group("Bloom") @label("Normalized complex spectrum")
Texture2D FilmLUT; // @group("Film response") @label("PQ grading LUT")
float3 SceneTint = float3(1, 1, 1); // @color @label("Pre-bloom tint")
float ExposureScale = 1; // @range(0, 4)
float FilterRadius = 0; // @label("Film filter radius (px)") @range(0, 1)
float3 ShadowLift = float3(0, 0, 0); // @label("Shadow lift (display RGB)") @color
float BlurWeight = 0.6; // @group("Local exposure") @range(0, 1)
float HighlightContrastOffset = 0; // @label("Surface highlight contrast offset") @range(-1, 0)
float ShadowContrast = 0.85; // @range(0, 1)

float WrapStrength = 0; // @group("Light wrap") @range(0, 1)
float RimIntensity = 0; // @group("Light wrap")
float RimDistance = 0; // @group("Light wrap") @label("Directional offset")

float AtmosphereBaseHeight = 0; // @group("Atmosphere") @label("Base height (m)")

#include "Lighting/SurfaceView.hlsli"
#include "Lighting/HeightFog.hlsli"
#include "Lighting/ContactShadows/DirectionalShadow.hlsli"

// Integrate once over the resolved opaque, layered and water surfaces.
// Zero reverse Z belongs to the sky dome, which uses its own finite ray.
float4 ScreenFogPSMain(VertexOutput Input) : SV_Target0
{
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    float Z = Depth.Load(int3(Input.position.xy, 0));
    if (Z <= 0) { return float4(0, 0, 0, 1); }
    ViewUniforms View = GetViewUniforms();
    float2 NDC = Input.position.xy * View.viewportSize.zw * float2(2, -2) + float2(-1, 1);
    float4 Point = mul(View.clipToView, float4(NDC, Z, 1));
    float3 Ray = mul((float3x3)View.viewToWorld, Point.xyz / max(Point.w, 1e-8));
    return StageHeightFogRay(Ray, AtmosphereBaseHeight, 1);
}

// Four bilinear background footprints and a point-sampled coverage test.
// The last half-resolution pixel can span the edge of an odd-sized view.
float4 LightWrapSetupPSMain(VertexOutput Input) : SV_Target0
{
    Texture2D<float4> Color = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
    Texture2D<float4> Mask = ResourceDescriptorHeap[scenePass.surfaceMaskTextureIndex];
    float4 Size = GetViewUniforms().viewportSize;
    float2 Center = Input.position.xy * 2;
    float3 Radiance = clamp(Color.SampleLevel(linearClamp, (Center + float2( 1, -1)) * Size.zw, 0).rgb, 0, 100)
                    + clamp(Color.SampleLevel(linearClamp, (Center + float2(-1, -1)) * Size.zw, 0).rgb, 0, 100)
                    + clamp(Color.SampleLevel(linearClamp, (Center + float2(-1,  1)) * Size.zw, 0).rgb, 0, 100)
                    + clamp(Color.SampleLevel(linearClamp, (Center + float2( 1,  1)) * Size.zw, 0).rgb, 0, 100);
    Radiance *= 0.25;
    float2 HalfSize = ceil(Size.xy * 0.5);
    float2 MaskUV = min(Input.position.xy * rcp(HalfSize), (Size.xy - 0.5) / (2 * HalfSize));
    float4 Sample = Mask.SampleLevel(pointClamp, MaskUV, 0);
    float Coverage = Sample.r;
    if (scenePass.layerDepthTextureIndex != 0xffffffffu)
    {
        Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
        Texture2D<float> Layer = ResourceDescriptorHeap[scenePass.layerDepthTextureIndex];
        float LayerZ, SceneZ;
        if (any(2 * HalfSize != Size.xy))
        {
            // The mask is padded, but both depths have the original extent.
            // Follow the texel chosen by the mask's point sampler.
            int3 Pixel = int3(2 * uint2(Input.position.xy) + uint2(Sample.ba), 0);
            LayerZ = Layer.Load(Pixel);
            SceneZ = Depth.Load(Pixel);
        }
        else
        {
            LayerZ = Layer.SampleLevel(pointClamp, MaskUV, 0);
            SceneZ = Depth.SampleLevel(pointClamp, MaskUV, 0);
        }
        if (LayerZ != 0 && SceneZ > LayerZ) { Coverage = 1; }
    }
    return float4(Radiance - Coverage * Radiance, 1 - Coverage);
}

// R is the surface coverage, G suppresses the directional contribution.
// Preserve the diffuse wrap even where an outline suppresses the bright rim.
float4 LightWrapCompositePSMain(VertexOutput Input) : SV_Target0
{
    Texture2D<float4> Scene = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    Texture2D<float2> Mask = ResourceDescriptorHeap[scenePass.surfaceMaskTextureIndex];
    Texture2D<float4> Filtered = ResourceDescriptorHeap[scenePass.lightWrapTextureIndex];
    int3 Pixel = int3(Input.position.xy, 0);
    float3 Color = Scene.Load(Pixel).rgb;
    float2 Surface = Mask.Load(Pixel);
    if (Surface.r == 0 || WrapStrength == 0) { return float4(Color, 1); }

    ViewUniforms View = GetViewUniforms();
    float2 Extent = ceil(View.viewportSize.xy * 0.5) * 2;
    float2 UV = Input.position.xy / Extent;
    float3 Background = Filtered.SampleLevel(linearClamp, UV, 0).rgb;
    float Z = Depth.Load(Pixel);
    float Distance = SurfaceViewDepth(Z);
    float Fade = saturate(1.05263161659 - Distance * 0.0526315765);
    float Weight = Fade * Fade * (3 - 2 * Fade) * Surface.r;
    float3 Gap = (1 - Background / (1 + Background)) * (1 - Color / (1 + Color));
    float3 Target = (1 - Gap) / (Gap + 0.00010001659393310547);

    float3 Light = PortraitTransitionDirection(0);
    float2 Direction = mul((float3x3)View.worldToView, Light).xy * float2(-1, 1);
    float2 SampleUV = UV - (Direction * 0.01 * RimDistance) / (Distance + 0.0001);
    float2 MaskUV = min(SampleUV, (View.viewportSize.xy - 0.5) / Extent);
    float Outside = saturate(Surface.r - Mask.SampleLevel(pointClamp, MaskUV, 0).r);
    SampleUV *= Extent * View.viewportSize.zw;
    float Edge = float(Z != 0 && Z > Depth.SampleLevel(pointClamp, SampleUV, 0)) * Outside;
    float3 Rim = RimIntensity * Background * Edge;
    return float4(((Rim + (Target - Color) * Weight) - Rim * Surface.g) * WrapStrength + Color, 1);
}

// The volume is indexed by ST 2084 code values. Linear 1.0 represents
// 100 cd/m2, and texel centers correspond to the endpoints of each axis.
float3 GradePortrait(float3 Radiance)
{
    float3 L = pow(max(0, Radiance) * 0.01, 0.1593017578125);
    float3 PQ = pow((0.8359375 + 18.8515625 * L) / (1 + 18.6875 * L), 78.84375);
    uint Width, Height;
    FilmLUT.GetDimensions(Width, Height);
    float3 Index = saturate(PQ) * (Height - 1);
    float Slice = floor(Index.z);
    float2 UV = (Index.xy + 0.5 + float2(Slice * Height, 0)) / float2(Width, Height);
    float2 Next = UV + float2(float(Height) / Width, 0);
    float3 Lower = FilmLUT.SampleLevel(linearClamp, UV, 0).rgb;
    float3 Upper = FilmLUT.SampleLevel(linearClamp, Next, 0).rgb;
    return lerp(Lower, Upper, frac(Index.z)) * 1.05;
}

// The source exposure pass gathers nine 2x2 footprints from the surface
// class buffer. The depth-normal shaders mark the matching profiles in A.
float2 LocalExposurePSMain(VertexOutput Input) : SV_Target0
{
    Texture2D<float4> Reduced = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
    uint2 Pixel = uint2(Input.position.xy);
    float3 Color = Reduced.Load(int3(Pixel, 0)).rgb;
    float LogLight = log2(max(dot(Color, 1.0 / 3.0), 1.0 / 1024.0));
    if (HighlightContrastOffset == 0 || scenePass.sceneNormalTextureIndex == 0xffffffffu)
        return float2(LogLight, 0);

    uint Width, Height;
    Reduced.GetDimensions(Width, Height);
    Texture2D<float4> Profiles = ResourceDescriptorHeap[scenePass.sceneNormalTextureIndex];
    float Coverage = 0;
    [unroll] for (uint X = 0; X < 3; ++X)
    {
        [unroll] for (uint Y = 0; Y < 3; ++Y)
        {
            float2 UV = (float2(Pixel) + (float2(X, Y) + 0.5) * 0.25) / float2(Width, Height);
            float4 Tags = Profiles.GatherAlpha(pointClamp, UV);
            Coverage += dot(float4(Tags < 0), (1.0 / 36.0).xxxx);
        }
    }
    return float2(LogLight, Coverage);
}

// Build the local reference luminance from the current scene's bilateral
// grid and the blurred low-resolution log luminance. One grid cell spans
// 256 pixels. Clamp each slice separately before interpolating in log space.
float LocalExposure(float2 UV, float3 Radiance, float2 OutputSize)
{
    if (scenePass.localExposureGridTextureIndex == 0xffffffffu ||
        scenePass.logLuminanceTextureIndex == 0xffffffffu)
    {
        return 1;
    }

    Texture2D<float2> Grid = ResourceDescriptorHeap[scenePass.localExposureGridTextureIndex];
    Texture2D<float2> LowPass = ResourceDescriptorHeap[scenePass.logLuminanceTextureIndex];
    float LogLight = log2(max(dot(Radiance, float3(1, 1, 1)) / 3.0, 1.0 / 1024.0));
    float Z = saturate(LogLight / 30 + 1.0 / 3.0) * 31;
    float2 Extent = ceil(OutputSize / 256);
    float2 Position = clamp(UV * OutputSize / 256, 0.5, Extent - 0.5) / Extent;
    float2 Lower = float2((Position.x + floor(Z)) / 32, Position.y);
    float2 Upper = float2((Position.x + min(31, floor(Z) + 1)) / 32, Position.y);
    float2 Sum = lerp(Grid.SampleLevel(linearClamp, Lower, 0), Grid.SampleLevel(linearClamp, Upper, 0), frac(Z));
    float2 Filtered = LowPass.SampleLevel(linearClamp, UV, 0);
    float Blurred = Filtered.x;
    float Bilateral = Sum.y < 0.001 ? Blurred : Sum.x / Sum.y;
    float LogAverage = lerp(Bilateral, Blurred, BlurWeight);

    // In both captures detail contrast is 1, and both threshold widths
    // are zero. Only the difference from middle gray remains.
    float Delta = LogAverage + log2(max(ExposureScale, 1e-6)) - log2(0.18);
    float Contrast = Delta > 0 ? saturate(1 + HighlightContrastOffset * Filtered.y) : ShadowContrast;
    return exp2(Delta * (Contrast - 1));
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    ViewUniforms View = GetViewUniforms();
    float2 UV = Input.position.xy * View.viewportSize.zw;
    Texture2D<float4> Scene = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
    // Integrate fine strands and metallic highlights before the nonlinear LUT.
    float3 Radiance;
    if (FilterRadius > 0)
    {
        float2 D = FilterRadius * View.viewportSize.zw;
        Radiance = (Scene.SampleLevel(linearClamp, UV + D, 0).rgb +
                    Scene.SampleLevel(linearClamp, UV - D, 0).rgb +
                    Scene.SampleLevel(linearClamp, UV + float2(D.x, -D.y), 0).rgb +
                    Scene.SampleLevel(linearClamp, UV + float2(-D.x, D.y), 0).rgb) * 0.25;
    }
    else
    {
        Radiance = Scene.SampleLevel(linearClamp, UV, 0).rgb;
    }
    float3 Color = Radiance * SceneTint * LocalExposure(UV, Radiance, View.viewportSize.xy);
    if (scenePass.sceneBloomTextureIndex != 0xffffffffu)
    {
        Texture2D<float4> Bloom = ResourceDescriptorHeap[scenePass.sceneBloomTextureIndex];
        Color += Bloom.SampleLevel(linearClamp, UV, 0).rgb * View.bloomIntensity;
    }
    float3 Linear = max(0, GradePortrait(Color * ExposureScale));
    float3 Display = lerp(Linear * 12.92, 1.055 * pow(Linear, 1.0 / 2.4) - 0.055, step(0.0031308, Linear));
    float3 Shadow = 1 - smoothstep(0, 0.55, Display);
    return float4(Display + ShadowLift * Shadow, 1);
}
