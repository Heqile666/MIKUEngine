// @domain Surface
Texture2D BaseColorMap; // @srgb
float AmbientWeight = 0.65; // @group("Shading") @range(0, 2) @label("Ambient weight")
float DiffuseWeight = 0.35; // @range(0, 2) @label("Diffuse weight")
Texture2D SphereMap; // @srgb @group("Reflection") @label("Sphere map")
float SphereMode = 0; // @range(0, 2) @label("Sphere mode (off, multiply, add)")

#include "Lighting.hlsli"

float4 PSMain(VertexOutput input) : SV_Target0
{
    float3 normal = normalize(input.normal);
    float3 illumination = AmbientWeight;
    for (uint i = 0; i < scenePass.lightCount; ++i)
    {
        float cosine;
        float3 radiance = AccumulateLight(input, normal, i, cosine);
        illumination += radiance * (DiffuseWeight * saturate(cosine));
    }
    return ShadeCharacter(input, illumination);
}
