void EvaluateLight(SceneLight light, float3 worldPosition, out float3 towardLight, out float attenuation)
{
    towardLight = light.direction;
    attenuation = 1.0;
    if (light.type != 0)
    {
        float3 offset = light.position - worldPosition;
        float distance = length(offset);
        towardLight = offset / max(distance, 0.0001);
        float normalizedDistanceSquared = dot(offset, offset) / max(light.range * light.range, 0.0001);
        attenuation = pow(saturate(1.0 - normalizedDistanceSquared), light.falloffExponent);
        if (light.inverseSquaredFalloff)
        {
            float window = saturate(1.0 - normalizedDistanceSquared * normalizedDistanceSquared);
            attenuation = window * window / (1.0 + distance * distance);
        }
        if (light.type == 2)
        {
            float cone = dot(-towardLight, light.direction);
            float angle = saturate((cone - light.coneCosine) / max(light.innerConeCosine - light.coneCosine, 0.0001));
            attenuation *= angle * angle;
        }
    }
}

float3 EvaluateDefaultLighting(float3 worldPosition, float3 normal)
{
    float3 lighting = 0.65;
    for (uint index = 0; index < scenePass.lightCount; ++index)
    {
        StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[scenePass.lightsBufferIndex];
        SceneLight light = lights[index];
        float3 towardLight;
        float attenuation;
        EvaluateLight(light, worldPosition, towardLight, attenuation);
        float diffuse = saturate(dot(normal, normalize(towardLight)));
        diffuse *= SampleSceneShadow(worldPosition, normal, index);
        lighting += 0.35 * diffuse * light.intensity * light.diffuseScale * light.color * attenuation;
    }
    return lighting;
}
