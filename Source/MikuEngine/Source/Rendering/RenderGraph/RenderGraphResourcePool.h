#pragma once

#include "Foundation/FrameConfig.h"
#include "RenderGraphCommon.h"

namespace MIKU
{
    class RenderGraphPersistentTexture
    {
    public:

        RenderGraphPersistentTexture()
        {

        }

        RenderGraphPersistentTexture(const char* name, RenderBackend* backend, const RenderBackendTextureDesc& desc, RenderBackendTextureHandle handle)
            : active(false)
            , state(desc.initialState)
            , name(name)
            , backend(backend)
            , desc(desc)
            , handle(handle)
        {
            renderTargetViews.resize(desc.mipLevelCount);
            if (backend && handle && EnumClassHasFlags(desc.flags, RenderBackendTextureCreateFlags::ShaderResource))
            {
                shaderResourceIndex = backend->GetTextureSRVBindlessResourceDescriptorIndex(handle);
            }
        }

        bool IsValid() const
        {
            return handle.IsValid();
        }
        const char* GetName() const
        {
            return name.c_str();
        }
        RenderBackendTextureHandle GetHandle() const
        {
            return handle;
        }
        const RenderBackendTextureDesc& GetDesc() const
        {
            return desc;
        }
        int32 GetShaderResourceIndex() const { return shaderResourceIndex; }

        RenderBackendTextureViewHandle FindOrCreateRenderTargetView(uint32 mipLevel)
        {
            if (!renderTargetViews[mipLevel])
            {
                RenderBackendTextureViewDesc textureViewDesc = RenderBackendTextureViewDesc::CreateRenderTargetView(mipLevel);
                renderTargetViews[mipLevel] = backend->CreateTextureView(handle, &textureViewDesc, nullptr);
            }
            return renderTargetViews[mipLevel];
        }

    private:
        friend class RenderGraphResourcePool;
        friend class RenderGraph;
        bool active = false;
        std::optional<uint32> lastReleaseSlot;
        uint64 lastReleaseFrame = 0;
        RenderBackendResourceState state = RenderBackendResourceState::Undefined;
        std::string name;
        RenderBackend* backend = nullptr;
        RenderBackendTextureDesc desc;
        RenderBackendTextureHandle handle;
        int32 shaderResourceIndex = -1;

        std::vector<RenderBackendTextureViewHandle> renderTargetViews;
    };

    class RenderGraphPersistentBuffer
    {
    public:
        RenderGraphPersistentBuffer(const char* name, RenderBackend* backend, const RenderBackendBufferDescription& desc, RenderBackendBufferHandle handle)
            : RenderGraphPersistentBuffer(name, desc, handle)
        {
            if (backend && handle && EnumClassHasFlags(desc.flags, RenderBackendBufferCreateFlags::ShaderResource))
            { shaderResourceIndex = backend->GetBufferSRVBindlessResourceDescriptorIndex(handle); }
        }
        RenderGraphPersistentBuffer(const char* name, const RenderBackendBufferDescription& desc, RenderBackendBufferHandle handle)
            : active(false)
            , state(EnumClassHasFlags(desc.flags, RenderBackendBufferCreateFlags::Readback)
                ? RenderBackendResourceState::CopyDst : RenderBackendResourceState::ShaderResource)
            , name(name)
            , desc(desc)
            , handle(handle)
        {

        }
        bool IsValid() const
        {
            return handle.IsValid();
        }
        const char* GetName() const
        {
            return name.c_str();
        }
        RenderBackendBufferHandle GetHandle() const
        {
            return handle;
        }
        const RenderBackendBufferDescription& GetDesc() const
        {
            return desc;
        }
        int32 GetShaderResourceIndex() const { return shaderResourceIndex; }
    private:
        friend class RenderGraphResourcePool;
        friend class RenderGraph;
        bool active = false;
        std::optional<uint32> reusableAfterSlot;
        RenderBackendResourceState state = RenderBackendResourceState::Undefined;
        std::string name;
        RenderBackendBufferDescription desc;
        RenderBackendBufferHandle handle;
        int32 shaderResourceIndex = -1;
    };

    class RenderGraphStagingBuffer : public RenderGraphPersistentBuffer
    {
    public:
        RenderGraphStagingBuffer(const char* name, const RenderBackendBufferDescription& desc, RenderBackendBufferHandle handle)
            : RenderGraphPersistentBuffer(name, desc, handle)
        {

        }
    };

    class RenderGraphResourcePool
    {
    public:
        explicit RenderGraphResourcePool(RenderBackend* backend, uint32 frameCount = DefaultFramesInFlight);
        ~RenderGraphResourcePool();
        // The caller has completed the fence for this slot. Other slots may still be in flight.
        bool BeginFrame(uint32 frameSlot);
        bool IsValid() const { return backend && !bufferUploader.empty(); }
        RenderGraphPersistentTexture* CacheTexture(RenderBackendTextureHandle handle, const RenderBackendTextureDesc& desc, const char* name);
        RenderGraphPersistentBuffer* CacheBuffer(RenderBackendBufferHandle handle, const RenderBackendBufferDescription& desc, const char* name);
        RenderGraphPersistentTexture* AllocateTexture(const RenderBackendTextureDesc& desc, const char* name);
        RenderGraphPersistentBuffer* AllocateBuffer(const RenderBackendBufferDescription& desc, const char* name);
        void ReleaseTexture(RenderGraphPersistentTexture* texture);
        // Imported textures can be dropped between frames. Retire after the next participating
        // slot completes, so an outstanding upload or an editor draw cannot outlive its SRV.
        void RetireTexture(RenderBackendTextureHandle handle);
        // Transfer an exported lease to a caller that owns and destroys the RHI texture.
        RenderBackendTextureHandle TakeTexture(RenderGraphPersistentTexture*& texture);
        void ReleaseBuffer(RenderGraphPersistentBuffer* buffer);
        // Submission failed and the device is idle. Its recorded resource state cannot be reused.
        void DiscardBuffer(RenderGraphPersistentBuffer* buffer);

        RenderGraphStagingBuffer* AllocateStagingBuffer(uint64 size);
        static constexpr uint64 MaxStagingBytes = uint64(UINT32_MAX) & ~uint64(3);

    private:
        friend class RenderGraph;
        RenderBackend* backend;
        std::vector<RenderGraphPersistentTexture*> allocatedTextures;
        std::vector<RenderGraphPersistentBuffer*> allocatedBuffers;

        struct BufferUploader
        {
            std::vector<std::unique_ptr<RenderGraphStagingBuffer>> buffers;
            size_t usedCount = 0;
        };
        std::vector<BufferUploader> bufferUploader;
        std::vector<RenderBackendTextureHandle> pendingTextures;
        std::vector<std::vector<RenderBackendTextureHandle>> retiredTextures;
        uint32 currentFrameIndex = 0;
        uint64 frameNumber = 0;
    };
}
