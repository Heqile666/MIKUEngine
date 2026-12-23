#ifndef PORTRAIT_VIEW_INPUTS
#define PORTRAIT_VIEW_INPUTS

#include "PortraitKeyLight.hlsli"
#include "Lighting/ContactShadows/DirectionalShadow.hlsli"

struct FPortraitInputs
{
    float4 Tangent, Normal, Weights, UVPair;
    float4 Model1, Model2, Model3, Model4;
    float4 RelativePosition, ViewRight, ViewUp, ViewForward;
    float4 Screen, KeyEnergy, KeyDirection, Visibility, Camera, Center;
    float4 Viewport, Animation, Projection, Environment, FaceSign, LinearDepth;
};

// Material programs work in centimetres, with positive Z up. Keep all of
// their vectors in the same basis, including the tangent frame's handedness.
FPortraitInputs GetPortraitGeometry(VertexOutput Input, bool FrontFace)
{
    FPortraitInputs P = (FPortraitInputs)0;
    ViewUniforms View = GetViewUniforms();
    float3x3 R = (float3x3)View.worldToReference;
    P.Tangent = float4(mul(R, Input.tangent.xyz), 0);
    P.Normal = float4(mul(R, Input.normal), Input.tangent.w * sign(determinant(R)));
    P.Weights = Input.MaterialWeights;
    P.UVPair = float4(Input.uv, Input.uv1);
    P.FaceSign.x = FrontFace ? 1 : -1;

    P.ViewRight.xyz = mul(R, View.worldToView[0].xyz);
    P.ViewUp.xyz = mul(R, View.worldToView[1].xyz);
    P.ViewForward.xyz = mul(R, -View.worldToView[2].xyz);
    P.RelativePosition.xyz = mul(R, Input.worldPosition - View.cameraPosition.xyz) * 100;
    P.Camera.xyz = mul(R, View.cameraPosition.xyz) * 100;
    float ViewZ = max(1e-4, dot(P.RelativePosition.xyz, P.ViewForward.xyz));
    P.Screen = float4(Input.position.xy, 2 / ViewZ, rcp(ViewZ));
    P.Viewport = View.viewportSize;
    float2 Focal = float2(View.viewToClip[0][0], View.viewToClip[1][1]);
    P.Projection = float4(rcp(Focal), Focal);
    P.Animation = float4(View.sampleIndex, 0, View.worldTimeSeconds, 0);
    return P;
}

// Only the forward color and outline programs need the light and visibility buffers.
void SetPortraitLighting(inout FPortraitInputs P, VertexOutput Input, float Reception)
{
    ViewUniforms View = GetViewUniforms();
    float3x3 R = (float3x3)View.worldToReference;
    SceneLight Key = GetPortraitKeyLight();
    P.KeyDirection.xyz = mul(R, Key.direction);
    P.KeyEnergy.rgb = Key.color * Key.intensity;
    float Shadow = View.hasShadows && Reception > 0 ? lerp(1, PortraitDirectionalMask(Input, Key), Reception) : 1;
    P.Visibility = float4(1, 0, Shadow, 1);
    if (scenePass.sceneShadingMaskTextureIndex != 0xffffffffu)
    {
        Texture2D<float2> Masks = ResourceDescriptorHeap[scenePass.sceneShadingMaskTextureIndex];
        P.Visibility.w = Masks.Load(int3(Input.position.xy, 0)).y;
    }
}

FPortraitInputs GetPortraitViewInputs(VertexOutput Input, bool FrontFace, float Reception = 1)
{
    FPortraitInputs P = GetPortraitGeometry(Input, FrontFace);
    SetPortraitLighting(P, Input, Reception);
    return P;
}

// The outline pixel program reads the directional visibility pass. Some
// materials project the undeformed surface, others sample the raster pixel.
float SamplePortraitVisibility(VertexOutput Input, bool ProjectSurface)
{
    // Expanded outlines can project onto a different receiver in the visibility pass.
    if (draw.skipShadowMaps) { return 1; }
    if (scenePass.sceneShadingMaskTextureIndex == 0xffffffffu)
    {
        if (!GetViewUniforms().hasShadows) { return 1; }
        return PortraitDirectionalMask(Input, GetPortraitKeyLight());
    }
    Texture2D<float2> Mask = ResourceDescriptorHeap[scenePass.sceneShadingMaskTextureIndex];
    if (!ProjectSurface) { return Mask.Load(int3(Input.position.xy, 0)).r; }
    float4 Clip = mul(GetViewUniforms().worldToClip, float4(Input.worldPosition, 1));
    float2 UV = Clip.xy / Clip.w * float2(0.5, -0.5) + 0.5;
    return Mask.SampleLevel(pointClamp, UV, 0).r;
}

#endif
