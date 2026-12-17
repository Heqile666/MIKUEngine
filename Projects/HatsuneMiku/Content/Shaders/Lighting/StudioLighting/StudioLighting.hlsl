// @domain ScreenPass
// @pass SceneLighting
// @lightParameters Shaders/Common/Studio/LightParameters.hlsli
Texture2D VisibilityLUT; // @label("Occlusion lookup")

#include "../../Common/Studio/StudioScene.hlsli"

// A sphere clipped against the tangent plane contributes an occlusion cone.
// Store its log visibility as the four coefficients of first-order spherical harmonics.
float4 GetSphereLogVisibility(float3 Position, float3 Normal, float3 Center, float Radius)
{
    float3 ToCenter = Center - Position;
    float Distance = length(ToCenter);
    float Height = dot(ToCenter, Normal);
    if (Height + Radius <= 0 || (Distance < Radius + 1e-5 && Height <= 0)) { return 0; }

    float VisibleRadius = Radius;
    if (abs(Height) <= Radius)
    {
        float3 Projected = Center - Normal * Height;
        ToCenter = (Center + Normal * Radius + Projected) * 0.5 - Position;
        Distance = length(ToCenter);
        float Coverage = 1;
        if (Height <= 0)
        {
            float Intersection = sqrt(Radius * Radius - Height * Height);
            Coverage = min(1.0, (length(Position - Projected) - Intersection) / max(Intersection, 1e-6));
        }
        VisibleRadius = 0.5 * (Height + Radius) * Coverage;
    }

    float ConeCosine = sqrt(max(Distance * Distance - VisibleRadius * VisibleRadius, 0)) / max(Distance, 1e-6);
    float U = (ConeCosine * 255 + 0.5) / 256;
    float2 Coefficients = VisibilityLUT.SampleLevel(linearMipPointClamp, float2(U, 0.5), 0).ba;
    const float2 Scale = float2(17.4207, 9.55479);
    Coefficients = Coefficients * Scale - Scale;
    float3 Direction = normalize(ToCenter);
    return Coefficients.xyyy * float4(0.2820948, -0.4886025 * Direction.y, 0.4886025 * Direction.z, -0.4886025 * Direction.x);
}

// Approximate one capsule with overlapping spheres along its axis.
float4 GetCapsuleLogVisibility(float3 Position, float3 Normal, SceneOcclusionCapsule Capsule)
{
    float3 Start = mul(GetWorldToStudioMatrix(), float4(Capsule.start, 1)).xyz;
    float3 End = mul(GetWorldToStudioMatrix(), float4(Capsule.end, 1)).xyz;
    float Radius = Capsule.radius;
    float3 Axis = End - Start;
    float Length = length(Axis);
    if (Radius <= 0) { return 0; }
    float Extent = Length + 2 * Radius;
    float Distance = distance((Start + End) * 0.5, Position);
    float Range = Capsule.range * Extent;
    if (Distance > Range) { return 0; }
    float Fade = 1 - saturate((saturate(Distance / Range) - 0.3) * 1.4285715);
    if (Length < 1e-6) { return GetSphereLogVisibility(Position, Normal, Start, Radius) * Fade * Capsule.strength; }
    Axis /= Length;
    float Spacing = max(0.96 * Radius, Extent / 8.0);
    uint Count = min(uint(ceil(Extent / Spacing)), 8u);
    float3 Center = Start + Axis * (Spacing - Radius);
    float4 LogSH = 0;
    [loop] for (uint Sphere = 1; Sphere < Count; ++Sphere)
    {
        LogSH += GetSphereLogVisibility(Position, Normal, Center, Radius);
        Center += Axis * Spacing;
    }
    return LogSH * Fade * Capsule.strength;
}

[earlydepthstencil]
float4 PSMain(VertexOutput Input) : SV_Target0
{
    float2 UV = float2(Input.uv.x, 1 - Input.uv.y);
    float Depth = SampleStudioDepth(UV);
    float2 NDC = UV * 2 - 1;
    float4 Homogeneous = mul(GetStudioClipToWorld(), float4(NDC.x, -NDC.y, Depth, 1));
    float3 Position = Homogeneous.xyz / Homogeneous.w;
    float2 Encoded = SampleStudioNormal(UV);
    float3 Normal = DecodeOctahedralNormal(Encoded);

    // Products of independent visibility terms add in log space.
    float4 LogVisibility = 0;
    [loop] for (uint Index = 0; Index < GetOcclusionCapsuleCount(); ++Index)
    {
        LogVisibility += GetCapsuleLogVisibility(Position, Normal, GetOcclusionCapsule(Index));
    }
    return LogVisibility;
}
