#include "mikupch.h"
#include "RenderResources.h"
#include "ResourceUpload.h"
#include "Rendering/Renderer/Mesh/DeferredMaterial.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include "Foundation/Memory/Memory.h"
#include "Foundation/Hash/Sha256.h"
#include <atomic>

namespace MIKU
{
    static std::atomic<uint64> nextVersion{1};
    ResourceVersion::ResourceVersion() : id(nextVersion.fetch_add(1, std::memory_order_relaxed)) {}

    // Built-in lit, unlit and depth pixel entries share this parameter layout.
    // Their compiled handles are owned by ShaderLibrary.
    const ShaderRef& DefaultSurfaceShader()
    {
        static const ShaderRef program = [] {
            auto shader = std::make_shared<ShaderResource>();
            ShaderParameter texture;
            texture.name = DefaultSurfaceTextureName;
            texture.defaultValue.type = ShaderParameterType::Texture2D;
            texture.defaultValue.resourceKey = DefaultShaderResource(texture.defaultValue.type);
            texture.srgb = true;
            shader->layout.Append(std::move(texture));
            return shader;
        }();
        return program;
    }

    static std::string_view Bytes(const void* data, size_t length)
    { return length ? std::string_view(static_cast<const char*>(data), length) : std::string_view{}; }

    ShaderRef RenderResources::CreateShader(ShaderTarget target, ShaderLayout layout, ShaderProgramCode code, std::string* error)
    {
        auto pending = std::make_shared<ShaderResource>();
        auto& resource = *pending;
        resource.target = target;
        if (!code.vertex.empty())
        {
            resource.vertex = shaders.LoadVertexShader(code.vertex, error);
            if (!resource.vertex) { return {}; }
        }
        const auto load = [&](PixelShaderCode& stage, std::shared_ptr<const CompiledShader>& result) {
            result = shaders.LoadPixelShader(stage.file, stage.entry.c_str(), target, std::move(stage.usage), error, resource.vertex.get());
            return bool(result);
        };
        if (!load(code.primary, resource.primary) ||
            (!code.gBuffer.file.empty() && !load(code.gBuffer, resource.gBuffer)) ||
            (!code.depthNormals.file.empty() && !load(code.depthNormals, resource.depthNormals)) ||
            (!code.shadowDepth.file.empty() && !load(code.shadowDepth, resource.shadowDepth)) ||
            (!code.customDepth.file.empty() && !load(code.customDepth, resource.customDepth)) ||
            (!code.ambientOcclusion.file.empty() && !load(code.ambientOcclusion, resource.ambientOcclusion)) ||
            (!code.screenFog.file.empty() && !load(code.screenFog, resource.screenFog)) ||
            (!code.lightWrapSetup.file.empty() && !load(code.lightWrapSetup, resource.lightWrapSetup)) ||
            (!code.lightWrapComposite.file.empty() && !load(code.lightWrapComposite, resource.lightWrapComposite)) ||
            (!code.localExposure.file.empty() && !load(code.localExposure, resource.localExposure)) ||
            (!code.colorGrading.file.empty() && !load(code.colorGrading, resource.colorGrading))) { return {}; }
        for (ShaderParameter& parameter : layout.parameters)
        {
            const auto used = [&](const auto& entry) { return entry && entry->GetUsage().Uses(parameter.byteOffset); };
            // The convolution compute pass consumes its spectrum independently of PSMain.
            parameter.usedByEntry = parameter.name == layout.convolutionBloom ||
                                    used(resource.primary) || used(resource.gBuffer) || used(resource.depthNormals) ||
                                    used(resource.shadowDepth) || used(resource.customDepth) || used(resource.ambientOcclusion) ||
                                    used(resource.colorGrading) || used(resource.localExposure) ||
                                    used(resource.screenFog) || used(resource.lightWrapSetup) || used(resource.lightWrapComposite);
        }
        if (resource.gBuffer) { BindDeferredFields(layout, resource); }
        resource.layout = std::move(layout);
        return pending;
    }

    const std::filesystem::path& RenderResources::GetShaderDirectory() const
    {
        return shaders.GetDirectory();
    }

    GeometryRef RenderResources::UploadGeometry(const std::vector<SceneVertex>& vertices,
        bool dynamic)
    {
        if (vertices.empty() || vertices.size() > UINT32_MAX / sizeof(SceneVertex)) { return {}; }
        const uint32 count = static_cast<uint32>(vertices.size());
        std::string key;
        if (!dynamic)
        {
            key = Sha256({Bytes(&count, sizeof(count)), Bytes(vertices.data(), vertices.size() * sizeof(SceneVertex))});
            if (!key.empty()) { if (auto found = meshes[key].lock()) { return found; } }
        }
        auto mesh = std::make_shared<GeometryResource>();
        mesh->storage = std::make_unique<ResourceUpload>(backend, pool);
        LinearArena scratch("Mesh import", DefaultFrameArenaBytes);
        mesh->vertices = mesh->storage->UploadVertices(frameArena ? *frameArena : scratch, vertices.data(),
            sizeof(SceneVertex), count, frameArena != nullptr);
        if (!mesh->vertices) { return {}; }
        if (!key.empty()) { meshes[key] = mesh; }
        return mesh;
    }

    bool RenderResources::UpdateDynamicGeometry(GeometryRef& version, const std::vector<SceneVertex>& vertices,
                                                const std::vector<MeshVertexRange>& ranges)
    {
        if (!version)
        {
            version = UploadGeometry(vertices, true);
            return bool(version);
        }
        LinearArena scratch("Geometry update", DefaultFrameArenaBytes);
        return vertices.size() <= UINT32_MAX / sizeof(SceneVertex) &&
            version->storage->UpdateVertices(frameArena ? *frameArena : scratch, vertices.data(),
                sizeof(SceneVertex), static_cast<uint32>(vertices.size()), ranges, frameArena != nullptr);
    }

    TextureRef RenderResources::WhiteTexture(const char* name, ShaderParameterType type)
    {
        std::array<uint8, 6 * 4> white;
        white.fill(255);
        if (type == ShaderParameterType::Texture2D) { return Color(name, white.data(), 1, 1, TextureColorSpace::Linear); }
        const bool cube = type == ShaderParameterType::TextureCube;
        if (!cube && type != ShaderParameterType::Texture3D) { return {}; }
        const auto format = RenderBackendTextureFormat::R8G8B8A8Unorm;
        const auto flags = RenderBackendTextureCreateFlags::ShaderResource;
        auto desc = cube ? RenderBackendTextureDesc::CreateCube(1, format, flags)
                         : RenderBackendTextureDesc::Create3D(1, 1, 1, format, flags);
        desc.initialState = RenderBackendResourceState::ShaderResource;
        return UploadTexture(name, desc, white.data(), cube ? white.size() : 4);
    }

    TextureRef RenderResources::Color(const char* name, const uint8* rgba, uint32 width, uint32 height, TextureColorSpace space)
    {
        auto desc = RenderBackendTextureDesc::CreateTexture2D(width, height, 1, space == TextureColorSpace::Srgb ?
            RenderBackendTextureFormat::R8G8B8A8UnormSrgb : RenderBackendTextureFormat::R8G8B8A8Unorm);
        desc.flags = RenderBackendTextureCreateFlags::ShaderResource;
        desc.initialState = RenderBackendResourceState::ShaderResource;
        return UploadTexture(name, desc, rgba, size_t(width) * height * 4);
    }

    TextureRef RenderResources::Texture(const char* name, const TextureSource& source)
    {
        RenderBackendTextureDesc desc;
        desc.width = source.width;
        desc.height = source.height;
        desc.depth = source.depth;
        desc.arrayLayerCount = source.arrayLayerCount;
        desc.mipLevelCount = source.mipLevelCount;
        desc.flags = RenderBackendTextureCreateFlags::ShaderResource;
        desc.initialState = RenderBackendResourceState::ShaderResource;
        switch (source.type)
        {
        case TextureDimension::Texture2D: desc.type = RenderBackendTextureType::Texture2D; break;
        case TextureDimension::Texture3D: desc.type = RenderBackendTextureType::Texture3D; break;
        case TextureDimension::TextureCube: desc.type = RenderBackendTextureType::TextureCube; break;
        default: return {};
        }
        switch (source.format)
        {
#define SOURCE_FORMAT(name) case PixelFormat::name: desc.format = RenderBackendTextureFormat::name; break
        SOURCE_FORMAT(R8Unorm); SOURCE_FORMAT(R8G8Unorm); SOURCE_FORMAT(R8G8B8A8Unorm);
        SOURCE_FORMAT(R8G8B8A8UnormSrgb); SOURCE_FORMAT(B8G8R8A8Unorm); SOURCE_FORMAT(B8G8R8A8UnormSrgb);
        SOURCE_FORMAT(R16Float); SOURCE_FORMAT(R16G16Float); SOURCE_FORMAT(R16G16B16A16Float);
        SOURCE_FORMAT(R32Float); SOURCE_FORMAT(R32G32Float); SOURCE_FORMAT(R32G32B32A32Float);
        SOURCE_FORMAT(R11G11B10Float); SOURCE_FORMAT(BC1Unorm); SOURCE_FORMAT(BC1UnormSrgb);
        SOURCE_FORMAT(BC2Unorm); SOURCE_FORMAT(BC2UnormSrgb); SOURCE_FORMAT(BC3Unorm);
        SOURCE_FORMAT(BC3UnormSrgb); SOURCE_FORMAT(BC4Unorm); SOURCE_FORMAT(BC4Snorm);
        SOURCE_FORMAT(BC5Unorm); SOURCE_FORMAT(BC5Snorm); SOURCE_FORMAT(BC6HUF);
        SOURCE_FORMAT(BC6HSF); SOURCE_FORMAT(BC7Unorm); SOURCE_FORMAT(BC7UnormSrgb);
#undef SOURCE_FORMAT
        default: return {};
        }
        return UploadTexture(name, desc, source.pixels.data(), source.pixels.size());
    }

    TextureRef RenderResources::UploadTexture(const char* name, const RenderBackendTextureDesc& desc, const void* data, size_t size)
    {
        if (!data || !size || desc.sampleCount != 1 ||
            desc.arrayLayerCount != (desc.type == RenderBackendTextureType::TextureCube ? 6u : 1u)) { return {}; }
        const uint32 signature[]{desc.width, desc.height, desc.depth, desc.arrayLayerCount, desc.mipLevelCount,
            uint32(desc.type), uint32(desc.format), uint32(desc.flags)};
        const auto key = Sha256({"Texture", Bytes(signature, sizeof(signature)), Bytes(data, size)});
        if (!key.empty()) { if (auto found = textures[key].lock()) { return found; } }
        auto result = std::make_shared<TextureResource>();
        result->storage = std::make_unique<ResourceUpload>(backend, pool);
        result->type = desc.type == RenderBackendTextureType::TextureCube ? ShaderParameterType::TextureCube :
            desc.type == RenderBackendTextureType::Texture3D ? ShaderParameterType::Texture3D : ShaderParameterType::Texture2D;
        result->view = result->storage->UploadTexture(name, desc, data);
        if (!result->view) { return {}; }
        if (!key.empty()) { textures[key] = result; }
        return result;
    }

    BufferRef RenderResources::Buffer(const char* name, const void* data, uint32 size)
    {
        if (!data || !IsValidShaderBufferSize(size)) { return {}; }
        const auto key = Sha256({"Buffer", Bytes(data, size)});
        if (!key.empty()) { if (auto found = buffers[key].lock()) { return found; } }
        auto result = std::make_shared<BufferResource>();
        result->storage = std::make_unique<ResourceUpload>(backend, pool);
        result->view = result->storage->UploadRawBuffer(name, data, size);
        if (!result->view) { return {}; }
        if (!key.empty()) { buffers[key] = result; }
        return result;
    }

    SurfaceRef RenderResources::CacheSurface(uint64 meshId, SurfaceBinding value)
    {
        auto matches = [](const auto& a, const auto& b) {
            return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](const auto& x, const auto& y) {
                return x.byteOffset == y.byteOffset && x.owner == y.owner;
            });
        };
        auto range = surfaces.equal_range(meshId);
        for (auto it = range.first; it != range.second; ++it)
        {
            auto current = it->second.lock();
            if (current && current->renderState == value.renderState && current->baseColorFactor == value.baseColorFactor &&
                current->parameters.shader == value.parameters.shader && current->parameters.words == value.parameters.words &&
                matches(current->parameters.textures, value.parameters.textures) && matches(current->parameters.buffers, value.parameters.buffers))
            { return current; }
        }
        auto result = std::make_shared<const SurfaceBinding>(std::move(value));
        surfaces.emplace(meshId, result);
        return result;
    }

    void RenderResources::Prune()
    {
        auto discard = [](auto& cache) {
            for (auto it = cache.begin(); it != cache.end(); )
            { if (it->second.expired()) { it = cache.erase(it); } else { ++it; } }
        };
        discard(meshes);
        discard(textures);
        discard(buffers);
        discard(surfaces);
    }
}
