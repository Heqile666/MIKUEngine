// @domain Surface
// @vertexAttribute("CUSTOM0")
float4 custom0;
// @vertexAttribute("CUSTOM1")
float4 custom1;
// @vertexAttribute("CUSTOM2")
float4 custom2;
// @vertexAttribute("CUSTOM5")
float4 custom5;
// @vertexAttribute("CUSTOM6")
float4 custom6;
#define SOURCE_SHADOW_GROUP_TAG 256u
#define SOURCE_ABSOLUTE_FROM_PROJECT float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -300.012886268, 1.88724113794e-10, 0.998875742711, -0.0474046046288, 300.014656224, 0.0393561840829, 0.0473678746383, 0.998101822089, -300.271702792, 0, 0, 0, 1)
#define PROJECT_FROM_SOURCE_REFERENCE float4x4(-0.999225258827, -5.82076609135e-11, 0.0393561907113, -0.0357475596677, 0.00186566472985, 0.998875796795, 0.0473678819835, 1.29020759544, 0.0393119417131, -0.0474046058953, 0.998101949692, 3.73079575191, 0, 0, 0, 1)
#define PROJECT_FROM_SOURCE_ABSOLUTE float4x4(-0.999225258827, -5.82076609897e-11, 0.0393561907113, -287.962903514, 0.00186566472985, 0.998875796795, 0.0473678819835, -284.894420745, 0.0393119417131, -0.0474046058953, 0.998101949692, 325.717937633, 0, 0, 0, 1)
#define SOURCE_LIGHT_FROM_WORLD float4x4(-0.999225231441, 0.00186566445678, 0.0393119422424, -300.012886268, 1.88724113794e-10, 0.998875742711, -0.0474046046288, 300.014656224, 0.0393561840829, 0.0473678746383, 0.998101822089, -300.271702792, 0, 0, 0, 1)
ByteAddressBuffer DataBinding0_17;
ByteAddressBuffer DataBinding0_53;
Texture2D<float4> TextureBinding1_6;
Texture2D<float4> TextureBinding1_3;
Texture2D<float4> TextureBinding0_46;
Texture2D<float4> TextureBinding0_43;
Texture2D<float4> TextureBinding0_41;
Texture2D<float4> TextureBinding1_8;
Texture2D<float4> TextureBinding1_4;
Texture2D<float4> TextureBinding1_7;
Texture2D<float4> TextureBinding1_5;
TextureCube<float4> TextureBinding0_47;
Texture2D<float4> TextureBinding1_1;
Texture2D<float4> TextureBinding1_2;
Texture2D<float4> TextureBinding0_29;
#include "../SourceBridge/SceneInputs.hlsli"
#include "../SourceBridge/SceneView.hlsli"
#include "../SourceBridge/SceneLights.hlsli"
#include "Generated/GarmentDetails.hlsli"

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    return EvaluateSourceSurface(input, frontFace);
}

// BEGIN GENERATED DEPTH NORMALS

#include "Generated/GarmentDetailsDepthNormals.hlsli"

float4 DepthNormalsPSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float4 captured = DepthNormals_EvaluateSourceSurface(input, frontFace);
    float2 oct = captured.xy * 2.0 - 1.0;
    float3 source = float3(oct.x, 1.0 - dot(abs(oct), 1.0), oct.y);
    if (source.y < 0.0)
    { source.xz = (1.0 - abs(source.zx)) * float2(source.x >= 0 ? 1 : -1, source.z >= 0 ? 1 : -1); }
    float3 reference = mul((float3x3)PROJECT_FROM_SOURCE_REFERENCE, normalize(source));
    float3 world = normalize(mul((float3x3)GetDrawTransform(input).normalToWorld, reference));
    // Keep the source's two-bit surface category without losing the normal's coverage marker.
    return float4(world * 0.5 + 0.5, 1.0 + round(saturate(captured.w) * 3.0));
}
// END GENERATED DEPTH NORMALS
