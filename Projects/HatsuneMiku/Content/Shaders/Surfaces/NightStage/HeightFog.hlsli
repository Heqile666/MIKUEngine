#ifndef MIKU_STAGE_HEIGHT_FOG
#define MIKU_STAGE_HEIGHT_FOG

// Closed-form integral of two height fog layers with a shared height falloff.
// Inverse distances are expressed per metre. The second layer only absorbs.
float4 StageHeightFogRay(float3 Ray, float BaseHeight, float Strength)
{
    float3 Camera = GetViewUniforms().cameraPosition.xyz;
    float Height = max(-127.0, Ray.y * 0.02);
    float Integral = abs(Height) > 0.01 ? (1 - exp2(-Height)) / Height : 0.69314718 - 0.24022651 * Height;
    float OpticalLength = length(Ray) * exp2(-max(-127.0, (Camera.y - BaseHeight) * 0.02)) * Integral;
    float2 Transmission = lerp(1, exp2(-float2(0.08, 0.01) * OpticalLength), Strength);
    float3 Scatter = float3(0.004319, 0.006916, 0.010417) * (1 - Transmission.x) * Transmission.y;
    return float4(Scatter, Transmission.x * Transmission.y);
}

float4 StageHeightFog(float3 WorldPosition, float BaseHeight, float Strength)
{
    return StageHeightFogRay(WorldPosition - GetViewUniforms().cameraPosition.xyz, BaseHeight, Strength);
}

float4 StageOpaqueFog(float3 WorldPosition, float BaseHeight)
{
    if (GetViewUniforms().hasScreenFog) { return float4(0, 0, 0, 1); }
    return StageHeightFog(WorldPosition, BaseHeight, 1);
}

#endif
