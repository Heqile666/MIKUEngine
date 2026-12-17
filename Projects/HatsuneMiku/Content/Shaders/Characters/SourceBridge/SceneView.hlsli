#ifndef MIKU_CAPTURE_SCENE_VIEW
#define MIKU_CAPTURE_SCENE_VIEW

// Imported coordinate conventions. Camera matrices and image extents come from SceneView.
float4x4 SourceFlipClipY()
{
    return float4x4(1,0,0,0, 0,-1,0,0, 0,0,1,0, 0,0,0,1);
}

float3 SourceCameraPosition()
{
    return mul(SOURCE_ABSOLUTE_FROM_PROJECT, float4(GetViewUniforms().cameraPosition.xyz, 1)).xyz;
}

float3 SourceRelativeWorldPosition(float3 world)
{
    return mul((float3x3)SOURCE_ABSOLUTE_FROM_PROJECT, world - GetViewUniforms().cameraPosition.xyz);
}

float3 SourceReferenceWorldPosition(VertexOutput input, float3 reference)
{
    float3 local = mul(PROJECT_FROM_SOURCE_REFERENCE, float4(reference, 1)).xyz;
    return mul(GetDrawTransform(input).localToWorld, float4(local, 1)).xyz;
}

float3 SourceRelativeReferencePosition(VertexOutput input, float3 reference)
{
    return SourceRelativeWorldPosition(SourceReferenceWorldPosition(input, reference));
}

float4x4 SourceWorldToView()
{
    return mul(GetViewUniforms().worldToView, PROJECT_FROM_SOURCE_ABSOLUTE);
}

float4x4 SourceViewToWorld()
{
    return mul(SOURCE_ABSOLUTE_FROM_PROJECT, GetViewUniforms().viewToWorld);
}

float4x4 SourceViewToClip()
{
    return mul(SourceFlipClipY(), GetViewUniforms().viewToClip);
}

float4x4 SourceClipToView()
{
    return mul(GetViewUniforms().clipToView, SourceFlipClipY());
}

float4x4 SourceWorldToClip(bool jittered)
{
    ViewUniforms view = GetViewUniforms();
    float4x4 projection = jittered ? view.worldToClip : view.unjitteredWorldToClip;
    return mul(mul(SourceFlipClipY(), projection), PROJECT_FROM_SOURCE_ABSOLUTE);
}

float4x4 SourceRelativeToClip(bool jittered)
{
    ViewUniforms view = GetViewUniforms();
    float3x3 directions = mul((float3x3)view.worldToView, (float3x3)PROJECT_FROM_SOURCE_ABSOLUTE);
    float4x4 rotation = float4x4(float4(directions[0], 0), float4(directions[1], 0),
                               float4(directions[2], 0), float4(0, 0, 0, 1));
    float4x4 projection = jittered ? view.viewToClip : mul(view.unjitteredWorldToClip, view.viewToWorld);
    return mul(mul(SourceFlipClipY(), projection), rotation);
}

float4x4 SourceClipToWorld(bool jittered)
{
    ViewUniforms view = GetViewUniforms();
    float4x4 projection = jittered ? view.clipToWorld : view.unjitteredClipToWorld;
    return mul(mul(SOURCE_ABSOLUTE_FROM_PROJECT, projection), SourceFlipClipY());
}

float4 SourceLinearDepthParameters()
{
    float4 depth = GetViewUniforms().depthReconstruction;
    return float4(depth.w / depth.z - 1, 1, depth.x, depth.y);
}

float4 SourceNearFarParameters()
{
    float4 depth = GetViewUniforms().depthReconstruction;
    return float4(-1, depth.z, depth.w, 1.0 / depth.w);
}

float4x4 SourcePrimaryShadowTransform(uint slot)
{
    ViewUniforms view = GetViewUniforms();
    if (!view.hasShadows || slot != 0u) { return (float4x4)0; }
    float4x4 bias = float4x4(.5,0,0,.5, 0,.5,0,.5, 0,0,1,0, 0,0,0,1);
    return mul(mul(bias, view.worldToShadow), PROJECT_FROM_SOURCE_ABSOLUTE);
}

float4 SourcePrimaryShadowDirection(uint slot)
{
    ViewUniforms view = GetViewUniforms();
    if (!view.hasShadows || slot != 0u) { return 0; }
    return float4(mul((float3x3)SOURCE_ABSOLUTE_FROM_PROJECT, GetSceneLight(view.shadowLightIndex).direction), 0);
}

float4 SourcePrimaryShadowBias(uint slot)
{
    ViewUniforms view = GetViewUniforms();
    if (!view.hasShadows || slot != 0u) { return 0; }
    return float4(GetSceneLight(view.shadowLightIndex).shadowBias, SOURCE_SHADOW_GROUP_TAG);
}

float4 SourcePrimaryShadowRect(uint slot)
{
    return slot == 0u ? GetViewUniforms().shadowAtlasTransform : 0;
}

float4 SourceShadowAtlasSize()
{
    if (!GetViewUniforms().hasShadows) { return 1; }
    Texture2D<float> atlas = ResourceDescriptorHeap[scenePass.shadowTextureIndex];
    uint width, height;
    atlas.GetDimensions(width, height);
    return float4(1.0 / width, 1.0 / height, width, height);
}
#endif
