#pragma once
#include "Rendering/Shader/ShaderParameters.h"
#include <cmath>
#include "Engine/AssetManagement/AssetKey.h"
#include <nlohmann/json.hpp>

namespace MIKU
{
    // Saved resource keys have no type tag. AssetManager resolves the exact texture dimension after upload.
    inline bool ReadShaderParameterValue(const nlohmann::json& data, ShaderParameterValue& value)
    {
        ShaderParameterValue parsed;
        if (const auto* key = data.get_ptr<const std::string*>())
        {
            if (key->empty()) { return false; }
            parsed.type = ShaderResourceTypeHint(*key);
            parsed.resourceKey = *key;
        }
        else
        {
            const bool vector = data.is_array();
            if (vector && (data.size() < 2 || data.size() > 4)) { return false; }
            const std::size_t width = vector ? data.size() : 1;
            constexpr ShaderParameterType types[] = {ShaderParameterType::Float, ShaderParameterType::Float2,
                                                     ShaderParameterType::Float3, ShaderParameterType::Float4};
            parsed.type = types[width - 1];
            for (std::size_t i = 0; i < width; ++i)
            {
                const nlohmann::json& component = vector ? data[i] : data;
                if (!component.is_number()) { return false; }
                parsed.numbers[i] = component.get<float>();
                if (!std::isfinite(parsed.numbers[i])) { return false; }
            }
        }
        value = std::move(parsed);
        return true;
    }

    inline bool ReadShaderParameters(const nlohmann::json& object, ShaderParameterValues& values)
    {
        if (!object.is_object()) { return false; }
        for (nlohmann::json::const_iterator field = object.begin(); field != object.end(); ++field)
        {
            ShaderParameterValue value;
            if (!IsShaderParameterName(field.key()) || !ReadShaderParameterValue(*field, value) ||
                (IsShaderResourceParameter(value.type) && !IsValidAssetKey(value.resourceKey))) { return false; }
            values.emplace(field.key(), std::move(value));
        }
        return true;
    }

    inline bool WriteShaderParameters(const ShaderParameterValues& values, nlohmann::json& component,
                                      const char* key = "shaderParameters")
    {
        if (values.empty()) { return true; }
        nlohmann::json parameters = nlohmann::json::object();
        for (const ShaderParameterValues::value_type& field : values)
        {
            if (!IsShaderParameterName(field.first)) { return false; }
            const ShaderParameterValue& value = field.second;
            if (IsShaderResourceParameter(value.type))
            {
                if (value.embeddedImage || value.resourceKey.empty() || !IsValidAssetKey(value.resourceKey)) { return false; }
                parameters[field.first] = value.resourceKey;
                continue;
            }
            const std::size_t count = ShaderParameterComponents(value.type);
            if (!std::all_of(value.numbers.begin(), value.numbers.begin() + count,
                             [](float n) { return std::isfinite(n); })) { return false; }
            if (count == 1) { parameters[field.first] = value.numbers.front(); }
            else { parameters[field.first] = std::vector<float>(value.numbers.begin(), value.numbers.begin() + count); }
        }
        component[key] = std::move(parameters);
        return true;
    }

}
