#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace MIKU
{
    enum class ShaderParameterType;
    // The key identifies built-ins and raw buffers. File texture dimensions come from the decoded image.
    ShaderParameterType ShaderResourceTypeHint(std::string_view key);

    // Keys are optional, slash-separated UTF-8 paths relative to Content.
    bool IsValidAssetKey(const std::string& key);
    // The root is canonical. Existing references must still be inside it after resolving links.
    std::filesystem::path ResolveAssetFile(const std::filesystem::path& root, const std::filesystem::path& input);
    bool IsValidMaterialAssetKey(const std::string& key);
    bool IsValidShaderAssetKey(const std::string& key);
    bool IsValidAnimationAssetKey(const std::string& key);
}
