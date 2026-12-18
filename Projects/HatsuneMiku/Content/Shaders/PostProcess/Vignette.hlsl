// @domain PostProcess
float Radius = 0.5; // @range(0, 1)
float Strength = 0.4; // @range(0, 1)

float4 PSMain(VertexOutput input) : SV_Target
{
    Texture2D<float4> scene = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
    float4 color = scene.Load(int3(input.position.xy, 0));
    float2 position = input.uv * 2 - 1;
    float fade = smoothstep(Radius, 1.414214, length(position));
    return float4(color.rgb * (1 - Strength * fade), color.a);
}
