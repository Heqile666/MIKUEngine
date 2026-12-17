// @domain Surface
Texture2D ToonRamp; // @srgb @label("Toon ramp")
float UseRamp = 0; // @range(0, 1) @label("Use ramp")
Texture2D SphereMap; // @srgb @label("Sphere map")
float SphereMode = 0; // @range(0, 2) @label("Sphere mode (off, multiply, add)")
float3 ToonShade = float3(0.50, 0.54, 0.64); // @group("Procedural ramp") @color @label("Shade color")
float ToonThreshold = 0.08; // @range(-1, 1) @label("Threshold")
float ToonFeather = 0.012; // @range(0.001, 0.5) @label("Edge softness")

#ifdef MIKU_SHADER_DESCRIPTOR
#define ToonRamp GetToonRamp()
#define UseRamp GetUseRamp()
#define SphereMap GetSphereMap()
#define SphereMode GetSphereMode()
#define ToonShade GetToonShade()
#define ToonThreshold GetToonThreshold()
#define ToonFeather GetToonFeather()
#endif

// PMX sphere maps use the view-space normal and image coordinates with Y down.
float3 ApplySphereMap(float3 color, float3 viewNormal)
{
    if (SphereMode == 0) { return color; }
    float2 uv = normalize(viewNormal).xy * float2(0.5, -0.5) + 0.5;
    float3 reflection = SphereMap.Sample(linearClamp, uv).rgb;
    return SphereMode == 2 ? color + reflection : color * reflection;
}

float3 SampleToonRamp(float normalDotLight)
{
    if (UseRamp > 0.5)
    {
        return ToonRamp.SampleLevel(linearClamp, float2(0.5, 0.5 - 0.5 * normalDotLight), 0).rgb;
    }
    float edge = max(fwidth(normalDotLight), ToonFeather);
    return lerp(ToonShade, 1.0, smoothstep(ToonThreshold - edge, ToonThreshold + edge, normalDotLight));
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 color = SampleSurface(input);
    float3 normal = normalize(input.normal);
    float3 shadow = SampleToonRamp(-1.0);
    float3 lighting = shadow;
    for (uint index = 0; index < scenePass.lightCount; ++index)
    {
        StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[scenePass.lightsBufferIndex];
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
