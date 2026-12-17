#ifndef PORTRAIT_OUTLINE
#define PORTRAIT_OUTLINE

// Back-face outline. BA encodes an octahedral tangent-space direction.
// Only its projection into the view plane contributes to line width.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    ViewUniforms View = GetViewUniforms();
    if (View.shadowDepthPass) { return; }

    float4 Weights = Input.MaterialWeights;
    float2 XY = Weights.ba * 2 - 1;
    float Z = 1 - dot(abs(XY), float2(1, 1));
    XY -= float2(XY.x >= 0 ? 1 : -1, XY.y >= 0 ? 1 : -1) * max(-Z, 0);
    float3 Axis = normalize(float3(XY, Z));
    float3 Bitangent = cross(Input.normal, Input.tangent.xyz) * Input.tangent.w;
#ifdef PORTRAIT_NORMALIZE_BITANGENT
    Bitangent *= rsqrt(max(dot(Bitangent, Bitangent), 1e-16));
#endif
    float3 Direction = Axis.x * Input.tangent.xyz + Axis.y * Bitangent + Axis.z * Input.normal;
    float3 Right = View.worldToView[0].xyz;
    float3 Up = View.worldToView[1].xyz;
    float3 Planar = dot(Direction, Right) * Right + dot(Direction, Up) * Up;

    // The captured material curve uses view depth in metres and the tangent
    // of the horizontal half-FOV. Its result and the ray offset are in cm.
    float3 Relative = Input.worldPosition - View.cameraPosition.xyz;
    // Use the unexpanded vertex's clip W, just as the width curve does.
    // Orthographic W is constant, so recover depth from clip Z instead.
    float Depth = Input.position.w;
    if (View.viewToClip[3][3] >= 1)
    {
        float4 Point = mul(View.clipToView, Input.position);
        Depth = -Point.z / Point.w;
    }
    float TanHalfFov = rcp(View.viewToClip[0][0]);
    float Ratio = 0.4069 / TanHalfFov;
    float NearScale = clamp(Ratio, 0, 4) * 0.4;
    float Distance = clamp(Depth, NearScale, Ratio * 2.3);
    float Curve = (Distance - NearScale) / (Ratio * 4 - NearScale) * -0.16000003 + 0.91;
    float Attenuation = Curve <= 2.980233e-8 ? 0 : exp2(log2(Curve) * 8.4);

#ifdef PORTRAIT_UNMASKED_OUTLINE
    const float Mask = 0;
#elif defined(PORTRAIT_CLAMPED_OUTLINE)
    float Mask = SurfaceMasks.SampleLevel(anisotropicClamp, Input.uv, -1).r;
#else
    float Mask = SurfaceMasks.SampleLevel(anisotropicWrap, Input.uv, -1).r;
#endif
    float Width = Weights.r * OutlineSettings.z * (1 - 0.3 * saturate(Mask));
    float Bias = (1 - Weights.g) * OutlineSettings.x + OutlineSettings.y;
    precise float3 PlanarOffset = (Planar * Width) * (TanHalfFov * (Distance * Attenuation));
    precise float3 Offset = normalize(Relative) * Bias + PlanarOffset;
    // Preserve the undeformed interpolants for shading the original surface.
    Input.position += mul(View.worldToClip, float4(Offset * 0.01, 0));
}

// The outline PS applies the inverse projection to SV_Position. Keep the
// original vertex position for texture gradients and shadow reception.
float3 GetOutlineRelativePosition(VertexOutput Input)
{
    ViewUniforms View = GetViewUniforms();
    float2 Clip = Input.position.xy * View.viewportSize.zw * float2(2, -2) + float2(-1, 1);
    float4 World = mul(View.clipToWorld, float4(Clip, Input.position.z, 1));
    float3 Relative = World.xyz / World.w - View.cameraPosition.xyz;
    return mul((float3x3)View.worldToReference, Relative) * 100;
}

#endif
