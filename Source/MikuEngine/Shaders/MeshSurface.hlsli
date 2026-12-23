#include "Shared/SceneDrawData.h"
#include "MeshVertex.hlsli"

#include "Shared/ShaderRoot.h"

DrawData GetDrawData()
{
    // Full-screen entries have no per-draw record and receive every shadow layer.
    if (bindings.drawBuffer == 0xffffffffu)
    {
        DrawData defaults = (DrawData)0;
        defaults.directionalShadowMask = 0xffffffffu;
        return defaults;
    }
    StructuredBuffer<DrawData> records = ResourceDescriptorHeap[bindings.drawBuffer];
    return records[bindings.drawIndex];
}

ScenePassData GetScenePassData()
{
    StructuredBuffer<ScenePassData> records = ResourceDescriptorHeap[bindings.passBuffer];
    return records[bindings.passIndex];
}

#ifdef MIKU_DEFERRED_LIGHTING
// Screen-space lighting reconstructs the original draw for each covered pixel.
static DrawData draw;
#else
static const DrawData draw = GetDrawData();
#endif
static const ScenePassData scenePass = GetScenePassData();

uint LoadSurfaceWord(uint byteOffset)
{
    ByteAddressBuffer parameters = ResourceDescriptorHeap[bindings.materialBuffer];
#ifdef MIKU_VERTEX_MODIFIER
    return parameters.Load(bindings.vertexMaterialOffset + byteOffset);
#else
    return parameters.Load(bindings.materialOffset + byteOffset);
#endif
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
    float4 previousClipDelta : TEXCOORD5;
#ifdef MIKU_MESH_FIELDS
    MIKU_MESH_FIELDS
#endif
};

float4 ApplySurfaceTint(float4 sampleColor)
{
    float4 color = sampleColor * draw.baseColorFactor;
    clip(color.a - draw.alphaThreshold);
    return color;
}

float4 SampleSurface(VertexOutput input, Texture2D<float4> albedo)
{
    return ApplySurfaceTint(albedo.Sample(linearWrap, input.uv));
}

float4 DefaultDepthNormals(VertexOutput input)
{
    return float4(normalize(input.normal) * 0.5 + 0.5, 1.0);
}

float4 SurfaceOutput(float3 linearColor, float alpha)
{
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[bindings.viewBuffer];
    float3 color = views[bindings.viewIndex].linearOutput ? max(linearColor, 0.0) : pow(saturate(linearColor), 1.0 / 2.2);
    return float4(color, draw.blendAlpha ? alpha : 1.0);
}

// For translucent reflection or contact receivers, call from DepthNormalsPSMain.
float4 ReflectionSurface(VertexOutput input, float3 worldNormal)
{
    return float4(normalize(worldNormal) * 0.5 + 0.5, input.position.z);
}

// Preserve RGB10 normals and 8-bit roughness through the existing RGBA16F
// field. Each half carries 10 normal bits and up to 3 roughness bits in
// a finite, normalized range. Negative B marks hierarchical receivers.
float4 HierarchicalReflectionSurface(float3 normal, float roughness, float deviceDepth)
{
    uint3 n = uint3(round(saturate(normal * 0.5 + 0.5) * 1023));
    uint r = uint(round(saturate(roughness) * 255));
    uint3 packed = (n << 3) | (uint3(r, r >> 3, r >> 6) & 7u);
    float3 field = f16tof32(0x2000u + packed);
    return float4(field.xy, -field.z, deviceDepth);
}

ViewUniforms GetViewUniforms()
{
    StructuredBuffer<ViewUniforms> views = ResourceDescriptorHeap[bindings.viewBuffer];
    return views[bindings.viewIndex];
}

// Additive fields accumulate the two signs independently. Materials decide
// visibility before packing, so a foreground sample cannot leak into the sum.
float4 DistortionVector(VertexOutput input, float2 uvOffset, float coverage)
{
    if (GetViewUniforms().additiveDistortion)
    {
        float2 displacement = uvOffset * (4 * saturate(coverage));
        return max(float4(displacement, -displacement), 0);
    }
    return float4(uvOffset, input.position.z, 1) * saturate(coverage);
}

DrawTransform GetDrawTransform(VertexOutput input)
{
    StructuredBuffer<DrawTransform> transforms = ResourceDescriptorHeap[NonUniformResourceIndex(draw.transformsBufferIndex)];
    DrawTransform transform = transforms[draw.transformIndex + input.instanceID];
    ViewUniforms view = GetViewUniforms();
    if (view.shadowDepthPass) { transform.localToClip = mul(view.worldToShadow, transform.localToWorld); }
    // The shared instance transform already contains the scene's temporal jitter.
    // Selection uses the unjittered view for both built-in and material vertex shaders.
    else if (bindings.selectionDepthPass) { transform.localToClip = mul(view.worldToClip, transform.localToWorld); }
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

// Layer zero is the default projection, including any unassigned layers.
// Additional regions share the same light energy and depth atlas.
SceneShadowRegion GetSceneShadowRegion(SceneLight light, uint index)
{
    if (index > 0)
    {
        StructuredBuffer<SceneShadowRegion> regions = ResourceDescriptorHeap[scenePass.shadowRegionsIndex];
        return regions[light.shadowRegionStart + index - 1];
    }
    SceneShadowRegion region;
    region.projection = light.shadowMatrix;
    region.rect = light.shadowRect;
    region.mask = light.defaultShadowMask;
    return region;
}

float SampleSceneShadowRegion(float3 worldPosition, float3 normal, SceneLight light, SceneShadowRegion region)
{
    float4 rect = region.rect;
    float3 receiver = worldPosition + normal * light.shadowBias.y;
    if (light.type == 1) { receiver = PointShadowPosition(receiver - light.position, rect); }
    float4 position = mul(region.projection, float4(receiver, 1.0));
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
    return visibility / 9.0;
}

float SampleSceneShadow(float3 worldPosition, float3 normal, uint lightIndex)
{
    if (draw.skipShadowMaps) { return 1.0; }
    SceneLight light = GetSceneLight(lightIndex);
    if (light.shadowStrength <= 0.0 || scenePass.shadowTextureIndex == 0xffffffffu) { return 1.0; }
    float visibility = 1;
    [loop] for (uint i = 0; i <= light.shadowRegionCount; ++i)
    {
        SceneShadowRegion region = GetSceneShadowRegion(light, i);
        if (light.type == 0 && (draw.directionalShadowMask & region.mask) == 0) { continue; }
        visibility = min(visibility, SampleSceneShadowRegion(worldPosition, normal, light, region));
    }
    return lerp(1.0 - light.shadowStrength, 1.0, visibility);
}
