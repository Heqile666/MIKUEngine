#include "mikupch.h"
#include "ShaderAssetCompiler.h"
#include "AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/Hash/Sha256.h"
#include "AssetKey.h"
#include <algorithm>
#include <atomic>
#include <fstream>

namespace MIKU
{
    static std::atomic<std::uint64_t> compilationCount{0};
    std::uint64_t GetShaderCompilationCount() { return compilationCount.load(std::memory_order_relaxed); }

    namespace fs = std::filesystem;

    namespace
    {
        constexpr char SurfacePixelProfile[] = "ps_6_6";

        bool PublishCacheEntry(const fs::path& file, const std::string& bytes, std::string* error)
        {
            // Two editors may compile the same key while the cache is cold. Windows may deny
            // replacing a file that the other editor has already published and opened for reading.
            const auto matches = [&]() {
                std::error_code ec;
                if (fs::file_size(file, ec) != bytes.size() || ec) { return false; }
                std::ifstream existing(file, std::ios::binary);
                std::string contents(bytes.size(), '\0');
                return existing.read(contents.data(), contents.size()) && contents == bytes;
            };
            std::string diagnostic;
            if (matches() || WriteTextFileAtomically(file, bytes, &diagnostic) || matches()) { return true; }
            if (error) { *error = std::move(diagnostic); }
            return false;
        }

        fs::path ResolveSource(const ShaderAsset& shader, const fs::path& contentRoot, std::string* error)
        {
            const auto source = ResolveAssetFile(contentRoot, shader.source);
            if (!source.empty()) { return source; }
            Log::Error("Expected an HLSL source inside the shader root for " + shader.source.u8string(), error);
            return {};
        }
    }

    bool CollectSurfaceShaderSources(const ShaderAsset& shader, const fs::path& contentRoot,
                                     const fs::path& shaderLibrary, std::vector<fs::path>& files, std::string* error)
    {
        const fs::path source = ResolveSource(shader, contentRoot, error);
        if (source.empty()) { return false; }
        // Reuse the import snapshot. Simple programs without includes need no DXC session.
        if (shader.hlsl.authored.find('#') == std::string::npos)
        {
            if (std::find(files.begin(), files.end(), source) == files.end()) { files.push_back(source); }
        }
        else
        {
            const auto compiler = ShaderCompiler::Open({source, contentRoot, SurfacePixelProfile}, shaderLibrary, error);
            if (!compiler) { return false; }
            const auto unit = SurfaceTranslationUnit(shader.layout, source, compiler->GetIncludeDirectory());
            if (!compiler->Preprocess(unit, &shader.hlsl.bindless, nullptr, &files, error)) { return false; }
        }
        const auto& key = shader.hlsl.lightParameterFile;
        if (!key.empty())
        {
            const auto file = ResolveAssetFile(contentRoot, fs::u8path(key));
            if (file.empty()) { return Log::Error("Invalid light parameter header: " + key, error); }
            if (std::find(files.begin(), files.end(), file) == files.end()) { files.push_back(file); }
        }
        for (const auto& file : shader.hlsl.parameterFiles)
        {
            if (std::find(files.begin(), files.end(), file) == files.end()) { files.push_back(file); }
        }
        return true;
    }

    ShaderAssetCompiler::ShaderAssetCompiler(const ShaderAsset& asset, const fs::path& root, const fs::path& library,
                                             const fs::path& projectRoot)
        : shader(asset), contentRoot(root), shaderLibrary(library), projectContent(projectRoot.empty() ? root : projectRoot) {}

    fs::path ShaderAssetCompiler::CacheFile(const std::string& key, std::string* error)
    {
        if (key.empty()) { Log::Error("Cannot hash shader: " + shader.source.u8string(), error); return {}; }
        if (cacheDirectory.empty())
        {
            // Engine sources may be installed read-only. Cache compiled programs with the active project.
            const auto project = ProjectDescriptor::FindOwner(projectContent);
            const auto directory = (project ? project->rootDirectory : projectContent.parent_path()) / "Saved" / "ShaderCache";
            std::error_code ec;
            fs::create_directories(directory, ec);
            if (ec) { Log::Error("Cannot create shader cache in " + directory.u8string() + " (" + ec.message() + ")", error); return {}; }
            cacheDirectory = directory;
        }
        return cacheDirectory / (key + AssetFileExtensions::ShaderBytecode);
    }

    fs::path ShaderAssetCompiler::CompileVertex(std::string* error)
    {
        const fs::path source = ResolveSource(shader, contentRoot, error);
        if (source.empty()) { return {}; }
        const auto compiler = ShaderCompiler::Open({source, contentRoot, "vs_6_6"}, shaderLibrary, error);
        if (!compiler) { return {}; }
        const auto unit = MeshVertexTranslationUnit(shader.layout, source, compiler->GetIncludeDirectory());
        const auto* bindless = shader.layout.vertexModifier ? &shader.hlsl.bindless : nullptr;
        std::string expanded, signature;
        if (!compiler->Preprocess(unit, bindless, &expanded, nullptr, error) ||
            !compiler->GetCompilationSignature("VSMain", signature, error)) { return {}; }
        const auto artifact = CacheFile(Sha256({"mesh-vertex-v1|", signature, expanded}), error);
        if (artifact.empty() || compiler->HasDxilProgram(artifact)) { return artifact; }
        std::string bytecode;
        compilationCount.fetch_add(1, std::memory_order_relaxed);
        if (!compiler->Compile(expanded, "VSMain", bytecode, error) || !PublishCacheEntry(artifact, bytecode, error)) { return {}; }
        return artifact;
    }

    bool ShaderAssetCompiler::PreparePixelSource(std::string* error)
    {
        if (pixelCompiler) { return true; }
        const fs::path source = ResolveSource(shader, contentRoot, error);
        if (source.empty()) { return false; }
        auto compiler = ShaderCompiler::Open({source, contentRoot, SurfacePixelProfile}, shaderLibrary, error);
        if (!compiler) { return false; }
        unit = SurfaceTranslationUnit(shader.layout, source, compiler->GetIncludeDirectory());
        if (!compiler->Preprocess(unit, &shader.hlsl.bindless, &finalInput, nullptr, error)) { return false; }
        pixelCompiler = std::move(compiler);
        return true;
    }

    fs::path ShaderAssetCompiler::CompilePixel(const std::string& entry, ShaderParameterUsage& usage, std::string* error)
    {
        std::string signature;
        if (!PreparePixelSource(error) || !pixelCompiler->GetCompilationSignature(entry, signature, error)) { return {}; }
        const std::string key = Sha256({"hlsl-pixel-v1|", ShaderTargetName(shader.target), signature,
                                        finalInput, shader.hlsl.authored});
        const auto artifact = CacheFile(key, error);
        if (artifact.empty()) { return {}; }
        std::error_code ec;
        // Usage is generated cache data. Rebuild an incomplete pair after an interrupted write.
        const fs::path bindings = cacheDirectory / (key + ".bindings");
        const size_t words = shader.layout.byteSize / sizeof(std::uint32_t);
        if (fs::file_size(bindings, ec) == words && !ec && pixelCompiler->HasDxilProgram(artifact))
        {
            std::ifstream stream(bindings, std::ios::binary);
            usage.mask.resize(words);
            if (stream.read(usage.mask.data(), words) && usage.mask.find_first_not_of("01") == std::string::npos)
            { return artifact; }
        }
        if (authoredSource.empty() &&
            !pixelCompiler->Preprocess(unit, &shader.hlsl.authored, &authoredSource, nullptr, error)) { return {}; }
        if (!pixelCompiler->ReflectParameters(authoredSource, entry, shader.layout, usage, error)) { return {}; }
        std::string bytecode;
        compilationCount.fetch_add(1, std::memory_order_relaxed);
        if (!pixelCompiler->Compile(finalInput, entry, bytecode, error)) { return {}; }
        if (!PublishCacheEntry(bindings, usage.mask, error) || !PublishCacheEntry(artifact, bytecode, error)) { return {}; }
        return artifact;
    }
}
