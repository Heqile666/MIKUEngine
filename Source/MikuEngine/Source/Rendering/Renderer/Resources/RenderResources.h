#pragma once
#include "TextureSource.h"
#include "Rendering/Renderer/Mesh/SceneVertex.h"
#include "Rendering/Renderer/Mesh/MeshVertexRange.h"
#include "Rendering/Shader/Shader.h"
#include "ShaderBindings.h"
#include "Rendering/SurfaceState.h"
#include "Rendering/Shader/ShaderLayout.h"
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace MIKU
{
    class CompiledShader;
    class MemoryArena;
    class RenderBackend;
    struct RenderBackendTextureDesc;
    class RenderGraphResourcePool;
    class RenderGraphPersistentBuffer;
    class RenderGraphPersistentTexture;
    class ResourceUpload;
    class ShaderLibrary;

    // A strong, typed reference identifies one publication. IDs never repeat on reload.
    struct ResourceVersion
    {
        ResourceVersion();
        const uint64 id;
    };

    struct GeometryResource : ResourceVersion
    {
        std::unique_ptr<ResourceUpload> storage;
        RenderGraphPersistentBuffer* vertices = nullptr;
    };
    using GeometryRef = std::shared_ptr<const GeometryResource>;

    struct TextureResource : ResourceVersion
    {
        std::unique_ptr<ResourceUpload> storage;
        ShaderParameterType type = ShaderParameterType::Texture2D;
        RenderGraphPersistentTexture* view = nullptr;
    };

    struct BufferResource : ResourceVersion
    {
        std::unique_ptr<ResourceUpload> storage;
        RenderGraphPersistentBuffer* view = nullptr;
    };

    struct MeshAttributeStream
    {
        uint32 components;
        BufferRef buffer;
    };
    struct PixelShaderCode
    {
        std::filesystem::path file;
        std::string entry;
        ShaderParameterUsage usage;
    };

    struct ShaderProgramCode
    {
        std::filesystem::path vertex;
        PixelShaderCode primary, gBuffer, depthNormals, shadowDepth, customDepth;
        PixelShaderCode ambientOcclusion;
        PixelShaderCode colorGrading, localExposure, screenFog, lightWrapSetup, lightWrapComposite;
    };

    struct ShaderResource : ResourceVersion
    {
        ShaderTarget target = ShaderTarget::Surface;
        ShaderLayout layout;
        // Resolve the named lighting fields once when the program (re)loads.
        struct DeferredField
        {
            uint32 source, destination, bytes; // Zero bytes denotes a texture descriptor.
            bool primitive = false;
        };
        std::vector<DeferredField> deferredFields;
        std::shared_ptr<const CompiledShader> vertex, primary, gBuffer, depthNormals, shadowDepth, customDepth;
        std::shared_ptr<const CompiledShader> ambientOcclusion;
        std::shared_ptr<const CompiledShader> colorGrading, localExposure, screenFog, lightWrapSetup, lightWrapComposite;
    };

    const ShaderRef& DefaultSurfaceShader();

    struct SurfaceBinding : ResourceVersion
    {
        glm::vec4 baseColorFactor{1.f};
        SurfaceRenderState renderState;
        ShaderBindings parameters;
    };
    using SurfaceRef = std::shared_ptr<const SurfaceBinding>;

    // Device-scoped caches hold weak references. A scene, a preview or a submitted frame owns each live version.
    class RenderResources
    {
    public:
        RenderResources(RenderBackend& backend, RenderGraphResourcePool& pool, ShaderLibrary& shaders)
            : backend(backend), pool(pool), shaders(shaders) {}
        RenderResources(const RenderResources&) = delete;
        RenderResources& operator=(const RenderResources&) = delete;

        void BeginFrame(MemoryArena& arena) { frameArena = &arena; Prune(); }
        void EndFrame() { frameArena = nullptr; }
        const std::filesystem::path& GetShaderDirectory() const;
        ShaderRef CreateShader(ShaderTarget target, ShaderLayout layout, ShaderProgramCode code, std::string* error);

        GeometryRef UploadGeometry(const std::vector<SceneVertex>& vertices,
            bool dynamic);
        // The first upload establishes a dynamic stream. Later updates only touch changed vertices.
        bool UpdateDynamicGeometry(GeometryRef& version, const std::vector<SceneVertex>& vertices,
                                   const std::vector<MeshVertexRange>& ranges);
        TextureRef WhiteTexture(const char* name, ShaderParameterType type);
        TextureRef Color(const char* name, const uint8* rgba, uint32 width, uint32 height, TextureColorSpace space);
        TextureRef Texture(const char* name, const TextureSource& source);
        BufferRef Buffer(const char* name, const void* data, uint32 size);
        SurfaceRef CacheSurface(uint64 meshId, SurfaceBinding value);
    private:
        TextureRef UploadTexture(const char* name, const RenderBackendTextureDesc& desc, const void* data, size_t size);
        void Prune();
        // A frame fence keeps staging buffers alive. Imports outside a frame complete synchronously.
        MemoryArena* frameArena = nullptr;
        RenderBackend& backend;
        RenderGraphResourcePool& pool;
        ShaderLibrary& shaders;
        std::map<std::string, std::weak_ptr<const GeometryResource>> meshes;
        std::map<std::string, std::weak_ptr<const TextureResource>> textures;
        std::map<std::string, std::weak_ptr<const BufferResource>> buffers;
        std::multimap<uint64, std::weak_ptr<const SurfaceBinding>> surfaces;
    };
}
