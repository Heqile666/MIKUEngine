#include "mikupch.h"
#include "SurfaceShaderCompiler.h"
#include "AssetFileExtensions.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/IO/Sha256.h"
#include "Rendering/ShaderCompiler/ShaderCompilerModule.h"
#include <fstream>
#include <limits>

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        constexpr char SurfacePixelProfile[] = "ps_6_6";

        std::string ParameterAccessors(const ShaderParameterLayout& layout)
        {
            std::ostringstream output;
            for (const ShaderParameter& parameter : layout.parameters)
            {
                const ShaderParameterType type = parameter.defaultValue.type;
                if (IsShaderResourceParameter(type))
                {
                    const std::string spelling = std::string(ShaderParameterTypeName(type)) + (IsShaderTextureParameter(type) ? "<float4>" : "");
                    output << spelling << " Get" << parameter.name << "() { " << spelling << " result = "
                           << SurfaceParameterReadExpression(parameter) << "; return result; }\n";
                }
                else
                {
                    output << ShaderParameterTypeName(type) << " Get" << parameter.name << "() { return "
                           << SurfaceParameterReadExpression(parameter) << "; }\n";
                }
            }
            return output.str();
        }

        std::string SurfaceTranslationUnit(const ShaderAsset& shader, const fs::path& source, const fs::path& includeDirectory)
        {
            return "#include \"" + (includeDirectory / "MeshSurface.hlsli").generic_u8string() + "\"\n" +
                (shader.standalone ? std::string{} : ParameterAccessors(shader.layout)) +
                "#include \"" + source.generic_u8string() + "\"\n";
        }

        fs::path ResolveSource(const ShaderAsset& shader, const fs::path& descriptor, const fs::path& contentRoot, std::string* error)
        {
            std::error_code ec;
            const fs::path source = fs::canonical(descriptor.parent_path() / shader.source, ec);
            const fs::path relative = source.lexically_relative(contentRoot);
            if (!ec && !relative.empty() && !relative.has_root_path() && *relative.begin() != ".." &&
                fs::is_regular_file(source, ec)) { return source; }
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
            return true;
        }
        const std::unique_ptr<ShaderCompiler> compiler = ShaderCompiler::Open({source, contentRoot, SurfacePixelProfile}, shaderLibrary, error);
        if (!compiler) { return false; }
        const std::string unit = SurfaceTranslationUnit(shader, source, compiler->GetIncludeDirectory());
        return compiler->Preprocess(unit, shader.standalone ? &shader.standalone->bindless : nullptr, nullptr, &files, error);
    }

    fs::path CompileSurfaceShader(const ShaderAsset& shader, const fs::path& descriptor, const fs::path& contentRoot,
                                  const fs::path& shaderLibrary, std::string* error)
    {
        const fs::path source = ResolveSource(shader, descriptor, contentRoot, error);
        if (source.empty()) { return {}; }
        const std::unique_ptr<ShaderCompiler> compiler = ShaderCompiler::Open({source, contentRoot, SurfacePixelProfile}, shaderLibrary, error);
        if (!compiler) { return {}; }
        const std::string unit = SurfaceTranslationUnit(shader, source, compiler->GetIncludeDirectory());
        std::string finalInput;
        if (!compiler->Preprocess(unit, shader.standalone ? &shader.standalone->bindless : nullptr, &finalInput, nullptr, error)) { return {}; }

        std::string signature;
        if (!compiler->GetCompilationSignature(shader.entry, signature, error)) { return {}; }
        const std::string mode = shader.standalone ? "standalone-reflected-v1|" : "";
        const std::string key = Sha256({mode, signature, finalInput});
        if (key.empty()) { Log::Error("Cannot hash preprocessed shader: " + descriptor.u8string(), error); return {}; }
        std::error_code ec;
        const std::optional<ProjectDescriptor> project = ProjectDescriptor::FindOwner(descriptor);
        const fs::path directory = (project ? project->rootDirectory : contentRoot.parent_path()) / "Saved" / "ShaderCache";
        fs::create_directories(directory, ec);
        if (ec)
        {
            Log::Error("Cannot create shader cache in " + directory.u8string() + " (" + ec.message() + "): " + descriptor.u8string(), error);
            return {};
        }
        const fs::path artifact = directory / (key + AssetFileExtensions::ShaderBytecode);
        if (fs::is_regular_file(artifact, ec)) { return artifact; }
        if (shader.standalone)
        {
            std::string authoredSource;
            if (!compiler->Preprocess(unit, &shader.standalone->authored, &authoredSource, nullptr, error) ||
                !compiler->ValidateSurfaceParameters(authoredSource, shader.entry, shader.layout, error)) { return {}; }
        }
        std::string bytecode;
        if (!compiler->Compile(finalInput, shader.entry, bytecode, error)) { return {}; }
        if (!WriteTextFileAtomically(artifact, bytecode, error)) { return {}; }
        return artifact;
    }
}
