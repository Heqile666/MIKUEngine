#ifndef MIKU_STAGE_WAVE_FIELD
#define MIKU_STAGE_WAVE_FIELD

float WaterMipBias()
{
    return MaterialMipBias() + MipBias;
}

struct WaterSample
{
    float3 Normal;
    float3 Emission;
    float Breaking;
    float Coverage;
    float Shore;
    float DepthOffset;
};

float WavePower(float X, float Exponent)
{
    return X <= 2.98023295e-8 ? 0 : exp2(log2(X) * Exponent);
}

// One cycle of the advected wave. Keep the signed field in centimetres until
// applying its scale, so 180, 60 and 55 cm waves share the same coordinates.
float WaveRipple(float2 Grid, float Shore, float FlowY, out float2 Oscillation)
{
    precise float Stream = Grid.y + FlowY * Shore;
    precise float2 Angle = Stream * float2(0.2422, 0.751773) * 6.28318548;
    Angle -= floor(Angle * 0.159154943) * 6.28318548;
    Oscillation = float2(sin(Angle.x), cos(Angle.y));
    float Ripple = RippleNoise.SampleBias(anisotropicWrap, Grid * 0.257288, WaterMipBias()).r - 0.5;
    return 0.121 * Stream + (-0.0375 * Oscillation.y - 0.135 * Oscillation.x)
         + Ripple * saturate(0.35 * Shore - 0.05);
}

// The coarse waves carry slope and crest alpha. The fine layer carries
// a second normal and the mask that controls both coverage and depth.
float4 WaveLayer(Texture2D Map, float2 UV, float2 Drift, float Phase, float Center, float2 B, float2 C)
{
    precise float3 Phases = frac(Phase) + float3(0, 0.333333343, 0.666666687);
    float3 Weights = (1 - cos(Phases * 6.28318548)) * 0.333333343;
    precise float3 Shifts = frac(Phases) - Center;
    float Bias = WaterMipBias();
    float4 A0 = Map.SampleBias(anisotropicWrap, UV + Shifts.x * Drift, Bias);
    float4 A1 = Map.SampleBias(anisotropicWrap, (UV + B) + Shifts.y * Drift, Bias);
    float4 A2 = Map.SampleBias(anisotropicWrap, (UV + C) + Shifts.z * Drift, Bias);
    return Weights.x * A0 + Weights.y * A1 + Weights.z * A2;
}

float FoamRidge(float Phase, float Time, float Mask, float2 Noise, float Frequency, float Spread, float Falloff)
{
    float Pulse = WavePower(Phase, lerp(1 - Spread, 1 + Spread, Noise.y));
    float Wave = frac((Pulse - 0.072 * sin(Pulse * 6.28)) * Frequency - Time * 0.2);
    float Ridge = max(WavePower(1 - Wave, 40), WavePower(Wave, 30 * (0.3 * (Noise.x - 1) + 1)));
    float Band = (Phase - 0.5) * 4;
    return Mask * saturate(Ridge * Falloff * 10 * saturate(1 - Band * Band));
}

WaterSample SampleWater(VertexOutput Input)
{
    precise float Time = (GetViewUniforms().worldTimeSeconds + PhaseSeconds) * 0.8;
    precise float Size = FieldSize * 100;
    precise float2 Grid = (Input.uv - 0.5) * Size;
    precise float2 UV = (Grid + Size * 0.5) * rcp(Size);
    float Bias = WaterMipBias();
    precise float3 Field = 0.5 - VectorField.SampleBias(anisotropicClamp, UV, Bias).rgb;
    precise float2 Flow = Field.gb / max(length(Field.gb), 1e-6);
    precise float2 Ahead = (Grid + 400 * Flow + Size * 0.5) * rcp(Size);
    float Drop = ScalarField.SampleBias(anisotropicClamp, UV, Bias).r
               - ScalarField.SampleBias(anisotropicClamp, Ahead, Bias).r;
    precise float Shore = Field.r * 8000;
    float2 Slope = normalize(float3(Flow * 400, Drop)).xy;
    Slope = lerp(Slope, Flow, saturate((Shore + 10) * 0.0025));

    float2 Oscillation;
    precise float DistancePhase = Shore * 0.00555555569;
    precise float Offset = WaveRipple(Grid * 0.00555555569, DistancePhase, Flow.y, Oscillation);
    precise float Base = 10 - DistancePhase;
    precise float Wave = Base - ((1 + 0.25 * Time) + Offset);
    precise float2 GradientUV = float2(Wave, 0.5 * (Base + (0.15 * Oscillation.y - 0.25 * Oscillation.x) - frac(Wave)));
    float3 Gradient = GradientField.SampleLevel(linearMipPointWrapUClampV, GradientUV, Bias - 1).rgb;
    precise float2 Drift = (Slope * ((Gradient.r - 0.3) * 90)) * ((saturate(Shore * 0.004) + 0.2) * 0.0006)
                         + Flow * ((saturate(Shore * 0.005) - 0.5) * 0.1);
    float4 Vector = WaveLayer(WaveVectorMask, 0.001 * Grid, -1.2 * Drift, 0.5 * Time, 0.3,
                              float2(0.66, 0.33), float2(0.33, 0.66));
    float4 Detail = WaveLayer(WaveNormalMask, 0.01 * Grid, ((Drift * 400) * 4) * 0.01, 0.6 * Time, 0.5,
                              float2(0.124905, 0.836666), float2(0.500952, 0.887143));

    float Shallow = saturate(1 - (Shore - 35) * 0.00666666683);
    float Falloff = Shallow * Shallow;
    float3 V = GetSurfaceViewDirection(Input.worldPosition);
    float Distance = length(Input.worldPosition - GetViewUniforms().cameraPosition.xyz) * 100;
    float Amplitude = min(lerp(0.3, 1, Falloff), 1 - saturate((Distance - 500) * 0.00033333333));
    float2 XY = (Vector.rg - 0.501960814) * (0.0266666673 * (15 * Amplitude)) * 1.5;
    float3 Normal = float3(XY, sqrt(saturate(1 - dot(XY, XY))));
    float Deep = saturate((Shore - 150) * 0.01);
    Normal = lerp(lerp(float3(0, 0, 1), 2 * Normal, 0.3), Normal, Deep);

    float Crest = Gradient.b * 0.3;
    float Strength = lerp(saturate(Shallow + max(Crest * 1.3 - 0.5, -0.1)),
                          saturate(1.8 * WavePower(Vector.a, 1.6)), Deep);
    Strength = WavePower(Strength, 3);
    float Coverage = lerp(Detail.a, 1, 0.7 * max(Strength, GradientUV.y * Crest));
    float Breaking = Strength * WavePower(Coverage, 1 + 5 * saturate(Shallow - Crest));
    Normal.xy += (Detail.rg * 2 - 1) * (Normal.z * Breaking);
    float3x3 Basis = (float3x3)GetDrawTransform(Input).normalToWorld;
    float3 Up = normalize(mul(Basis, float3(0, 1, 0)));
    float3 N = normalize(mul(Basis, Normal.xzy));
    N = normalize(N + V * saturate(dot(Up, V) - 2 * dot(Up, N) * dot(N, V)));
    float Grazing = WavePower(max(abs(1 - max(0, dot(N, V))), 0.0001), 20);
    float Foam = max(0.3, 1 - saturate((Distance - 1415.51172) * 0.00333333341)) * Breaking;
    float3 Emission = (0.04 + Grazing * 0.96) * float3(0.04167, 0.051392, 0.1)
                    + Foam * float3(0.6, 0.666666, 1);

    // Foam uses the displaced surface in the actor's reference plane.
    float3 Origin = mul(GetDrawTransform(Input).localToWorld, float4(0, 0, 0, 1)).xyz;
    float3 Local = mul(Input.worldPosition - Origin, Basis);
    float2 FoamUV = (Local.xz - WaveOrigin) * (1.0 / 6.0) + Time * 0.05;
    float4 Mask = FoamMask.SampleBias(anisotropicWrap, FoamUV, Bias);
    float Weight = (1 - saturate((Shore - 150) * 0.02)) * (0.7 * (Coverage - 1) + 1);
    float B = 0.5 - Shore * 0.0166666675 - (5 + Time * 0.8) * 0.25
            - WaveRipple(Grid * 0.0166666675, Shore * 0.0166666675, Flow.y, Oscillation);
    float C = 0.5 - Shore * 0.0181818176 - (2.4 + Time * 0.7) * 0.25
            - WaveRipple(Grid * 0.0181818176, Shore * 0.0181818176, Flow.y, Oscillation);
    float Surf = Weight * FoamRidge(frac(Wave + 0.248), Time, saturate(Mask.x - 0.2), Mask.yz, 3.8, 0.3, Falloff);
    float Lip = Weight * FoamRidge(frac(B + 0.248), Time, saturate(Mask.x - 0.2), Mask.yz, 2, 0.7, Falloff);
    float Fringe = Weight * FoamRidge(frac(C + 0.248), Time, saturate(Mask.w - 0.25), Mask.yz, 2, 0.7, Falloff);
    Emission = lerp(Emission, float3(0.49, 0.5145, 0.7), Surf);
    Emission = lerp(Emission, float3(0.05, 0.208333, 1), Lip);
    Emission = lerp(Emission, float3(0.2, 0.826666, 1), Fringe);
    float Opacity = 0.05 + 0.45 * Foam;
    WaterSample S;
    S.Normal = N;
    S.Emission = max(0, Emission * (1 - Shallow * 0.6));
    S.Breaking = Foam;
    S.Coverage = saturate(lerp(Opacity, 1, (1 - Shallow) * (1 - Shallow) * saturate(max(Surf, max(Lip, Fringe)))));
    S.Shore = Shore * 0.01;
    float2 Pixel = Input.position.xy;
    uint2 Phase = uint2(Pixel) + GetViewUniforms().sampleIndex;
    float Pattern = float(((Phase.y << 1u) + Phase.x) % 5u);
    float Noise = DitherNoise.SampleBias(anisotropicWrap, Pixel / 64, Bias).r;
    S.DepthOffset = Breaking * ((2 - Detail.a) * (10 * ((0.8 + (Pattern + Noise) * 0.16665) - 0.5))) * 0.01;
    return S;
}
#endif
