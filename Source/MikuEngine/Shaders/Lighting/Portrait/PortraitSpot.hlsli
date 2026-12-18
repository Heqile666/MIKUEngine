#ifndef PORTRAIT_SPOT_INCLUDED
#define PORTRAIT_SPOT_INCLUDED

// Sphere highlight direction refined on the arc between the centre of the
// emitter and the mirror ray. Store all projections in the same tangent frame.
void RefineSpotHalfVector(float3 Vt, inout float3 Lt, float VoL, float SinAlpha,
                          out float3 Ht, out float VoH)
{
    Ht = float3(0, 0, 1);
    VoH = 1;
    float NoL = Lt.z;
    float NoV = Vt.z;
    if (SinAlpha > 0)
    {
        float Co = sqrt(saturate(1 - SinAlpha * SinAlpha));
        float RoL = clamp(2 * NoL * NoV - VoL, -1, 1);
        if (RoL >= Co)
        {
            Lt = float3(-Vt.xy, NoV);
            Ht = float3(0, 0, 1);
            VoH = saturate(abs(NoV));
            return;
        }
        float Radial = SinAlpha * rsqrt(max(1 - RoL * RoL, 1e-8));
        float Hand = Vt.y * Lt.x - Lt.y * Vt.x < 0 ? -1 : 1;
        float Span = sqrt(saturate(1 - NoL * NoL - NoV * NoV - VoL * VoL + 2 * NoL * NoV * VoL));
        float4 Axis = Radial * (float4(-Vt.xy, NoV, 2 * NoV * NoV - 1) - RoL * float4(Lt, VoL));
        float4 Side = Radial * float4(Hand * float2(-NoL * Vt.y - Lt.y * NoV, Lt.x * NoV + Vt.x * NoL),
                                      Span, 2 * NoV * Span);
        float A = Co * NoL + NoV;
        float B = A + Axis.z;
        float C = Co * VoL + 1 + Axis.w;
        float X = Side.z * C;
        float Y = B * C;
        float Z = Side.w * B;
        float P = (Z * 0.25 - X * 0.5) * Y;
        float Q = (Z - 2 * X) * Z + X * X + (C * C * A - 0.5 * (1 + C + Co * VoL) * Y) * B;
        float Denom = P * P + Q * Q;
        float Step = Denom > 0 ? (2 * P / Denom) : 0;
        float4 Shifted = Co * float4(Lt, VoL) + (1 - Step * P) * Axis + (Step * Q) * Side;
        Lt = Shifted.xyz;
        VoL = clamp(Shifted.w, -1, 1);
    }
    float InvLength = rsqrt(max(2 * VoL + 2, 1e-8));
    Ht = (Lt + Vt) * InvLength;
    VoH = saturate((1 + VoL) * InvLength);
}

float SpotBroadening(float Alpha2, float Angle, float VoH)
{
    float Root = asfloat((asuint(Alpha2) >> 1u) + 532487669u);
    return Alpha2 + 0.25 * Angle * (3 * Root + Angle) / (VoH + 0.001);
}

float3 PortraitSpotSpecular(float3 V, float3 N, float3 T, float3 L,
                             float Roughness, float3 Specular, float Anisotropy,
                             float SinAlpha, float SinSoft, float CosLength, float NoL)
{
    float3 B = cross(N, T);
    B *= rsqrt(max(dot(B, B), 1e-8));
    float3 Vt = float3(dot(T, V), dot(B, V), dot(N, V));
    float3 Lt = float3(dot(T, L), dot(B, L), dot(N, L));
    float3 Ht;
    float VoH;
    RefineSpotHalfVector(Vt, Lt, dot(V, L), SinAlpha, Ht, VoH);
    float NoV = saturate(abs(Vt.z) + 1e-5);
    float Alpha = Roughness * Roughness;
    float Soft = SinSoft * SinSoft / (3.6 * VoH + 0.4);
    float LineAngle = CosLength < 1 ? sqrt((1.0001 - CosLength) / max(CosLength + 1, 1e-8)) : 0;
    float Weight = 1;
    float D;
    float Vis;
    if (abs(Anisotropy) > 0)
    {
        float2 Width = max(Alpha * float2(1 + Anisotropy, 1 - Anisotropy), 0.001);
        float2 Axes = sqrt(min(Width * Width + Soft, max(Width * Width, 1)));
        float2 Broad = Axes * Axes + (SinAlpha * 0.25 / (VoH + 0.001)) * (3 * Axes + SinAlpha);
        float Stretch = sqrt(max(Broad.x * Broad.y, 1e-16));
        float Area = Axes.x * Axes.y;
        Weight = Area / Stretch;
        float Uniform = Alpha * Alpha * Stretch / max(Width.x * Width.y, 1e-8);
        if (LineAngle > 0) { Weight *= sqrt(Uniform / max(SpotBroadening(Uniform, LineAngle, VoH), 1e-5)); }
        float3 Scaled = Ht * float3(Axes.yx, Area);
        float Ratio = Area / max(dot(Scaled, Scaled), 1e-16);
        D = Ratio * Ratio * Area / 3.14159265;
        float Lit = SinAlpha > 0 ? saturate(Lt.z) : NoL;
        float Lambda = length(float3(Axes * Lt.xy, Lit)) * NoV + length(float3(Axes * Vt.xy, NoV)) * Lit;
        Vis = 0.5 / max(Lambda, 1e-8);
    }
    else
    {
        float Alpha2 = saturate(Alpha * Alpha + Soft);
        float Spread = SpotBroadening(Alpha2, SinAlpha, VoH);
        Weight = Alpha2 / max(Spread, 1e-12);
        if (LineAngle > 0) { Weight *= sqrt(Spread / max(SpotBroadening(Spread, LineAngle, VoH), 1e-5)); }
        float NoH = saturate(Ht.z);
        float Denom = (Alpha2 - 1) * NoH * NoH + 1;
        D = Alpha2 / max(3.14159265 * Denom * Denom, 1e-15);
        float A = sqrt(Alpha2);
        Vis = 0.5 / max(lerp(NoV, 1, A) * NoL + lerp(NoL, 1, A) * NoV, 1e-8);
    }
    float M = 1 - VoH;
    float3 Fresnel = lerp(Specular, saturate(50 * Specular.g), M * M * M * M * M);
    return Weight * D * Vis * Fresnel;
}

// The face edge test projects a 1 mm offset along the live view-space normal.
// The custom stencil identifies the face even under another visible layer.
float PortraitFaceRimMask(VertexOutput Input, float3 N, float Width)
{
    if (scenePass.customStencilTextureIndex == 0xffffffffu || scenePass.sceneDepthTextureIndex == 0xffffffffu) { return 0; }
    ViewUniforms View = GetViewUniforms();
    float2 Pixel = floor(Input.position.xy);
    float2 UV = Pixel * View.viewportSize.zw;
    float2 Direction = mul((float3x3)View.worldToView, N).xy * float2(1, -1);
    float2 Extent = 0.5 * View.viewportSize.zw;
    float2 Delta = clamp(UV + Direction, Extent, 1 - Extent) - UV;
    float2 Projection = abs(float2(View.viewToClip[0][0], View.viewToClip[1][1]));
    float Z = SurfaceViewDepth(Input.position.z);
    float W = View.viewToClip[3][2] == 0 ? 1 : max(Z, 1e-5);
    float2 SampleUV = UV + Delta * Projection * (Width * 0.001 / W);
    int3 P = int3(clamp(SampleUV * View.viewportSize.xy, 0, View.viewportSize.xy - 1), 0);
    Texture2D<uint2> Stencil = ResourceDescriptorHeap[scenePass.customStencilTextureIndex];
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    bool OnFace = (Stencil.Load(P).y & 128u) != 0u;
    return !OnFace || SurfaceViewDepth(Depth.Load(P)) - Z >= 0.2 ? 1 : 0;
}

float3 EvaluatePortraitSpot(VertexOutput Input, SceneLight Light, float3 N, float3 V, float3 BaseColor,
                            float Metallic, float Roughness, float3 Tangent, float Anisotropy, uint Subtype,
                            float HairMask, float Shadow, float DistanceScale = 1)
{
    // The shadowed-light pass exits before evaluating the grazing rim.
    // Faces use their per-object anchor later in the source program.
    if (Subtype != 4u && Shadow <= 0) { return 0; }

    float3 Offset = Light.position - Input.worldPosition;
    float Distance2 = dot(Offset, Offset);
    float Distance = sqrt(max(Distance2, 1e-12));
    float3 L = Offset / Distance;
    float Cone = saturate((dot(-L, Light.direction) - Light.coneCosine)
                        / max(Light.innerConeCosine - Light.coneCosine, 1e-5));
    float Fraction = Distance / max(Light.range, 1e-5);
    float Window = saturate(1 - Fraction * Fraction * Fraction * Fraction);
    float Attenuation = Window * Window;
    float RimAttenuation = (1 - saturate(Fraction)) / (Distance2 + 0.0001);
    if (!Light.inverseSquaredFalloff)
    {
        Attenuation = pow(saturate(1 - Fraction * Fraction), Light.falloffExponent);
        RimAttenuation = Attenuation;
    }
    if (Cone <= 0 || Attenuation <= 0) { return 0; }

    // Integrate the line between the two endpoints of the emitter.
    float3 Segment = Light.sourceLength * Light.sourceTangent;
    float3 A = Offset - 0.5 * Segment;
    float3 B = Offset + 0.5 * Segment;
    float IA = rsqrt(max(dot(A, A), 1e-12));
    float IB = rsqrt(max(dot(B, B), 1e-12));
    float CosLength = Light.sourceLength > 0 ? clamp(dot(A, B) * IA * IB, -1, 1) : 1;
    float InvSquare = IA * IB / max(0.0001 * IA * IB + 0.5 * (1 + CosLength) * DistanceScale * DistanceScale, 1e-10);
    float NoL = 0.5 * dot(N, A * IA + B * IB);
    float Horizon = sqrt(saturate(Light.sourceRadius * Light.sourceRadius * InvSquare));
    if (Horizon > 0 && NoL < Horizon)
    {
        float X = max(NoL, -Horizon) + Horizon;
        NoL = X * X / (4 * Horizon);
    }
    // The face lobe uses the fully wrapped diffuse branch (width 1, shift -1).
    NoL = Subtype == 4 ? 1 : saturate(NoL);
    float3 Mirror = reflect(-V, N);
    float Projection = dot(Mirror, Segment);
    float Along = saturate(dot(A, Mirror * Projection - Segment)
                        / max(dot(Segment, Segment) - Projection * Projection, 1e-10));
    float3 Nearest = A + Along * Segment;
    float InvDistance = rsqrt(max(dot(Nearest, Nearest), 1e-12));
    Roughness = max(Roughness, 0.02);
    float Source = saturate(Light.sourceRadius * InvDistance * (1 - Roughness * Roughness));
    float Soft = saturate(Light.softSourceRadius * InvDistance);
    float3 F0 = lerp(Subtype == 2u ? HairMask * 0.64 : 0.04, BaseColor, Metallic);
    bool SkinOrFace = Subtype == 3 || Subtype == 4;
    float Mask = SkinOrFace ? saturate(HairMask) : 1;
    float3 Diffuse = Light.diffuseScale * (1 - Metallic) * BaseColor * Mask * (1 / 3.14159265);
    float3 Specular = 0;
    if (!SkinOrFace && NoL > 0)
    {
        Specular = Light.specularScale * PortraitSpotSpecular(V, N, Tangent, Nearest * InvDistance,
            Roughness, F0, Anisotropy, Source, Soft, CosLength, NoL);
    }
    float Visibility = saturate(Shadow) * Mask;
    // Only the hair and face spotlight branches test the accessory at this pixel.
    if ((Subtype == 2u || Subtype == 4u) && scenePass.customStencilTextureIndex != 0xffffffffu
        && scenePass.sceneDepthTextureIndex != 0xffffffffu)
    {
        Texture2D<uint2> Stencil = ResourceDescriptorHeap[scenePass.customStencilTextureIndex];
        int3 Pixel = int3(Input.position.xy, 0);
        if ((Stencil.Load(Pixel).y & 32u) != 0u)
        {
            Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
            // The GBuffer sample is at the pixel centre. The second scene-depth
            // lookup uses the integer dispatch coordinate, halfway between four texels.
            float2 CornerUV = float2(Pixel.xy) * GetViewUniforms().viewportSize.zw;
            float NeighborZ = Depth.SampleLevel(pointClamp, CornerUV, 0);
            float Delta = SurfaceViewDepth(NeighborZ) - SurfaceViewDepth(Input.position.z);
            Visibility = min(Visibility, saturate(abs(Delta * 100) - 20));
        }
    }
    float3 Direct = (Diffuse + Specular) * Light.color * SpotRadianceScale;
    Direct *= Visibility * Attenuation * NoL * (Light.inverseSquaredFalloff ? InvSquare : 1);

    // The rim has its own angular mask and receives light at grazing angles.
    float Lit = max(0, dot(N, L));
    float Beam = lerp(SpotRimShade, SpotRimLit, Lit * Visibility);
    float3 Rim = Beam * RimAttenuation * Mask * lerp(SpotRimTint, BaseColor, saturate(SpotRimBaseMix));
    if (Subtype == 4)
    {
        Rim *= PortraitFaceRimMask(Input, N, SpotRimWidth) / (1 + 3 * SpotRimFalloff);
    }
    else
    {
        float3 EyeAxis = GetViewUniforms().worldToView[2].xyz;
        float Facing = saturate(dot(N, EyeAxis) * 1.3 - 0.3) * SpotRimWidth;
        float Edge = saturate(dot(N, lerp(V, EyeAxis, Facing)));
        float EdgeMask = smoothstep(0, max(SpotRimSoftness, 1e-5), SpotRimWidth - Edge);
        float Grazing = pow(max(abs(1 - max(0, dot(N, V))), 1e-4), 5);
        float Falloff = smoothstep(0.01, max(SpotRimFalloff - 0.04, 0.01001), 0.96 * Grazing);
        Rim *= EdgeMask * Falloff * smoothstep(-0.25, 0.25, Lit - SpotRimThreshold);
    }
    return (Direct + Rim) * (Light.intensity * Cone * Cone);
}

#include "Lighting/Portrait/PortraitLocal.hlsli"
#include "Lighting/ContactShadows/LightParameters.hlsli"

float3 EvaluatePortraitLight(uint Index, VertexOutput Input, SceneLight Light, float3 N, float3 V,
                             float3 BaseColor, float Metallic, float Roughness, float3 Tangent,
                             float Anisotropy, uint Subtype, float HairMask, float Shadow)
{
    if (Light.type == 2u && scenePass.lightParametersIndex != 0xffffffffu)
    {
        StructuredBuffer<LightParameters> Styles = ResourceDescriptorHeap[scenePass.lightParametersIndex];
        if (Styles[Index].model == 1u)
        {
            float DistanceScale = 1 - clamp(Styles[Index].portraitDistanceCompression, 0, 0.999);
            return EvaluatePortraitSpot(Input, Light, N, V, BaseColor, Metallic, Roughness,
                                        Tangent, Anisotropy, Subtype, HairMask, Shadow, DistanceScale);
        }
    }
    return EvaluatePortraitLocal(Input, Light, N, V, BaseColor, Metallic, Roughness,
                                 Tangent, Anisotropy, Subtype, HairMask, Shadow);
}
#endif
