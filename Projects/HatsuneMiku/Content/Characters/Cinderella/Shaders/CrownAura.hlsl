// @domain Surface
Texture2D RayMask; // @group("Crown rays")
Texture2D SpikeMask;
Texture2D FlameMask;
Texture2D SwirlNoise;
// COLOR1 is uniform across this emitter. Its alpha gates the entire layer.
float4 ParticleColor = float4(1, 1, 1, 1);
float3 RayTint = float3(1, 0.5, 0.17); // @color
float RayIntensity = 0.32; // @range(0, 4)

float4 PSMain(VertexOutput Input) : SV_Target0
{
    if (ParticleColor.a <= 0) { return 0; }
    float Rays = RayMask.Sample(linearClamp, Input.uv).r;
    float Spikes = SpikeMask.Sample(linearClamp, Input.uv).r;
    float Swirl = SwirlNoise.Sample(linearWrap, Input.uv1).r;
    float Fire = FlameMask.Sample(linearClamp, Input.uv).r;
    float Mask = saturate(0.35 * Spikes + Rays * Fire * (0.18 + Swirl * 0.22));
    return SurfaceOutput(ParticleColor.rgb * RayTint * RayIntensity, saturate(Mask * ParticleColor.a));
}
