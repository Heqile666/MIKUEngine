Texture2D BaseColorMap; // @default(baseColor)
Texture2D NormalMap; // @default(normal)
Texture2D ShadingMask; // @default(gray)
Texture2D CoverageMap; // @default(gray)
Texture2D LayerMasks; // @default(black)
Texture2D DitherNoise; // @default(black)
float3 HeadOrigin = float3(0, 0, 0);
float3 HeadUp = float3(0, 1, 0);
float3 HeadForward = float3(0, 0, 1);
float3 HeadRight = float3(1, 0, 0);
float3 ProbeCenter = float3(0, 0, 0);
float3 FringeTint = float3(1, 1, 1);
float FringeStrength = 0;
float FringeSide = 0;
float HeadOffset = 0.1;
float2 HairHeightRange = float2(0, 1); // @group("Hair") @label("Local height bounds (m)")
float NormalStrength = 1.5;
float4 FacingRange = float4(0.3, 0.8, 0.27, 0.9);
float TipDissolve = 0;
float MaskMipBias = 0;
float2 FadeLength = float2(1.5, 1.73);
float2 FadePower = float2(6, 15);
// @vertexAttribute("CAPTURE_COLOR")
float4 MaterialWeights = float4(1, 1, 1, 1);
// @vertexAttribute("TEXCOORD_2")
float2 StrandUV = float2(0, 0);
// @vertexAttribute("MATERIAL_DATA")
float4 ModelData = float4(0, 0, 0, 0);
