// @domain Surface
float3 EffectOrigin = float3(0, 0, 0); // @group("Scattering") @label("Emitter origin (m)")
float3 ParticleCenter = float3(0, 0, 0); // @label("Local particle center (m)")
float3 ScatterTint = float3(1, 1, 1); // @color
float ScatterStrength = 1; // @range(0, 2)
float Radius = 10; // @range(0.01, 50) @label("Falloff radius (m)")
float FalloffExponent = 20; // @range(1, 40)

// The back surface bounds the projection. Evaluate radiance at the opaque hit
// using that surface's normal and the particle's own transform and color.
#include "../../../Shaders/Common/Surface/SurfaceView.hlsli"

float4 PSMain(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    if (bFrontFace || scenePass.sceneDepthTextureIndex == 0xffffffffu ||
        scenePass.sceneNormalTextureIndex == 0xffffffffu) { discard; }
    ViewUniforms View = GetViewUniforms();
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    Texture2D<float4> Normals = ResourceDescriptorHeap[scenePass.sceneNormalTextureIndex];
    int3 Pixel = int3(Input.position.xy, 0);
    float Z = Depth.Load(Pixel);
    if (Z <= 0) { discard; }
    float3 ToEye = GetSurfaceViewDirection(Input.worldPosition);
    float SurfaceDepth = -mul(View.worldToView, float4(Input.worldPosition, 1)).z;
    float Gap = (SurfaceViewDepth(Z) - SurfaceDepth) / max(1e-5, dot(ToEye, View.worldToView[2].xyz));
    float3 Hit = Input.worldPosition - Gap * ToEye;
    float3 Normal = Normals.Load(Pixel).rgb * 2 - 1;
    float4x4 Model = GetDrawTransform(Input).localToWorld;
    float3 Center = mul(Model, float4(ParticleCenter, 1)).xyz;
    float3 Up = mul((float3x3)Model, float3(0, 1, 0));
    float Scale = max(length(Up), 1e-5);
    float3 Origin = mul(Model, float4(EffectOrigin, 1)).xyz;
    float Height = dot(Input.worldPosition - Origin, Up / Scale);
    float Range = max(1e-5, Radius * Scale);
    float Vertical = pow(saturate(1 - Height / Range), 15);
    float3 Delta = Center - Hit;
    float Distance = length(Delta);
    float Facing = saturate(dot(Delta / max(Distance, 1e-6), Normal));
    float Radial = saturate(1 - Distance / Range);
    float Attenuation = pow(Radial, FalloffExponent + 1) * Vertical * Facing;
    return SurfaceOutput(ScatterStrength * ScatterTint * Attenuation, 0);
}
