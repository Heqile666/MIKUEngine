#define MIKU_DEFERRED_LIGHTING
#include "MeshSurface.hlsli"
#include "MeshLighting.hlsli"
#include "GBuffer.hlsli"
#include "Shared/DeferredMaterial.h"
#include "Lighting/SurfaceView.hlsli"

// Material constants are selected per pixel. Textures use non-uniform descriptor
// indices at the sample sites, since a wave may straddle multiple materials.
static uint pixelDrawIndex;
static DeferredMaterial style;
#define MIKU_VALUE(Type, Name) static Type Name;
#define MIKU_TEXTURE(Type, Name)
#include "Shared/DeferredMaterial.inc"
#undef MIKU_TEXTURE
#undef MIKU_VALUE
#include "Lighting/Portrait/PortraitFaceShadow.hlsli"
#include "Lighting/Portrait/PortraitSpot.hlsli"
#include "Lighting/Portrait/PortraitProbe.hlsli"
#include "Lighting/DiskLighting.hlsli"

struct SurfaceSample
{
    VertexOutput Input;
    float3 BaseColor;
    float3 Emission;
    float Metallic;
    float Roughness;
    float Mask;
    float Occlusion;
    float Anisotropy;
    uint Profile;
};

SurfaceSample LoadSurface(float4 Position, bool Reflections)
{
    int3 Pixel = int3(Position.xy, 0);
    Texture2D<float4> Materials = ResourceDescriptorHeap[scenePass.gBufferIndices[1]];
    float4 Material = Materials.Load(Pixel);
    uint Profile = uint(round(Material.a * 255));
    if (Profile == 0 || (Reflections && Profile == GBufferDefaultLit)) { discard; }

    Texture2D<float4> Normals = ResourceDescriptorHeap[scenePass.gBufferIndices[0]];
    Texture2D<float4> Colors = ResourceDescriptorHeap[scenePass.gBufferIndices[2]];
    Texture2D<float4> Tangents = ResourceDescriptorHeap[scenePass.gBufferIndices[3]];
    Texture2D<uint2> Draws = ResourceDescriptorHeap[scenePass.gBufferIndices[4]];
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    uint2 IDs = Draws.Load(Pixel);
    pixelDrawIndex = IDs.x;
    StructuredBuffer<DrawData> Records = ResourceDescriptorHeap[bindings.drawBuffer];
    StructuredBuffer<DeferredMaterial> Styles = ResourceDescriptorHeap[bindings.materialBuffer];
    draw = Records[IDs.x];
    style = Styles[IDs.x];
#define MIKU_VALUE(Type, Name) Name = style.Name;
#define MIKU_TEXTURE(Type, Name)
#include "Shared/DeferredMaterial.inc"
#undef MIKU_TEXTURE
#undef MIKU_VALUE

    ViewUniforms View = GetViewUniforms();
    float Z = Depth.Load(Pixel);
    float2 NDC = Position.xy * View.viewportSize.zw * float2(2, -2) + float2(-1, 1);
    float4 World = mul(View.clipToWorld, float4(NDC, Z, 1));
    float4 Base = Colors.Load(Pixel);
    float4 Packed = Tangents.Load(Pixel);
    float4 T = Packed * 2 - 1;
    SurfaceSample S = (SurfaceSample)0;
    S.Input.position = float4(Position.xy, Z, World.w);
    S.Input.worldPosition = World.xyz / World.w;
    S.Input.normal = normalize(Normals.Load(Pixel).xyz * 2 - 1);
    S.Input.instanceID = IDs.y;
    if (Profile == GBufferDiskLit)
    {
        S.Emission = Packed.rgb * exp2(round(Packed.a * 255) - 128);
    }
    else
    {
        S.Input.tangent = float4(normalize(T.xyz), 1);
        S.Anisotropy = abs(T.w) < 0.004 ? 0 : T.w;
    }
    S.BaseColor = Base.rgb;
    S.Occlusion = Base.a;
    S.Metallic = Material.r;
    S.Mask = Material.g;
    S.Roughness = Material.b;
    S.Profile = Profile;
    return S;
}

// Local point lights precede the projected directional shadow. Portrait
// spot lights and the stage direct light are evaluated after that projection.
float4 ShadeCartoonLights(SurfaceSample S, bool SpotLights)
{
    VertexOutput Input = S.Input;
    float3 N = Input.normal;
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float3 Color = 0;
    [loop] for (uint Index = GetViewUniforms().directionalLightCount; Index < scenePass.lightCount; ++Index)
    {
        SceneLight Light = GetSceneLight(Index);
        if (Light.intensity <= 0 || (Light.type == 2u) != SpotLights) { continue; }
        float Visibility;
        if (S.Profile == GBufferFace)
        {
            float3 Axis = RotateByBone(HeadForwardLocal, HeadRotation);
            float3 Forward = normalize(mul((float3x3)GetDrawTransform(Input).localToWorld, Axis));
            Visibility = SampleFaceShadow(Input, Forward, Light, Index, HeadRotation,
                                          BoneOffset(HeadOrigin, HeadPosition, HeadRotation));
        }
        else
        {
            Visibility = SamplePortraitSpotShadow(Input.worldPosition, N, Light, Index,
                                                   S.Profile == GBufferHair ? 166.666656 : 149.999985);
        }
        Color += EvaluatePortraitLight(Index, Input, Light, N, V, S.BaseColor, S.Metallic,
                                       S.Roughness, Input.tangent.xyz, S.Anisotropy,
                                       S.Profile == GBufferPearl ? GBufferCloth : S.Profile, S.Mask, Visibility);
    }
    // In-scattering is added once by the forward color layer.
    return SurfaceOutput(Color * StageOpaqueFog(Input.worldPosition, FogHeight).a, 1);
}

float4 DeferredLocalLightsPS(float4 Position : SV_Position) : SV_Target0
{
    SurfaceSample S = LoadSurface(Position, false);
    // Initialize all covered pixels before additive lighting. Sky is discarded
    // by LoadSurface, so background color never leaks into opaque geometry.
    if (S.Profile == GBufferDefaultLit || S.Profile == GBufferDiskLit) { return float4(0, 0, 0, 1); }
    return ShadeCartoonLights(S, false);
}

float4 DeferredLightingPS(float4 Position : SV_Position) : SV_Target0
{
    SurfaceSample S = LoadSurface(Position, false);
    VertexOutput Input = S.Input;
    float3 N = Input.normal;
    if (S.Profile == GBufferDefaultLit)
    {
        return SurfaceOutput(S.BaseColor * EvaluateDefaultLighting(Input.worldPosition, N), 1);
    }

    if (S.Profile == GBufferDiskLit)
    {
        float3 Radiance = S.Emission + EvaluateDiskLighting(Input, N, S.BaseColor, S.Mask, S.Roughness);
        float4 Fog = StageOpaqueFog(Input.worldPosition, FogHeight);
        return SurfaceOutput(Radiance * Fog.a + Fog.rgb, 1);
    }
    return ShadeCartoonLights(S, true);
}

float4 DeferredReflectionsAndSkyLightingPS(float4 Position : SV_Position) : SV_Target0
{
    SurfaceSample S = LoadSurface(Position, true);
    VertexOutput Input = S.Input;
    float AO = S.Occlusion;
    if (S.Profile != GBufferDiskLit && scenePass.sceneShadingMaskTextureIndex != 0xffffffffu)
    {
        Texture2D<float2> Masks = ResourceDescriptorHeap[scenePass.sceneShadingMaskTextureIndex];
        AO *= Masks.Load(int3(Position.xy, 0)).g;
    }
    float3 Color = 0;
    if (S.Profile == GBufferPearl) { Color += SamplePortraitIrradiance(Input.normal) * ProbeScale * S.BaseColor * ((1 - S.Metallic) * AO); }
    if (style.ReflectionCube != 0xffffffffu && style.EnvironmentBRDF != 0xffffffffu)
    {
        float3 F0 = lerp((S.Profile == GBufferPearl || S.Profile == GBufferDiskLit) ? 0.64 * S.Mask : 0.04, S.BaseColor, S.Metallic);
        Color += EvaluateSphereProbe(Input, Input.normal, F0, S.Roughness, Input.tangent.xyz, S.Anisotropy, AO);
    }
    return float4(max(0, Color) * StageOpaqueFog(Input.worldPosition, FogHeight).a, 0);
}
