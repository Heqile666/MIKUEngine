#include "mikupch.h"
#include "ShaderCollection.h"
#include <fstream>

namespace MIKU
{
    namespace
    {
        struct ShaderType
        {
            RenderBackendShaderStage stage;
            const char* filename;
            const char* entry;
        };

        constexpr ShaderType BuiltinShaders[] = {
#define MIKU_BUILTIN_SHADER(id, stage, source, entry) {RenderBackendShaderStage::stage, #id ".dxil", #entry},
#include "BuiltinShaders.inc"
#undef MIKU_BUILTIN_SHADER
        };
        static_assert(std::size(BuiltinShaders) == static_cast<std::size_t>(ShaderID::Count));
    }

    CompiledPixelShader::~CompiledPixelShader()
    {
        if (backend.FlushRenderDevices()) { backend.DestroyShader(handle); }
    }

    ShaderCollection::ShaderCollection(RenderBackend* backend, const std::filesystem::path& directory)
        : renderBackend(backend), rootDirectory(directory)
    {
        if (!backend) { MIKU_CORE_ERROR("ShaderCollection requires a backend"); }
    }
    ShaderCollection::~ShaderCollection()
    {
        if (!renderBackend || !renderBackend->FlushRenderDevices()) { return; }
        for (RenderBackendShaderHandle shader : shaders) { if (shader) { renderBackend->DestroyShader(shader); } }
    }
    RenderBackendShaderHandle ShaderCollection::ReadShader(const std::filesystem::path& file, RenderBackendShaderStage stage,
                                                            const char* entry, std::string* error) const
    {
        std::ifstream stream(file, std::ios::binary | std::ios::ate);
        if (!stream || stream.tellg() <= 0) { Log::Error("Cannot open shader: " + file.u8string(), error); return {}; }
        std::vector<char> data(static_cast<size_t>(stream.tellg()));
        stream.seekg(0);
        if (!stream.read(data.data(), static_cast<std::streamsize>(data.size())) ||
            data.size() < 32 || std::memcmp(data.data(), "DXBC", 4) != 0)
        { Log::Error("Expected a compiled DXIL shader: " + file.u8string(), error); return {}; }
        const RenderBackendShaderDesc desc{stage, data.data(), data.size(), entry};
        const RenderBackendShaderHandle handle = renderBackend->CreateShader(&desc, file.filename().u8string().c_str());
        if (!handle) { Log::Error("Cannot create shader: " + file.u8string(), error); }
        return handle;
    }

    std::shared_ptr<const CompiledPixelShader> ShaderCollection::LoadPixelShader(const std::filesystem::path& file, bool reload,
                                                                                std::string* error, const char* entry)
    {
        if (!reload)
        {
            const PixelShaderCache::const_iterator cached = customPixelShaders.find(file);
            if (cached != customPixelShaders.end())
            {
                if (std::shared_ptr<const CompiledPixelShader> shader = cached->second.lock()) { return shader; }
            }
        }
        const RenderBackendShaderHandle handle = ReadShader(file, RenderBackendShaderStage::Pixel, entry, error);
        if (!handle) { return {}; }
        if (!renderBackend->ValidateGraphicsShaders(GetShader(ShaderID::SceneVS), handle,
            RenderBackendTextureFormat::R8G8B8A8Unorm, RenderBackendTextureFormat::D32Float))
        {
            renderBackend->DestroyShader(handle);
            Log::Error("Pixel shader is incompatible with the mesh vertex shader or root signature: " + file.u8string(), error);
            return {};
        }
        const std::shared_ptr<const CompiledPixelShader> shader = std::make_shared<CompiledPixelShader>(*renderBackend, handle);
        for (PixelShaderCache::iterator cached = customPixelShaders.begin(); cached != customPixelShaders.end();)
        {
            if (cached->second.expired()) { cached = customPixelShaders.erase(cached); }
            else { ++cached; }
        }
        customPixelShaders.insert_or_assign(file, shader);
        return shader;
    }
    RenderBackendShaderHandle ShaderCollection::GetShader(ShaderID id) const { return size_t(id) < shaders.size() ? shaders[size_t(id)] : RenderBackendShaderHandle{}; }
    RenderBackendShaderHandle ShaderCollection::GetOrLoadShader(ShaderID id)
    {
        const std::size_t index = static_cast<std::size_t>(id);
        if (!renderBackend || index >= shaders.size()) { Log::Error("Invalid built-in shader type"); return {}; }
        RenderBackendShaderHandle& handle = shaders[index];
        if (!handle)
        {
            const ShaderType& type = BuiltinShaders[index];
            handle = ReadShader(rootDirectory / type.filename, type.stage, type.entry, nullptr);
        }
        return handle;
    }
}
