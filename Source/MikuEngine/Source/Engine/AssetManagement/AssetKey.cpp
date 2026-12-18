#include "mikupch.h"
#include "AssetKey.h"
#include "Foundation/IO/RelativePath.h"
#include "AssetFileExtensions.h"
#include "Rendering/Shader/ShaderParameters.h"
#include <algorithm>
#include <string_view>

namespace MIKU
{
    ShaderParameterType ShaderResourceTypeHint(std::string_view key)
    {
        if (const auto type = BuiltinShaderResourceType(key)) { return *type; }
        const auto dot = key.rfind('.');
        if (dot != key.npos && AssetFileExtensions::Equals(key.substr(dot), AssetFileExtensions::Buffer))
        { return ShaderParameterType::ByteAddressBuffer; }
        return ShaderParameterType::Texture2D;
    }

    bool IsValidAssetKey(const std::string& key)
    {
        return key.empty() || IsNormalizedRelativePath(key);
    }

    std::filesystem::path ResolveAssetFile(const std::filesystem::path& root, const std::filesystem::path& input)
    {
        namespace fs = std::filesystem;
        if (root.empty() || input.empty()) { return {}; }
        std::error_code ec;
        const auto file = fs::canonical(input.is_absolute() ? input : root / input, ec);
        if (ec || !fs::is_regular_file(file, ec)) { return {}; }
        const std::string key = file.lexically_relative(root).generic_u8string();
        return !key.empty() && IsValidAssetKey(key) ? file : fs::path{};
    }

    bool IsValidAnimationAssetKey(const std::string& key)
    {
        if (!IsValidAssetKey(key)) { return false; }
        const std::size_t filename = key.find_last_of('/') + 1;
        const std::size_t dot = key.rfind('.');
        return dot != std::string::npos && dot > filename &&
               AssetFileExtensions::Equals(std::string_view(key).substr(dot), AssetFileExtensions::Animation);
    }

    bool IsValidMaterialAssetKey(const std::string& key)
    {
        if (key.empty()) { return true; }
        const auto dot = key.rfind('.');
        return IsValidAssetKey(key) && dot != key.npos && dot > key.find_last_of('/') + 1 &&
            AssetFileExtensions::Equals(std::string_view(key).substr(dot), AssetFileExtensions::Material);
    }

    bool IsValidShaderAssetKey(const std::string& key)
    {
        if (key.empty()) { return true; }
        if (!IsValidAssetKey(key)) { return false; }
        const std::size_t filename = key.find_last_of('/') + 1;
        const std::size_t dot = key.rfind('.');
        return dot != std::string::npos && dot > filename && AssetFileExtensions::IsShader(std::string_view(key).substr(dot));
    }
}
