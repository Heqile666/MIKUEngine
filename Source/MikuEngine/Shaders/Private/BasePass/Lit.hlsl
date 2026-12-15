#include "Public/MeshSurface.hlsli"
#include "Public/MeshLighting.hlsli"

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 color = SampleSurface(input);
    float3 normal = normalize(input.normal);
    float3 lighting = 0.65;
    for (uint index = 0; index < scenePass.lightCount; ++index)
    {
        StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[scenePass.lightsBufferIndex];
        SceneLight light = lights[index];
        float3 towardLight;
        float attenuation;
        EvaluateLight(light, input.worldPosition, towardLight, attenuation);
        float diffuse = saturate(dot(normal, normalize(towardLight)));
        diffuse *= SampleSceneShadow(input.worldPosition, normal, index);
        lighting += 0.35 * diffuse * light.intensity * light.diffuseScale * light.color * attenuation;
    }
    return SurfaceOutput(color.rgb * lighting, color.a);
}
