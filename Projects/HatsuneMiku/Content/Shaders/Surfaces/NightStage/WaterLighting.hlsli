#ifndef STAGE_WATER_LIGHTING_INCLUDED
#define STAGE_WATER_LIGHTING_INCLUDED
#include "../../Lighting/PortraitContours/LightParameters.hlsli"

LightParameters WaterLightParameters(uint Index)
{
    if (scenePass.lightParametersIndex == 0xffffffffu) { return (LightParameters)0; }
    StructuredBuffer<LightParameters> Styles = ResourceDescriptorHeap[scenePass.lightParametersIndex];
    return Styles[Index];
}

// Coverage of the visible part of a spherical emitter at the horizon.
float WaterNoL(float NoL, float Horizon)
{
    if (Horizon > 0 && NoL < Horizon)
    {
        float X = max(NoL, -Horizon) + Horizon;
        NoL = X * X / (4 * Horizon);
    }
    return saturate(NoL);
}

// The point on the emitter's disk nearest the mirror lobe is found by
// rotating in the plane perpendicular to L, then refining the half vector.
float WaterSpecular(float3 N, float3 V, float3 L, float Roughness, float F0, float Radius, float Facing)
{
    float NoL = dot(N, L);
    float NoV = dot(N, V);
    float VoL = dot(V, L);
    float RoL = 2 * NoL * NoV - VoL;
    float A = max(Roughness, 0.02);
    A *= A;
    float Sine = saturate(Radius * (1 - A));
    float Cosine = sqrt(1 - Sine * Sine);
    float NoH = 1;
    float VoH = abs(NoV);
    if (RoL < Cosine || Sine == 0)
    {
        float Radial = Sine * rsqrt(max(1 - RoL * RoL, 1e-8));
        float NoT = Radial * (NoV - RoL * NoL);
        float VoT = Radial * ((2 * NoV * NoV - 1) - RoL * VoL);
        float NoB = Radial * sqrt(saturate(1 - NoL * NoL - NoV * NoV - VoL * VoL + 2 * NoL * NoV * VoL));
        float VoB = 2 * NoV * NoB;
        float Base = Cosine * NoL + NoV;
        float P = Base + NoT;
        float Q = Cosine * VoL + 1 + VoT;
        float X = NoB * Q;
        float Y = P * Q;
        float Z = VoB * P;
        float U = (Z * 0.25 - X * 0.5) * Y;
        float D = (Z - 2 * X) * Z + X * X + ((-0.5 - 0.5 * (Q + Cosine * VoL)) * Y + Q * Q * Base) * P;
        float Step = 2 * U / max(U * U + D * D, 1e-18);
        float S = D * Step;
        float C = 1 - U * Step;
        float VoDisk = S * VoB + Cosine * VoL + C * VoT;
        float InvH = rsqrt(max(2 * VoDisk + 2, 1e-8));
        NoH = saturate((Base + S * NoB + C * NoT) * InvH);
        VoH = saturate((VoDisk + 1) * InvH);
    }

    float Alpha2 = A * A;
    float Root = asfloat((asuint(Alpha2) >> 1u) + 532487669u);
    float Weight = Alpha2 / (Alpha2 + (0.25 * Sine * (3 * Root + Sine)) / (VoH + 0.001));
    float Divisor = (Alpha2 * NoH - NoH) * NoH + 1;
    float Distribution = Alpha2 / (3.14159265 * Divisor * Divisor);
    float Eye = saturate(abs(NoV) + 1e-5);
    float Visibility = 0.5 / max(lerp(Eye, 1, A) * Facing + lerp(Facing, 1, A) * Eye, 1e-8);
    float F = 1 - VoH;
    float F2 = F * F;
    return Distribution * Weight * Visibility * lerp(F0, saturate(F0 * 50), F2 * F2 * F);
}

#endif
