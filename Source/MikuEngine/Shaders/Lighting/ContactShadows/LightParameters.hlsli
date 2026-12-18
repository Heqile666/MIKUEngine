#ifndef PORTRAIT_LIGHT_PARAMETERS
#define PORTRAIT_LIGHT_PARAMETERS

struct LightParameters
{
    uint model; // @label("Light response") @choices("Local", "Portrait spot", "Shadow transition")
    float spotDepthBias; // @label("Linear spot depth bias") @range(0, 0.03)
    float angularRadiusSine; // @label("Light angular radius sine") @range(0, 1)
    uint excludeWater; // @label("Water lighting") @choices("Enabled", "Disabled")
    float portraitDistanceCompression; // @label("Portrait distance compression") @range(0, 0.999)
};

#endif
