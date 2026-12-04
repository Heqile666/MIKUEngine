#include "SceneDrawData.h"
#include "MeshVertex.hlsli"

ConstantBuffer<DrawConstants> draw : register(b999);

uint LoadSurfaceWord(uint byteOffset)
{
    ByteAddressBuffer parameters = ResourceDescriptorHeap[draw.surfaceParametersIndex];
    return parameters.Load(draw.surfaceParametersOffset + byteOffset);
}

SamplerState linearWrap : register(s103);
SamplerState linearClamp : register(s104);

struct VertexOutput
{
    float4 position : SV_Position;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float3 worldPosition : TEXCOORD1;
    float3 viewNormal : TEXCOORD2;
};

float4 SampleSurface(VertexOutput input)
{
    Texture2D<float4> albedo = ResourceDescriptorHeap[draw.baseColorIndex];
    float4 color = albedo.Sample(linearWrap, input.uv) * draw.baseColorFactor;
    clip(color.a - draw.alphaThreshold);
    return color;
}

// PMX sphere maps use the view-space normal and image coordinates with Y down.
float3 ApplySphereMap(float3 color, float3 viewNormal)
{
    if (draw.sphereMode == 0) { return color; }
    float2 uv = normalize(viewNormal).xy * float2(0.5, -0.5) + 0.5;
    Texture2D<float4> sphereMap = ResourceDescriptorHeap[draw.sphereTextureIndex];
    float3 reflection = sphereMap.Sample(linearClamp, uv).rgb;
    return draw.sphereMode == 2 ? color + reflection : color * reflection;
}

float4 SurfaceOutput(float3 linearColor, float alpha)
{
    return float4(pow(saturate(linearColor), 1.0 / 2.2), draw.blendAlpha ? alpha : 1.0);
}
