#ifndef PORTRAIT_FACE_SURFACE
#define PORTRAIT_FACE_SURFACE

#include "GBuffer.hlsli"

// The face and iris only contribute within 10 cm of the visible surface.
// Keep the original reciprocal depth convention for the face rim test.
float4 GetFaceScreen(VertexOutput Input, out float DeviceDepth)
{
    float W = 1 / max(SurfaceViewDepth(Input.position.z) * 100, 1e-6);
    float4 Screen = float4(Input.position.xy, W * 2, W);
    DeviceDepth = Screen.z;
    if (scenePass.sceneDepthTextureIndex != 0xffffffffu)
    {
        Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
        float Z = Depth.Load(int3(Input.position.xy, 0));
        DeviceDepth = Z > 0 ? 0.02 / SurfaceViewDepth(Z) : Screen.z;
    }
    clip(10 - abs(rcp(DeviceDepth * 0.5 + 1e-8) - rcp(Screen.z * 0.5 + 1e-8)));
    return Screen;
}

GBufferOutput EncodePortraitFace(VertexOutput Input, float3 BaseColor, float Mask)
{
    float DeviceDepth;
    GetFaceScreen(Input, DeviceDepth);
    return EncodeGBuffer(Input, normalize(Input.normal), saturate(BaseColor), 0, 1,
        Input.tangent.xyz, 0, 1, GBufferFace, saturate(Mask));
}

#endif
