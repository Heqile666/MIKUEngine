// @domain Surface
// @vertexModifier ModifySurfaceVertex
// @vertexAttribute("PARTICLE_COLOR")
float4 ParticleColor = float4(1, 1, 1, 1);
// @vertexAttribute("PARTICLE_DYNAMIC_PARAM0")
float4 ParticleParameters = float4(1, 1, 0, 0);
#include "SkyParticleParameters.hlsli" // @parameters
#include "SkyParticleShading.hlsli"

void ModifySurfaceVertex(inout VertexOutput Input)
{
    ApplyParticleFog(Input);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    return ShadeSkyParticle(Input, Input.uv, Input.ParticleColor, Input.ParticleParameters);
}
