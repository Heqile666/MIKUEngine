#pragma once
#include "Engine/AssetManagement/ShaderAsset.h"

namespace MIKU
{
    // Returns an immutable compiled artifact shared by descriptors with the same compiled inputs.
    std::filesystem::path CompileSurfaceShader(const ShaderAsset& shader, const std::filesystem::path& descriptor,
        const std::filesystem::path& contentRoot, const std::filesystem::path& shaderLibrary, std::string* error);

    // Collect the project's source and included files using the same preprocessing rules as compilation.
    bool CollectSurfaceShaderSources(const ShaderAsset& shader, const std::filesystem::path& descriptor,
        const std::filesystem::path& contentRoot, const std::filesystem::path& shaderLibrary,
        std::vector<std::filesystem::path>& files, std::string* error);
}
