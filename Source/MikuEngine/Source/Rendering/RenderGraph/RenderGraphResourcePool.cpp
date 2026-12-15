#include "mikupch.h"
#include "RenderGraphResourcePool.h"
#include <limits>

namespace MIKU
{
    RenderGraphResourcePool::RenderGraphResourcePool(RenderBackend* backend, uint32 frameCount)
        : backend(backend), bufferUploader(frameCount), retiredTextures(frameCount)
    {
        if (!frameCount || !backend) { MIKU_CORE_ERROR("Render graph pool requires a backend and at least one frame slot"); }
    }

    void RenderGraphResourcePool::RetireTexture(RenderBackendTextureHandle handle)
    {
        if (handle) { pendingTextures.push_back(handle); }
    }

    RenderGraphResourcePool::~RenderGraphResourcePool()
    {
        // A standalone pool may be destroyed without another BeginFrame. Drain once on shutdown.
        for (const auto& slot : retiredTextures)
        { pendingTextures.insert(pendingTextures.end(), slot.begin(), slot.end()); }
        if (!pendingTextures.empty() && backend->FlushRenderDevices())
        { for (const auto handle : pendingTextures) { backend->DestroyCompletedTexture(handle); } }
        for (RenderGraphPersistentTexture* texture : allocatedTextures)
        {
            if (texture->IsValid())
            {
                backend->DestroyTexture(texture->GetHandle());
            }
            delete texture;
        }

        for (RenderGraphPersistentBuffer* buffer : allocatedBuffers)
        {
            if (buffer->IsValid())
            {
                backend->DestroyBuffer(buffer->GetHandle());
            }
            delete buffer;
        }
        for (BufferUploader& uploader : bufferUploader)
        {
            for (const std::unique_ptr<RenderGraphStagingBuffer>& buffer : uploader.buffers)
            {
                backend->DestroyBuffer(buffer->GetHandle());
            }
        }
    }

    bool RenderGraphResourcePool::BeginFrame(uint32 frameSlot)
    {
        if (!backend || frameSlot >= bufferUploader.size()) { return Log::Error("Invalid render graph frame slot"); }
        auto& completed = retiredTextures[frameSlot];
        for (const auto handle : completed) { backend->DestroyCompletedTexture(handle); }
        completed.clear();
        completed.swap(pendingTextures);
        bufferUploader[frameSlot].usedCount = 0;
        currentFrameIndex = frameSlot;
        ++frameNumber;
        // Keep one full rotation of idle textures so recurring sizes, including a one-slot renderer, remain reusable.
        const std::vector<RenderGraphPersistentTexture*>::iterator expired = std::remove_if(allocatedTextures.begin(), allocatedTextures.end(), [&](RenderGraphPersistentTexture* texture) {
            if (texture->lastReleaseSlot == frameSlot) { texture->lastReleaseSlot.reset(); }
            if (texture->active || texture->lastReleaseSlot || frameNumber - texture->lastReleaseFrame <= bufferUploader.size())
            { return false; }
            backend->DestroyCompletedTexture(texture->GetHandle());
            delete texture;
            return true;
        });
        allocatedTextures.erase(expired, allocatedTextures.end());
        for (RenderGraphPersistentBuffer* buffer : allocatedBuffers)
        {
            if (buffer->reusableAfterSlot == frameSlot) { buffer->reusableAfterSlot.reset(); }
        }
        return true;
    }

    RenderGraphPersistentTexture* RenderGraphResourcePool::CacheTexture(RenderBackendTextureHandle handle, const RenderBackendTextureDesc& desc, const char* name)
    {
        if (!IsValid() || !handle) { MIKU_CORE_ERROR("Cannot cache invalid texture"); return nullptr; }
        RenderGraphPersistentTexture* persistentTexture = new RenderGraphPersistentTexture(name, backend, desc, handle);
        persistentTexture->state = RenderBackendResourceState::ShaderResource;
        persistentTexture->active = true;
        allocatedTextures.push_back(persistentTexture);
        return persistentTexture;
    }

    RenderGraphPersistentBuffer* RenderGraphResourcePool::CacheBuffer(RenderBackendBufferHandle handle, const RenderBackendBufferDescription& desc, const char* name)
    {
        if (!IsValid() || !handle) { MIKU_CORE_ERROR("Cannot cache invalid buffer"); return nullptr; }
        RenderGraphPersistentBuffer* persistentBuffer = new RenderGraphPersistentBuffer(name, desc, handle);
        persistentBuffer->active = true;
        allocatedBuffers.push_back(persistentBuffer);
        return persistentBuffer;
    }

    RenderGraphPersistentTexture* RenderGraphResourcePool::AllocateTexture(const RenderBackendTextureDesc& desc, const char* name)
    {
        if (!IsValid()) { MIKU_CORE_ERROR("Render graph pool is unavailable"); return nullptr; }
        for (RenderGraphPersistentTexture* texture : allocatedTextures)
        {
            const RenderBackendTextureCreateFlags cpuFlags = RenderBackendTextureCreateFlags::Dynamic | RenderBackendTextureCreateFlags::Readback;
            if (texture->active || (texture->lastReleaseSlot && (texture->desc.flags & cpuFlags) != RenderBackendTextureCreateFlags::None))
            { continue; }
            if (texture->desc == desc)
            {
                texture->active = true;
                texture->name = name;
                return texture;
            }
        }

        RenderBackendTextureHandle textureHandle = backend->CreateTexture(&desc, nullptr, name);
        if (!textureHandle) { MIKU_CORE_ERROR("Cannot allocate render graph texture: {}", name); return nullptr; }

        RenderGraphPersistentTexture* persistentTexture = new RenderGraphPersistentTexture(name, backend, desc, textureHandle);
        persistentTexture->state = desc.initialState;
        persistentTexture->active = true;

        allocatedTextures.push_back(persistentTexture);

        return persistentTexture;
    }

    RenderGraphPersistentBuffer* RenderGraphResourcePool::AllocateBuffer(const RenderBackendBufferDescription& desc, const char* name)
    {
        if (!IsValid()) { MIKU_CORE_ERROR("Render graph pool is unavailable"); return nullptr; }
        for (RenderGraphPersistentBuffer* buffer : allocatedBuffers)
        {
            if (buffer->active || buffer->reusableAfterSlot)
            {
                continue;
            }

            if (buffer->desc == desc)
            {
                buffer->active = true;
                buffer->name = name;
                return buffer;
            }
        }

        RenderBackendBufferHandle bufferHandle = backend->CreateBuffer(&desc, nullptr, name);
        if (!bufferHandle) { MIKU_CORE_ERROR("Cannot allocate render graph buffer: {}", name); return nullptr; }

        RenderGraphPersistentBuffer* persistentBuffer = new RenderGraphPersistentBuffer(name, desc, bufferHandle);
        if (!EnumClassHasFlags(desc.flags, RenderBackendBufferCreateFlags::Readback))
        { persistentBuffer->state = RenderBackendResourceState::Undefined; }
        persistentBuffer->active = true;

        allocatedBuffers.push_back(persistentBuffer);

        return persistentBuffer;
    }

    RenderBackendTextureHandle RenderGraphResourcePool::TakeTexture(RenderGraphPersistentTexture*& texture)
    {
        const std::vector<RenderGraphPersistentTexture*>::iterator found = std::find(allocatedTextures.begin(), allocatedTextures.end(), texture);
        if (found == allocatedTextures.end() || !texture->active) { return {}; }
        const RenderBackendTextureHandle handle = texture->GetHandle();
        allocatedTextures.erase(found);
        delete texture;
        texture = nullptr;
        return handle;
    }

    void RenderGraphResourcePool::ReleaseTexture(RenderGraphPersistentTexture* texture)
    {
        for (uint32 index = 0; index < (uint32)allocatedTextures.size(); index++)
        {
            if (allocatedTextures[index] == texture && texture->active)
            {
                // The direct queue orders all readers. The fence of the latest release covers earlier leases as well.
                texture->lastReleaseSlot = currentFrameIndex;
                texture->lastReleaseFrame = frameNumber;
                texture->active = false;
                break;
            }
        }
    }

    void RenderGraphResourcePool::ReleaseBuffer(RenderGraphPersistentBuffer* buffer)
    {
        for (uint32 index = 0; index < (uint32)allocatedBuffers.size(); index++)
        {
            if (allocatedBuffers[index] == buffer && buffer->active)
            {
                const RenderBackendBufferCreateFlags cpuFlags = RenderBackendBufferCreateFlags::Upload | RenderBackendBufferCreateFlags::Readback |
                    RenderBackendBufferCreateFlags::CreateMapped | RenderBackendBufferCreateFlags::CpuOnly |
                    RenderBackendBufferCreateFlags::CpuToGpu | RenderBackendBufferCreateFlags::GpuToCpu;
                if ((buffer->desc.flags & cpuFlags) != RenderBackendBufferCreateFlags::None)
                { buffer->reusableAfterSlot = currentFrameIndex; }
                buffer->active = false;
                break;
            }
        }
    }

    void RenderGraphResourcePool::DiscardBuffer(RenderGraphPersistentBuffer* buffer)
    {
        const std::vector<RenderGraphPersistentBuffer*>::iterator found = std::find(allocatedBuffers.begin(), allocatedBuffers.end(), buffer);
        if (found == allocatedBuffers.end()) { return; }
        backend->DestroyBuffer(buffer->GetHandle());
        allocatedBuffers.erase(found);
        delete buffer;
    }

    RenderGraphStagingBuffer* RenderGraphResourcePool::AllocateStagingBuffer(uint64 size)
    {
        // Pose edits can produce a different byte range every frame. Keep reusable size classes per frame slot.
        if (!IsValid() || !size || size > MaxStagingBytes) { MIKU_CORE_ERROR("Invalid staging buffer request"); return nullptr; }
        uint64 capacity = 4;
        while (capacity < size) { capacity = (std::min)(capacity * 2, MaxStagingBytes); }
        const RenderBackendBufferDescription desc = RenderBackendBufferDescription::CreateUpload(capacity);
        BufferUploader& uploader = bufferUploader[currentFrameIndex];
        std::vector<std::unique_ptr<RenderGraphStagingBuffer>>::iterator available = std::find_if(uploader.buffers.begin() + uploader.usedCount, uploader.buffers.end(),
            [&](const std::unique_ptr<RenderGraphStagingBuffer>& buffer) { return buffer->GetDesc().size == desc.size; });
        if (available == uploader.buffers.end())
        {
            const RenderBackendBufferHandle handle = backend->CreateBuffer(&desc, nullptr, "RenderGraphStagingBuffer");
            if (!handle) { MIKU_CORE_ERROR("Cannot create staging buffer"); return nullptr; }
            try
            {
                uploader.buffers.push_back(std::make_unique<RenderGraphStagingBuffer>("RenderGraphStagingBuffer", desc, handle));
            }
            catch (...) { backend->DestroyBuffer(handle); MIKU_CORE_ERROR("Cannot retain staging buffer"); return nullptr; }
            available = uploader.buffers.end() - 1;
        }
        std::swap(uploader.buffers[uploader.usedCount], *available);
        return uploader.buffers[uploader.usedCount++].get();
    }
}
