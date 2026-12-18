#include "mikupch.h"
#include "AssetFileExtensions.h"
#include "Rendering/ShaderCompiler/HlslSource.h"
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

    bool IsShaderAssetFile(const std::filesystem::path& path, ShaderTarget* target)
    {
        if (!IsShader(path.extension().u8string())) { return false; }
        const auto usage = ReadShaderTarget(path);
        if (!usage) { return false; }
        if (target) { *target = *usage; }
        return true;
    }
}
