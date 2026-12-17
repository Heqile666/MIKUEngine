#ifndef PORTRAIT_STRAND_DEPTH_INCLUDED
#define PORTRAIT_STRAND_DEPTH_INCLUDED

// Shadow-casting geometry is unchanged. Only the custom stencil silhouette
// expands in the horizontal plane about the head and shifts with the light.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    ViewUniforms View = GetViewUniforms();
    if (!View.customDepthPass)
    {
        ModifyCasterVertex(Input);
        return;
    }

    float4x4 Model = GetDrawTransform(Input).localToWorld;
    float3 Center = mul(Model, float4(HeadOrigin, 1)).xyz;
    float3 Radial = Input.worldPosition - Center;
    Radial.y = 0;
    Radial *= rsqrt(max(dot(Radial, Radial), 1e-12));
    float4 Clip = Input.position + mul(View.worldToClip, float4(Radial * StrandProjection.w, 0));
    float3 Right = normalize(mul((float3x3)Model, HeadRight));
    float Side = clamp(dot(Right, GetSurfaceViewDirection(Input.worldPosition)), -1, 1);
    float LightX = mul((float3x3)Model, GetPortraitKeyLight().direction).x;
    float2 Shift = float2(StrandProjection.x * LightX + StrandProjection.y * Side, StrandProjection.z);
#ifdef PORTRAIT_STRAND_DEPTH_MASK
    float Mask = StrandDepthMask.SampleLevel(anisotropicWrap, Input.uv, -1).r;
#else
    const float Mask = 1;
#endif
    float2 Focal = float2(View.viewToClip[0][0], View.viewToClip[1][1]);
    float Depth = -mul(View.worldToView, float4(Input.worldPosition, 1)).z;
    Clip.xy -= Clip.w * Focal * Shift * Mask / max(Depth, 1e-5);
    Input.position = Clip;
}

#endif
