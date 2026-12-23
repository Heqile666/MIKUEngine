// @domain Surface
// @pass SingleLayerWater
Texture2D WaveNormalMask; // @group("Water")
Texture2D WaveVectorMask;
Texture2D RippleNoise;
Texture2D FoamMask;
Texture2D VectorField;
Texture2D ScalarField;
Texture2D GradientField;
Texture2D FineGrain;
Texture2D DitherNoise; // @default(black)
#include "../../Common/Surface/SphereProbeParameters.hlsli" // @parameters
float FieldSize = 32; // @range(1, 256) @label("Field width (m)")
float PhaseSeconds = 0;
float FogHeight = 0; // @label("Base height (m)")
float3 SkyIntensity = float3(1.2, 1.1058983, 1.0755233); // @color
float MipBias = 0; // @range(-3, 1)
float2 WaveOrigin = float2(0, 0); // @label("Wave field origin in local XZ (m)")
float ReflectionOutlierFilter = 0; // @range(0, 1) @label("Isolated reflection rejection")

#include "Lighting/SphereProbe.hlsli"
#include "Lighting/Portrait/PortraitIrradiance.hlsli"
#include "Lighting/HeightFog.hlsli"
#include "../../Common/Surface/MaterialSampling.hlsli"
#include "WaveField.hlsli"
#include "WaterLighting.hlsli"
#include "Lighting/DiskShadow.hlsli"

// Apply the same view-space displacement to reflection depth and color.
// In reverse Z, moving a crest away can only reduce its device depth.
float WaterDeviceDepth(VertexOutput Input, float Offset)
{
    float4x4 Projection = GetViewUniforms().viewToClip;
    float ClipW = Projection[3][2] == 0 ? 1 : SurfaceViewDepth(Input.position.z);
    float2 Delta = (-Offset / max(ClipW, 1e-6)) * float2(Projection[2][2], Projection[3][2]);
    float DeviceDepth = (Input.position.z + Delta.x) / (1 + Delta.y);
    return min(Input.position.z, DeviceDepth);
}

// Both reflection passes read the normal and roughness stored by the
// deferred surface. Lighting and transmission use the unquantized values.
float3 StoredWaterNormal(float3 Normal)
{
    return normalize(round(saturate(Normal * 0.5 + 0.5) * 1023) * (2.0 / 1023) - 1);
}

float StoredWaterRoughness(float Foam)
{
    return round(saturate(lerp(0.03, 0.9, Foam)) * 255) / 255;
}

float4 DepthNormalsPSMain(VertexOutput Input, out float Depth : SV_Depth) : SV_Target0
{
    WaterSample S = SampleWater(Input);
    Depth = WaterDeviceDepth(Input, S.DepthOffset);
    return HierarchicalReflectionSurface(S.Normal, lerp(0.03, 0.9, S.Breaking), Depth);
}

float3 WaterTransmission(VertexOutput Input, WaterSample S, float3 V, float3 Up, float3 Irradiance, float Reflectance)
{
    ViewUniforms View = GetViewUniforms();
    float Separation;
    bool Hit = GetOpaqueSeparation(Input, V, Separation);
    float Path = Hit ? max(0, Separation * max(0, dot(V, View.worldToView[2].xyz)) - S.DepthOffset) : 1e4;
    float Depth = Hit ? max(0, Separation) * abs(dot(Up, V)) : 1e4;
    float3 Scatter = float3(0.006, 0.009, 0.012);
    float AbsorptionScale = lerp(3, 0.2, saturate(S.Shore));
    float3 Extinction = Scatter + 1 / (AbsorptionScale * float3(0.4, 0.44666615, 0.8));
    float3 Transmission = exp(-Path * Extinction);
    float3 Volume = Scatter / Extinction;
    // Schlick phase function. The direct term follows the directional
    // component illuminating the environment.
    float F = sqrt(min(0.99, 0.64 * saturate(lerp(20, 0.1, S.Breaking) * 0.125)));
    float3 EntryNormal = dot(V, S.Normal) >= 0 ? S.Normal : -S.Normal;
    float3 Through = refract(-V, EntryNormal, (1 - F) / (1 + F));
    float3 ScatterLight = 0.25 * Irradiance;
    const float K = (1.55 - (0.6 * 0.6) * 0.55) * 0.6;
    [loop] for (uint Index = 0; Index < View.directionalLightCount; ++Index)
    {
        LightParameters Style = WaterLightParameters(Index);
        if (Style.excludeWater != 0u) { continue; }
        SceneLight Light = GetSceneLight(Index);
        float Denom = 1 - dot(Light.direction, Through) * K;
        float Phase = (1 - K * K) / (12.56637061 * Denom * Denom);
        ScatterLight += Light.color * Light.intensity * Phase;
    }
    float3 Water = (1 - Transmission) * Volume * ScatterLight * (1 - Reflectance);
    if (Hit && scenePass.sceneColorTextureIndex != 0xffffffffu)
    {
        Texture2D<float4> Background = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
        float2 Screen = Input.position.xy * View.viewportSize.zw;
        float3 Behind = Background.SampleLevel(linearClamp, Screen, 0).rgb;
        float Phase = frac((View.worldTimeSeconds + PhaseSeconds) * 0.32);
        float2 Tile = floor(float2(64, 8) * Phase);
        float2 GrainUV = frac((Input.uv - 0.5) * FieldSize / 3 + 0.2 * S.Normal.xz);
        float3 Grain = FineGrain.SampleBias(anisotropicWrap, (Tile + GrainUV) * 0.125, WaterMipBias()).rgb;
        float Luma = dot(Grain, float3(0.3, 0.59, 0.11));
        float3 Tint = Luma * float3(0.16, 0.1666666, 0.2) + float3(0.15, 0.167499, 0.3);
        Water += Transmission * lerp(1, Tint, saturate(Path * 2)) * exp(-Depth * Extinction) * Behind;
    }
    return Water * (1 - S.Coverage);
}

float4 PSMain(VertexOutput Input, out float Depth : SV_Depth) : SV_Target0
{
    WaterSample S = SampleWater(Input);
    Depth = WaterDeviceDepth(Input, S.DepthOffset);
    ViewUniforms View = GetViewUniforms();
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 Up = normalize(mul((float3x3)GetDrawTransform(Input).normalToWorld, float3(0, 1, 0)));
    float3 N = S.Normal;
    float3 Irradiance = SkyIntensity * SamplePortraitIrradiance(N);
    float3 Base = lerp(float3(0.4, 0.5, 1), float3(0.6, 0.666666, 1), S.Breaking);
    float3 Albedo = Base * S.Coverage;
    float Specular = saturate(lerp(20, 0.1, S.Breaking) * 0.125) * 0.64;
    float Roughness = lerp(0.03, 0.9, S.Breaking);
    float2 BRDF = EnvironmentBRDF.SampleLevel(linearClamp, float2(saturate(dot(N, V)), Roughness), 0).rg;
    float Reflectance = BRDF.x * Specular + saturate(Specular * 50) * BRDF.y;
    float3 Color = S.Emission + Albedo * Irradiance * max(1, 0.99960005 + Base * 0.00049972534);
    [loop] for (uint Index = 0; Index < scenePass.lightCount; ++Index)
    {
        LightParameters Style = WaterLightParameters(Index);
        if (Style.excludeWater != 0u) { continue; }
        SceneLight Light = GetSceneLight(Index);
        float3 L;
        float Attenuation;
        EvaluateLight(Light, Input.worldPosition, L, Attenuation);
        if (Attenuation <= 0) { continue; }
        bool Local = Index >= View.directionalLightCount;
        float Radius = Style.angularRadiusSine;
        float Horizon = sqrt(saturate(0.5 * Radius * Radius));
        if (Local)
        {
            float3 Offset = Light.position - Input.worldPosition;
            float Distance2 = max(dot(Offset, Offset), 1e-12);
            // The source attenuation uses distances in centimetres.
            if (Light.inverseSquaredFalloff) { Attenuation *= (1 + Distance2) / (0.0001 + Distance2); }
            Radius = Light.sourceRadius * rsqrt(Distance2);
            Horizon = saturate(Light.sourceRadius * rsqrt(0.0001 + Distance2));
        }
        float Facing = WaterNoL(dot(N, L), Horizon);
        if (Facing <= 0) { continue; }
        if (!Local) { Attenuation *= DiskShadowVisibility(Light, Input.worldPosition, N, Radius); }
        float3 Radiance = Light.color * Light.intensity * Attenuation;
        float3 Diffuse = Albedo * Light.diffuseScale * (1.0 / 3.14159265);
        float Glint = WaterSpecular(N, V, L, Roughness, Specular, Radius, Facing);
        float Highlight = Light.specularScale * Glint;
        Color += Radiance * Facing * (Diffuse + Highlight);
    }
    Color += WaterTransmission(Input, S, V, Up, Irradiance, Reflectance);
    // Composite the reflection over the local probe using its fractional
    // coverage. Both inputs use the same quantized material response.
    float3 StoredN = StoredWaterNormal(S.Normal);
    float StoredR = StoredWaterRoughness(S.Breaking);
    float F0 = round(saturate(lerp(20, 0.1, S.Breaking) * 0.125) * 255) * (0.64 / 255);
    float3 Environment = EvaluateSphereProbe(Input, StoredN, F0.xxx, StoredR, 0, 0, 1);
    float SSR = saturate(2 - StoredR * (20.0 / 3.0));
    if (SSR > 0 && scenePass.sceneReflectionTextureIndex != 0xffffffffu)
    {
        Texture2D<float4> Reflections = ResourceDescriptorHeap[scenePass.sceneReflectionTextureIndex];
        float4 Hit = Reflections.Load(int3(Input.position.xy, 0));
        // A jittered screen-space ray can hit an unrelated bright silhouette.
        // Only reduce confidence on unsupported highlights, leaving coherent
        // reflections sharp and filling rejected hits with the local probe.
        if (ReflectionOutlierFilter > 0 && Hit.a > 0)
        {
            const float3 Luma = float3(0.2126, 0.7152, 0.0722);
            float Peak = dot(Hit.rgb, Luma);
            float Support = 0;
            [unroll] for (int y = -1; y <= 1; ++y)
            [unroll] for (int x = -1; x <= 1; ++x)
            {
                if (x == 0 && y == 0) { continue; }
                float4 Neighbor = Reflections.Load(int3(int2(Input.position.xy) + int2(x, y), 0));
                float Confidence = saturate(Neighbor.a / max(Hit.a, 1e-4));
                Support += Confidence * saturate(1.5 * dot(Neighbor.rgb, Luma) / max(Peak, 1e-5));
            }
            float Reject = (1 - smoothstep(2.5, 5.5, Support)) * smoothstep(0.01, 0.06, Peak);
            Hit.a *= 1 - saturate(ReflectionOutlierFilter) * Reject;
        }
        float2 Response = EnvironmentBRDF.SampleLevel(linearClamp, float2(saturate(dot(StoredN, V)), StoredR), 0).rg;
        float Factor = Response.x * F0 + saturate(F0 * 50) * Response.y;
        Environment = lerp(Environment, Factor * Hit.rgb, Hit.a * SSR);
    }
    float DistanceBehind;
    float Path = GetOpaqueSeparation(Input, V, DistanceBehind)
               ? SurfaceViewDepth(Input.position.z) + DistanceBehind * dot(V, View.worldToView[2].xyz) - SurfaceViewDepth(Depth) : 1;
    Color += Environment * saturate(2 * Path);
    float4 Fog = StageOpaqueFog(Input.worldPosition, FogHeight);
    return SurfaceOutput(Color * Fog.a + Fog.rgb, 1);
}
