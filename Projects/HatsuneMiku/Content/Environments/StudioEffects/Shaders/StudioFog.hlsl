// @domain Surface
Texture2D FogMap;
float3 FogTint = float3(0.8214345, 0.8214345, 0.8214345); // @color @label("Fog tint")
float FogOpacity = 1; // @range(0, 3) @label("Fog opacity")

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float4 VertexColor = Input.color;
    float Density = FogMap.SampleBias(linearMipPointWrap, Input.uv, -1).r;
    float Opacity = saturate(VertexColor.a * Density * FogOpacity);
    float3 Tint = clamp(VertexColor.rgb * FogTint, 0, 1000);
    return float4(Tint * Opacity, Opacity);
}
