// @domain Surface
Texture2D BaseColorMap; // @group("Stone") @default(baseColor)
Texture2D NormalMap; // @default(normal)
Texture2D CloudNoise; // @default(black)
Texture2D DitherNoise; // @group("Waterline") @default(gray)
float ShoreHeight = 0; // @label("Waterline height (m)")
float HeightScale = 0.25612863; // @label("Height scale (1/m)")
float2 FadeRange = float2(-0.032799, 0.1); // @label("Normalized fade interval")
float Coverage = 0.8; // @range(0, 1)
TextureCube ReflectionCube;
float CloudTiling = 0.488; // @group("Cloud pattern") @range(0, 4)
float2 CloudOffset = float2(-0.0368, 0.7328);
float CloudFadeHeight = 1.2; // @range(0.001, 10) @label("Cloud fade height (m)")
float3 StoneTint = float3(0.75765, 0.775201, 0.989583); // @color
float3 CloudTint = float3(0.12, 0.141003, 0.3); // @color
float3 EdgeTint = float3(0.725, 0.7975, 1.45); // @color
float3 ReflectionAnchor = float3(0, 0, 0); // @group("Reflection") @label("Local focus (m)")
float ReflectionRotation = 6.812657; // @label("Rotation (rad)")
float ReflectionAmount = 0.2; // @range(0, 1)
float FogHeight = 0; // @label("Fog base (m)")

#include "../../Common/Surface/SurfaceView.hlsli"
#include "../../Common/Surface/MaterialSampling.hlsli"
#include "HeightFog.hlsli"
#include "../Portrait/PortraitDither.hlsli"

// The depth pass masks the stone before the equal-depth color pass.
// Both stages need identical coverage so the water shows through the gaps.
float GetMaterialCoverage(VertexOutput Input)
{
    float Height = saturate((Input.worldPosition.y - ShoreHeight) * HeightScale);
    float Alpha = Coverage * smoothstep(FadeRange.x, FadeRange.y, Height);
    return PortraitDitherCoverage(Input, Alpha);
}

// This material contributes emissive color only. The two gradient terms use
// the unnormalized normal, whereas the cube reflection uses the unit normal.
float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Bias = MaterialMipBias();
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float2 XY = NormalMap.SampleBias(anisotropicWrap, Input.uv, Bias).rg * 2 - 1;
    float3 Local = lerp(float3(0, 0, 1), float3(XY, sqrt(saturate(1 - dot(XY, XY)))), 0.9);
    float3 T = Input.tangent.xyz;
    float3 B = cross(Input.normal, T) * Input.tangent.w;
    float3 N = mul(Local, float3x3(T, B, Input.normal));
    float2 UV = CloudTiling * Input.uv + CloudOffset + 0.2 * Local.xy;
    UV -= 0.325 * float2(dot(T, V), dot(B, V));
    float Cloud = CloudNoise.SampleBias(anisotropicWrap, UV, Bias).r;
    float Facing = max(0.0001, abs(1 - max(0, dot(N, V))));
    float Facing3 = Facing * Facing * Facing;
    float Rim = smoothstep(0.05, 1, Facing3);
    float Noise = saturate(lerp(1.1 * Cloud - 0.1, Cloud, Rim));
    float Height = Input.worldPosition.y - ShoreHeight;
    float3 Base = BaseColorMap.SampleBias(anisotropicWrap, Input.uv, Bias).rgb;
    float Threshold = smoothstep(0.537597, 0.955207, Base.r);
    float3 Color = 4 * StoneTint * lerp(Threshold.xxx, Base, 0.572);
    Color += lerp(CloudTint, EdgeTint, Rim) * Noise * 1.8 * smoothstep(0, max(CloudFadeHeight, 1e-5), Height);

    float3 Center = mul(GetDrawTransform(Input).localToWorld, float4(ReflectionAnchor, 1)).xyz;
    float3 Ray = lerp(V, normalize(Center - Input.worldPosition), 0.95);
    float3 R = GetEnvironmentReflection(Ray, normalize(N));
    float Sn, Cs;
    sincos(ReflectionRotation, Sn, Cs);
    R.xy = float2(Cs * R.x - Sn * R.y, Cs * R.y + Sn * R.x);
    float3 Environment = ReflectionCube.SampleLevel(anisotropicClamp, normalize(R), 3).rgb;
    float Luma = saturate(7 * dot(Environment, float3(0.3, 0.59, 0.11)) - 3);
    float Specular = 0.96 * Facing3 * Facing + 0.04;
    float3 Reflection = float3(0.142225, 0.151648, 0.255208) * (10 * Specular * Specular);
    Reflection += float3(0.5, 0.557582, 1) * (Luma * ReflectionAmount * (0.98 * Facing3 + 0.02));
    Color += Reflection * smoothstep(-0.069601, 0.05, saturate(Height * HeightScale));
    float4 Fog = StageOpaqueFog(Input.worldPosition, FogHeight);
    return SurfaceOutput(max(Color * 0.2, 0) * Fog.a + Fog.rgb, 1);
}
