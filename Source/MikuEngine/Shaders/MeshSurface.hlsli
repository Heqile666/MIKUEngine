#include "SceneDrawData.h"
#include "MeshVertex.hlsli"

ConstantBuffer<DrawConstants> draw : register(b999);

uint LoadSurfaceWord(uint byteOffset)
{
    ByteAddressBuffer parameters = ResourceDescriptorHeap[draw.surfaceParametersIndex];
    return parameters.Load(draw.surfaceParametersOffset + byteOffset);
}

#include "SceneSamplers.hlsli"

struct VertexOutput
{
    float4 position : SV_Position;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    float3 worldPosition : TEXCOORD1;
    float3 viewNormal : TEXCOORD2;
    float2 uv1 : TEXCOORD3;
    float4 custom[8] : TEXCOORD4;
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
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[draw.viewBufferIndex];
    float3 color = views[0].linearOutput ? max(linearColor, 0.0) : pow(saturate(linearColor), 1.0 / 2.2);
    return float4(color, draw.blendAlpha ? alpha : 1.0);
}

ViewUniforms GetViewUniforms()
{
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[draw.viewBufferIndex];
    return views[0];
}

DrawTransform GetDrawTransform()
{
    StructuredBuffer<DrawTransform> transforms = ResourceDescriptorHeap[draw.transformsBufferIndex];
    return transforms[draw.transformIndex];
}

SceneLight GetSceneLight(uint index)
{
    if (index >= draw.lightCount) { return (SceneLight)0; }
    StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[draw.lightsBufferIndex];
    return lights[index];
}

float SampleSceneShadow(float3 worldPosition, float3 normal, uint lightIndex)
{
    ViewUniforms view = GetViewUniforms();
    if (!view.hasShadows || lightIndex != view.shadowLightIndex) { return 1.0; }
    SceneLight light = GetSceneLight(lightIndex);
    float4 position = mul(view.worldToShadow, float4(worldPosition + normal * light.shadowBias.y, 1.0));
    float3 projected = position.xyz / position.w;
    float2 uv = projected.xy * float2(0.5, -0.5) + 0.5;
    if (any(uv < 0.0) || any(uv > 1.0) || projected.z < 0.0 || projected.z > 1.0) { return 1.0; }
    Texture2D<float> shadowMap = ResourceDescriptorHeap[draw.shadowTextureIndex];
    uint width, height;
    shadowMap.GetDimensions(width, height);
    int2 center = int2(uv * float2(width, height));
    float visibility = 0.0;
    [unroll] for (int y = -1; y <= 1; ++y)
    {
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            int2 pixel = clamp(center + int2(x, y), int2(0, 0), int2(width - 1, height - 1));
            float closest = shadowMap.Load(int3(pixel, 0));
            visibility += projected.z + light.shadowBias.z >= closest ? 1.0 : 0.0;
        }
    }
    return lerp(1.0 - view.shadowParameters.y, 1.0, visibility / 9.0);
}
