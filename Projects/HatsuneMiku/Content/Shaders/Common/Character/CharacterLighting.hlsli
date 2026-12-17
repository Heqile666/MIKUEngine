#ifndef CHARACTER_LIGHTING_INCLUDED
#define CHARACTER_LIGHTING_INCLUDED

// Light directions, the surface and the lighting pivot all use studio coordinates.
// Shadow receivers stay in the engine's coordinate system.
struct FCharacterPixel
{
    float3 WorldPosition;
    float3 ViewDirection;
    float3 ViewAxis;
    float3 RadialNormal;
    float3 ReceiverPosition;
    float3 ReceiverNormal;
    float2 ScreenUV;
    float ViewDepth;
};

FCharacterPixel GetCharacterPixel(VertexOutput Input, float3 RelativePosition, float3 Pivot)
{
    FCharacterPixel Pixel;
    Pixel.WorldPosition = RelativePosition + GetStudioCameraPosition();
    Pixel.ViewDirection = GetStudioViewDirection(RelativePosition);
    Pixel.ViewAxis = GetStudioViewAxis();
    float2 Offset = Pixel.WorldPosition.xz - GetStudioLocalPosition(Input, Pivot).xz;
    Pixel.RadialNormal = normalize(float3(Offset.x, 0.00006103515625, Offset.y));
    Pixel.ReceiverPosition = Input.worldPosition;
    Pixel.ReceiverNormal = Input.normal * rsqrt(max(dot(Input.normal, Input.normal), 1e-12));
    Pixel.ScreenUV = GetStudioScreenUV(Input.position.xy);
    Pixel.ViewDepth = 1.0 / (1.0 / Input.position.w);
    return Pixel;
}

uint2 GetCharacterScreenPixel(VertexOutput Input)
{
    return uint2(Input.position.x, GetViewUniforms().viewportSize.y - Input.position.y);
}

struct FCharacterLight
{
    float3 Direction;
    float3 Radiance;
    float Attenuation;
    float Visibility;
    LightParameters Style;
};

float3 GetLightAxis(float3 Direction)
{
    // Preserve the minimum Z slope used by the studio's two-component direction encoding.
    float3 Unit = Direction / max(dot(abs(Direction), 1.0), 0.0001);
    float2 Packed = float2((Direction.z >= 0 ? 1 : -1) * (0.5 - 0.5 * Unit.x + 0.5 * Unit.y), Unit.x + Unit.y);
    float X = 0.5 + 0.5 * Packed.y - abs(Packed.x);
    float Y = Packed.y - X;
    float Z = max(1.0 - abs(X) - abs(Y), 0.00048828125);
    return normalize(float3(X, Y, Packed.x >= 0.0 ? Z : -Z));
}

float GetLineLightAttenuation(float3 ToLight, float3 Axis, float SourceLength, inout float3 Direction)
{
    float3 HalfExtent = Axis * SourceLength * 0.5;
    float3 A = ToLight - HalfExtent;
    float3 B = ToLight + HalfExtent;
    float LengthA = length(A);
    float LengthB = length(B);
    Direction = normalize(cross(cross(Axis, Direction), Axis));
    float Projected = saturate(0.5 * (dot(Direction, A) / LengthA + dot(Direction, B) / LengthB));
    return (1.0 / ((LengthA * LengthB + dot(A, B)) * 0.5 + 1.0)) * Projected;
}

FCharacterLight GetCharacterLight(FCharacterPixel Pixel, uint LightIndex)
{
    SceneLight Light = GetSceneLight(LightIndex);
    FCharacterLight Result;
    Result.Style = GetLightStyle(LightIndex);
    bool bSpot = Light.type == 2u;
    bool bLine = !bSpot && Light.sourceLength > 0;
    bool bFlat = Result.Style.model == 4u;
    float3 Axis = GetLightAxis(mul((float3x3)GetWorldToStudioMatrix(), Light.direction));
    float3 ToLight = mul(GetWorldToStudioMatrix(), float4(Light.position, 1)).xyz - Pixel.WorldPosition;
    if (bFlat && bSpot && Result.Style.materialMask != 0) { ToLight = -Axis * dot(ToLight, -Axis); }

    float DistanceSquared = dot(ToLight, ToLight);
    Result.Direction = ToLight * rsqrt(DistanceSquared);
    float LineWeight = 1;
    if (bLine) { LineWeight = GetLineLightAttenuation(ToLight, Axis, Light.sourceLength, Result.Direction); }
    float InverseRange = 1.0 / max(Light.range, 0.0001);
    float Falloff = Light.inverseSquaredFalloff ? -1.0 : Light.falloffExponent;
    if (bFlat) { Falloff = max(2.0 * Result.Style.albedoBlend, 0.1); }
    if (Falloff < 0)
    {
        float NormalizedDistance = DistanceSquared * (InverseRange * InverseRange);
        float Window = saturate(1.0 - NormalizedDistance * NormalizedDistance);
        Result.Attenuation = (bLine ? LineWeight : 1.0 / (DistanceSquared + 1)) * (Window * Window);
    }
    else
    {
        float3 Scaled = ToLight * InverseRange;
        Result.Attenuation = LineWeight * pow(1.0 - saturate(dot(Scaled, Scaled)), Falloff);
    }
    if (bSpot)
    {
        float ConeScale = 1.0 / max(Light.innerConeCosine - Light.coneCosine, 0.0001);
        float Angular = saturate((dot(Result.Direction, -Axis) - Light.coneCosine) * ConeScale);
        Result.Attenuation *= Angular * Angular;
    }
    Result.Radiance = Light.color * Light.intensity;
    [branch] if (Light.shadowStrength > 0)
    {
        Result.Radiance *= SampleSceneShadow(Pixel.ReceiverPosition, Pixel.ReceiverNormal, LightIndex);
    }
    Result.Visibility = saturate(dot(Pixel.RadialNormal, Result.Direction) + 1);
    return Result;
}

float3 GetRimDirection(FCharacterPixel Pixel, float3 ToLight)
{
    return -normalize(cross(Pixel.ViewAxis, cross(Pixel.ViewAxis, ToLight)));
}

float GetRimWeight(float Grazing, float Threshold)
{
    return smoothstep(lerp(0.8, 0.2, Threshold), lerp(0.9, 0.5, Threshold), Grazing);
}

float GetHairRimWeight(FCharacterPixel Pixel, float3 Normal, float Width)
{
    float4 Size = GetViewUniforms().viewportSize;
    float2 Offset = normalize(mul((float3x3)GetStudioWorldToView(), Normal).xy) * float2(Size.y / Size.x, 1);
    float2 Limits = 1.0 + Size.zw;
    float2 UV = clamp(Pixel.ScreenUV + Offset * Width * 0.006, Limits - 1, 2 - Limits);
    float Depth = SampleStudioDepth(UV);
    float2 LinearDepth = GetViewUniforms().depthReconstruction.xy;
    return smoothstep(0.1, 0.2, rcp(LinearDepth.x * Depth + LinearDepth.y) - Pixel.ViewDepth);
}

float3 GetLimitedRadiance(FCharacterLight Light, float NoL, float Occlusion, float MinLight = 0.25)
{
    float Peak = MaxChannel(Light.Radiance * Light.Attenuation);
    float Limit = rcp(max(1.0, Peak * lerp(0.75, 0.5, Occlusion)));
    float Blend = Light.Style.albedoBlend;
    return Light.Radiance * ((1 - Blend) + Limit * Blend) * lerp(MinLight * Light.Style.threshold, 1.0, saturate(NoL + 0.5));
}

float3 SampleCharacterColorLUT(Texture2D<float4> ColorLUT, float3 LinearColor)
{
    uint Width, Height;
    ColorLUT.GetDimensions(Width, Height);
    // A missing or non-strip lookup table leaves the albedo unchanged.
    if (Height < 2 || Width != Height * Height) { return LinearColor; }
    float3 Low = LinearColor * 12.92;
    float3 High = pow(abs(LinearColor), 0.41666666) * 1.055 - 0.055;
    float3 Encoded = saturate(float3(LinearColor.r <= 0.0031308 ? Low.r : High.r,
                                     LinearColor.g <= 0.0031308 ? Low.g : High.g,
                                     LinearColor.b <= 0.0031308 ? Low.b : High.b));
    float BlueSlice = Encoded.b * (Height - 1);
    float2 UV = (Encoded.rg * (Height - 1) + 0.5) / float2(Width, Height);
    UV.x += floor(BlueSlice) / Height;
    float3 A = ColorLUT.SampleLevel(linearMipPointClamp, UV, 0).rgb;
    float3 B = ColorLUT.SampleLevel(linearMipPointClamp, UV + float2(1.0 / Height, 0), 0).rgb;
    return lerp(A, B, frac(BlueSlice));
}

float3 GetTintedRampColor(float3 Albedo, float3 Ramp)
{
    float Chroma = MaxChannel(Ramp) - MinChannel(Ramp);
    float3 Colored = Albedo * ((1 - Chroma) + Ramp * Chroma);
    float LuminanceScale = GetStudioLuminance(Albedo) * rcp(max(GetStudioLuminance(Colored), 0.001));
    return Colored * clamp(LuminanceScale, 0.0, 1.5);
}

float3 EnhanceCharacterHighlights(float3 Color)
{
    float Weight = clamp(GetStudioLuminance(Color) - 0.5, 0.0, 0.5);
    return AdjustSaturation(Color, 1.0 + Weight * Weight);
}
#endif
