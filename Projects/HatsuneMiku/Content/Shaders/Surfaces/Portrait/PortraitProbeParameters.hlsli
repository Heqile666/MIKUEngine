TextureCube ReflectionCube; // @group("Reflection probe")
Texture2D EnvironmentBRDF;
float3 ReflectionCenter = float3(0, 0, 0); // @label("World center (m)")
float ReflectionRadius = 5; // @range(0.01, 100) @label("Influence radius (m)")
float3 ReflectionOffset = float3(0, 0, 0); // @label("Capture offset (m)")
float3 ReflectionTint = float3(1, 1, 1); // @color
float ReflectionMip = 4; // @range(0, 12)

float FogHeight = 0; // @label("Fog base height (m)")
