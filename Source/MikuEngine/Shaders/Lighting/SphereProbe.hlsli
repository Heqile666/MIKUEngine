#ifndef MIKU_SPHERE_PROBE
#define MIKU_SPHERE_PROBE
#include "Lighting/SurfaceView.hlsli"

// The probe is a sphere in world space. The cubemap direction uses the
// environment coordinate frame, just like the diffuse irradiance basis.
float4 SampleSphereProbe(float3 Delta, float Dist2, float3 R, float Roughness)
{
    float Span = dot(R, Delta);
    float Hit = sqrt(max(0, Span * Span + ReflectionRadius * ReflectionRadius - Dist2)) - Span;
    float3 ProbeRay = Delta + R * Hit - ReflectionOffset;
    float3 Direction = mul((float3x3)GetViewUniforms().worldToReference, ProbeRay);
    float Mip = ReflectionMip + 1.2 * log2(max(0.001, Roughness));
#ifdef MIKU_DEFERRED_LIGHTING
    TextureCube<float4> ReflectionCube = ResourceDescriptorHeap[NonUniformResourceIndex(style.ReflectionCube)];
#endif
    float3 Environment = ReflectionCube.SampleLevel(linearClamp, Direction, Mip).rgb;
    float Influence = 1 - smoothstep(0.6, 1, sqrt(Dist2) / ReflectionRadius);
    return float4(Environment * ReflectionTint, Influence);
}

float3 EvaluateSphereProbe(VertexOutput Input, float3 N, float3 F0, float Roughness,
                           float3 Tangent, float Anisotropy, float Occlusion)
{
    float3 Delta = Input.worldPosition - ReflectionCenter;
    float Dist2 = dot(Delta, Delta);
    if (ReflectionRadius <= 0 || Dist2 >= ReflectionRadius * ReflectionRadius) { return 0; }

    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    if (abs(Anisotropy) > 0)
    {
        float3 Axis = Anisotropy >= 0 ? cross(N, Tangent) : Tangent;
        Axis *= rsqrt(max(dot(Axis, Axis), 1e-12));
        float3 Bent = cross(cross(Axis, V), Axis);
        N = lerp(N, Bent, abs(Anisotropy) * saturate(5 * Roughness));
        N *= rsqrt(max(dot(N, N), 1e-12));
    }
    float NoV = saturate(dot(N, V));
    float Alpha = Roughness * Roughness;
    float Fade = saturate(1 - Alpha);
    float3 R = lerp(N, reflect(-V, N), Fade * (Alpha + sqrt(Fade)));
    float4 Radiance = SampleSphereProbe(Delta, Dist2, R, Roughness);
    float AO = saturate(Occlusion);
    float SpecularAO = saturate(AO + pow(max(1e-8, AO + NoV), Alpha) - 1);
#ifdef MIKU_DEFERRED_LIGHTING
    Texture2D<float4> EnvironmentBRDF = ResourceDescriptorHeap[NonUniformResourceIndex(style.EnvironmentBRDF)];
#endif
    float2 BRDF = EnvironmentBRDF.SampleLevel(linearClamp, float2(NoV, Roughness), 0).rg;
    return max(0, Radiance.rgb * (Radiance.a * SpecularAO)
                * (BRDF.x * F0 + saturate(F0.g * 50) * BRDF.y));
}

#endif
