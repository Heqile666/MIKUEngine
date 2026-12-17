Texture2D ShapeMask; // @group("Particle masks") @default(black)
Texture2D WarpNormal; // @default(normal)
Texture2D Gradient; // @default(gray)
Texture2D Cells; // @default(gray)
Texture2D Detail; // @default(gray)
float Warp = 0.1; // @group("Distortion")
float ShapeWarp = 0.2;
float CellWarp = 0.2;
float2 CellScale = float2(1, 1);
float2 CellOffset = float2(0, 0);
float CellGrayscale = 0; // @range(0, 1)
float3 CellColor = float3(1, 1, 1); // @color
float CellLift = 0.1; // @range(0, 1)
float3 CellCurve = float3(1, 1, 0); // @label("Power, gain, linear gain")
float3 ShapeCurve = float3(1, 1, 0); // @label("Power, gain, linear gain")
float2 DetailScale = float2(1, 1); // @group("Dissolve")
float GradientWeight = 0.4; // @range(0, 1)
float Contrast = 1;
float FogHeight = 0; // @group("Atmosphere") @label("Base height (m)")
float IntersectionFade = 1; // @label("Soft intersection (m)")
float NearFade = 0.32; // @label("Near fade (m)")
float2 GradientScale = float2(1, 1);
float2 GradientOffset = float2(0, 0);
float GradientOpacity = 0;
float AlphaScale = 1;
float4 ShapeChannels = float4(1, 0, 0, 0);
