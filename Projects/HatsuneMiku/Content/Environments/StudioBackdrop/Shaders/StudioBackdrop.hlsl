// @domain Surface
TextureCube BackdropMap;
float BackdropYaw = 294; // @range(0, 360) @label("Yaw (degrees)")
float BackdropIntensity = 0.8207547; // @range(0, 4) @label("Brightness")

#include "../../../Shaders/Common/Studio/StudioScene.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float3 Direction = GetStudioNormal(Input);
    float Yaw = BackdropYaw * 0.017453294;
    float Sine, Cosine;
    sincos(Yaw, Sine, Cosine);
    Direction.xz = mul(float2x2(Cosine, -Sine, Sine, Cosine), Direction.xz);
    return float4(BackdropMap.Sample(linearClamp, Direction).rgb * BackdropIntensity, 1);
}
