#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace MIKU
{
    inline constexpr char ShaderDefaultWhiteTexture[] = "white";
    enum class ShaderParameterType { Float, Float2, Float3, Float4, Texture2D };

    inline constexpr std::array<std::string_view, 5> ShaderParameterTypeNames = {
        "float", "float2", "float3", "float4", "Texture2D"
    };

    constexpr std::string_view ShaderParameterTypeName(ShaderParameterType type)
    {
        return ShaderParameterTypeNames[static_cast<std::size_t>(type)];
    }

    inline std::optional<ShaderParameterType> ParseShaderParameterType(std::string_view name)
    {
        for (std::size_t i = 0; i < ShaderParameterTypeNames.size(); ++i)
        {
            if (ShaderParameterTypeNames[i] == name) { return static_cast<ShaderParameterType>(i); }
        }
        return std::nullopt;
    }

    constexpr std::uint32_t ShaderParameterComponents(ShaderParameterType type)
    {
        switch (type)
        {
        case ShaderParameterType::Float2: return 2;
        case ShaderParameterType::Float3: return 3;
        case ShaderParameterType::Float4: return 4;
        default: return 1;
        }
    }

    struct ShaderParameterValue
    {
        ShaderParameterType type = ShaderParameterType::Float;
        std::array<float, 4> numbers{};
        std::string texture;

        bool operator==(const ShaderParameterValue& other) const
        {
            return type == other.type && numbers == other.numbers && texture == other.texture;
        }
        bool operator!=(const ShaderParameterValue& other) const { return !(*this == other); }
    };

    using ShaderParameterValues = std::map<std::string, ShaderParameterValue>;

    struct ShaderParameter
    {
        std::string name;
        ShaderParameterValue defaultValue;
        std::uint32_t byteOffset = 0;
        std::optional<std::array<float, 2>> range;
        bool color = false;
        std::string displayName;

        const std::string& GetDisplayName() const { return displayName.empty() ? name : displayName; }
    };

    struct ShaderParameterLayout
    {
        std::vector<ShaderParameter> parameters;
        std::uint32_t byteSize = 0;

        bool Append(ShaderParameter parameter)
        {
            const std::uint32_t bytes = sizeof(std::uint32_t) * ShaderParameterComponents(parameter.defaultValue.type);
            if (byteSize > UINT32_MAX - bytes) { return false; }
            parameter.byteOffset = byteSize;
            parameters.push_back(std::move(parameter));
            byteSize += bytes;
            return true;
        }

        const ShaderParameter* Find(const std::string& name) const
        {
            for (const ShaderParameter& parameter : parameters)
            {
                if (parameter.name == name) { return &parameter; }
            }
            return nullptr;
        }
    };

    inline const ShaderParameterValue& ResolveShaderParameterValue(const ShaderParameter& parameter,
            const ShaderParameterValues& model, const ShaderParameterValues& mesh, const ShaderParameterValues* slot)
    {
        for (const ShaderParameterValues* values : {slot, &mesh, &model})
        {
            if (!values) { continue; }
            const ShaderParameterValues::const_iterator found = values->find(parameter.name);
            if (found != values->end() && found->second.type == parameter.defaultValue.type) { return found->second; }
        }
        return parameter.defaultValue;
    }
}
