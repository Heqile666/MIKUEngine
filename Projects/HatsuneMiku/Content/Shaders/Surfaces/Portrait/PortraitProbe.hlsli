#ifndef PORTRAIT_REFLECTION_INCLUDED
#define PORTRAIT_REFLECTION_INCLUDED
#include "../../Common/Surface/SphereProbe.hlsli"
#include "../NightStage/HeightFog.hlsli"

float3 EvaluatePortraitProbe(VertexOutput Input, float3 N, float3 BaseColor, float Roughness,
                             float Metallic, float3 Tangent, float Anisotropy, float Occlusion)
{
    // These lit surface profiles receive screen-space occlusion. The
    // independent outline and transmission draws do not evaluate a probe.
    if (scenePass.sceneShadingMaskTextureIndex != 0xffffffffu)
    {
        Texture2D<float2> Mask = ResourceDescriptorHeap[scenePass.sceneShadingMaskTextureIndex];
        Occlusion *= Mask.Load(int3(Input.position.xy, 0)).g;
    }
    return EvaluateSphereProbe(Input, N, lerp(0.04, BaseColor, Metallic), Roughness,
                               Tangent, Anisotropy, Occlusion);
}

float3 EvaluatePortraitProbe(VertexOutput Input, float3 N, float3 BaseColor, float Roughness, float Metallic)
{
    return EvaluatePortraitProbe(Input, N, BaseColor, Roughness, Metallic, 0, 0, 1);
}

float3 ApplySurfaceFog(VertexOutput Input, float3 Color)
{
    float4 Fog = StageOpaqueFog(Input.worldPosition, FogHeight);
    // Fog in-scattering belongs to the composed surface only once.
    return Color * Fog.a + (scenePass.surfaceLayerPass == SurfaceLayerBase ? 0 : Fog.rgb);
}
#endif
