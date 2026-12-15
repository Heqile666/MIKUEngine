#include "mikupch.h"
#include "ResourceUpload.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include <limits>

namespace MIKU
{
    ResourceUpload::ResourceUpload(RenderBackend& backend, RenderGraphResourcePool& pool)
        : backend(backend), pool(pool) {}

    ResourceUpload::~ResourceUpload()
    {
        if (!vertexBuffer && textures.empty() && buffers.empty()) { return; }
        // Commands retain immutable versions in FrameScheduler. The pool fences imported
        // textures separately. The backend also synchronizes destruction of raw buffers.
        if (vertexBuffer) { pool.ReleaseBuffer(vertexBuffer); }
        for (const std::unique_ptr<RenderGraphPersistentTexture>& texture : textures) { pool.RetireTexture(texture->GetHandle()); }
        for (const std::unique_ptr<RenderGraphPersistentBuffer>& buffer : buffers) { backend.DestroyBuffer(buffer->GetHandle()); }
    }

    RenderGraphPersistentTexture* ResourceUpload::UploadColorTexture(
        const char* name, const uint8* rgba, uint32 width, uint32 height, TextureColorSpace colorSpace)
    {
        const RenderBackendTextureFormat format = colorSpace == TextureColorSpace::Srgb
            ? RenderBackendTextureFormat::R8G8B8A8UnormSrgb : RenderBackendTextureFormat::R8G8B8A8Unorm;
        RenderBackendTextureDesc desc = RenderBackendTextureDesc::CreateTexture2D(width, height, 1, format);
        desc.flags = RenderBackendTextureCreateFlags::ShaderResource;
        desc.initialState = RenderBackendResourceState::ShaderResource;
        return UploadTexture(name, desc, rgba);
    }

    RenderGraphPersistentTexture* ResourceUpload::UploadTexture(const char* name, const RenderBackendTextureDesc& desc, const void* pixels)
    {
        const RenderBackendTextureHandle handle = backend.CreateTexture(&desc, pixels, name);
        if (!handle) { MIKU_CORE_ERROR("Cannot create texture: {}", name); return nullptr; }
        try
        {
            textures.push_back(std::make_unique<RenderGraphPersistentTexture>(name, &backend, desc, handle));
        }
        catch (...)
        {
            backend.DestroyTexture(handle);
            MIKU_CORE_ERROR("Cannot retain scene texture");
            return nullptr;
        }
        if (textures.back()->GetShaderResourceIndex() < 0)
        {
            textures.pop_back();
            backend.DestroyTexture(handle);
            MIKU_CORE_ERROR("Texture has no SRV: {}", name);
            return nullptr;
        }
        return textures.back().get();
    }

    RenderGraphPersistentBuffer* ResourceUpload::UploadRawBuffer(const char* name, const void* data, uint32 byteSize)
    {
        if (!data || !byteSize || byteSize % sizeof(uint32)) { Log::Error("Shader buffers require a nonempty word-aligned payload"); return nullptr; }
        const RenderBackendBufferDescription description = RenderBackendBufferDescription::Create(sizeof(uint32),
            byteSize / sizeof(uint32), RenderBackendBufferCreateFlags::ShaderResource);
        const RenderBackendBufferHandle handle = backend.CreateBuffer(&description, data, name);
        if (!handle) { Log::Error(std::string("Cannot upload shader buffer: ") + name); return nullptr; }
        buffers.push_back(std::make_unique<RenderGraphPersistentBuffer>(name, &backend, description, handle));
        return buffers.back().get();
    }

    RenderGraphPersistentBuffer* ResourceUpload::UploadVertices(MemoryArena& arena, const void* vertices, uint32 stride,
                                                                  uint32 count, bool frameOwnsUpload)
    {
        if (vertexBuffer) { MIKU_CORE_ERROR("Scene vertices already uploaded"); return nullptr; }
        const MeshVertexRange all{0, count};
        return WriteVertices(arena, vertices, stride, all, &all, 1, frameOwnsUpload);
    }

    bool ResourceUpload::UpdateVertices(MemoryArena& arena, const void* vertices, uint32 stride,
                                          uint32 first, uint32 count, bool frameOwnsUpload)
    {
        if (!vertexBuffer) { return Log::Error("No vertex buffer to update"); }
        const MeshVertexRange changed{first, count};
        return WriteVertices(arena, vertices, stride, changed, &changed, 1, frameOwnsUpload) != nullptr;
    }

    bool ResourceUpload::UpdateVertices(MemoryArena& arena, const void* vertices, uint32 stride, uint32 count,
                                          const std::vector<MeshVertexRange>& ranges, bool frameOwnsUpload)
    {
        if (!vertexBuffer) { return Log::Error("No vertex buffer to update"); }
        if (ranges.empty()) { return true; }
        return WriteVertices(arena, vertices, stride, {0, count}, ranges.data(), ranges.size(), frameOwnsUpload) != nullptr;
    }

    RenderGraphPersistentBuffer* ResourceUpload::WriteVertices(MemoryArena& arena, const void* vertices, uint32 stride,
                                                                  MeshVertexRange source, const MeshVertexRange* ranges,
                                                                  size_t rangeCount, bool frameOwnsUpload)
    {
        if (!vertices || !stride || !source.count || source.count > (std::numeric_limits<uint32>::max)() / stride)
        { MIKU_CORE_ERROR("Invalid scene vertex buffer size"); return nullptr; }

        RenderBackendCommandList commands(&arena);
        RenderGraph graph(&arena, &pool, nullptr);
        const RenderBackendBufferDescription desc = RenderBackendBufferDescription::Create(stride, source.count,
            RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
        const RenderGraphBufferHandle buffer = vertexBuffer ? graph.ImportExternalBuffer(vertexBuffer, "PosedVertices")
                                                            : graph.CreateBuffer(desc, "SceneVertices");
        for (size_t index = 0; index < rangeCount; ++index)
        {
            const MeshVertexRange& range = ranges[index];
            if (!range.count || range.first < source.first || uint64(range.first) + range.count > uint64(source.first) + source.count)
            { MIKU_CORE_ERROR("Vertex upload range exceeds its source"); return nullptr; }
            const uint8* data = static_cast<const uint8*>(vertices) + uint64(range.first - source.first) * stride;
            graph.UploadBufferDeferred(buffer, data, uint64(range.count) * stride, RenderGraphSourceDataLifetimeHint::ValidUntilExecution,
                                       uint64(range.first) * stride);
        }
        RenderGraphPersistentBuffer* uploaded = vertexBuffer;
        if (!vertexBuffer) { graph.ExportBufferDeferred(buffer, &uploaded); }
        if (!graph.Execute(commands)) { return nullptr; }
        RenderBackendCommandList* list = &commands;
        const bool submitted = backend.SubmitCommandLists(&list, 1, {});
        // Upload and draw share the direct queue. During a frame its fence owns the staging allocation.
        if ((!submitted || !frameOwnsUpload) && !backend.FlushRenderDevices()) { return nullptr; }
        if (!submitted)
        {
            if (!vertexBuffer) { pool.DiscardBuffer(uploaded); }
            return nullptr;
        }
        vertexBuffer = uploaded;
        return vertexBuffer;
    }
}
