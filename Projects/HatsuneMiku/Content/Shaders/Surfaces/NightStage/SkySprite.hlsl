// @domain Surface
// @vertexModifier ModifySurfaceVertex
// @instanceData
float4 ParticleTint = float4(1, 1, 1, 1);
// @instanceData
float FlipV = 0;
// @instanceData
float Dissolve = 1;
// @instanceData
float ReverseFan = 0;
float3 ParticleAnchor = float3(0, 0, 0); // @group("Coordinates") @label("Stage anchor (m)")
float3 ParticleOriginCM = float3(0, 0, 0); // @label("Particle coordinate at anchor (cm)")
#include "SkyParticleParameters.hlsli" // @parameters
#include "SkyParticleShading.hlsli"

void ModifySurfaceVertex(inout VertexOutput Input)
{
    ViewUniforms View = GetViewUniforms();
    if (View.shadowDepthPass) { return; }
    // The reverse fan changes the triangle diagonals as well as the silhouette.
    // A mesh without a second UV set inherits its first set during import.
    if (ReverseFan > 0.5)
    {
        DrawTransform Transform = GetDrawTransform(Input);
        Input.uv = Input.uv1;
        float4 Point = float4(Input.uv.x - 0.5, 0.5 - Input.uv.y, 0, 1);
        Input.position = mul(Transform.localToClip, Point);
        Input.worldPosition = mul(Transform.localToWorld, Point).xyz;
    }
    // Match the source vertex shader's FP32 world-space addition before
    // rebasing. Keep the origin fixed in stage space as the camera moves.
    precise float3 Local = (Input.worldPosition - ParticleAnchor) * 100;
    precise float3 Absolute = Local + ParticleOriginCM;
    precise float3 Relative = Absolute - ParticleOriginCM;
    precise float3 Correction = (Relative - Local) * 0.01;
    Input.worldPosition += Correction;
    Input.position = mul(View.worldToClip, float4(Input.worldPosition, 1));
    if (draw.isSky) { Input.position.z = 0; }
    ApplyParticleFog(Input);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float2 UV = float2(Input.uv.x, FlipV > 0.5 ? 1 - Input.uv.y : Input.uv.y);
    return ShadeSkyParticle(Input, UV, ParticleTint, float4(Dissolve, 1, 0, 0));
}
