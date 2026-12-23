#ifndef MIKU_DISK_SHADOW
#define MIKU_DISK_SHADOW

// Contact-hardening shadows from an orthographic disk light. Keep the
// pattern in light space so it doesn't swim with the camera or TAA jitter.
float2 DiskTap(uint Index, float InverseCount)
{
    float2 Direction;
    sincos(float(Index) * 2.39996323, Direction.y, Direction.x);
    return Direction * sqrt((float(Index) + 0.5) * InverseCount);
}

float DiskRegionVisibility(float3 Receiver, SceneShadowRegion Region, float Bias, float AngularSine)
{
    float4 P = mul(Region.projection, float4(Receiver, 1));
    if (P.w <= 0 || P.z < 0 || P.z > P.w || any(abs(P.xy) > P.w)) { return 1; }
    float4 Rect = Region.rect;
    float2 Pixel = Rect.xy + (0.5 + P.xy / P.w * float2(0.5, -0.5)) * Rect.zw;
    float Z = max(1e-6, P.z / P.w + Bias);
    float2 Lo = Rect.xy + 0.501;
    float2 Hi = Rect.xy + Rect.zw - 0.501;
    Texture2D<float> Atlas = ResourceDescriptorHeap[scenePass.shadowTextureIndex];
    uint W, H;
    Atlas.GetDimensions(W, H);
    float2 Texel = rcp(float2(W, H));

    // Reversed Z. Convert depth separation to metres before projecting the
    // source angle onto each axis, including non-square tiles.
    float2 Density = 0.5 * Rect.zw * float2(length(Region.projection[0].xyz), length(Region.projection[1].xyz));
    float InvDepth = max(1e-7, length(Region.projection[2].xyz));
    float Sine = clamp(AngularSine, 0, 0.999);
    float2 Spread = Density * (Sine * rsqrt(1 - Sine * Sine) / InvDepth);
    float2 Search = clamp(Spread * saturate(1 - Z), 1.5, 0.04 * Rect.zw);
    float Distance = 0;
    float Weight = 0;
    // Center and short-range probes catch thin heels even when the
    // conservative search disk covers the full height of the character.
    [unroll] for (uint I = 0; I < 17; ++I)
    {
        float2 Tap = I == 0 ? 0 : DiskTap(I - 1, 1.0 / 16);
        float2 Offset = Tap * (I < 5 ? 3.0 : Search * length(Tap));
        float D = Atlas.Load(int3(int2(clamp(Pixel + Offset, Lo, Hi)), 0)) - Z;
        float2 Radius = max(1.5, D * Spread);
        float2 R = Offset / Radius;
        float Contribution = D > 0 ? saturate(1.5 - dot(R,R)) : 0;
        Distance += D * Contribution;
        Weight += Contribution;
    }
    if (Weight <= 0) { return 1; }
    float2 Penumbra = clamp(Spread * (Distance / Weight), 1.25, Search);
    float Sum = 0;
    [unroll] for (uint J = 0; J < 32; ++J)
    {
        float2 UV = clamp(Pixel + DiskTap(J, 1.0 / 32) * Penumbra, Lo, Hi) * Texel;
        Sum += Atlas.SampleCmpLevelZero(shadowGreaterClamp, UV, Z);
    }
    return Sum * (1.0 / 32);
}

float DiskShadowVisibility(SceneLight Light, float3 Position, float3 N, float AngularSine)
{
    if (Light.shadowStrength <= 0 || scenePass.shadowTextureIndex == 0xffffffffu ||
        draw.directionalShadowMask == 0) { return 1; }
    float Visibility = 1;
    [loop] for (uint I = 0; I <= Light.shadowRegionCount; ++I)
    {
        SceneShadowRegion Region = GetSceneShadowRegion(Light, I);
        if ((draw.directionalShadowMask & Region.mask) == 0) { continue; }
        Visibility = min(Visibility, DiskRegionVisibility(Position + N * Light.shadowBias.y,
                         Region, Light.shadowBias.z, AngularSine));
    }
    return lerp(1, Visibility, Light.shadowStrength);
}
#endif
