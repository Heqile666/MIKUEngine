#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace MIKU
{
    struct ShaderParameterLayout;
    struct ShaderParameterUsage;

    struct ShaderCompileInput
    {
        std::filesystem::path sourceFile;
        std::filesystem::path sourceRoot;
        std::string targetProfile;
    };

    class ShaderCompiler
    {
    public:
        static std::unique_ptr<ShaderCompiler> Open(const ShaderCompileInput& input,
            const std::filesystem::path& shaderLibrary, std::string* error);
        ~ShaderCompiler();

        const std::filesystem::path& GetIncludeDirectory() const;
        bool GetCompilationSignature(const std::string& entry, std::string& signature, std::string* error) const;

        // A source override substitutes the main include while retaining its filename for diagnostics.
        bool Preprocess(const std::string& translationUnit, const std::string* sourceOverride,
            std::string* expandedSource, std::vector<std::filesystem::path>* sourceDependencies, std::string* error);
        bool HasDxilProgram(const std::filesystem::path& artifact) const;
        bool Compile(const std::string& expandedSource, const std::string& entry,
            std::string& bytecode, std::string* error);
        bool ReflectParameters(const std::string& expandedSource, const std::string& entry,
            const ShaderParameterLayout& layout, ShaderParameterUsage& usage, std::string* error);

    private:
        struct Impl;
        explicit ShaderCompiler(std::unique_ptr<Impl> implementation);
        std::unique_ptr<Impl> impl;
    };
}
