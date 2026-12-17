// Horizon visibility in view space (+Z forward). All twelve samples use
// mip zero of the half-resolution reversed-Z pyramid.
float PortraitAOHit(Texture2D<float> Depth, float2 NDC, float3 Center, float3 ScaledNormal,
                    float2 Focal, float2 Size, float2 InvTextureSize, ViewUniforms View)
{
    // Clamp the 2x2 footprint as a unit. The final pair overlaps for odd sizes.
    float2 Block = 2 * floor((NDC * float2(0.25, -0.25) + 0.25) * Size);
    float2 Footprint = clamp(Block, 0, max(Size - 2, 0)) + 1;
    float4 Z = Depth.GatherRed(pointClamp, Footprint * InvTextureSize);
    float Device = min(min(Z.x, Z.y), min(Z.z, Z.w));
    if (Device <= 0) { return 0; }

    if (View.viewToClip[3][2] == 0)
    {
        float4 ViewPoint = mul(View.clipToView, float4(NDC, Device, 1));
        float Distance = -ViewPoint.z / ViewPoint.w;
        float3 Delta = float3((NDC * Distance - Center.xy) / Focal, Distance - Center.z);
        return saturate(dot(Delta, ScaledNormal) / max(dot(Delta, Delta), 1e-12));
    }

    // The original pyramid stores near / distance rounded down to R16F.
    // Convert finite reversed Z before rounding to preserve the same interval.
    float Bias = View.viewToClip[2][2];
    float ReversedZ = (Device + Bias) / (1 + Bias);
    uint Packed = f32tof16(ReversedZ);
    Packed -= uint(f16tof32(Packed) > ReversedZ);
    float Distance = rcp(f16tof32(Packed) / (View.depthReconstruction.z * 100) + 1e-8);
    float3 Delta = float3((NDC * Distance - Center.xy) / Focal, Distance - Center.z);
    return saturate(dot(Delta, ScaledNormal) / max(dot(Delta, Delta), 1e-12));
}

float3 PortraitAOPosition(float2 Pixel, float Z, float2 Scale, float2 Offset, ViewUniforms View)
{
    float W = (Z * View.depthReconstruction.x + View.depthReconstruction.y) * 0.01;
    return float3(Pixel * Scale + Offset, 1) / max(W, 1e-7);
}

float PortraitAmbientVisibility(Texture2D<float> Depth, float2 UV, float Z, ViewUniforms View)
{
    if (ContactStrength <= 0) { return 1; }
    // Keep the original centimeter arithmetic for the perspective kernel.
    // Orthographic views use inverse projection and distances in meters.
    bool Perspective = View.viewToClip[3][2] != 0;
    float Distance = Perspective ? rcp((Z * View.depthReconstruction.x + View.depthReconstruction.y) * 0.01 + 1e-8)
                                 : -ContactPosition(UV, Z).z;
    float Fade = saturate(Distance * (Perspective ? 0.0002 : 0.02) - 0.6);
    if (Fade >= 1) { return 1; }

    // Choose the shallower derivative in each direction to avoid normals
    // that span a discontinuity between the character and the background.
    uint Width, Height;
    Depth.GetDimensions(Width, Height);
    float2 InvTextureSize = rcp(float2(Width, Height));
    float2 Texel = floor(UV * View.viewportSize.xy) + 0.5;
    float2 DepthUV = Texel * InvTextureSize;
    float2 Dx = float2(InvTextureSize.x, 0);
    float2 Dy = float2(0, InvTextureSize.y);
    float2 Back = Z - float2(Depth.SampleLevel(pointClamp, DepthUV - Dx, 0), Depth.SampleLevel(pointClamp, DepthUV - Dy, 0));
    float2 Next = float2(Depth.SampleLevel(pointClamp, DepthUV + Dx, 0), Depth.SampleLevel(pointClamp, DepthUV + Dy, 0)) - Z;
    float2 Slope = float2(abs(Back.x) < abs(Next.x) ? Back.x : Next.x, abs(Back.y) < abs(Next.y) ? Back.y : Next.y);
    // Form pixel-to-view rays before the cross product, keeping the projection jitter.
    float2 InvFocal = float2(View.clipToView[0][0], View.clipToView[1][1]);
    float2 Scale = float2(2, -2) * View.viewportSize.zw * InvFocal;
    float2 Offset = float2(View.clipToView[0][3], View.clipToView[1][3]) + float2(-1, 1) * InvFocal;
    float3 Position = PortraitAOPosition(Texel, Z, Scale, Offset, View);
    float3 X = PortraitAOPosition(Texel + float2(1, 0), Z + Slope.x, Scale, Offset, View) - Position;
    float3 Y = PortraitAOPosition(Texel + float2(0, 1), Z + Slope.y, Scale, Offset, View) - Position;
    if (!Perspective)
    {
        Position = ContactPosition(UV, Z);
        X = ContactPosition(UV + float2(View.viewportSize.z, 0), Z + Slope.x) - Position;
        Y = ContactPosition(UV + float2(0, View.viewportSize.w), Z + Slope.y) - Position;
        X.z = -X.z;
        Y.z = -Y.z;
    }
    float3 N = normalize(cross(X, Y));

    uint NoiseWidth, NoiseHeight;
    HorizonNoise.GetDimensions(NoiseWidth, NoiseHeight);
    float2 NoiseUV = Texel / float2(NoiseWidth, NoiseHeight) + NoiseOffset * (View.sampleIndex & 7u);
    float2 Rotation = (HorizonNoise.SampleLevel(pointWrap, NoiseUV, 0).rg * 2 - 1) * (ContactRadius * Distance);
    float2 Focal = float2(View.viewToClip[0][0], View.viewToClip[1][1]);
    float2 NDC = UV * float2(2, -2) + float2(-1, 1);
    float3 Center = float3(NDC, 1) * Distance + (0.003 * Distance) * N * float3(Focal, 1);
    float2 Origin = Center.xy / Center.z;
    float2 T = Rotation * Focal / Center.z;
    float2 B = float2(Rotation.y, -Rotation.x) * Focal / Center.z;
    float2 Directions[3] = { B * 0.43, T * 0.406 - B * 0.5698, -T * 0.58 - B * 0.814 };
    float3 ScaledNormal = N * (Distance * 0.08);
    float Sum = 0.0001;
    [unroll] for (uint I = 0; I < 6; ++I)
    {
        float2 D = Directions[I / 2] * ((I & 1) == 0 ? 1 : -1);
        float Inner = PortraitAOHit(Depth, Origin + D * 0.5, Center, ScaledNormal, Focal, View.viewportSize.xy, InvTextureSize, View);
        float Outer = PortraitAOHit(Depth, Origin + D, Center, ScaledNormal, Focal, View.viewportSize.xy, InvTextureSize, View);
        float V = 1 - max(Inner, Outer);
        Sum += V * V;
    }
    float Visibility = lerp(Sum / 6.0001, 1, Fade);
    return lerp(1, Visibility * Visibility, ContactStrength);
}
