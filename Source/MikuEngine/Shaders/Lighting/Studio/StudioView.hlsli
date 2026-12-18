#ifndef STUDIO_VIEW_INCLUDED
#define STUDIO_VIEW_INCLUDED

static const float4x4 FlipStudioClipY = float4x4(
    1, 0, 0, 0,
    0,-1, 0, 0,
    0, 0, 1, 0,
    0, 0, 0, 1);

float3 GetStudioCameraPosition()
{
    return mul(GetWorldToStudioMatrix(), float4(GetViewUniforms().cameraPosition.xyz, 1)).xyz;
}

float3 GetStudioRelativePosition(float3 WorldPosition)
{
    return mul((float3x3)GetWorldToStudioMatrix(), WorldPosition - GetViewUniforms().cameraPosition.xyz);
}

float3 GetStudioLocalPosition(VertexOutput Input, float3 LocalPosition)
{
    float3 World = mul(GetDrawTransform(Input).localToWorld, float4(LocalPosition, 1)).xyz;
    return mul(GetWorldToStudioMatrix(), float4(World, 1)).xyz;
}

float3x3 GetStudioHeadBasis(VertexOutput Input, float3 X, float3 Y, float3 Z)
{
    float3x3 LocalToWorld = (float3x3)GetDrawTransform(Input).localToWorld;
    float3x3 Axes = transpose(mul(LocalToWorld, float3x3(X, Y, Z)));
    // Remove scale while keeping the orientation of a mirrored mesh.
    float3x3 UnitAxes = float3x3(Axes[0] * rsqrt(max(1e-12, dot(Axes[0], Axes[0]))),
                                Axes[1] * rsqrt(max(1e-12, dot(Axes[1], Axes[1]))),
                                Axes[2] * rsqrt(max(1e-12, dot(Axes[2], Axes[2]))));
    return mul((float3x3)GetWorldToStudioMatrix(), transpose(UnitAxes));
}

float3 GetStudioNormal(VertexOutput Input)
{
    return mul((float3x3)GetWorldToStudioMatrix(), Input.normal);
}

float4 GetStudioTangent(VertexOutput Input)
{
    float3x3 Basis = (float3x3)GetWorldToStudioMatrix();
    float Handedness = determinant(Basis) < 0 ? -1.0 : 1.0;
    return float4(mul(Basis, Input.tangent.xyz), Handedness * Input.tangent.w);
}

float4x4 GetStudioWorldToView()
{
    return mul(GetViewUniforms().worldToView, GetStudioToWorldMatrix());
}

float4x4 GetStudioViewToWorld()
{
    return mul(GetWorldToStudioMatrix(), GetViewUniforms().viewToWorld);
}

float4x4 GetStudioRelativeToClip()
{
    ViewUniforms View = GetViewUniforms();
    float3x3 Axes = mul((float3x3)View.worldToView, (float3x3)GetStudioToWorldMatrix());
    float4x4 Rotation = float4x4(float4(Axes[0], 0), float4(Axes[1], 0), float4(Axes[2], 0), float4(0, 0, 0, 1));
    float4x4 Projection = mul(View.unjitteredWorldToClip, View.viewToWorld);
    return mul(mul(FlipStudioClipY, Projection), Rotation);
}

float4x4 GetStudioClipToWorld()
{
    return mul(mul(GetWorldToStudioMatrix(), GetViewUniforms().clipToWorld), FlipStudioClipY);
}

float4x4 GetStudioWorldToShadow()
{
    float4x4 ToUV = float4x4(0.5,0,0,0.5, 0,0.5,0,0.5, 0,0,1,0, 0,0,0,1);
    return mul(mul(ToUV, GetViewUniforms().worldToShadow), GetStudioToWorldMatrix());
}
#endif
