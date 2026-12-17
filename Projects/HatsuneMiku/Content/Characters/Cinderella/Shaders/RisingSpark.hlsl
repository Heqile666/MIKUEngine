// @domain Surface
// @instanceData
float4 ParticleState = float4(0, 0, 1, 0);
// @instanceData
float4 ParticleTint = float4(1, 1, 1, 1);

Texture2D EmissionMap; // @group("Sparks")
float IntersectionFade = 0.5; // @label("Soft intersection (m)") @range(0, 1)
float NearFade = 0.32; // @label("Distance fade (m)") @range(0, 1)

#include "../../../Shaders/Common/Surface/SurfaceView.hlsli"
#include "../../../Shaders/Common/Surface/MaterialSampling.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Intensity = EmissionMap.SampleLevel(anisotropicWrap, Input.uv, MaterialMipBias() - 1).b;
    float3 View = GetSurfaceViewDirection(Input.worldPosition);
    float3 Forward = GetViewUniforms().worldToView[2].xyz;
    float ViewZ = abs(dot(GetViewUniforms().cameraPosition.xyz - Input.worldPosition, Forward));
    float Alpha = Intensity * ParticleTint.a;
    Alpha *= (1 - saturate((1 - ViewZ / max(1e-5, NearFade)) / 0.9));
    float Gap;
    if (IntersectionFade > 0 && GetOpaqueSeparation(Input, View, Gap))
    {
        Alpha *= saturate(Gap * dot(View, Forward) / IntersectionFade);
    }
    return SurfaceOutput(min(10000, min(60000, Intensity) * ParticleTint.rgb), saturate(Alpha));
}
