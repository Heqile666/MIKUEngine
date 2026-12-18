// @domain Surface
Texture2D NormalMap; // @default(normal)
Texture2D MaterialMap;
Texture2D MatcapMap; // @srgb
Texture2D WetMask; // @default(black)
Texture2D Drips; // @default(black)
float NormalStrength = 1; // @group("Glass") @range(0, 2)
float2 ThicknessRange = float2(0, 1);
float3 TransmissionTint = float3(1, 1, 1); // @color
float3 SpecularTint = float3(1, 1, 1); // @color
float ReflectionScale = 1; // @range(0.1, 5)
float ReflectionStrength = 1; // @range(0, 5)
float FresnelPower = 2; // @range(0.01, 6)
float EdgeOpacity = 1; // @range(0, 1)
float Opacity = 0.28; // @range(0, 1)
float RefractionLight = 0; // @range(0, 1) @label("Refraction light influence")
float Wetness = 0; // @group("Rain") @range(0, 1)
float2 DripScale = float2(10, 10);
#include "../Portrait/PortraitKeyLight.hlsli"

float4 PSMain(VertexOutput input, bool frontFace : SV_IsFrontFace) : SV_Target0
{
    float3 n = normalize(input.normal) * (frontFace ? 1 : -1);
    float3 bitangent = cross(n, input.tangent.xyz) * input.tangent.w;
    float2 xy = 2 * NormalMap.Sample(linearWrap, input.uv).rg - 1;
    if (Wetness > 0)
    {
        float2 uv = input.uv * DripScale - float2(0, 0.18 * GetViewUniforms().worldTimeSeconds);
        xy += (Drips.Sample(linearWrap, uv).rg * 2 - 1) * Wetness * WetMask.Sample(linearWrap, input.uv).r;
    }
    n = normalize(n + NormalStrength * (input.tangent.xyz * xy.x - bitangent * xy.y));
    float3 v = GetSurfaceViewDirection(input.worldPosition);
    float edge = pow(1 - saturate(abs(dot(n, v))), max(0.01, FresnelPower));
    float4 packed = MaterialMap.Sample(linearWrap, input.uv);
    float thickness = lerp(ThicknessRange.x, ThicknessRange.y, packed.a);
    float3 viewNormal = mul((float3x3)GetViewUniforms().worldToView, n);
    float2 uvCap = 0.5 + viewNormal.xy * float2(0.5, -0.5) / max(0.1, ReflectionScale);
    float3 reflection = MatcapMap.Sample(linearClamp, uvCap).rgb;
    float3 glass = lerp(draw.baseColorFactor.rgb, TransmissionTint, edge * thickness);
    SceneLight key = GetPortraitKeyLight();
    float gloss = pow(saturate(dot(n, normalize(key.direction + v))), lerp(128, 4, packed.g));
    glass += key.color * key.intensity * SpecularTint * gloss * key.specularScale;
    glass += reflection * ReflectionStrength * (0.04 + 0.96 * edge);
    // The fluid is a separate opaque surface under this shell. Only the
    // reflected part of the shell should obscure it at normal incidence.
    float reflectance = 0.04 + 0.96 * pow(1 - saturate(abs(dot(n, v))), 5);
    float transmission = lerp(1, reflectance, RefractionLight);
    float coverage = lerp(Opacity * thickness, EdgeOpacity, edge) * transmission;
    float glint = max(gloss, dot(reflection, float3(0.3, 0.59, 0.11)) * ReflectionStrength * edge);
    return SurfaceOutput(glass, saturate(coverage + RefractionLight * glint * Opacity));
}
