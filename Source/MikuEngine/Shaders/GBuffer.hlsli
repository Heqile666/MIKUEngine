#ifndef MIKU_GBUFFER
#define MIKU_GBUFFER

// Zero is reserved for sky and forward-only pixels. The first five profiles
// share the character lighting model. All vectors are in world space.
static const uint GBufferCloth = 1u;
static const uint GBufferHair = 2u;
static const uint GBufferSkin = 3u;
static const uint GBufferFace = 4u;
static const uint GBufferPearl = 5u;
static const uint GBufferDefaultLit = 6u;
static const uint GBufferDiskLit = 7u;
struct GBufferOutput
{
    float4 Normal : SV_Target0;
    float4 Material : SV_Target1;
    float4 BaseColor : SV_Target2;
    float4 Tangent : SV_Target3;
    uint2 Draw : SV_Target4;
};

GBufferOutput EncodeGBuffer(VertexOutput Input, float3 Normal, float3 BaseColor,
                            float Metallic, float Roughness, float3 Tangent, float Anisotropy,
                            float Occlusion, uint Profile, float Mask)
{
    GBufferOutput Result;
    Result.Normal = float4(Normal * 0.5 + 0.5, 0);
    Result.Material = float4(Metallic, Mask, Roughness, Profile / 255.0);
    Result.BaseColor = float4(BaseColor, Occlusion);
    Result.Tangent = float4(Tangent, Anisotropy) * 0.5 + 0.5;
    Result.Draw = uint2(bindings.drawIndex, Input.instanceID);
    return Result;
}

// Isotropic disk lighting has no tangent. Reuse those four bytes for RGBE
// emission so bright sub-pixel highlights survive the split lighting passes.
GBufferOutput EncodeDiskSurface(VertexOutput Input, float3 N, float3 BaseColor, float Roughness,
                               float Specular, float3 Emission)
{
    GBufferOutput Result = EncodeGBuffer(Input, N, BaseColor, 0, Roughness, 0, 0, 1, GBufferDiskLit, Specular);
    float Peak = max(Emission.x, max(Emission.y, Emission.z));
    float Exponent = ceil(log2(max(Peak, 1e-8)));
    Result.Tangent = float4(Emission * exp2(-Exponent), (Exponent + 128) / 255.0);
    return Result;
}

#endif
