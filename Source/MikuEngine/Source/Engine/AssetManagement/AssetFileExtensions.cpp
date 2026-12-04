#include "mikupch.h"
#include "AssetFileExtensions.h"
#include "ShaderAsset.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace MIKU::AssetFileExtensions
{
    std::filesystem::path DescriptorShaderSource(const std::filesystem::path& descriptor)
    {
        std::ifstream stream(descriptor, std::ios::binary);
        if (!stream) { return {}; }
        const nlohmann::json document = nlohmann::json::parse(stream, nullptr, false);
        const nlohmann::json::const_iterator source = document.find("source");
        if (source == document.end() || !source->is_string()) { return {}; }
        std::error_code error;
        return std::filesystem::canonical(descriptor.parent_path() / std::filesystem::u8path(source->get_ref<const std::string&>()), error);
    }

    bool IsShaderAssetFile(const std::filesystem::path& path)
    {
        const std::string extension = path.extension().u8string();
        if (IsShaderDescriptor(extension)) { return true; }
        if (!Equals(extension, ShaderSource) || !IsSurfaceShaderSource(path)) { return false; }

        // A descriptor-driven effect often has a same-named source with a PSMain entry.
        // Its generated parameter accessors are available only when compiling the descriptor.
        for (const char* suffix : {Shader, LegacyShader})
        {
            std::filesystem::path descriptor = path;
            descriptor.replace_extension(suffix);
            const std::filesystem::path referenced = DescriptorShaderSource(descriptor);
            std::error_code error;
            if (!referenced.empty() && std::filesystem::equivalent(path, referenced, error)) { return false; }
        }
        return true;
    }
}
