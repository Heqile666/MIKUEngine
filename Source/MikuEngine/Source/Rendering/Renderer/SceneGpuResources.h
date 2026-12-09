#pragma once
#include "Foundation/FundamentalTypes.h"
#include "MeshVertexRange.h"
#include "Rendering/RenderBackend/RenderBackendTypes.h"
#include <memory>
#include <vector>

namespace MIKU
{
    class RenderBackend;
    class RenderGraphResourcePool;
    class RenderGraphPersistentTexture;
    class RenderGraphPersistentBuffer;
    class MemoryArena;

    enum class TextureColorSpace { Linear, Srgb };

    // Owns the GPU storage referenced by the meshes of a single static scene.
    class SceneGpuResources
    {
    public:
        SceneGpuResources(RenderBackend& backend, RenderGraphResourcePool& pool);
        ~SceneGpuResources();
        SceneGpuResources(const SceneGpuResources&) = delete;
        SceneGpuResources& operator=(const SceneGpuResources&) = delete;

        RenderGraphPersistentTexture* UploadColorTexture(const char* name, const uint8* rgba, uint32 width, uint32 height,
                                                         TextureColorSpace colorSpace = TextureColorSpace::Srgb);
        RenderGraphPersistentTexture* UploadTexture(const char* name, const RenderBackendTextureDesc& description, const void* pixels);
        RenderGraphPersistentBuffer* UploadRawBuffer(const char* name, const void* data, uint32 byteSize);
        RenderGraphPersistentBuffer* UploadVertices(MemoryArena& arena, const void* vertices, uint32 stride, uint32 count,
                                                  bool frameOwnsUpload = false);

        bool UpdateVertices(MemoryArena& arena, const void* vertices, uint32 stride, uint32 first, uint32 count,
                            bool frameOwnsUpload);
        bool UpdateVertices(MemoryArena& arena, const void* vertices, uint32 stride, uint32 count,
                            const std::vector<MeshVertexRange>& ranges, bool frameOwnsUpload);

    private:
        RenderGraphPersistentBuffer* WriteVertices(MemoryArena& arena, const void* vertices, uint32 stride,
                                                 MeshVertexRange source, const MeshVertexRange* ranges,
                                                 size_t rangeCount, bool frameOwnsUpload);
        RenderBackend& backend;
        RenderGraphResourcePool& pool;
        RenderGraphPersistentBuffer* vertexBuffer = nullptr;
        std::vector<std::unique_ptr<RenderGraphPersistentTexture>> textures;
        std::vector<std::unique_ptr<RenderGraphPersistentBuffer>> buffers;
    };
}
