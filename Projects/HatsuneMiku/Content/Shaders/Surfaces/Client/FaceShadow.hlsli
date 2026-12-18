#include "Lighting/BoneTransform.hlsli"

struct FaceShadowData
{
    float3 forward;
    float3 right;
    float3 up;
    float2 distances;
};

FaceShadowData ReadFaceShadow(VertexOutput input)
{
    FaceShadowData face;
    float3x3 basis = (float3x3)GetDrawTransform(input).normalToWorld;
    face.forward = normalize(mul(basis, RotateByBone(float3(0, 0, 1), HeadRotation)));
    face.right = normalize(cross(mul(basis, RotateByBone(float3(0, 1, 0), HeadRotation)), face.forward));
    face.up = cross(face.forward, face.right);
    // MIT_Face and MIT_Eye use UV1 for the two halves of the SDF angular sweep.
    // Resolve both mirror directions once so all lights share the same pair.
    float2 direct = FaceShadow.SampleLevel(linearClamp, input.uv1, 0).rg;
    float2 mirror = FaceShadow.SampleLevel(linearClamp, float2(1 - input.uv1.x, input.uv1.y), 0).rg;
    face.distances = float2(direct.r + direct.g, mirror.r + mirror.g) * 0.505 - 0.005;
    return face;
}

float FaceVisibility(FaceShadowData face, float3 direction)
{
    // Near the vertical axis the azimuth is undefined. Ease toward the
    // back-lit end of the angular sweep, as in MIT_Face and MIT_Eye.
    float weight = smoothstep(0, 0.06, 1 - abs(dot(direction, face.up)));
    direction = lerp(direction * 0.9 - face.forward * 0.1, direction, weight * weight);
    float2 horizontal = float2(dot(direction, face.right), dot(direction, face.forward));
    float facing = clamp(horizontal.y / max(length(horizontal), 0.0001), -1, 1);
    float threshold = 0.5 - 0.5 * facing;
    float distance = horizontal.x >= 0 ? face.distances.x : face.distances.y;
    return smoothstep(threshold - max(0.001, ShadowSoftness), threshold, distance);
}
