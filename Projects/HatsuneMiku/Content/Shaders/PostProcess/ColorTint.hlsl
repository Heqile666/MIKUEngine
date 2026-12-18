// @domain PostProcess
float3 Tint = float3(1, 1, 1); // @color
float Saturation = 1; // @range(0, 2)

float4 PSMain(VertexOutput input) : SV_Target
{
    Texture2D<float4> scene = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
    float4 color = scene.Load(int3(input.position.xy, 0));
    float luminance = dot(color.rgb, float3(0.2126, 0.7152, 0.0722));
    return float4(max(0, lerp(luminance.xxx, color.rgb, Saturation)) * Tint, color.a);
}
