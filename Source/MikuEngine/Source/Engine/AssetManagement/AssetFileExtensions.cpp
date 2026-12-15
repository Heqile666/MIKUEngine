#include "mikupch.h"
#include "AssetFileExtensions.h"
#include "ShaderAsset.h"
#include "Importers/FbxSceneImporter.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace MIKU::AssetFileExtensions
{
    bool IsMeshAssetFile(const std::filesystem::path& file)
    {
        const std::string extension = file.extension().u8string();
        if (IsGltf(extension)) { return true; }
        if (!Equals(extension, Json)) { return false; }
        std::ifstream stream(file, std::ios::binary);
        return stream && IsFbxSceneManifest(nlohmann::json::parse(stream, nullptr, false));
    }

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

    bool IsShaderAssetFile(const std::filesystem::path& path, ShaderTarget* target)
    {
        const std::string extension = path.extension().u8string();
        if (IsShaderDescriptor(extension))
        {
            if (target) { *target = ShaderTarget::Surface; }
            return true;
        }
        if (!Equals(extension, ShaderSource)) { return false; }
        const auto usage = ReadShaderTarget(path);
        if (!usage) { return false; }
        if (target) { *target = *usage; }

        // A descriptor-driven effect often has a same-named source with a PSMain entry.
        // Its generated parameter accessors are available only when compiling the descriptor.
        {
            std::filesystem::path descriptor = path;
            descriptor.replace_extension(Shader);
            const std::filesystem::path referenced = DescriptorShaderSource(descriptor);
            std::error_code error;
            if (!referenced.empty() && std::filesystem::equivalent(path, referenced, error)) { return false; }
        }
        return true;
    }
}
