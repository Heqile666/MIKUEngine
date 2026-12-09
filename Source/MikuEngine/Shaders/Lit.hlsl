#include "MeshSurface.hlsli"
#include "MeshLighting.hlsli"

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 color = SampleSurface(input);
    float3 normal = normalize(input.normal);
    float3 lighting = 0.65;
    for (uint index = 0; index < draw.lightCount; ++index)
    {
        StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[draw.lightsBufferIndex];
        SceneLight light = lights[index];
        float3 towardLight;
        float attenuation;
        EvaluateLight(light, input.worldPosition, towardLight, attenuation);
        float diffuse = saturate(dot(normal, normalize(towardLight)));
        diffuse *= SampleSceneShadow(input.worldPosition, normal, index);
        lighting += 0.35 * diffuse * light.intensity * light.diffuseScale * light.color * attenuation;
    }
    return SurfaceOutput(ApplySphereMap(color.rgb * lighting, input.viewNormal), color.a);
}
