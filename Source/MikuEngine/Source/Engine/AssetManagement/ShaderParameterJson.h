#pragma once
#include "Rendering/Material/ShaderParameters.h"
#include <cmath>
#include "Engine/AssetManagement/AssetKey.h"
#include <nlohmann/json.hpp>

namespace MIKU
{
    inline bool IsShaderParameterName(std::string_view name)
    {
        const auto isLetter = [](char c) { return c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); };
        if (name.empty() || !isLetter(name.front())) { return false; }
        for (char c : name.substr(1))
        {
            if (!isLetter(c) && !(c >= '0' && c <= '9')) { return false; }
        }
        return true;
    }

    // Scalars, vectors and texture references are unambiguous without a separate type tag.
    // Each caller resolves texture strings relative to its own asset format.
    inline bool ReadShaderParameterValue(const nlohmann::json& data, ShaderParameterValue& value)
    {
        ShaderParameterValue parsed;
        if (const std::string* texture = data.get_ptr<const std::string*>())
        {
            if (texture->empty()) { return false; }
            parsed.type = ShaderParameterType::Texture2D;
            parsed.texture = *texture;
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
                (IsShaderResourceParameter(value.type) && !IsValidMeshAssetKey(value.texture))) { return false; }
            values.emplace(field.key(), std::move(value));
        }
        return true;
    }

    inline bool WriteShaderParameters(const ShaderParameterValues& values, nlohmann::json& component)
    {
        if (values.empty()) { return true; }
        nlohmann::json parameters = nlohmann::json::object();
        for (const ShaderParameterValues::value_type& field : values)
        {
            if (!IsShaderParameterName(field.first)) { return false; }
            const ShaderParameterValue& value = field.second;
            if (IsShaderResourceParameter(value.type))
            {
                if (value.texture.empty() || !IsValidMeshAssetKey(value.texture)) { return false; }
                parameters[field.first] = value.texture;
                continue;
            }
            const std::size_t count = ShaderParameterComponents(value.type);
            if (!std::all_of(value.numbers.begin(), value.numbers.begin() + count,
                             [](float n) { return std::isfinite(n); })) { return false; }
            if (count == 1) { parameters[field.first] = value.numbers.front(); }
            else { parameters[field.first] = std::vector<float>(value.numbers.begin(), value.numbers.begin() + count); }
        }
        component["shaderParameters"] = std::move(parameters);
        return true;
    }

}
