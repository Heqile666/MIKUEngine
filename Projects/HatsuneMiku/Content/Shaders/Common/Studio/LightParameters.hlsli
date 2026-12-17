#ifndef STUDIO_LIGHT_PARAMETERS
#define STUDIO_LIGHT_PARAMETERS

struct LightParameters
{
    uint model;             // @label("Shading model") @choices("Default", "Fill", "Toon", "Rim", "Flat")
    float threshold;        // @label("Toon threshold") @range(-1, 1)
    float albedoBlend;      // @label("Albedo blend") @range(0, 1)
    uint materialMask;      // @label("Material mask") @range(0, 1)
    uint directionalRole;   // @label("Directional role") @choices("Auto", "Character key", "Environment")
    float normalInfluence;  // @label("Normal influence") @range(0, 1)
};

#endif
