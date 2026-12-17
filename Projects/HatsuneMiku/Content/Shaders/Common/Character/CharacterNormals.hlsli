#ifndef CHARACTER_NORMALS_INCLUDED
#define CHARACTER_NORMALS_INCLUDED

float3x3 GetTangentBasis(float3 Normal, float4 Tangent)
{
    return float3x3(Tangent.xyz, cross(Normal, Tangent.xyz) * Tangent.w, Normal);
}

float3 DecodeNormalXY(float2 Encoded)
{
    float2 XY = Encoded * 2.0 - 1.0;
    return float3(XY, max(1e-16, sqrt(1 - saturate(dot(XY, XY)))));
}

float3 NormalizeCharacterDirection(float3 Direction)
{
    return Direction * rsqrt(max(1.1754944e-38, dot(Direction, Direction)));
}

float3 GetCharacterNormal(float2 Encoded, float3x3 Basis, bool bFrontFace)
{
    return NormalizeCharacterDirection(mul(DecodeNormalXY(Encoded), Basis)) * (bFrontFace ? 1.0 : -1.0);
}

// Retain the studio octahedral fold before converting into world-space normals.
// Alpha zero is reserved for uncovered pixels. The next two bits identify the surface.
float4 EncodeCharacterNormal(float3 Normal, float Category)
{
    Normal = normalize(Normal);
    float2 Oct = Normal.xz / dot(1.0, abs(Normal));
    if (Normal.y <= 0)
    {
        Oct = (1 - abs(Oct.yx)) * float2(Oct.x >= 0 ? 1 : -1, Oct.y >= 0 ? 1 : -1);
    }
    float3 World = normalize(mul((float3x3)GetStudioToWorldMatrix(), DecodeOctahedralNormal(Oct * 0.5 + 0.5)));
    return float4(World * 0.5 + 0.5, 1 + Category);
}
#endif
