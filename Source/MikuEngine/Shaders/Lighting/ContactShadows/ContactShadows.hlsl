// @domain ScreenPass
// @pass ShadingMask
// @surfaceMask true
Texture2D HorizonNoise; // @group("Contact shading") @default(gray)
float2 NoiseOffset = float2(0, 0); // @label("Pattern offset per sample")
float ContactRadius = 0.1875; // @label("Radius / view depth") @range(0, 1)
float ContactStrength = 0.5; // @range(0, 1)

// Reconstruct the visible neighbourhood with the active view. The inverse
// projection handles perspective, orthographic cameras and temporal jitter.
float3 ContactPosition(float2 UV, float DeviceDepth)
{
    float2 NDC = UV * float2(2, -2) + float2(-1, 1);
    float4 P = mul(GetViewUniforms().clipToView, float4(NDC, DeviceDepth, 1));
    return P.xyz / max(1e-7, P.w);
}

#include "HorizonVisibility.hlsli"

#include "DirectionalShadow.hlsli"

// R stores projected key-light visibility. G stores horizon visibility.
float ScreenKeyVisibility(VertexOutput Input, float2 UV, float Depth, ViewUniforms View)
{
    if (!View.hasShadows || View.shadowLightIndex >= View.directionalLightCount ||
        scenePass.sceneNormalTextureIndex == 0xffffffffu) { return 1; }
    Texture2D<float4> Normal = ResourceDescriptorHeap[scenePass.sceneNormalTextureIndex];
    int3 Pixel = int3(Input.position.xy, 0);
    float4 Surface = Normal.Load(Pixel);
    Input.normal = Surface.xyz * 2 - 1;
    uint Receiver = 0xffffffffu;
    if (Surface.a < 0 && scenePass.surfaceMaskTextureIndex != 0xffffffffu)
    {
        Texture2D<float4> Masks = ResourceDescriptorHeap[scenePass.surfaceMaskTextureIndex];
        uint2 Encoded = (uint2)round(Masks.Load(Pixel).ba * 255);
        Receiver = Encoded.x | (Encoded.y << 8u);
        if (Receiver == 0xffffu) { Receiver = 0xffffffffu; }
    }
    float2 Clip = UV * float2(2, -2) + float2(-1, 1);
    float4 P = mul(View.clipToWorld, float4(Clip, Depth, 1));
    Input.worldPosition = P.xyz / P.w;
    return PortraitDirectionalMask(Input, GetSceneLight(View.shadowLightIndex), Receiver, any(Surface.xyz != 0));
}

// Initialize both mask channels before the shadow atlas is available.
float2 AmbientOcclusionPSMain(VertexOutput Input) : SV_Target0
{
    ViewUniforms View = GetViewUniforms();
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    float2 UV = Input.position.xy * View.viewportSize.zw;
    float Z = Depth.Load(int3(Input.position.xy, 0));
    if (Z <= 0) { return 1; }
    return float2(1, PortraitAmbientVisibility(Depth, UV, Z, View));
}

float PSMain(VertexOutput Input) : SV_Target0
{
    ViewUniforms View = GetViewUniforms();
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    float2 UV = Input.position.xy * View.viewportSize.zw;
    float Z = Depth.Load(int3(Input.position.xy, 0));
    if (Z <= 0) { return 1; }
    return ScreenKeyVisibility(Input, UV, Z, View);
}
