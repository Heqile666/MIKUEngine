// Both character materials evaluate the same scene lights and view-space sphere projection.
float3 AccumulateLight(VertexOutput input, float3 normal, uint index, out float nDotL)
{
    StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[scenePass.lightsBufferIndex];
    SceneLight light = lights[index];
    float3 direction;
    float attenuation;
    EvaluateLight(light, input.worldPosition, direction, attenuation);
    nDotL = dot(normal, normalize(direction));
    float visibility = SampleSceneShadow(input.worldPosition, normal, index);
    return light.color * (light.intensity * light.diffuseScale * visibility * attenuation);
}

float4 ShadeCharacter(VertexOutput input, float3 illumination)
{
    float4 surface = SampleSurface(input, BaseColorMap);
    float3 color = surface.rgb * max(illumination, 0.0);
    if (SphereMode > 0.0)
    {
        float2 uv = 0.5 + normalize(input.viewNormal).xy * float2(0.5, -0.5);
        float3 reflection = SphereMap.Sample(linearClamp, uv).rgb;
        color = SphereMode == 2.0 ? color + reflection : color * reflection;
    }
    return SurfaceOutput(color, surface.a);
}
