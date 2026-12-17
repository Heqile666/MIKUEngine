#ifndef MIKU_SCENE_SAMPLERS
#define MIKU_SCENE_SAMPLERS
// Shared graphics root-signature sampler contract, provided by the RHI.
SamplerState pointWrap : register(s100);
SamplerState pointClamp : register(s101);
SamplerState linearWrap : register(s103);
SamplerState linearClamp : register(s104);
SamplerComparisonState shadowGreaterClamp : register(s107);
SamplerComparisonState shadowLessClamp : register(s108);
SamplerState linearMipPointWrap : register(s109);
SamplerState linearMipPointClamp : register(s110);
SamplerState anisotropicWrap : register(s111);
SamplerState anisotropicClamp : register(s112);
SamplerState linearMipPointWrapUClampV : register(s113);
#endif
