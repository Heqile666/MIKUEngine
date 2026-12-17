#include "Shared/SceneDrawData.h"
#include "MeshVertex.hlsli"

#include "Shared/ShaderRoot.h"

DrawData GetDrawData()
{
    StructuredBuffer<DrawData> records = ResourceDescriptorHeap[bindings.drawBuffer];
    return records[bindings.drawIndex];
}

ScenePassData GetScenePassData()
{
    StructuredBuffer<ScenePassData> records = ResourceDescriptorHeap[bindings.passBuffer];
    return records[bindings.passIndex];
}

static const DrawData draw = GetDrawData();
static const ScenePassData scenePass = GetScenePassData();

uint LoadSurfaceWord(uint byteOffset)
{
    ByteAddressBuffer parameters = ResourceDescriptorHeap[bindings.materialBuffer];
    return parameters.Load(bindings.materialOffset + byteOffset);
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
    // World-space frame. B = cross(normal, tangent.xyz) * tangent.w.
    float4 tangent : TANGENT;
    float4 color : COLOR0;
    nointerpolation uint instanceID : TEXCOORD4;
#ifdef MIKU_MESH_FIELDS
    MIKU_MESH_FIELDS
#endif
};

float4 SampleSurface(VertexOutput input)
{
    Texture2D<float4> albedo = ResourceDescriptorHeap[draw.baseColorIndex];
    float4 color = albedo.Sample(linearWrap, input.uv) * draw.baseColorFactor;
    clip(color.a - draw.alphaThreshold);
    return color;
}

float4 DefaultDepthNormals(VertexOutput input)
{
    SampleSurface(input);
    return float4(normalize(input.normal) * 0.5 + 0.5, 1.0);
}

float4 SurfaceOutput(float3 linearColor, float alpha)
{
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[bindings.viewBuffer];
    float3 color = views[bindings.viewIndex].linearOutput ? max(linearColor, 0.0) : pow(saturate(linearColor), 1.0 / 2.2);
    return float4(color, draw.blendAlpha ? alpha : 1.0);
}

ViewUniforms GetViewUniforms()
{
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[bindings.viewBuffer];
    return views[bindings.viewIndex];
}

DrawTransform GetDrawTransform(VertexOutput input)
{
    StructuredBuffer<DrawTransform> transforms = ResourceDescriptorHeap[draw.transformsBufferIndex];
    DrawTransform transform = transforms[draw.transformIndex + input.instanceID];
    ViewUniforms view = GetViewUniforms();
    if (view.shadowDepthPass) { transform.localToClip = mul(view.worldToShadow, transform.localToWorld); }
    return transform;
}

// Available to SceneLighting passes. Empty views have no descriptor to read.
uint GetOcclusionCapsuleCount() { return scenePass.occlusionCapsuleCount; }

SceneOcclusionCapsule GetOcclusionCapsule(uint index)
{
    if (index >= GetOcclusionCapsuleCount()) { return (SceneOcclusionCapsule)0; }
    StructuredBuffer<SceneOcclusionCapsule> capsules = ResourceDescriptorHeap[scenePass.occlusionCapsulesIndex];
    return capsules[index];
}

SceneLight GetSceneLight(uint index)
{
    if (index >= scenePass.lightCount) { return (SceneLight)0; }
    StructuredBuffer<SceneLight> lights = ResourceDescriptorHeap[scenePass.lightsBufferIndex];
    return lights[index];
}

// Project onto the same right-handed face basis used to draw the point light's 3x2 atlas block.
float3 PointShadowPosition(float3 offset, inout float4 rect)
{
    float3 magnitude = abs(offset);
    uint axis = magnitude.x >= max(magnitude.y, magnitude.z) ? 0 : (magnitude.y >= magnitude.z ? 1 : 2);
    uint face = axis * 2 + (offset[axis] < 0 ? 1 : 0);
    rect.xy += float2(face % 3, face / 3) * rect.zw;
    float3 forward = 0;
    forward[axis] = (face & 1) ? -1 : 1;
    float3 up = axis == 1 ? float3(0, 0, 1) : float3(0, 1, 0);
    return float3(dot(cross(forward, up), offset), dot(up, offset), -magnitude[axis]);
}

float SampleSceneShadow(float3 worldPosition, float3 normal, uint lightIndex)
{
    SceneLight light = GetSceneLight(lightIndex);
    if (light.shadowStrength <= 0.0) { return 1.0; }
    float4 rect = light.shadowRect;
    float3 receiver = worldPosition + normal * light.shadowBias.y;
    if (light.type == 1) { receiver = PointShadowPosition(receiver - light.position, rect); }
    float4 position = mul(light.shadowMatrix, float4(receiver, 1.0));
    if (position.w <= 0.0) { return 1.0; }
    float3 projected = position.xyz / position.w;
    float2 uv = projected.xy * float2(0.5, -0.5) + 0.5;
    if (any(uv < 0.0) || any(uv > 1.0) || projected.z < 0.0 || projected.z > 1.0) { return 1.0; }
    Texture2D<float> shadowMap = ResourceDescriptorHeap[scenePass.shadowTextureIndex];
    int2 center = int2(uv * rect.zw);
    float visibility = 0.0;
    [unroll] for (int y = -1; y <= 1; ++y)
    {
        [unroll] for (int x = -1; x <= 1; ++x)
        {
            int2 pixel = int2(rect.xy) + clamp(center + int2(x, y), int2(0, 0), int2(rect.zw) - 1);
            float closest = shadowMap.Load(int3(pixel, 0));
            visibility += projected.z + light.shadowBias.z >= closest ? 1.0 : 0.0;
        }
    }
    return lerp(1.0 - light.shadowStrength, 1.0, visibility / 9.0);
}
