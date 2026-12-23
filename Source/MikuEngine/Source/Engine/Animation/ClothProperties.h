#pragma once
#include "GarmentData.h"
#include <map>
#include <string>

namespace MIKU
{
    struct ClothProperties : GarmentMaterial
    {
        float gravityScale = 1.f;
        float bakedLimit = 0.f;
    };

    // Presets, map overrides and the inspector use the same units and accepted ranges.
    struct ClothProperty
    {
        const char* key;
        float ClothProperties::* field;
        float low, high;
        bool optional = false;
        bool Accepts(float v) const { return v >= low && v <= high; }
    };

    inline constexpr ClothProperty ClothFields[] = {
        {"density", &ClothProperties::density, .01f, 2.f},
        {"warp", &ClothProperties::warp, 0.f, 10000.f},
        {"weft", &ClothProperties::weft, 0.f, 10000.f},
        {"shear", &ClothProperties::shear, 0.f, 5000.f},
        {"bending", &ClothProperties::bending, 0.f, .01f},
        {"buckling", &ClothProperties::buckling, 0.f, 1.f},
        {"damping", &ClothProperties::damping, 0.f, 30.f},
        {"thickness", &ClothProperties::thickness, .0001f, .012f},
        {"friction", &ClothProperties::friction, 0.f, 2.f},
        {"frequency", &ClothProperties::frequency, 0.f, 15.f},
        {"gain", &ClothProperties::gain, 0.f, 3.f},
        {"gravityScale", &ClothProperties::gravityScale, 0.f, 2.f},
        // Both limits must fit the signed 16-bit cache and the live displacement check.
        {"limit", &ClothProperties::limit, .001f, .48f},
        {"bakedLimit", &ClothProperties::bakedLimit, .001f, .48f},
        {"floor", &ClothProperties::floor, -5.f, 5.f},
        {"motionAir", &ClothProperties::motionAir, 0.f, 2.f, true},
        {"foldSupport", &ClothProperties::foldSupport, 0.f, 1.f, true}
    };

    inline bool ApplyClothOverrides(const std::map<std::string, float>& values, ClothProperties& material)
    {
        std::size_t applied = 0;
        for (const auto& property : ClothFields)
        {
            const auto it = values.find(property.key);
            if (it == values.end()) { continue; }
            if (!property.Accepts(it->second)) { return false; }
            material.*property.field = it->second;
            ++applied;
        }
        return applied == values.size();
    }
}
