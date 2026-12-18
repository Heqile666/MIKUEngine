#include "mikupch.h"
#include "ShaderLibrary.h"
#include "GBufferFormats.h"
#include <fstream>
#include <string_view>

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
#include "Rendering/Shader/BuiltinShaders.inc"
#undef MIKU_BUILTIN_SHADER
        };
        static_assert(std::size(BuiltinShaders) == static_cast<std::size_t>(ShaderID::Count));
    }

    CompiledShader::~CompiledShader()
    {
        // FrameScheduler retains the shader version through its final submitted frame.
        backend.DestroyShader(handle);
    }

    ShaderLibrary::ShaderLibrary(RenderBackend* backend, const std::filesystem::path& directory)
        : renderBackend(backend), rootDirectory(directory)
    {
        if (!backend) { MIKU_CORE_ERROR("ShaderLibrary requires a backend"); }
    }
    ShaderLibrary::~ShaderLibrary()
    {
        if (!renderBackend || !renderBackend->FlushRenderDevices()) { return; }
        for (RenderBackendShaderHandle shader : shaders) { if (shader) { renderBackend->DestroyShader(shader); } }
    }
    RenderBackendShaderHandle ShaderLibrary::ReadShader(const std::filesystem::path& file, RenderBackendShaderStage stage,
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

    std::shared_ptr<const CompiledShader> ShaderLibrary::LoadVertexShader(const std::filesystem::path& file, std::string* error)
    {
        const auto found = customShaders.find(file);
        if (found != customShaders.end())
        {
            if (auto shader = found->second.lock()) { return shader; }
        }
        const auto handle = ReadShader(file, RenderBackendShaderStage::Vertex, "VSMain", error);
        if (!handle) { return {}; }
        auto shader = std::make_shared<CompiledShader>(*renderBackend, handle, ShaderParameterUsage{});
        customShaders.insert_or_assign(file, shader);
        return shader;
    }

    std::shared_ptr<const CompiledShader> ShaderLibrary::LoadPixelShader(const std::filesystem::path& file,
        const char* entry, ShaderTarget target, ShaderParameterUsage usage, std::string* error, const CompiledShader* vertexOverride)
    {
        // Compiled filenames are content hashes, including entry and target.
        const auto found = customShaders.find(file);
        if (found != customShaders.end())
        {
            if (auto shader = found->second.lock()) { return shader; }
        }
        const RenderBackendShaderHandle handle = ReadShader(file, RenderBackendShaderStage::Pixel, entry, error);
        if (!handle) { return {}; }
        const auto vertex = vertexOverride ? vertexOverride->GetHandle() : GetOrLoadShader(DomainOf(target) == ShaderDomain::Surface ? ShaderID::SceneVS : ShaderID::ScreenSurfaceVS);
        using Format = RenderBackendTextureFormat;
        const auto validate = [&](std::string_view name) {
            if (name == "GBufferPSMain")
            {
                const auto& [a, b, c, d, e] = GBufferFormats;
                return renderBackend->ValidateGraphicsShaders(vertex, handle, {a, b, c, d, e}, Format::D32Float) &&
                       renderBackend->ValidateGraphicsShaders(vertex, handle, {a, b, c, d, e}, Format::D32FloatS8Uint);
            }
            // Single-output depth-normal shaders can also run with the optional coverage MRT bound.
            if (name == "DepthNormalsPSMain")
            { return renderBackend->ValidateGraphicsShaders(vertex, handle, {Format::R16G16B16A16Float, Format::R8G8Unorm}, Format::D32Float); }
            auto format = target == ShaderTarget::ShadingMask ? Format::R8G8Unorm : Format::R8G8B8A8Unorm;
            if (target == ShaderTarget::PostProcess)
            {
                if (name == "LocalExposurePSMain") { format = Format::R16G16Float; }
                else if (name == "ColorGradingPSMain" || name == "ScreenFogPSMain" ||
                         name == "LightWrapSetupPSMain" || name == "LightWrapCompositePSMain")
                { format = Format::R16G16B16A16Float; }
            }
            return renderBackend->ValidateGraphicsShaders(vertex, handle, {format}, Format::D32Float);
        };
        if (!vertex || !validate(entry))
        {
            renderBackend->DestroyShader(handle);
            Log::Error("Pixel shader is incompatible with the selected vertex shader or root signature: " + file.u8string(), error);
            return {};
        }
        const std::shared_ptr<const CompiledShader> shader = std::make_shared<CompiledShader>(*renderBackend, handle, std::move(usage));
        for (ShaderCache::iterator cached = customShaders.begin(); cached != customShaders.end();)
        {
            if (cached->second.expired()) { cached = customShaders.erase(cached); }
            else { ++cached; }
        }
        customShaders.insert_or_assign(file, shader);
        return shader;
    }
    RenderBackendShaderHandle ShaderLibrary::GetShader(ShaderID id) const { return size_t(id) < shaders.size() ? shaders[size_t(id)] : RenderBackendShaderHandle{}; }
    RenderBackendShaderHandle ShaderLibrary::GetOrLoadShader(ShaderID id)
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
