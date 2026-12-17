#ifndef PORTRAIT_LOCAL_INCLUDED
#define PORTRAIT_LOCAL_INCLUDED
// Included after the shared area-light functions in PortraitSpot.hlsli.

// Local lights use a radial window and a separate angular cone. Point
// lights use the same BRDF but have no cone or material-specific tint.
float3 EvaluatePortraitLocal(VertexOutput Input, SceneLight Light, float3 N, float3 V, float3 BaseColor,
                            float Metallic, float Roughness, float3 Tangent, float Anisotropy, uint Subtype,
                            float HairMask, float Shadow)
{
    float3 Offset = Light.position - Input.worldPosition;
    float Distance2 = dot(Offset, Offset);
    float Distance = sqrt(max(Distance2, 1e-12));
    float3 L = Offset / Distance;
    bool IsSpot = Light.type == 2;
    float Cone = IsSpot ? saturate((dot(-L, Light.direction) - Light.coneCosine)
                        / max(Light.innerConeCosine - Light.coneCosine, 1e-5)) : 1;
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
    float InvSquare = IA * IB / max(0.0001 * IA * IB + 0.5 * (1 + CosLength), 1e-10);
    float NoL = 0.5 * dot(N, A * IA + B * IB);
    float Horizon = sqrt(saturate(Light.sourceRadius * Light.sourceRadius * InvSquare));
    if (Horizon > 0 && NoL < Horizon)
    {
        float X = max(NoL, -Horizon) + Horizon;
        NoL = X * X / (4 * Horizon);
    }
    // The face lobe uses the fully wrapped diffuse branch (width 1, shift -1).
    NoL = IsSpot && Subtype == 4 ? 1 : saturate(NoL);
    float3 Mirror = reflect(-V, N);
    float Projection = dot(Mirror, Segment);
    float Along = saturate(dot(A, Mirror * Projection - Segment)
                        / max(dot(Segment, Segment) - Projection * Projection, 1e-10));
    float3 Nearest = A + Along * Segment;
    float InvDistance = rsqrt(max(dot(Nearest, Nearest), 1e-12));
    Roughness = max(Roughness, 0.02);
    float Source = saturate(Light.sourceRadius * InvDistance * (1 - Roughness * Roughness));
    float Soft = saturate(Light.softSourceRadius * InvDistance);
    float3 F0 = lerp(HairMask * 0.64, BaseColor, Metallic);
    bool SkinOrFace = Subtype == 3 || Subtype == 4;
    float Mask = SkinOrFace ? saturate(HairMask) : 1;
    float3 Diffuse = Light.diffuseScale * (1 - Metallic) * BaseColor * Mask * (1 / 3.14159265);
    float3 Specular = 0;
    if (!SkinOrFace && Light.specularScale > 0 && NoL > 0)
    {
        Specular = Light.specularScale * PortraitSpotSpecular(V, N, Tangent, Nearest * InvDistance,
            Roughness, F0, Anisotropy, Source, Soft, CosLength, NoL);
    }
    float Visibility = saturate(Shadow) * Mask;
    float3 Direct = (Diffuse + Specular) * Light.color * (IsSpot ? LocalRadianceScale : 1);
    Direct *= Visibility * Attenuation * NoL * (Light.inverseSquaredFalloff ? InvSquare : 1);

    // Only the conical emitters have a nonzero rim profile.
    if (!IsSpot) { return Direct * Light.intensity; }

    float Lit = max(0, dot(N, L));
    float Beam = lerp(LocalRimShade, LocalRimLit, Lit * Visibility);
    float3 Rim = Beam * RimAttenuation * Mask * lerp(LocalRimTint, BaseColor, saturate(LocalRimBaseMix));
    if (Subtype == 4)
    {
        Rim *= PortraitFaceRimMask(Input, N, LocalRimWidth) / (1 + 3 * LocalRimFalloff);
    }
    else
    {
        float3 EyeAxis = GetViewUniforms().worldToView[2].xyz;
        float Facing = saturate(dot(N, EyeAxis) * 1.3 - 0.3) * LocalRimWidth;
        float Edge = saturate(dot(N, lerp(V, EyeAxis, Facing)));
        float EdgeMask = smoothstep(0, max(LocalRimSoftness, 1e-5), LocalRimWidth - Edge);
        float Grazing = pow(max(abs(1 - max(0, dot(N, V))), 1e-4), 5);
        float Falloff = smoothstep(0.01, max(LocalRimFalloff - 0.04, 0.01001), 0.96 * Grazing);
        Rim *= EdgeMask * Falloff * smoothstep(-0.25, 0.25, Lit - LocalRimThreshold);
    }
    return (Direct + Rim) * (Light.intensity * Cone * Cone);
}
#endif
