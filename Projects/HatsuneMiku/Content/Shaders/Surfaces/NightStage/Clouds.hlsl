// @domain Surface
// @vertexModifier ModifySurfaceVertex
Texture2D CloudMap; // @group("Atmosphere")
Texture2D DensityNoise;
Texture2D EdgeMask;
float3 CloudColor = float3(0.20888, 0.27881, 0.57292); // @color
float2 CloudTiling = float2(3.7493, 0.77891);
float CloudOpacity = 0.1; // @range(0, 1)
float PhaseSeconds = 0;
float FlowRate = 0.0592; // @range(0, 1)
float FlowStrength = 0.2; // @range(0, 1)
float FogHeight = 0; // @group("Atmosphere") @label("Base height (m)")
float FogStrength = 0.7; // @range(0, 1)
float MipBias = 0; // @range(-3, 1)

float3 SkyIntensity = float3(1.2, 1.1058983, 1.0755233); // @color
#include "../../Common/Surface/MaterialSampling.hlsli"
#include "Lighting/HeightFog.hlsli"

// The additive horizon pass only consumes the vertex transmittance.
void ModifySurfaceVertex(inout VertexOutput Input)
{
    Input.color = float4(0, 0, 0, StageHeightFog(Input.worldPosition, FogHeight, saturate(FogStrength)).a);
}
#include "Lighting/Portrait/PortraitIrradiance.hlsli"

float4 PSMain(VertexOutput Input) : SV_Target0
{
    float Time = GetViewUniforms().worldTimeSeconds + PhaseSeconds;
    float2 Flow = DensityNoise.SampleBias(linearWrap, Input.uv + Time * 0.1, MaterialMipBias() + MipBias).rg;
    float2 Drift = (Flow + 1) * (0.5 * FlowStrength);
    float2 UV = (Input.uv - 0.5) * CloudTiling + 0.5;
    // Two overlapping advection phases keep the cloud field continuous as the flow wraps.
    float Phase = frac(FlowRate * Time);
    float3 A = CloudMap.SampleBias(linearWrap, UV + Drift * Phase, MaterialMipBias() + MipBias).rgb;
    float3 B = CloudMap.SampleBias(linearWrap, UV + Drift * frac(Phase + 0.5), MaterialMipBias() + MipBias).rgb;
    float3 Cloud = lerp(A, B, abs(2 * Phase - 1));
    float Edge = EdgeMask.SampleBias(linearClamp, Input.uv, MaterialMipBias() + MipBias).r;
    float Extinction = Input.color.a;
    float3 Emission = smoothstep(0, 1, Cloud) * CloudColor;
    float3 Lighting = SkyIntensity * SamplePortraitIrradiance(normalize(Input.normal));
    ViewUniforms View = GetViewUniforms();
    [loop] for (uint Index = 0; Index < View.directionalLightCount; ++Index)
    {
        if (View.hasShadows && Index == View.shadowLightIndex) { continue; }
        SceneLight Light = GetSceneLight(Index);
        Lighting += Light.color * Light.intensity * Light.diffuseScale * (0.25 / 3.14159265);
    }
    float3 Radiance = Emission + 0.21586 * Lighting;
    return SurfaceOutput(Radiance * Extinction * saturate(CloudOpacity * Cloud.r * Edge), 0);
}
