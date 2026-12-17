// The captured renderer stores intermediate images with the opposite vertical origin.
// Adapt scene inputs here; never import a frozen scene-color/depth/occlusion image.
#ifndef SOURCE_NORMAL_FROM_WORLD
#define SOURCE_NORMAL_FROM_WORLD float3x3(1,0,0,0,1,0,0,0,1)
#endif

float4 EncodeSourceNormal(float4 packed)
{
    float3 normal = normalize(mul(SOURCE_NORMAL_FROM_WORLD, packed.xyz * 2.0 - 1.0));
    normal /= dot(abs(normal), 1.0);
    float2 oct = normal.xz;
    if (normal.y < 0.0) { oct = (1.0 - abs(oct.yx)) * float2(oct.x >= 0.0 ? 1.0 : -1.0, oct.y >= 0.0 ? 1.0 : -1.0); }
    float category = saturate(round(packed.a - 1.0) / 3.0);
    return float4(round(saturate(oct * 0.5 + 0.5) * 1023.0) / 1023.0,
                  packed.a >= 0.5 ? 0.0 : 1.0, category);
}

struct SourceSceneTexture2D
{
    uint kind; // Scene-input semantics are assigned by the offline shader adapter.

    uint ResourceIndex()
    {
        if (kind == 0) { return scenePass.sceneDepthTextureIndex; }
        if (kind == 1) { return scenePass.sceneShadingMaskTextureIndex; }
        if (kind == 2) { return scenePass.sceneNormalTextureIndex; }
        if (kind == 4) { return scenePass.sceneColorTextureIndex; }
        if (kind == 5) { return scenePass.sceneBloomTextureIndex; }
        if (kind == 7) { return scenePass.sceneLightingTextureIndex; }
        if (kind == 6 || kind == 8) { return 0xffffffffu; }
        return GetViewUniforms().hasShadows ? scenePass.shadowTextureIndex : 0xffffffffu;
    }

    float4 Load(int3 pixel)
    {
        if (kind == 6)
        {
#ifdef SOURCE_SHADOW_GROUP_TAG
            return float4(float(SOURCE_SHADOW_GROUP_TAG) / 1023.0, 0, 0, 0);
#else
            return 0;
#endif
        }
        uint index = ResourceIndex();
        if (index == 0xffffffffu) { return kind == 0 || kind == 5 || kind == 7 || kind == 8 ? 0.0 : 1.0; }
        Texture2D<float4> source = ResourceDescriptorHeap[index];
        uint width, height;
        source.GetDimensions(width, height);
        pixel.y = int(height) - 1 - pixel.y;
        float4 value = source.Load(pixel);
        return kind == 2 ? EncodeSourceNormal(value) : value;
    }

    float4 SampleLevel(SamplerState samplerState, float2 uv, float lod)
    {
        uint index = ResourceIndex();
        if (index == 0xffffffffu) { return kind == 0 || kind == 5 || kind == 7 || kind == 8 ? 0.0 : 1.0; }
        Texture2D<float4> source = ResourceDescriptorHeap[index];
        if (kind == 2)
        {
            // The source normal image is octahedral and quantized before filtering.
            // Its only filtered consumer uses linear mip-point clamp at LOD 0.
            // Filtering XYZ first would change normals at material and silhouette edges.
            uint width, height;
            source.GetDimensions(width, height);
            int2 size = int2(width, height);
            float2 position = float2(uv.x, 1.0 - uv.y) * float2(size) - 0.5;
            int2 base = int2(floor(position));
            float2 fraction = frac(position);
            float4 a = EncodeSourceNormal(source.Load(int3(clamp(base, 0, size - 1), 0)));
            float4 b = EncodeSourceNormal(source.Load(int3(clamp(base + int2(1, 0), 0, size - 1), 0)));
            float4 c = EncodeSourceNormal(source.Load(int3(clamp(base + int2(0, 1), 0, size - 1), 0)));
            float4 d = EncodeSourceNormal(source.Load(int3(clamp(base + int2(1, 1), 0, size - 1), 0)));
            return lerp(lerp(a, b, fraction.x), lerp(c, d, fraction.x), fraction.y);
        }
        float4 value = source.SampleLevel(samplerState, float2(uv.x, 1.0 - uv.y), lod);
        return value;
    }

    float SampleCmpLevelZero(SamplerComparisonState samplerState, float2 uv, float reference)
    {
        if (kind == 8) { return reference > 0.0 ? 1.0 : 0.0; }
        uint index = ResourceIndex();
        if (index == 0xffffffffu) { return 1.0; }
        Texture2D<float> source = ResourceDescriptorHeap[index];
        return source.SampleCmpLevelZero(samplerState, float2(uv.x, 1.0 - uv.y), reference);
    }

    float4 GatherRed(SamplerState samplerState, float2 uv)
    {
        if (kind == 8) { return 0.0; }
        uint index = ResourceIndex();
        if (index == 0xffffffffu) { return 1.0; }
        Texture2D<float4> source = ResourceDescriptorHeap[index];
        return source.GatherRed(samplerState, float2(uv.x, 1.0 - uv.y)).wzyx;
    }

    void GetDimensions(out uint width, out uint height)
    {
        width = 1; height = 1;
        uint index = ResourceIndex();
        if (index == 0xffffffffu) { return; }
        Texture2D<float4> source = ResourceDescriptorHeap[index];
        source.GetDimensions(width, height);
    }
};

SourceSceneTexture2D SourceSceneTexture(uint kind)
{
    SourceSceneTexture2D texture;
    texture.kind = kind;
    return texture;
}
