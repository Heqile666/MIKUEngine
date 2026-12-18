#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace MIKU
{
    inline constexpr char ShaderDefaultWhiteTexture[] = "white";
    inline constexpr char DefaultSurfaceTextureName[] = "BaseColorMap";
    enum class ShaderParameterType { Float, Float2, Float3, Float4, Texture2D, TextureCube, Texture3D, ByteAddressBuffer };

    inline constexpr std::array<std::string_view, 8> ShaderParameterTypeNames = {
        "float", "float2", "float3", "float4", "Texture2D", "TextureCube", "Texture3D", "ByteAddressBuffer"
    };

    constexpr bool IsShaderTextureParameter(ShaderParameterType type)
    {
        return type == ShaderParameterType::Texture2D || type == ShaderParameterType::TextureCube || type == ShaderParameterType::Texture3D;
    }

    // ByteAddressBuffer loads address whole 32-bit words. The upload API accepts a 32-bit byte count.
    constexpr bool IsValidShaderBufferSize(std::uintmax_t bytes)
    {
        return bytes > 0 && bytes <= UINT32_MAX && bytes % sizeof(std::uint32_t) == 0;
    }

    constexpr bool IsShaderResourceParameter(ShaderParameterType type)
    {
        return IsShaderTextureParameter(type) || type == ShaderParameterType::ByteAddressBuffer;
    }

    struct ShaderResourceDefault
    {
        ShaderParameterType type;
        const char* key;
    };

    inline constexpr ShaderResourceDefault ShaderResourceDefaults[] = {
        {ShaderParameterType::Texture2D, ShaderDefaultWhiteTexture},
        {ShaderParameterType::TextureCube, "white_cube"},
        {ShaderParameterType::Texture3D, "white_volume"},
        {ShaderParameterType::ByteAddressBuffer, "zero_buffer"},
    };

    constexpr const char* DefaultShaderResource(ShaderParameterType type)
    {
        for (const auto& entry : ShaderResourceDefaults) { if (entry.type == type) { return entry.key; } }
        return "";
    }

    constexpr std::optional<ShaderParameterType> BuiltinShaderResourceType(std::string_view key)
    {
        for (const auto& entry : ShaderResourceDefaults) { if (key == entry.key) { return entry.type; } }
        return std::nullopt;
    }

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
        std::string resourceKey;
        bool hasSrgbView = true; // Derived from the registered resource, never serialized.
        // An imported image can be backed by model bytes instead of a separate content file.
        std::shared_ptr<const std::vector<std::uint8_t>> embeddedImage;

        bool operator==(const ShaderParameterValue& other) const
        {
            return type == other.type && numbers == other.numbers && resourceKey == other.resourceKey;
        }
        bool operator!=(const ShaderParameterValue& other) const { return !(*this == other); }
    };

    using ShaderParameterValues = std::map<std::string, ShaderParameterValue>;

    // These are binding policies, never texture asset paths or serialized overrides.
    enum class TextureFallback { White, Normal, Gray, Black };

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

    struct ShaderParameter
    {
        std::string name;
        ShaderParameterValue defaultValue;
        std::uint32_t byteOffset = 0;
        std::optional<std::array<float, 2>> range;
        bool color = false;
        std::string displayName;
        bool srgb = false;
        bool unsignedInteger = false;
        std::vector<std::string> choices;
        bool usedByEntry = true; // Union of reflected usage across the compiled passes.
        TextureFallback fallback = TextureFallback::White;
        std::string group; // Starts an inspector section, until the next group.

        bool Accepts(const ShaderParameterValue& value) const
        { return defaultValue.type == value.type && (!srgb || value.hasSrgbView); }

        const std::string& GetDisplayName() const { return displayName.empty() ? name : displayName; }
    };

    inline const ShaderParameterValue& ResolveShaderParameterValue(const ShaderParameter& parameter,
            const ShaderParameterValues& defaults, const ShaderParameterValues* overrides = nullptr)
    {
        for (const ShaderParameterValues* values : {overrides, &defaults})
        {
            if (!values) { continue; }
            const ShaderParameterValues::const_iterator found = values->find(parameter.name);
            if (found != values->end() && parameter.Accepts(found->second)) { return found->second; }
        }
        return parameter.defaultValue;
    }
}
