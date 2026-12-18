#ifndef PORTRAIT_IRRADIANCE_INCLUDED
#define PORTRAIT_IRRADIANCE_INCLUDED

// The stage probe stores RGB in three linear and three quadratic rows.
// Its final RGB coefficient multiplies the difference of the squared axes.
// Transform the live normal to the environment basis before evaluating it.
float3 SamplePortraitIrradiance(float3 WorldNormal)
{
    float3 N = mul((float3x3)GetViewUniforms().worldToReference, WorldNormal);
    float4 Linear = float4(N, 1);
    float4 Quadratic = N.xyzz * N.yzzx;
    float3 Energy;
    Energy.r = dot(Linear, float4(0.0155173447, -0.0542759113, 0.1062456, 0.224987492))
             + dot(Quadratic, float4(0.0134534687, -0.0261900853, 0.0118170762, 0.0342088193));
    Energy.g = dot(Linear, float4(0.0155272847, -0.0542759113, 0.10902898, 0.222802296))
             + dot(Quadratic, float4(0.0134451333, -0.0262067579, 0.0113478582, 0.0342088193));
    Energy.b = dot(Linear, float4(0.0155571066, -0.0543156751, 0.106643222, 0.22473608))
             + dot(Quadratic, float4(0.013436798, -0.0262067579, 0.0117448894, 0.0342088193));
    Energy += (N.x * N.x - N.y * N.y) * float3(0.0175211839, 0.0175211839, 0.0175378546);
    return max(0, Energy);
}
#endif
