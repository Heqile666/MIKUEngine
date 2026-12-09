#pragma once
#include "LightComponents.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <cstring>

namespace MIKU::LightComponentJson
{
    using Json = nlohmann::json;
    inline constexpr const char* ShadingModels[]{"default", "fill", "toon", "rim", "flat"};

    inline bool OptionalFloat(const Json& object, const char* name, float& value)
    {
        if (!object.contains(name)) { return true; }
        if (!object[name].is_number()) { return false; }
        value = object[name].get<float>();
        return std::isfinite(value);
    }

    inline bool OptionalBool(const Json& object, const char* name, bool& value)
    {
        if (!object.contains(name)) { return true; }
        if (!object[name].is_boolean()) { return false; }
        value = object[name].get<bool>();
        return true;
    }

    inline bool ValidShading(const LightShadingSettings& value)
    {
        return static_cast<unsigned>(value.model) < std::size(ShadingModels) &&
            std::isfinite(value.diffuseScale) && value.diffuseScale >= 0 &&
            std::isfinite(value.specularScale) && value.specularScale >= 0 &&
            std::isfinite(value.threshold) && value.threshold >= -1 && value.threshold <= 1 &&
            std::isfinite(value.albedoBlend) && value.albedoBlend >= 0 && value.albedoBlend <= 1 &&
            std::isfinite(value.normalInfluence) && value.normalInfluence >= 0 && value.normalInfluence <= 1;
    }

    inline bool ReadShading(const Json& object, LightShadingSettings& value)
    {
        if (!object.contains("shading")) { return true; }
        const Json& data = object["shading"];
        if (!data.is_object()) { return false; }
        if (data.contains("model"))
        {
            if (!data["model"].is_string()) { return false; }
            const std::string& name = data["model"].get_ref<const std::string&>();
            std::size_t index = 0;
            while (index < std::size(ShadingModels) && name != ShadingModels[index]) { ++index; }
            if (index == std::size(ShadingModels)) { return false; }
            value.model = static_cast<LightShadingModel>(index);
        }
        return OptionalFloat(data, "diffuseScale", value.diffuseScale) &&
            OptionalFloat(data, "specularScale", value.specularScale) && OptionalFloat(data, "threshold", value.threshold) &&
            OptionalFloat(data, "albedoBlend", value.albedoBlend) && OptionalBool(data, "materialMask", value.materialMask) &&
            OptionalFloat(data, "normalInfluence", value.normalInfluence) && ValidShading(value);
    }

    inline bool ValidShadowBias(const std::optional<LightShadowBias>& value)
    {
        return !value || (std::isfinite(value->slope) && value->slope >= 0 &&
            std::isfinite(value->normal) && value->normal >= 0 && std::isfinite(value->depth) && value->depth >= 0);
    }

    inline bool ReadShadowBias(const Json& object, std::optional<LightShadowBias>& value)
    {
        if (!object.contains("shadowBias")) { return true; }
        const Json& data = object["shadowBias"];
        LightShadowBias bias;
        if (!data.is_object() || !OptionalFloat(data, "slope", bias.slope) ||
            !OptionalFloat(data, "normal", bias.normal) || !OptionalFloat(data, "depth", bias.depth)) { return false; }
        value = bias;
        return ValidShadowBias(value);
    }

    inline void WriteShading(Json& object, const LightShadingSettings& value)
    {
        if (!(value != LightShadingSettings{})) { return; }
        object["shading"] = {{"model", ShadingModels[static_cast<unsigned>(value.model)]},
            {"diffuseScale", value.diffuseScale}, {"specularScale", value.specularScale}, {"threshold", value.threshold},
            {"albedoBlend", value.albedoBlend}, {"materialMask", value.materialMask}, {"normalInfluence", value.normalInfluence}};
    }

    template<class Light> bool ValidLocalOptions(const Light& value)
    {
        return std::isfinite(value.sourceRadius) && value.sourceRadius >= 0 &&
            std::isfinite(value.sourceLength) && value.sourceLength >= 0 &&
            std::isfinite(value.falloffExponent) && value.falloffExponent >= 0 && ValidShading(value.shading);
    }

    template<class Light> bool ReadLocalOptions(const Json& object, Light& value)
    {
        return OptionalFloat(object, "sourceRadius", value.sourceRadius) && OptionalFloat(object, "sourceLength", value.sourceLength) &&
            OptionalFloat(object, "falloffExponent", value.falloffExponent) && OptionalBool(object, "inverseSquaredFalloff", value.inverseSquaredFalloff) &&
            ReadShading(object, value.shading) && ValidLocalOptions(value);
    }

    template<class Light> void WriteLocalOptions(Json& object, const Light& value)
    {
        if (value.sourceRadius != 0) { object["sourceRadius"] = value.sourceRadius; }
        if (value.sourceLength != 0) { object["sourceLength"] = value.sourceLength; }
        if (value.falloffExponent != 2) { object["falloffExponent"] = value.falloffExponent; }
        if (value.inverseSquaredFalloff) { object["inverseSquaredFalloff"] = true; }
        WriteShading(object, value.shading);
    }
}
