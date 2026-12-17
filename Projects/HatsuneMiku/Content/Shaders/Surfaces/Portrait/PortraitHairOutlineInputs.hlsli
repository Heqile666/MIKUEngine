#ifndef PORTRAIT_HAIR_OUTLINE_INPUTS
#define PORTRAIT_HAIR_OUTLINE_INPUTS

// Hair outlines use one stencil texel at the expanded pixel. The hair body
// takes four samples instead. Project both depths into centimetres.
float HairOutlineAccessoryVisibility(VertexOutput Input)
{
    if (scenePass.customDepthTextureIndex == 0xffffffffu ||
        scenePass.customStencilTextureIndex == 0xffffffffu) { return 1; }
    Texture2D<uint2> Stencil = ResourceDescriptorHeap[scenePass.customStencilTextureIndex];
    int3 Pixel = int3(Input.position.xy, 0);
    if ((Stencil.Load(Pixel).y & 32u) == 0u) { return 1; }
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.customDepthTextureIndex];
    float Delta = SurfaceViewDepth(Depth.Load(Pixel)) - SurfaceViewDepth(Input.position.z);
    return saturate(abs(Delta * 100) - 20);
}

// The shadow lookup follows the undeformed interpolant. Only the accessory
// stencil and fragment depth use the expanded SV_Position.
FPortraitInputs GetHairOutlineInputs(VertexOutput Input)
{
    if (scenePass.sceneShadingMaskTextureIndex == 0xffffffffu) { return GetHairInputs(Input, false); }
    FPortraitInputs P = GetHairInputs(Input, false, 0);
    P.Visibility.z = SamplePortraitVisibility(Input, true);
    return P;
}

#endif
