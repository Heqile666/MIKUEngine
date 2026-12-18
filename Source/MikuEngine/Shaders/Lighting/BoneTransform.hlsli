#ifndef MIKU_BONE_TRANSFORM_INCLUDED
#define MIKU_BONE_TRANSFORM_INCLUDED

// Model-space rotation from the reference pose, packed as xyzw.
float3 RotateByBone(float3 direction, float4 rotation)
{
    float3 offset = 2 * cross(rotation.xyz, direction);
    return direction + rotation.w * offset + cross(rotation.xyz, offset);
}

// A missing position input leaves the joint in its reference position.
float3 BoneOffset(float3 Rest, float4 Position, float4 Rotation)
{
    float3 Origin = Position.w > 0 ? Position.xyz : Rest;
    return Origin - RotateByBone(Rest, Rotation);
}

#endif
