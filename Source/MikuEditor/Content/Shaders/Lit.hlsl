// @domain Surface
Texture2D SphereMap; // @srgb @label("Sphere map")
float SphereMode = 0; // @range(0, 2) @label("Sphere mode (off, multiply, add)")
float AmbientWeight = 0.65; // @range(0, 2) @label("Ambient weight")
float DiffuseWeight = 0.35; // @range(0, 2) @label("Diffuse weight")

#ifdef MIKU_SHADER_DESCRIPTOR
#define SphereMap GetSphereMap()
#define SphereMode GetSphereMode()
#define AmbientWeight GetAmbientWeight()
#define DiffuseWeight GetDiffuseWeight()
#endif

// PMX sphere maps use the view-space normal and image coordinates with Y down.
float3 ApplySphereMap(float3 color, float3 viewNormal)
{
    if (SphereMode == 0) { return color; }
    float2 uv = normalize(viewNormal).xy * float2(0.5, -0.5) + 0.5;
    float3 reflection = SphereMap.Sample(linearClamp, uv).rgb;
    return SphereMode == 2 ? color + reflection : color * reflection;
}

float4 PSMain(VertexOutput input) : SV_Target0
{
    float4 color = SampleSurface(input);
    float3 normal = normalize(input.normal);
    float3 lighting = AmbientWeight;
    for (uint index = 0; index < scenePass.lightCount; ++index)
    {
        StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[scenePass.lightsBufferIndex];
        SceneLight light = lights[index];
        float3 towardLight;
        float attenuation;
        EvaluateLight(light, input.worldPosition, towardLight, attenuation);
        float diffuse = saturate(dot(normal, normalize(towardLight)));
        diffuse *= SampleSceneShadow(input.worldPosition, normal, index);
        lighting += DiffuseWeight * diffuse * light.intensity * light.diffuseScale * light.color * attenuation;
    }
    return SurfaceOutput(ApplySphereMap(color.rgb * lighting, input.viewNormal), color.a);
}
