#pragma once
#include "Engine/Components/LightComponents.h"
#include "Engine/AssetManagement/ShaderParameterJson.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include <cstring>

namespace MIKU::LightComponentJson
{
    using Json = nlohmann::json;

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

    template<class Light> bool ValidResponse(const Light& value)
    {
        return std::isfinite(value.diffuseScale) && value.diffuseScale >= 0 &&
               std::isfinite(value.specularScale) && value.specularScale >= 0;
    }

    template<class Light> bool ReadResponse(const Json& object, Light& value)
    {
        if (object.contains("shading") ||
            (object.contains("parameters") && !ReadShaderParameters(object["parameters"], value.parameters))) { return false; }
        for (const auto& field : value.parameters)
        { if (field.second.type != ShaderParameterType::Float) { return false; } }
        return OptionalFloat(object, "diffuseScale", value.diffuseScale) &&
               OptionalFloat(object, "specularScale", value.specularScale) && ValidResponse(value);
    }

    template<class Light> void WriteResponse(Json& object, const Light& value)
    {
        if (value.diffuseScale != 1.f) { object["diffuseScale"] = value.diffuseScale; }
        if (value.specularScale != 1.f) { object["specularScale"] = value.specularScale; }
        for (const auto& field : value.parameters) { object["parameters"][field.first] = field.second.numbers.front(); }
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

    template<class Light> bool ValidLocalOptions(const Light& value)
    {
        return std::isfinite(value.sourceRadius) && value.sourceRadius >= 0 &&
            std::isfinite(value.sourceLength) && value.sourceLength >= 0 &&
            std::isfinite(value.softSourceRadius) && value.softSourceRadius >= 0 &&
            std::isfinite(glm::dot(value.sourceTangent, value.sourceTangent)) &&
            std::isfinite(value.falloffExponent) && value.falloffExponent >= 0 && ValidResponse(value);
    }

    template<class Light> bool ReadLocalOptions(const Json& object, Light& value)
    {
        if (object.contains("sourceTangent"))
        {
            const auto& axis = object["sourceTangent"];
            if (!axis.is_array() || axis.size() != 3) { return false; }
            for (int i = 0; i < 3; ++i)
            {
                if (!axis[i].is_number()) { return false; }
                value.sourceTangent[i] = axis[i].get<float>();
            }
        }
        return OptionalFloat(object, "softSourceRadius", value.softSourceRadius) &&
            OptionalFloat(object, "sourceRadius", value.sourceRadius) && OptionalFloat(object, "sourceLength", value.sourceLength) &&
            OptionalFloat(object, "falloffExponent", value.falloffExponent) && OptionalBool(object, "inverseSquaredFalloff", value.inverseSquaredFalloff) &&
            ReadResponse(object, value) && ValidLocalOptions(value);
    }

    template<class Light> void WriteLocalOptions(Json& object, const Light& value)
    {
        if (value.softSourceRadius != 0) { object["softSourceRadius"] = value.softSourceRadius; }
        if (value.sourceTangent != glm::vec3(0.f))
        {
            const auto& axis = value.sourceTangent;
            object["sourceTangent"] = {axis.x, axis.y, axis.z};
        }
        if (value.sourceRadius != 0) { object["sourceRadius"] = value.sourceRadius; }
        if (value.sourceLength != 0) { object["sourceLength"] = value.sourceLength; }
        if (value.falloffExponent != 2) { object["falloffExponent"] = value.falloffExponent; }
        if (value.inverseSquaredFalloff) { object["inverseSquaredFalloff"] = true; }
        WriteResponse(object, value);
    }
}
