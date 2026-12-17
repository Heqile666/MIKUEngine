// @domain Surface
Texture2D FlameAtlas; // @group("Flame particles")
Texture2D DetailAtlas;
Texture2D SmokeNoise;
float3 FlameTint = float3(1.75, 1.55, 1.4); // @color
float FlameOpacity = 0.85; // @range(0, 2)
float EdgeSoftness = 0.12; // @range(0, 1)
// @vertexAttribute("PARTICLE_COLOR")
float4 ParticleColor = float4(1, 1, 1, 1);
// @vertexAttribute("PARTICLE_DYNAMIC_PARAM0")
float4 FlameVariation = float4(0, 0, 1, 0);

float IntersectionFade = 0.08; // @range(0, 0.5) @label("Soft particle distance (m)")
float DetailStrength = 0.22; // @range(0, 1)
float3 CoreTint = float3(1, 0.36, 0.09); // @color
float CoreIntensity = 0.8; // @range(0, 4)
#include "../../../Shaders/Common/Surface/SurfaceView.hlsli"

// UV0 addresses the selected atlas cell. UV1 stays local to the billboard.
float4 PSMain(VertexOutput Input) : SV_Target0
{
    float4 Flame = FlameAtlas.Sample(linearClamp, Input.uv);
    float4 Detail = DetailAtlas.Sample(linearClamp, Input.uv);
    float Smoke = SmokeNoise.Sample(linearWrap, Input.uv1 + Input.FlameVariation.xx).r;
    float Edge = min(min(Input.uv1.x, Input.uv1.y), 1 - max(Input.uv1.x, Input.uv1.y));
    float2 Span = fwidth(Input.uv1);
    float Coverage = all(Span > 0) ? smoothstep(0, max(0.001, EdgeSoftness), Edge) : 1;
    float Gap;
    if (IntersectionFade > 0 && GetOpaqueSeparation(Input, GetSurfaceViewDirection(Input.worldPosition), Gap))
    {
        Coverage *= smoothstep(0, IntersectionFade, Gap);
    }
    float DetailWeight = DetailStrength * saturate(Input.FlameVariation.z);
    float Mask = lerp(Flame.a, Detail.a, DetailWeight);
    float Hot = smoothstep(0.16, 1, Mask + (Smoke - 0.5) * Input.FlameVariation.x);
    float3 Color = Flame.rgb * FlameTint * Input.ParticleColor.rgb + CoreTint * Hot * CoreIntensity;
    float Opacity = saturate(Mask * FlameOpacity * Input.ParticleColor.a);
    return SurfaceOutput(Color, Coverage * Opacity);
}
