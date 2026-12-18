Texture2D BaseColorMap; // @srgb
Texture2D NormalMap; // @default(normal)
Texture2D MaterialMap; // @default(gray) @label("Metallic / roughness / AO")
Texture2D LightingMask;
Texture2D HighlightMask; // @default(black)
Texture2D MatcapMap; // @srgb @default(black)
Texture2D EmissiveMap; // @default(black)
float NormalStrength = 0; // @group("Surface") @range(0, 2)
float UseMaterialMap = 0; // @range(0, 1)
float Roughness = 0.62; // @range(0, 1)
float Specular = 0.4; // @range(0, 1)
float Opacity = 1; // @range(0, 1)
float LightIntensity = 1; // @group("Lighting") @range(0, 3)
float ShadowStrength = 1; // @range(0, 1)
float MetalHighlight = 0; // @range(0, 3) @label("Metal highlight strength")
float SoftLighting = 0; // @range(0, 1)
float3 HighlightTint = float3(1, 1, 1); // @color
float MatcapStrength = 0; // @range(0, 4)
float3 EmissionTint = float3(1, 1, 1); // @group("Emission") @color
float EmissionStrength = 0; // @range(0, 4)
Texture2D BackColorMap; // @srgb
Texture2D BackNormalMap; // @default(normal)
Texture2D BackMaterialMap; // @default(gray)
Texture2D DetailNormal; // @default(normal)
Texture2D CoatMask;
Texture2D WetMask; // @default(black)
Texture2D Drips; // @default(black)
float UseBackMaterial = 0; // @group("Lining") @range(0, 1)
float2 DetailScale = float2(1, 1); // @group("Detail")
float DetailStrength = 0; // @range(0, 2)
float SilkStrength = 0; // @group("Silk") @range(0, 2)
float SilkWidth = 1; // @range(0.1, 2)
float3 SilkTint = float3(1, 1, 1); // @color
float Wetness = 0; // @group("Rain") @range(0, 1)
float WetRoughness = 0.22; // @range(0, 1)
float2 DripScale = float2(10, 10);
float ProbeStrength = 0; // @group("Reflection probe") @range(0, 2) @label("Reflection strength")
float FogStrength = 0; // @group("Atmosphere") @range(0, 1) @label("Height fog")
float3 HighlightTint2 = float3(1, 1, 1); // @group("Anisotropy") @color
float2 AnisotropyDirection = float2(0.5, -0.5); // @range(-1, 1)
float2 AnisotropyRoughness = float2(0.5, 0.65); // @range(0, 1)
float AnisotropyOffset = 0; // @range(-1, 1)
float AnisotropyIntensity = 0; // @range(0, 4)
float HighlightBaseBlend = 0; // @range(0, 1)
float3 SkinEdgeLight = float3(1, 1, 1); // @group("Skin") @color
float3 SkinEdgeShade = float3(1, 1, 1); // @color
float2 SkinEdgeStrength = float2(0, 0); // @range(0, 2)
float2 SkinEdgeWidth = float2(0.5, 0.6); // @range(0, 1)
float2 SkinEdgeSmooth = float2(0.4, 0.3); // @range(0, 1)
float3 SkinTerminator = float3(1, 1, 1); // @color
float2 SkinTransition = float2(0.5, 0.25); // @range(0, 1)
