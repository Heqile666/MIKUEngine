#include "Public/MeshSurface.hlsli"
#include "Private/PostProcessing/TemporalVelocity.hlsli"

float4 MeshVelocityPS(VertexOutput input) : SV_Target0
{
    // Recover clip W from the rasterized depth, after any material expansion.
    // The previous delta uses the same perspective interpolation as the silhouette.
    ViewUniforms view = GetViewUniforms();
    float2 uv = input.position.xy * view.viewportSize.zw;
    float3 ndc = float3(uv * float2(2, -2) + float2(-1, 1), input.position.z);
    float4 delta = input.previousClipDelta;
    float currentW = rcp(mul(view.clipToView, float4(ndc, 1)).w);
    float previousW = currentW + delta.w;
    if (previousW <= 0) { return 0; }
    float3 velocity = (ndc * delta.w - delta.xyz) / previousW;
    uint depthBits = asuint(velocity.z);
    return float4(EncodeVelocity(velocity.xy), float2(depthBits >> 16, depthBits & 65534u) / 65535);
}
