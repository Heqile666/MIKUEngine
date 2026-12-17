#include "mikupch.h"
#include "ShaderAssetCompiler.h"
#include "AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/Hash/Sha256.h"
#include "AssetKey.h"
#include <atomic>
#include <fstream>
#include <limits>
#include <cstring>
#include <sstream>

namespace MIKU
{
    static std::atomic<std::uint64_t> compilationCount{0};
    std::uint64_t GetShaderCompilationCount() { return compilationCount.load(std::memory_order_relaxed); }

    namespace fs = std::filesystem;

    namespace
    {
        constexpr char SurfacePixelProfile[] = "ps_6_6";

        fs::path ResolveSource(const ShaderAsset& shader, const fs::path& descriptor, const fs::path& contentRoot, std::string* error)
        {
            const auto source = ResolveAssetFile(contentRoot, descriptor.parent_path() / shader.source);
            if (!source.empty()) { return source; }
            Log::Error("Expected an HLSL source inside project Content for " + descriptor.u8string(), error);
            return {};
        }
    }

    bool CollectSurfaceShaderSources(const ShaderAsset& shader, const fs::path& descriptor, const fs::path& contentRoot,
                                     const fs::path& shaderLibrary, std::vector<fs::path>& files, std::string* error)
    {
        const fs::path source = ResolveSource(shader, descriptor, contentRoot, error);
        if (source.empty()) { return false; }
        std::ifstream input(source, std::ios::binary);
        if (!input) { return Log::Error("Cannot read shader source: " + source.u8string(), error); }
        // Most mesh shaders only consume the generated API and have no include directives.
        input.ignore((std::numeric_limits<std::streamsize>::max)(), '#');
        if (input.bad()) { return Log::Error("Cannot read shader source: " + source.u8string(), error); }
        if (input.eof())
        {
            if (std::find(files.begin(), files.end(), source) == files.end()) { files.push_back(source); }
        }
        else
        {
            const auto compiler = ShaderCompiler::Open({source, contentRoot, SurfacePixelProfile}, shaderLibrary, error);
            if (!compiler) { return false; }
            const auto unit = SurfaceTranslationUnit(shader.layout, shader.standalone.has_value(), source, compiler->GetIncludeDirectory());
            if (!compiler->Preprocess(unit, shader.standalone ? &shader.standalone->bindless : nullptr, nullptr, &files, error))
            { return false; }
        }
        if (shader.standalone)
        {
            const auto& key = shader.standalone->lightParameterFile;
            if (!key.empty())
            {
                const auto file = ResolveAssetFile(contentRoot, fs::u8path(key));
                if (file.empty())
                { return Log::Error("Invalid light parameter header: " + key, error); }
                if (std::find(files.begin(), files.end(), file) == files.end()) { files.push_back(file); }
            }
            for (const auto& file : shader.standalone->parameterFiles)
            {
                if (std::find(files.begin(), files.end(), file) == files.end()) { files.push_back(file); }
            }
        }
        return true;
    }

    ShaderAssetCompiler::ShaderAssetCompiler(const ShaderAsset& asset, const fs::path& file,
        const fs::path& root, const fs::path& library)
        : shader(asset), descriptor(file), contentRoot(root), shaderLibrary(library) {}

    fs::path ShaderAssetCompiler::CacheFile(const std::string& key, std::string* error)
    {
        if (key.empty()) { Log::Error("Cannot hash shader: " + descriptor.u8string(), error); return {}; }
        if (cacheDirectory.empty())
        {
            const auto project = ProjectDescriptor::FindOwner(descriptor);
            const auto directory = (project ? project->rootDirectory : contentRoot.parent_path()) / "Saved" / "ShaderCache";
            std::error_code ec;
            fs::create_directories(directory, ec);
            if (ec) { Log::Error("Cannot create shader cache in " + directory.u8string() + " (" + ec.message() + ")", error); return {}; }
            cacheDirectory = directory;
        }
        return cacheDirectory / (key + AssetFileExtensions::ShaderBytecode);
    }

    fs::path ShaderAssetCompiler::CompileVertex(std::string* error)
    {
        const auto compiler = ShaderCompiler::Open({descriptor, contentRoot, "vs_6_6"}, shaderLibrary, error);
        if (!compiler) { return {}; }
        const auto source = shader.layout.vertexModifier ? ResolveSource(shader, descriptor, contentRoot, error) : fs::path{};
        if (shader.layout.vertexModifier && source.empty()) { return {}; }
        const auto unit = MeshVertexTranslationUnit(shader.layout, shader.standalone.has_value(), source, compiler->GetIncludeDirectory());
        const auto* bindless = shader.layout.vertexModifier && shader.standalone ? &shader.standalone->bindless : nullptr;
        std::string expanded, signature;
        if (!compiler->Preprocess(unit, bindless, &expanded, nullptr, error) ||
            !compiler->GetCompilationSignature("VSMain", signature, error)) { return {}; }
        const auto artifact = CacheFile(Sha256({"mesh-vertex-v1|", signature, expanded}), error);
        if (artifact.empty() || compiler->HasDxilProgram(artifact)) { return artifact; }
        std::string bytecode;
        compilationCount.fetch_add(1, std::memory_order_relaxed);
        if (!compiler->Compile(expanded, "VSMain", bytecode, error) || !WriteTextFileAtomically(artifact, bytecode, error)) { return {}; }
        return artifact;
    }

    bool ShaderAssetCompiler::PreparePixelSource(std::string* error)
    {
        if (pixelCompiler) { return true; }
        const fs::path source = ResolveSource(shader, descriptor, contentRoot, error);
        if (source.empty()) { return false; }
        auto compiler = ShaderCompiler::Open({source, contentRoot, SurfacePixelProfile}, shaderLibrary, error);
        if (!compiler) { return false; }
        unit = SurfaceTranslationUnit(shader.layout, shader.standalone.has_value(), source, compiler->GetIncludeDirectory());
        const auto* bindless = shader.standalone ? &shader.standalone->bindless : nullptr;
        if (!compiler->Preprocess(unit, bindless, &finalInput, nullptr, error)) { return false; }
        pixelCompiler = std::move(compiler);
        return true;
    }

    fs::path ShaderAssetCompiler::CompilePixel(const std::string& entry, ShaderParameterUsage& usage, std::string* error)
    {
        std::string signature;
        if (!PreparePixelSource(error) || !pixelCompiler->GetCompilationSignature(entry, signature, error)) { return {}; }
        const std::string mode = shader.standalone ? "standalone-reflected-v1|" : "";
        const std::string key = Sha256({"shader-layout-v3|", ShaderTargetName(shader.target), mode, signature, finalInput,
            shader.standalone ? std::string_view(shader.standalone->authored) : std::string_view{}});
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
        if (shader.standalone)
        {
            if (authoredSource.empty() &&
                !pixelCompiler->Preprocess(unit, &shader.standalone->authored, &authoredSource, nullptr, error)) { return {}; }
            if (!pixelCompiler->ReflectParameters(authoredSource, entry, shader.layout, usage, error)) { return {}; }
        }
        else
        {
            // Explicit v3 accessors already use descriptor heap reads. Keep their declared inputs.
            usage.mask.assign(words, '1');
        }
        std::string bytecode;
        compilationCount.fetch_add(1, std::memory_order_relaxed);
        if (!pixelCompiler->Compile(finalInput, entry, bytecode, error)) { return {}; }
        if (!WriteTextFileAtomically(bindings, usage.mask, error) || !WriteTextFileAtomically(artifact, bytecode, error)) { return {}; }
        return artifact;
    }
}
