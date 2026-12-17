// @domain Surface
Texture2D Distortion; // @group("Heat haze")
Texture2D FlameMap;
float DistortionScale = 0.015; // @range(0, 0.15)
float NormalStrength = 0.12; // @range(0, 1)
float2 NoiseVelocity = float2(0, 0.5);
float PhaseSeconds = 0;
float3 EffectOrigin = float3(0, 0, 0); // @label("Local origin (m)")
float FadeDistance = 50; // @range(0.01, 100)
float IntersectionFade = 0.5; // @label("Soft intersection (m)") @range(0.01, 2)
float RefractionScale = 0.00023; // @label("Refraction per output pixel")

// @vertexAttribute("PARTICLE_DYNAMIC_PARAM")
float4 ParticleWarp = float4(1, 1, 1, 0);

#include "../../../Shaders/Common/Surface/SurfaceView.hlsli"
#include "../../../Shaders/Common/Surface/MaterialSampling.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    ViewUniforms View = GetViewUniforms();
    float Bias = MaterialMipBias();
    float Clock = frac((View.worldTimeSeconds + PhaseSeconds) / 120);
    float2 Flow = frac(Clock * round(120 * Input.ParticleWarp.y * NoiseVelocity));
    float2 XY = Distortion.SampleBias(anisotropicWrap, Input.uv * Input.ParticleWarp.z * 2 + Flow, Bias).rg * 2 - 1;
    float Z = sqrt(saturate(1 - dot(XY, XY)));
    float3 N = normalize(Input.normal);
    float3 T = normalize(Input.tangent.xyz);
    float3 B = cross(N, T) * Input.tangent.w;
    float3 Warp = normalize(N * Z + (XY.x * T + XY.y * B) * NormalStrength);

    float Mask = FlameMap.SampleBias(anisotropicClamp, Input.uv, Bias).r;
    float2 Edges = abs(sin(Input.uv * 3.14159265));
    float3 Origin = mul(GetDrawTransform(Input).localToWorld, float4(EffectOrigin, 1)).xyz;
    float Distance = length(Origin - View.cameraPosition.xyz);
    float Fade = saturate(1 - Distance / max(0.001, FadeDistance));
    float SurfaceZ = -mul(View.worldToView, float4(Input.worldPosition, 1)).z;
    if (scenePass.sceneDepthTextureIndex != 0xffffffffu)
    {
        Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
        float BackgroundZ = SurfaceViewDepth(Depth.Load(int3(Input.position.xy, 0)));
        Fade *= saturate((BackgroundZ - SurfaceZ) / max(0.001, IntersectionFade));
    }
    float2 Offset = mul((float3x3)View.worldToView, bFrontFace ? Warp : -Warp).xy;
    Offset *= DistortionScale * Input.ParticleWarp.x * Fade * Mask * Edges.x * Edges.y;
    if (all(abs(Offset) < View.viewportSize.zw)) { discard; }

    float2 Projection = float2(View.viewToClip[0][0], -View.viewToClip[1][1]);
    Offset *= RefractionScale * View.displaySize.xy * Projection;
    float Coverage = 1;
    if (scenePass.sceneDepthTextureIndex != 0xffffffffu)
    {
        Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
        float DeviceZ = Depth.SampleLevel(pointClamp, Input.position.xy * View.viewportSize.zw + Offset, 0);
        Coverage = saturate(100 * (SurfaceViewDepth(DeviceZ) - SurfaceZ));
    }
    return DistortionVector(Input, Offset, Coverage);
}
