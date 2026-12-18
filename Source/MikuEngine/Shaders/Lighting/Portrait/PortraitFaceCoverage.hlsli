#ifndef PORTRAIT_FACE_COVERAGE
#define PORTRAIT_FACE_COVERAGE

// The custom stencil accumulates bit 5 for accessories, bit 6 for hair
// and bit 7 for face layers. The source takes the smaller free fraction
// of masks 32 and 96. The second includes the first, so one count suffices.
float FaceFreeFraction(VertexOutput Input, out float OccluderCm)
{
    OccluderCm = 0;
    if (scenePass.customDepthTextureIndex == 0xffffffffu ||
        scenePass.customStencilTextureIndex == 0xffffffffu) { return 1; }
    Texture2D<uint2> Stencil = ResourceDescriptorHeap[scenePass.customStencilTextureIndex];
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.customDepthTextureIndex];
    uint4 Flags = Stencil.GatherGreen(pointClamp, Input.position.xy * GetViewUniforms().viewportSize.zw);
    float Z = Depth.Load(int3(int2(Input.position.xy), 0));
    OccluderCm = Z > 0 ? 100 * SurfaceViewDepth(Z) : 1e8;
    return dot(float4((Flags & 96u) == 0u), 0.25.xxxx);
}

#endif
