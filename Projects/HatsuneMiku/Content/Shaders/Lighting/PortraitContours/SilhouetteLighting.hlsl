// @domain ScreenPass
// @pass SceneLighting
// @lightParameters Shaders/Lighting/PortraitContours/LightParameters.hlsli
float RimWidth = 2.2; // @group("Silhouette lighting") @label("Radius at 1080p") @range(0, 10)
float RimSeparation = 0.08; // @label("Occluder separation (m)") @range(0.005, 0.5)
float RimRadiance = 0.86; // @range(0, 4)
float ShadowWidth = 0.021; // @group("Contact shadows") @label("Trace length (m)") @range(0, 0.1)
float ShadowOpacity = 0.4; // @range(0, 1)

// Projecting a directional light into view space preserves the side of the
// silhouette as the camera orbits. Only a drop in depth can expose a rim.
float ViewDistance(float2 UV, float Z, float4x4 ClipToView)
{
    float4 P = mul(ClipToView, float4(UV * float2(2, -2) + float2(-1, 1), Z, 1));
    return -P.z / max(P.w, 1e-7);
}

float4 PSMain(VertexOutput Input) : SV_Target0
{
    ViewUniforms View = GetViewUniforms();
    Texture2D<float> Depth = ResourceDescriptorHeap[scenePass.sceneDepthTextureIndex];
    float2 UV = Input.uv;
    float Z = Depth.SampleLevel(pointClamp, UV, 0);
    if (Z <= 0) { return float4(0, 0, 0, 1); }

    Texture2D<float4> Normals = ResourceDescriptorHeap[scenePass.sceneNormalTextureIndex];
    float3 N = Normals.SampleLevel(pointClamp, UV, 0).xyz * 2 - 1;
    float D = ViewDistance(UV, Z, View.clipToView);
    float W = mul(View.viewToClip, float4(0, 0, -D, 1)).w;
    float2 MetersToUV = 0.5 * float2(View.viewToClip[0][0], -View.viewToClip[1][1]) / max(1e-5, W);
    float2 Radius = RimWidth * View.viewportSize.zw * (View.viewportSize.y / 1080.0);
    float3 Rim = 0;
    float Occ = 0;
    [loop] for (uint Id = 0; Id < View.directionalLightCount; ++Id)
    {
        SceneLight Light = GetSceneLight(Id);
        float3 L = mul((float3x3)View.worldToView, Light.direction);
        float Back = smoothstep(-0.05, 0.65, -L.z);
        if (Back > 0 && RimWidth > 0)
        {
            float2 Side = float2(L.x, -L.y) * rsqrt(max(1e-5, dot(L.xy, L.xy)));
            float Exposure = 0;
            [unroll] for (int Tap = 0; Tap < 3; ++Tap)
            {
                float2 OtherUV = UV + Side * Radius * (0.26 + 0.37 * Tap);
                float SampleZ = Depth.SampleLevel(pointClamp, OtherUV, 0);
                float Delta = ViewDistance(OtherUV, SampleZ, View.clipToView) - D;
                Exposure += smoothstep(RimSeparation * 0.3, RimSeparation, Delta);
            }
            float Facing = saturate(0.58 + dot(N, Light.direction));
            Rim += Light.color * (Light.intensity * Light.specularScale * Facing * Back * Exposure / 3);
        }
        if (View.hasShadows && Id == View.shadowLightIndex && ShadowWidth > 0 && ShadowOpacity > 0)
        {
            // Look for a short occlusion above the receiver, rejecting unrelated foreground surfaces.
            [unroll] for (int Step = 1; Step <= 5; ++Step)
            {
                float Travel = ShadowWidth * (Step / 5.0);
                float2 P = UV + L.xy * MetersToUV * Travel;
                float Gap = D - L.z * Travel - ViewDistance(P, Depth.SampleLevel(pointClamp, P, 0), View.clipToView);
                float Hit = smoothstep(0.0015, 0.0045, Gap) * (1 - smoothstep(0.04, 0.08, Gap));
                Occ = max(Occ, Hit * (1.1 - Step * 0.15));
            }
        }
    }
    return float4(Rim * RimRadiance, 1 - ShadowOpacity * Occ);
}
