// @domain Surface
Texture2D LayerMap; // @group("Eye overlay") @default(baseColor)
float3 LayerTint = float3(1, 1, 1); // @color
float LayerOpacity = 0.5; // @range(0, 1)
float ReflectionOffset = 0; // @range(0, 2)

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float2 Offset = normalize(Input.viewNormal).xy * 0.08 * ReflectionOffset;
    float4 Layer = LayerMap.SampleBias(linearClamp, Input.uv + Offset, -0.6);
    float3 Color = Layer.rgb * LayerTint * draw.baseColorFactor.rgb;
    return SurfaceOutput(Color, saturate(Layer.a * LayerOpacity));
}
