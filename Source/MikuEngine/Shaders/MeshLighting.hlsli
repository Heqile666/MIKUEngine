void EvaluateLight(SceneLight light, float3 worldPosition, out float3 towardLight, out float attenuation)
{
    towardLight = light.direction;
    attenuation = 1.0;
    if (light.type != 0)
    {
        float3 offset = light.position - worldPosition;
        float distance = length(offset);
        towardLight = offset / max(distance, 0.0001);
        attenuation = saturate(1.0 - distance / max(light.range, 0.0001));
        attenuation *= attenuation;
        if (light.type == 2)
        {
            float cone = dot(-towardLight, light.direction);
            attenuation *= smoothstep(light.coneCosine, lerp(light.coneCosine, 1.0, 0.2), cone);
        }
    }
}
