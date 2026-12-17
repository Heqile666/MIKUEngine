#ifndef PORTRAIT_FACE_SHADOW
#define PORTRAIT_FACE_SHADOW
#include "PortraitSpotShadow.hlsli"

#include "PortraitFaceCoverage.hlsli"

// The same set of face-space anchor positions drives the skin of the face
// and both irises. Positive w contains the source group's per-anchor weight.
// The count comes from the asset so a rig may omit unavailable anchors.
float SampleFaceShadow(VertexOutput Input, float3 Forward, SceneLight Light, uint LightIndex)
{
    if (Light.shadowStrength <= 0 || scenePass.shadowTextureIndex == 0xffffffffu) { return 1; }
    uint Count, Height;
    FaceShadowAnchors.GetDimensions(Count, Height);
    if (Light.type != 2u || Height != 1 || Count < 2) { return SampleSceneShadow(Input.worldPosition, Input.normal, LightIndex); }

    // Share samples only between fragments of a single instance. Prefix
    // counts ignore helper and inactive lanes even after the material clip.
    float Bias = PortraitSpotDepthBias(LightIndex);
    bool Shared = WaveActiveAllEqual(Input.instanceID);
    uint Start = Shared ? WavePrefixCountBits(true) : 0u;
    uint Step = Shared ? max(WaveActiveCountBits(true), 1u) : 1u;
    uint Sum = 0, Valid = 0, Smallest = 20000, Largest = 0;
    DrawTransform Model = GetDrawTransform(Input);
    [loop] for (uint I = Start; I < Count; I += Step)
    {
        float4 Anchor = FaceShadowAnchors.Load(int3(I, 0, 0));
        if (Anchor.w <= 0) { continue; }
        float3 P = mul(Model.localToWorld, float4(Anchor.xyz, 1)).xyz;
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
#endif
