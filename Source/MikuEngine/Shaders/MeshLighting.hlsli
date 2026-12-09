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
