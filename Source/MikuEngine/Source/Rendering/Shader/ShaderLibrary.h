#pragma once
#include "Rendering/RenderBackend/RenderBackendInterface.h"
#include "Shader.h"
#include "ShaderLayout.h"
#include <array>
#include <filesystem>
#include <map>
#include <memory>

namespace MIKU
{
    // Immutable, device-owned shader object. Only pixel entries track parameter usage.
    class CompiledShader
    {
    public:
        CompiledShader(RenderBackend& backend, RenderBackendShaderHandle handle, ShaderParameterUsage usage)
            : backend(backend), handle(handle), usage(std::move(usage)) {}
        ~CompiledShader();
        CompiledShader(const CompiledShader&) = delete;
        CompiledShader& operator=(const CompiledShader&) = delete;
        RenderBackendShaderHandle GetHandle() const { return handle; }
        const ShaderParameterUsage& GetUsage() const { return usage; }
    private:
        RenderBackend& backend;
        RenderBackendShaderHandle handle;
        ShaderParameterUsage usage;
    };
    class ShaderLibrary
    {
    public:
        ShaderLibrary(RenderBackend* backend, const std::filesystem::path& rootDirectory);
        ~ShaderLibrary();
        ShaderLibrary(const ShaderLibrary&) = delete;
        ShaderLibrary& operator=(const ShaderLibrary&) = delete;
        std::shared_ptr<const CompiledShader> LoadPixelShader(const std::filesystem::path& file, const char* entry,
            ShaderTarget target, ShaderParameterUsage usage, std::string* error, const CompiledShader* vertexOverride = nullptr);
        std::shared_ptr<const CompiledShader> LoadVertexShader(const std::filesystem::path& file, std::string* error);
        RenderBackendShaderHandle GetShader(ShaderID id) const;
        RenderBackendShaderHandle GetOrLoadShader(ShaderID id);
        const std::filesystem::path& GetDirectory() const { return rootDirectory; }
    private:
        using ShaderCache = std::map<std::filesystem::path, std::weak_ptr<const CompiledShader>>;
        RenderBackendShaderHandle ReadShader(const std::filesystem::path& file, RenderBackendShaderStage stage,
                                             const char* entry, std::string* error) const;
        RenderBackend* renderBackend;
        std::filesystem::path rootDirectory;
        std::array<RenderBackendShaderHandle, size_t(ShaderID::Count)> shaders{};
        ShaderCache customShaders;
    };
}
