#ifndef PORTRAIT_FACE_SHADOW
#define PORTRAIT_FACE_SHADOW
#include "Lighting/Portrait/PortraitSpotShadow.hlsli"
#include "Lighting/BoneTransform.hlsli"

#include "Lighting/Portrait/PortraitFaceCoverage.hlsli"

// The same set of face-space anchor positions drives the skin of the face
// and both irises. Positive w contains the source group's per-anchor weight.
// The count comes from the asset so a rig may omit unavailable anchors.
float SampleFaceShadow(VertexOutput Input, float3 Forward, SceneLight Light, uint LightIndex,
                       float4 Rotation, float3 Offset)
{
    if (draw.skipShadowMaps || Light.shadowStrength <= 0 || scenePass.shadowTextureIndex == 0xffffffffu) { return 1; }
#ifdef MIKU_DEFERRED_LIGHTING
    if (style.FaceShadowAnchors == 0xffffffffu) { return SampleSceneShadow(Input.worldPosition, Input.normal, LightIndex); }
    Texture2D<float4> FaceShadowAnchors = ResourceDescriptorHeap[NonUniformResourceIndex(style.FaceShadowAnchors)];
#endif
    uint Count, Height;
    FaceShadowAnchors.GetDimensions(Count, Height);
    if (Light.type != 2u || Height != 1 || Count < 2) { return SampleSceneShadow(Input.worldPosition, Input.normal, LightIndex); }

    // Share samples only between fragments of a single instance. Prefix
    // counts ignore helper and inactive lanes even after the material clip.
    float Bias = PortraitSpotDepthBias(LightIndex);
    bool Shared = WaveActiveAllEqual(Input.instanceID);
#ifdef MIKU_DEFERRED_LIGHTING
    Shared = Shared && WaveActiveAllEqual(pixelDrawIndex);
#endif
    uint Start = Shared ? WavePrefixCountBits(true) : 0u;
    uint Step = Shared ? max(WaveActiveCountBits(true), 1u) : 1u;
    uint Sum = 0, Valid = 0, Smallest = 20000, Largest = 0;
    DrawTransform Model = GetDrawTransform(Input);
    [loop] for (uint I = Start; I < Count; I += Step)
    {
        float4 Anchor = FaceShadowAnchors.Load(int3(I, 0, 0));
        if (Anchor.w <= 0) { continue; }
        float3 Local = RotateByBone(Anchor.xyz, Rotation) + Offset;
        float3 P = mul(Model.localToWorld, float4(Local, 1)).xyz;
        uint Term = uint(PortraitSpotPCF(P, Forward, Light, FaceShadowTransition, Bias, 2) * Anchor.w * 10000);
        Smallest = min(Smallest, Term);
        Largest = max(Largest, Term);
        Sum += Term;
        Valid += 1;
    }
    if (Shared)
    {
        Sum = WaveActiveSum(Sum);
        Valid = WaveActiveSum(Valid);
        Smallest = WaveActiveMin(Smallest);
        Largest = WaveActiveMax(Largest);
    }
    if (Valid > 2 && Smallest < 20000 && Largest > 0)
    {
        Sum -= Smallest + Largest;
        Valid -= 2;
    }
    float Visibility = Valid > 0 ? saturate(round(float(Sum) * 0.001 / Valid) * 0.1) : 1;
    return lerp(1, Visibility * Visibility, Light.shadowStrength);
}
float SampleFaceShadow(VertexOutput Input, float3 Forward, SceneLight Light, uint LightIndex)
{
    return SampleFaceShadow(Input, Forward, Light, LightIndex, float4(0, 0, 0, 1), 0);
}
#endif
