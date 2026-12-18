// @domain PostProcess
float Threshold = 0.65; // @range(0, 4)
float Gain = 1; // @range(0, 5)

float4 PSMain(VertexOutput input) : SV_Target
{
    Texture2D<float4> scene = ResourceDescriptorHeap[scenePass.sceneColorTextureIndex];
    float4 color = scene.Load(int3(input.position.xy, 0));
    float luminance = dot(color.rgb, float3(0.2126, 0.7152, 0.0722));
    float excess = saturate((luminance - Threshold) / max(luminance, 1e-5));
    return float4(color.rgb * (1 + excess * Gain), color.a);
}
