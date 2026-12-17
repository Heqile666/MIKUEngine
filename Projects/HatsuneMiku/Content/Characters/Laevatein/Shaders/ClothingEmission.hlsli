float3 GetClothingEmission(VertexOutput Input, bool bInvertFacing)
{
    float2 EdgeUV = Input.uv1;
    float4 Pattern = EdgePattern.SampleLevel(linearMipPointWrap, EdgeUV, 0);
    float Mask = EdgeEmission.SampleLevel(linearMipPointWrap, EdgeUV + Pattern.r, 0).r * EdgeMaskGain;
    float Distance = Pattern.r - (EdgeThreshold * 2.02 - 1.01);
    float Edge = saturate(-Distance);
    float Strength = saturate(Mask * saturate(Distance));
    float3 HotColor = Pattern.rgb * saturate(Mask + Pattern.a) * EdgePatternColor;
    HotColor += EdgeCoreTint * EdgeIntensity;
    float3 EdgeColor = lerp(HotColor, EdgeRimTint * Edge * EdgeIntensity, Edge);
    float Facing = saturate(dot(GetStudioViewDirection(GetStudioRelativePosition(Input.worldPosition)), GetStudioNormal(Input)));
    float3 Glow = EmissiveMap.SampleBias(linearMipPointWrap, Input.uv, -1).rgb * EmissionStrength * EmissionTint;
    return Glow + lerp(EdgeColor, EdgeRimTint, bInvertFacing ? 1 - Facing : Facing) * Strength;
}
