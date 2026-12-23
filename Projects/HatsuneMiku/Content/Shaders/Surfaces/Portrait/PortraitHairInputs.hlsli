#ifndef PORTRAIT_HAIR_INPUTS
#define PORTRAIT_HAIR_INPUTS

#include "Lighting/SurfaceView.hlsli"
#include "Lighting/Portrait/PortraitSpot.hlsli"
#include "Lighting/Portrait/PortraitSpotShadow.hlsli"
#include "Lighting/Portrait/PortraitProbe.hlsli"
#include "PortraitSurfaceInputs.hlsli"

// Use the depth and stencil views of the accessory pass. The shader compares
// the nearest depth with the strand in centimetres and fades across one cm.
float HairAccessoryVisibility(VertexOutput Input, FPortraitInputs P)
{
    if (scenePass.customDepthTextureIndex == 0xffffffffu ||
        scenePass.customStencilTextureIndex == 0xffffffffu) { return 1; }
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.customDepthTextureIndex];
    Texture2D<uint2> Stencil = ResourceDescriptorHeap[scenePass.customStencilTextureIndex];
    float2 UV = Input.position.xy * P.Viewport.zw;
    uint4 Flags = Stencil.GatherGreen(pointClamp, UV);
    float Free = 1 - dot(float4((Flags >> 5u) & 1u), float4(0.25, 0.25, 0.25, 0.25));
    float DepthZ = Depth.Load(int3(int2(Input.position.xy), 0));
    float Distance = abs(100 * SurfaceViewDepth(DepthZ) - rcp(P.Screen.w));
    return lerp(Free, 1, saturate(Distance - 20));
}

// Evaluate the height ramp in the mesh's local units. The normal matrix
// transposed is the inverse of the linear part of localToWorld.
float GetHairHeightRamp(VertexOutput Input)
{
    DrawTransform Transform = GetDrawTransform(Input);
    float3 Origin = mul(Transform.localToWorld, float4(0, 0, 0, 1)).xyz;
    float Height = mul(Input.worldPosition - Origin, (float3x3)Transform.normalToWorld).y;
    float Extent = max(HairHeightRange.y - HairHeightRange.x, 1e-5);
    return saturate(((Height - HairHeightRange.x) / Extent - 0.2) / 0.8);
}

FPortraitInputs GetHairInputs(VertexOutput Input, bool FrontFace, float Reception = 1)
{
    FPortraitInputs P = GetPortraitInputs(Input, FrontFace, Reception);
    float4x4 Model = GetDrawTransform(Input).localToWorld;
    float3x3 R = (float3x3)GetViewUniforms().worldToReference;
    float3 Origin = mul(R, mul(Model, float4(HeadOrigin, 1)).xyz) * 100;
    float3x3 Transform = mul(R, (float3x3)Model);
    P.Model1 = float4(Input.StrandUV, 0, 0);
    P.Model2 = float4(normalize(mul(Transform, HeadUp)), Origin.x);
    P.Model3 = float4(normalize(mul(Transform, HeadForward)), Origin.y);
    P.Model4 = float4(normalize(mul(Transform, HeadRight)), Origin.z);
    return P;
}

// Color, camera depth and custom stencil can use different tip fades.
float GetHairCoverage(VertexOutput Input, float Dissolve)
{
    if (Dissolve <= 0) { return 1; }
    float Group = CoverageMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias() + MaskMipBias).g;
    float Length = saturate(lerp(FadeLength.x, FadeLength.y, Group) * Input.StrandUV.y);
    float Fade = Dissolve * pow(Length, max(0.01, lerp(FadePower.x, FadePower.y, Group)));
    uint Width, Height;
    DitherNoise.GetDimensions(Width, Height);
    float Noise = DitherNoise.SampleBias(anisotropicWrap, Input.position.xy / float2(Width, Height), MaterialMipBias() + MaskMipBias).r;
    uint2 Pixel = uint2(Input.position.xy + GetViewUniforms().sampleIndex);
    float Threshold = (Noise + (Pixel.x + Pixel.y * 2u) % 5u) * 0.16665;
    float Coverage = Fade > 0.99 ? 0 : 1 + (Threshold - 1.49900007) * Fade;
    return Coverage - 0.3333;
}


float GetHairCoverage(VertexOutput Input)
{
    // Both directional and spot casters use the full strand silhouette.
    if (GetViewUniforms().shadowDepthPass) { return 1; }
    return GetHairCoverage(Input, TipDissolve);
}

float3 GetHairNormal(VertexOutput Input, bool bFrontFace)
{
    float2 XY = NormalMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()).rg * 2 - 1;
    // Scale the XY slope after reconstructing Z, so high strengths keep
    // a positive normal component at the edges of the lock.
    float Z = sqrt(saturate(1 - dot(XY, XY)));
    float3 N = Input.normal;
    float3 T = Input.tangent.xyz;
    float3 B = cross(N, T) * Input.tangent.w;
    return normalize(N * Z + (T * XY.x + B * XY.y) * NormalStrength) * (bFrontFace ? 1 : -1);
}

// Reproduce the 10-bit normal target used by the shadow projection.
float3 HairGBufferNormal(float3 Surface)
{
    float3 Packed = round(saturate(Surface * 0.5 + 0.5) * 1023);
    return normalize(Packed * (2.0 / 1023) - 1);
}

FPortraitInputs GetLitHairInputs(VertexOutput Input, bool FrontFace)
{
    FPortraitInputs P = GetHairInputs(Input, FrontFace, 0);
    // Shadow projection sees the perturbed normal. The original tangent frame
    // is still consumed separately by the strand shading program.
    if (GetViewUniforms().hasShadows && !draw.skipShadowMaps)
    {
        Input.normal = HairGBufferNormal(GetHairNormal(Input, true));
        float Shadow = PortraitDirectionalMask(Input, GetPortraitKeyLight());
        P.Visibility.z = round(saturate(Shadow) * 255) / 255;
    }
    return P;
}

float4 HairDepthNormals(VertexOutput Input, bool bFrontFace : SV_IsFrontFace) : SV_Target0
{
    // The hair GBuffer stores log pre-exposure in D.a (UNORM8).
    const float PreExposure = 1.0;
    float Encoded = saturate(0.5 + log2(PreExposure + 1.0 / 256) / 16);
    float MaterialTag = -(2 + round(Encoded * 255) / 256);
    return float4(GetHairNormal(Input, bFrontFace) * 0.5 + 0.5, MaterialTag);
}

float3 GetStrandDye(float Distance, float Group)
{
    float Along = pow(saturate(lerp(1.3, 1.5, Group) * Distance), lerp(2.5, 4, Group));
    return 1 + Along * (float3(-0.50, -0.70659, -0.98686) + Along * float3(-0.10, -0.052947, -0.01314));
}

struct FHairChannels
{
    float3 BaseColor;
    float3 Normal;
    float3 Tangent;
    float Anisotropy;
};

static const float HairMaterialMask = 16.0 / 255;

FHairChannels GetHairChannels(VertexOutput Input)
{
    float4 Albedo = BaseColorMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias()) * draw.baseColorFactor;
    float3 GBufferBase = Albedo.rgb;
    if (Input.StrandUV.y > 0)
    {
        float Group = CoverageMap.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias() + MaskMipBias).g;
        GBufferBase *= GetStrandDye(Input.StrandUV.y, Group);
    }
    // Local lighting uses the original strand orientation on both faces.
    float3 N = GetHairNormal(Input, true);
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float4 Layers = LayerMasks.SampleBias(anisotropicWrap, Input.uv, MaterialMipBias());
    float3 T = normalize(Input.tangent.xyz);
    float4x4 Model = GetDrawTransform(Input).localToWorld;
    float3 Origin = mul(Model, float4(HeadOrigin, 1)).xyz;
    float3 Up = normalize(mul((float3x3)Model, HeadUp));
    float3 Forward = normalize(mul((float3x3)Model, HeadForward));
    float3 Radial = normalize(Input.worldPosition - Origin - HeadOffset * Up);
    // The fringe transition follows the head in object space. The ray
    // distance term uses the original centimetre-scale falloff in metres.
    if (FringeStrength > 0)
    {
        float3 Center = Origin + 0.03 * Up;
        float3 Local = normalize(Input.worldPosition - Center);
        float Vertical = saturate(dot(Local, Up));
        float Mask = smoothstep(0.2, 1, saturate(dot(Local, Forward))) *
            smoothstep(-2, 1, Vertical) * smoothstep(FringeSide, 1, 1 - Vertical);
        float3 Eye = GetViewUniforms().cameraPosition.xyz;
        float3 ToEye = Eye - Center;
        float Along = dot(ToEye, V);
        float Radius2 = max(0, dot(ToEye, ToEye) - Along * Along);
        float Hit = sqrt(max(0.0004 - Radius2, 0)) + Along;
        float Coverage = (1 - smoothstep(0, 0.0121, Radius2)) * step(0, Hit) *
            smoothstep(0, 0.20, 0.095 + Hit - length(Eye - Input.worldPosition));
        float Weight = Mask * Coverage * (1 - smoothstep(0.10, 0.21, length(Input.worldPosition - Origin)));
        GBufferBase = lerp(GBufferBase, FringeTint, 0.5 * Weight);
    }
    float3 GVolume = lerp(Input.normal, Radial, Layers.g + Layers.b);
    float FacingMask = smoothstep(FacingRange.x, FacingRange.y, saturate(dot(GVolume, V)));

    FHairChannels Channels;
    Channels.BaseColor = saturate(GBufferBase);
    Channels.Normal = N;
    Channels.Tangent = normalize(cross(cross(N, T), N));
    Channels.Anisotropy = min(FacingMask * Layers.r, 0.75);
    return Channels;
}

GBufferOutput EncodeHairSurface(VertexOutput Input)
{
    FHairChannels Channels = GetHairChannels(Input);
    return EncodeGBuffer(Input, Channels.Normal, Channels.BaseColor, 0, 1,
        Channels.Tangent, Channels.Anisotropy, 1, GBufferHair, HairMaterialMask);
}

float3 EvaluateHairSpots(VertexOutput Input)
{
    FHairChannels Channels = GetHairChannels(Input);
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 BaseColor = PortraitStoredColor(Channels.BaseColor);
    float3 GNormal = HairGBufferNormal(Channels.Normal);
    float4 GBufferF = round(saturate(float4(Channels.Tangent, Channels.Anisotropy) * 0.5 + 0.5) * 255) / 255;
    float3 SpotTangent = normalize(GBufferF.rgb * 2 - 1);
    float3 Color = 0;
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.intensity <= 0) { continue; }
        float Visibility = SamplePortraitSpotShadow(Input.worldPosition, GNormal, Light, Index, 166.666656);
        Color += EvaluatePortraitLight(Index, Input, Light, GNormal, V, BaseColor,
            0, 1, SpotTangent, GBufferF.a * 2 - 1, 2u, HairMaterialMask, Visibility);
    }
    Color += EvaluatePortraitProbe(Input, GNormal, BaseColor, 1, 0, SpotTangent, GBufferF.a * 2 - 1, 1);
    return Color;
}
#endif
