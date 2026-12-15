#ifndef MIKU_SCENE_TEXTURE_ACCESS
#define MIKU_SCENE_TEXTURE_ACCESS

float4 LoadSceneShadingMask(int3 pixel)
{
    if (scenePass.sceneShadingMaskTextureIndex == 0xffffffffu) { return 1.0; }
    Texture2D<float4> mask = ResourceDescriptorHeap[scenePass.sceneShadingMaskTextureIndex];
    return mask.Load(pixel);
}

float4 LoadSceneDepth(int3 pixel)
{
    if (scenePass.sceneDepthTextureIndex == 0xffffffffu) { return 0.0; }
    Texture2D<float> depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    return float4(depth.Load(pixel), 0, 0, 1);
}

float4 LoadSceneNormal(int3 pixel)
{
    if (scenePass.sceneNormalTextureIndex == 0xffffffffu) { return float4(0.5, 0.5, 1, 0); }
    Texture2D<float4> normals = ResourceDescriptorHeap[scenePass.sceneNormalTextureIndex];
    return normals.Load(pixel);
}

#endif
