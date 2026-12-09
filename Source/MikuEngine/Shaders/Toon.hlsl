#include "MeshSurface.hlsli"
#include "MeshLighting.hlsli"

float3 SampleToonRamp(float normalDotLight)
{
    if (draw.hasRampTexture)
    {
        Texture2D<float4> ramp = ResourceDescriptorHeap[draw.rampTextureIndex];
        return ramp.SampleLevel(linearClamp, float2(0.5, 0.5 - 0.5 * normalDotLight), 0).rgb;
    }
    float edge = max(fwidth(normalDotLight), 0.012);
    return lerp(float3(0.50, 0.54, 0.64), 1.0, smoothstep(0.08 - edge, 0.08 + edge, normalDotLight));
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 color = SampleSurface(input);
    float3 normal = normalize(input.normal);
    float3 shadow = SampleToonRamp(-1.0);
    float3 lighting = shadow;
    for (uint index = 0; index < draw.lightCount; ++index)
    {
        StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[draw.lightsBufferIndex];
        SceneLight light = lights[index];
        float3 towardLight;
        float attenuation;
        EvaluateLight(light, input.worldPosition, towardLight, attenuation);
        float visibility = SampleSceneShadow(input.worldPosition, normal, index);
        lighting += (SampleToonRamp(dot(normal, normalize(towardLight))) - shadow)
                    * light.color * light.intensity * light.diffuseScale * attenuation * visibility;
    }
    return SurfaceOutput(ApplySphereMap(color.rgb * max(lighting, 0.0), input.viewNormal), color.a);
}
