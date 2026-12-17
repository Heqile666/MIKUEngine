#ifndef PORTRAIT_ACCESSORY_INCLUDED
#define PORTRAIT_ACCESSORY_INCLUDED

// Project the accessory into the custom depth and stencil buffer only.
// Direct color, the regular depth pass and the light's shadow atlas retain
// their existing vertex paths.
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
    float3 Up = normalize(mul((float3x3)Model, HeadUp));
    float3 Delta = Input.worldPosition - Center;
    float3 ToEye = normalize(View.cameraPosition.xyz - Center);
    float Facing = 1 - smoothstep(AccessoryExpansion.y, AccessoryExpansion.x, -dot(ToEye, Up));
    float Falloff = 1 - saturate((length(Delta) - AccessoryExpansion.z) * 100);
    float3 Expansion = normalize(Delta) * (Facing * Falloff * AccessoryExpansion.w);
    float4 Clip = Input.position + mul(View.worldToClip, float4(Expansion, 0));

    // Light projection is relative to the two model axes in the capture.
    // Depth comes from the unexpanded position. Both lengths are in metres.
    float3 L = GetPortraitKeyLight().direction;
    float2 Axis = mul((float3x3)Model, L).xy;
    float2 Shift = Axis * AccessoryProjection.xz + AccessoryProjection.yw;
    float2 Focal = float2(View.viewToClip[0][0], View.viewToClip[1][1]);
    float Depth = -mul(View.worldToView, float4(Input.worldPosition, 1)).z;
    Clip.xy -= Clip.w * Focal * Shift / max(Depth, 1e-5);
    Input.position = Clip;
}

#endif
