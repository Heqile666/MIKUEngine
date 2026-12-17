#ifndef SURFACE_VIEW_INCLUDED
#define SURFACE_VIEW_INCLUDED

float3 GetSurfaceViewDirection(float3 WorldPosition)
{
    ViewUniforms View = GetViewUniforms();
    if (View.viewToClip[3][2] == 0) { return View.worldToView[2].xyz; }
    float3 Offset = View.cameraPosition.xyz - WorldPosition;
    return Offset * rsqrt(max(dot(Offset, Offset), 1e-12));
}

float3 GetEnvironmentReflection(float3 ToEye, float3 Normal)
{
    float3 Reflected = reflect(-ToEye, Normal);
    return mul((float3x3)GetViewUniforms().worldToReference, Reflected);
}

float SurfaceViewDepth(float DeviceDepth)
{
    float4 Point = mul(GetViewUniforms().clipToView, float4(0, 0, DeviceDepth, 1));
    return -Point.z / max(Point.w, 1e-8);
}

// Signed distance in metres along the viewing ray, positive behind the fragment.
// Zero reverse-Z is the sky. Without an opaque hit, callers keep their deep-water
// or unoccluded behaviour.
bool GetOpaqueSeparation(VertexOutput Input, float3 ToEye, out float Separation)
{
    Separation = 0;
    if (scenePass.sceneDepthTextureIndex == 0xffffffffu) { return false; }
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    float Sample = Depth.Load(int3(Input.position.xy, 0));
    if (Sample <= 0) { return false; }

    float4x4 WorldToView = GetViewUniforms().worldToView;
    float SurfaceZ = -mul(WorldToView, float4(Input.worldPosition, 1)).z;
    Separation = (SurfaceViewDepth(Sample) - SurfaceZ) / max(dot(ToEye, WorldToView[2].xyz), 1e-5);
    return true;
}

#endif
