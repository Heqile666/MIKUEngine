#ifndef STUDIO_GRADE_INCLUDED
#define STUDIO_GRADE_INCLUDED
#include "StudioGradeWeights.hlsli"

float4 GradeActivation(float4 Value)
{
    return Value / (1 + exp(-Value));
}

// Learn only the residual around the analytic film curve. Each channel group
// combines all groups of the previous layer before applying its SiLU activation.
float3 EvaluateGradeResidual(float3 Signal)
{
    float3 Basis[5] = { Signal, tanh(Signal), tanh(2 * Signal - 1), tanh(3 * Signal - 3.6), tanh(6 * Signal - 3) };
    float4 Features[6];
    [unroll] for (uint Group = 0; Group < 6; ++Group)
    {
        float4 Sum = GradeInputBias[Group];
        [unroll] for (uint Index = 0; Index < 5; ++Index)
        {
            Sum += mul(Basis[Index], GradeInputWeights[Group * 5 + Index]);
        }
        Features[Group] = GradeActivation(Sum);
    }
    float4 Hidden[5];
    [unroll] for (uint Group = 0; Group < 5; ++Group)
    {
        float4 Sum = GradeHiddenBias[Group];
        [unroll] for (uint Index = 0; Index < 6; ++Index)
        {
            Sum += mul(Features[Index], GradeHiddenWeights[Group * 6 + Index]);
        }
        Hidden[Group] = GradeActivation(Sum);
    }
    float4 Output[4];
    [unroll] for (uint Group = 0; Group < 4; ++Group)
    {
        float4 Sum = GradeOutputBias[Group];
        [unroll] for (uint Index = 0; Index < 5; ++Index)
        {
            Sum += mul(Hidden[Index], GradeOutputWeights[Group * 5 + Index]);
        }
        Output[Group] = GradeActivation(Sum);
    }
    float3 Residual = GradeResidualBias[0];
    [unroll] for (uint Group = 0; Group < 4; ++Group)
    {
        Residual += mul(Output[Group], GradeResidualWeights[Group]);
    }
    return Residual;
}

float3 GetStudioGrade(float3 LogColor)
{
    float3 Signal = (31 * LogColor - 12) / 6;
    float3 Film = 0.5 * (1 + tanh(1.64 * Signal - 0.58));
    float3 Perceptual = max(0, Film + 0.18 * EvaluateGradeResidual(Signal));
    return saturate(Perceptual * (Perceptual + 0.1));
}

float3 SampleStudioGrade(float3 LinearColor)
{
    float3 LogColor = saturate(log2(max(LinearColor * 5.555556 + 0.047996, 0)) * 0.30103 * 0.244161 + 0.386036);
    const float Side = ColorGradingLUTSide;
    float Slice = LogColor.b * (Side - 1);
    float2 UV = (LogColor.rg * (Side - 1) + 0.5) / float2(Side * Side, Side);
    UV.x += floor(Slice) / Side;
    float3 Lower = SampleStudioTexture(scenePass.colorGradingTextureIndex, UV, 1).rgb;
    float3 Upper = SampleStudioTexture(scenePass.colorGradingTextureIndex, UV + float2(1.0 / Side, 0), 1).rgb;
    return lerp(Lower, Upper, frac(Slice));
}
#endif
