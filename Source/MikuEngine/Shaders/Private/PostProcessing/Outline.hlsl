#include "Private/ScreenPass/ScreenPassCommon.hlsli"

float4 OutlinePS(ScreenVertex input) : SV_Target0
{
    Texture2D<float4> color = ResourceDescriptorHeap[passData.colorIndex];
    Texture2D<float> depth = ResourceDescriptorHeap[passData.depthIndex];
    Texture2D<float4> normals = ResourceDescriptorHeap[passData.normalIndex];
    float centerDepth = depth.SampleLevel(linearClamp, input.uv, 0);
    float4 centerNormal = normals.SampleLevel(linearClamp, input.uv, 0);
    float edge = 0.0;
    const float2 directions[4] = {float2(-1, 0), float2(1, 0), float2(0, -1), float2(0, 1)};
    [unroll] for (uint index = 0; index < 4; ++index)
    {
        float2 uv = input.uv + directions[index] * passData.inverseSize * passData.parameters.x;
        float otherDepth = depth.SampleLevel(linearClamp, uv, 0);
        float4 otherNormal = normals.SampleLevel(linearClamp, uv, 0);
        float silhouette = abs(step(0.5, centerNormal.a) - step(0.5, otherNormal.a));
        float normalEdge = length(centerNormal.xyz - otherNormal.xyz) / passData.parameters.y;
        float depthEdge = abs(centerDepth - otherDepth) / max(max(centerDepth, otherDepth), 0.00001);
        edge = max(edge, max(silhouette, min(normalEdge, depthEdge / passData.parameters.z)));
    }
    float4 source = color.SampleLevel(linearClamp, input.uv, 0);
    return float4(lerp(source.rgb, passData.tint.rgb, smoothstep(0.35, 0.9, edge) * 0.85), source.a);
}
