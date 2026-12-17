// @domain Surface
Texture2D BubbleAtlas; // @group("Bubbles")
Texture2D SoftNoise;
float BubbleIntensity = 1.3; // @range(0, 5)
// @vertexAttribute("PARTICLE_COLOR")
float4 ParticleColor = float4(1, 1, 1, 1);

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Soft = SoftNoise.Sample(linearWrap, Input.uv).r;
    float3 Bubble = BubbleAtlas.Sample(linearClamp, Input.uv).rgb;
    float3 Light = Bubble * Input.ParticleColor.rgb * (0.7 + 0.6 * Soft);
    return SurfaceOutput(Light * BubbleIntensity, saturate(Input.ParticleColor.a));
}
