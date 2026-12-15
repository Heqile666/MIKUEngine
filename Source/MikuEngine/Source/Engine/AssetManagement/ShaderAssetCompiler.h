#pragma once
#include <cstdint>
#include "Rendering/ShaderCompiler/ShaderCompilerModule.h"
#include "Engine/AssetManagement/ShaderAsset.h"

namespace MIKU
{
    std::uint64_t GetShaderCompilationCount();

    // One import owns one compiler session. Entries share preprocessing, never reflection or usage.
    class ShaderAssetCompiler
    {
    public:
        ShaderAssetCompiler(const ShaderAsset& asset, const std::filesystem::path& descriptor,
            const std::filesystem::path& contentRoot, const std::filesystem::path& shaderLibrary);

        std::filesystem::path CompileVertex(std::string* error);
        std::filesystem::path CompilePixel(const std::string& entry, ShaderParameterUsage& usage, std::string* error);

    private:
        bool PreparePixelSource(std::string* error);
        std::filesystem::path CacheFile(const std::string& key, std::string* error);

        const ShaderAsset& shader;
        std::filesystem::path descriptor, contentRoot, shaderLibrary, cacheDirectory;
        std::unique_ptr<ShaderCompiler> pixelCompiler;
        std::string unit, finalInput, authoredSource;
    };

    // Collect the project's source and included files using the same preprocessing rules as compilation.
    bool CollectSurfaceShaderSources(const ShaderAsset& shader, const std::filesystem::path& descriptor,
        const std::filesystem::path& contentRoot, const std::filesystem::path& shaderLibrary,
        std::vector<std::filesystem::path>& files, std::string* error);
}
