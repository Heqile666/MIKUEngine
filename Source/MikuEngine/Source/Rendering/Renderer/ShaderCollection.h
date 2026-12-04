#pragma once
#include "Rendering/RenderBackend/RenderBackendInterface.h"
#include "Rendering/Renderer/SurfaceShader.h"
#include <array>
#include <filesystem>
#include <map>
#include <memory>

namespace MIKU
{
    class CompiledPixelShader
    {
    public:
        CompiledPixelShader(RenderBackend& backend, RenderBackendShaderHandle handle) : backend(backend), handle(handle) {}
        ~CompiledPixelShader();
        CompiledPixelShader(const CompiledPixelShader&) = delete;
        CompiledPixelShader& operator=(const CompiledPixelShader&) = delete;
        RenderBackendShaderHandle GetHandle() const { return handle; }
    private:
        RenderBackend& backend;
        RenderBackendShaderHandle handle;
    };
    class ShaderCollection
    {
    public:
        ShaderCollection(RenderBackend* backend, const std::filesystem::path& rootDirectory);
        ~ShaderCollection();
        ShaderCollection(const ShaderCollection&) = delete;
        ShaderCollection& operator=(const ShaderCollection&) = delete;
        std::shared_ptr<const CompiledPixelShader> LoadPixelShader(const std::filesystem::path& file, bool reload,
                                                                 std::string* error, const char* entry = "PSMain");
        RenderBackendShaderHandle GetShader(ShaderID id) const;
        RenderBackendShaderHandle GetOrLoadShader(ShaderID id);
        const std::filesystem::path& GetDirectory() const { return rootDirectory; }
    private:
        using PixelShaderCache = std::map<std::filesystem::path, std::weak_ptr<const CompiledPixelShader>>;
        RenderBackendShaderHandle ReadShader(const std::filesystem::path& file, RenderBackendShaderStage stage,
                                             const char* entry, std::string* error) const;
        RenderBackend* renderBackend;
        std::filesystem::path rootDirectory;
        std::array<RenderBackendShaderHandle, size_t(ShaderID::Count)> shaders{};
        PixelShaderCache customPixelShaders;
    };
}
