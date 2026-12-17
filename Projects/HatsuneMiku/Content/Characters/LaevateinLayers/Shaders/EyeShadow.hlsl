// @domain Surface
Texture2D Mask; // @group("Textures")
float3 ShadowTint = float3(0.1, 0.09, 0.08); // @color @label("Shadow tint")
float Strength = 1.0; // @range(0, 1)

// The two eye surfaces select different stencil classes and multiply the lit color.
float4 PSMain(VertexOutput input) : SV_Target0
{
    float coverage = Mask.SampleBias(linearMipPointWrap, input.uv, -1.0).r * saturate(Strength);
    return float4(lerp(1.0.xxx, ShadowTint, coverage), coverage);
}
