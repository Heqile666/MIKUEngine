#ifndef STUDIO_SCENE_TEXTURES_INCLUDED
#define STUDIO_SCENE_TEXTURES_INCLUDED

// Studio UVs start at the bottom left. Flip once at the texture boundary.
float2 StudioToTextureUV(float2 UV)
{
    return float2(UV.x, 1 - UV.y);
}

float4 SampleStudioTexture(uint Descriptor, float2 UV, float4 Fallback)
{
    if (Descriptor == 0xffffffffu) { return Fallback; }
    Texture2D<float4> Image = ResourceDescriptorHeap[Descriptor];
    return Image.SampleLevel(linearMipPointClamp, StudioToTextureUV(UV), 0);
}

float4 LoadStudioTexture(uint Descriptor, int3 Pixel)
{
    if (Descriptor == 0xffffffffu) { return 1; }
    Texture2D<float4> Image = ResourceDescriptorHeap[Descriptor];
    uint Width, Height;
    Image.GetDimensions(Width, Height);
    Pixel.y = int(Height) - 1 - Pixel.y;
    return Image.Load(Pixel);
}

float SampleStudioDepth(float2 UV)
{
    if (scenePass.sceneDepthTextureIndex == 0xffffffffu) { return 0; }
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    return Depth.SampleLevel(pointClamp, StudioToTextureUV(UV), 0);
}

float4 EncodeStudioNormal(float4 Packed)
{
    float3 Normal = normalize(mul((float3x3)GetWorldToStudioMatrix(), Packed.xyz * 2 - 1));
    Normal /= dot(abs(Normal), 1);
    float2 Oct = Normal.xz;
    if (Normal.y < 0)
    {
        Oct = (1 - abs(Oct.yx)) * float2(Oct.x >= 0 ? 1 : -1, Oct.y >= 0 ? 1 : -1);
    }
    float Category = saturate(round(Packed.a - 1) / 3);
    return float4(round(saturate(Oct * 0.5 + 0.5) * 1023) / 1023, Packed.a >= 0.5 ? 0 : 1, Category);
}

float4 LoadStudioNormal(int3 Pixel)
{
    if (scenePass.sceneNormalTextureIndex == 0xffffffffu) { return 1; }
    return EncodeStudioNormal(LoadStudioTexture(scenePass.sceneNormalTextureIndex, Pixel));
}

// Interpolate the packed octahedral representation for the half-resolution lighting pass.
float2 SampleStudioNormal(float2 UV)
{
    if (scenePass.sceneNormalTextureIndex == 0xffffffffu) { return 1; }
    Texture2D<float4> Normals = ResourceDescriptorHeap[scenePass.sceneNormalTextureIndex];
    uint Width, Height;
    Normals.GetDimensions(Width, Height);
    int2 Size = int2(Width, Height);
    float2 Position = StudioToTextureUV(UV) * Size - 0.5;
    int2 Base = int2(floor(Position));
    float2 Weight = frac(Position);
    float2 A = EncodeStudioNormal(Normals.Load(int3(clamp(Base, 0, Size - 1), 0))).xy;
    float2 B = EncodeStudioNormal(Normals.Load(int3(clamp(Base + int2(1, 0), 0, Size - 1), 0))).xy;
    float2 C = EncodeStudioNormal(Normals.Load(int3(clamp(Base + int2(0, 1), 0, Size - 1), 0))).xy;
    float2 D = EncodeStudioNormal(Normals.Load(int3(clamp(Base + int2(1, 1), 0, Size - 1), 0))).xy;
    return lerp(lerp(A, B, Weight.x), lerp(C, D, Weight.x), Weight.y);
}

float4 GetStudioShadowAtlasSize()
{
    Texture2D<float> Atlas = ResourceDescriptorHeap[scenePass.shadowTextureIndex];
    uint Width, Height;
    Atlas.GetDimensions(Width, Height);
    return float4(1.0 / Width, 1.0 / Height, Width, Height);
}

float2 ShadowTileUV(float2 UV)
{
    float4 Rect = GetViewUniforms().shadowAtlasTransform;
    float2 Border = min(Rect.zw * 0.5, GetStudioShadowAtlasSize().xy * 0.501);
    return StudioToTextureUV(clamp(UV, Rect.xy + Border, Rect.xy + Rect.zw - Border));
}

float CompareStudioShadow(float2 UV, float Reference)
{
    Texture2D<float> Atlas = ResourceDescriptorHeap[scenePass.shadowTextureIndex];
    return Atlas.SampleCmpLevelZero(shadowGreaterClamp, ShadowTileUV(UV), Reference);
}

float4 GatherStudioShadow(float2 UV)
{
    Texture2D<float> Atlas = ResourceDescriptorHeap[scenePass.shadowTextureIndex];
    return Atlas.GatherRed(linearMipPointClamp, ShadowTileUV(UV)).wzyx;
}
#endif
