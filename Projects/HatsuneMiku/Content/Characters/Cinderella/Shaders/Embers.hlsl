// @domain Surface
Texture2D EmissionMap; // @group("Embers")
Texture2D GlowNoise; // @default(gray)
float3 EmberTint = float3(1, 0.25, 0.03); // @color
float GlowStrength = 0.27; // @range(0, 3)
float NoiseStrength = 0.08; // @range(0, 1)
// @vertexAttribute("PARTICLE_COLOR")
float4 ParticleColor = float4(1, 1, 1, 1);

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float3 Emission = EmissionMap.Sample(linearClamp, Input.uv).rgb;
    float Noise = GlowNoise.Sample(linearWrap, Input.uv * 2).g;
    float Opacity = saturate(Input.ParticleColor.a + (Noise - 0.5) * NoiseStrength);
    return SurfaceOutput(Emission * Input.ParticleColor.rgb * EmberTint * GlowStrength, Opacity);
}
