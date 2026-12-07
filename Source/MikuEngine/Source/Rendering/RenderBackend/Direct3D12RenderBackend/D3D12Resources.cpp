#include "mikupch.h"
#include "Direct3D12RenderBackendPrivate.h"

namespace MIKU
{
    RenderBackendBufferHandle D3D12RenderBackend::CreateBuffer(const RenderBackendBufferDescription* desc,const void* data,const char* name)
    {
        RenderBackendBufferHandle handle = handleManager.Allocate<RenderBackendBufferHandle>();
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12Buffer(desc, data, name);
        if (index == UINT32_MAX) { handleManager.Free(handle); return {}; }
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(), index);
        return handle;
    }

    void D3D12RenderBackend::ResizeBuffer(RenderBackendBufferHandle handle,uint64 size)
    {
        D3D12Device* device = devices[0];
        uint32 index = 0;
        if (device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(),&index))
        {
            device->ResizeD3D12Buffer(index, size);
        }
    }

    void D3D12RenderBackend::MapBuffer(RenderBackendBufferHandle handle,void** data)
    {
        D3D12Device* device = devices[0];
        D3D12Buffer* buffer = device->GetBuffer(handle);

        /*
            HRESULT ID3D12Resource::Map(
                UINT            Subresource,   // 子资源索引
                const D3D12_RANGE* pReadRange, // CPU 要读取的范围
                void**          ppData         // 输出：CPU 可访问的指针
            );

            子资源索引:
                对于 Buffer（缓冲区）：永远是 0
                Buffer 只有一个子资源，没有 mip level、没有 array slice
                对于 Texture（纹理）：可以是 0, 1, 2...
                每个 mip level、每个 array slice 都是一个子资源

                例如一个 3 级 mipmap 的纹理：
                子资源 0 = mip 0（最大）
                子资源 1 = mip 1（中等）
                子资源 2 = mip 2（最小）


            nullptr 的含义：
                "CPU 可能会读取整个缓冲区的任何位置"
                驱动会确保整个缓冲区对 CPU 可读

                如果传具体范围：
                D3D12_RANGE range = { 0, 0 };  // Begin=0, End=0
                buffer->resource->Map(0, &range, &data);

                range { 0, 0 } 的含义：
                "CPU 不会读取任何数据，只会写入"
                驱动可以跳过 GPU→CPU 的缓存同步

           传入 void**:
                Map 会把 CPU 可访问的地址写进去
                Map 之后：data 指向一块 CPU 可以直接访问的内存
                这块内存和 GPU 的缓冲区是"映射"关系
        */

        buffer->resource->Map(0, nullptr, data);

    }

    void D3D12RenderBackend::UnmapBuffer(RenderBackendBufferHandle handle)
    {
        D3D12Device* device = devices[0];
        D3D12Buffer* buffer = device->GetBuffer(handle);
        /*
            三种传法：
              ┌─────────────────────────────────────────────────────────┐
              │  nullptr                                                │
              │                                                         │
              │  "我可能修改了整个缓冲区的任何位置"                         │
              │                                                         │
              │  驱动会刷新整个缓冲区                                     │
              │  最安全，但性能不是最优                                    │
              └─────────────────────────────────────────────────────────┘

              ┌─────────────────────────────────────────────────────────┐
              │  D3D12_RANGE { Begin, End }                             │
              │                                                         │
              │  "我只修改了 [Begin, End) 这个范围"                       │
              │                                                         │
              │  驱动只刷新这个范围                                       │
              │  性能更好                                             │
              └─────────────────────────────────────────────────────────┘

              ┌─────────────────────────────────────────────────────────┐
              │  D3D12_RANGE { 0, 0 }                                   │
              │                                                         │
              │  "我没有修改任何东西"（只读场景）                           │
              │                                                         │
              │   驱动不需要刷新任何数据                                    │
              │   性能最好（用于 Readback 堆只读的情况）                  │
              └─────────────────────────────────────────────────────────┘
        */
        buffer->resource->Unmap(0, nullptr);
    }

    void D3D12RenderBackend::DestroyBuffer(RenderBackendBufferHandle handle)
    {
        if (!handle || !numDevices) { return; }
        D3D12Device* device = devices[0];
        if (!device->WaitIdle()) { return; }
        device->ReleaseBuffer(device->handleRepresentations.at(handle.GetIndex()));
        device->handleRepresentations.erase(handle.GetIndex());
        handleManager.Free(handle);
    }

    RenderBackendTextureHandle D3D12RenderBackend::CreateTexture(const RenderBackendTextureDesc* desc,const void* data,const char* name)
    {
        RenderBackendTextureHandle handle = handleManager.Allocate<RenderBackendTextureHandle>();
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12Texture(desc, data, name);
        if (index == UINT32_MAX) { handleManager.Free(handle); return {}; }
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(),index);
        return handle;
    }

    void D3D12RenderBackend::DestroyTexture(RenderBackendTextureHandle texture)
    {
        if (!texture || !numDevices) { return; }
        if (!devices[0]->WaitIdle()) { return; }
        DestroyCompletedTexture(texture);
    }

    void D3D12RenderBackend::DestroyCompletedTexture(RenderBackendTextureHandle texture)
    {
        if (!texture || !numDevices) { return; }
        D3D12Device* device = devices[0];
        device->ReleaseTexture(device->handleRepresentations.at(texture.GetIndex()));
        device->handleRepresentations.erase(texture.GetIndex());
        handleManager.Free(texture);
    }

    void D3D12RenderBackend::UploadTexture(RenderBackendTextureHandle handle, const RenderBackendTextureUploadDataDesc& data)
    {

    }

    void D3D12RenderBackend::GetTextureReadbackData(RenderBackendTextureHandle handle, void** data, RenderBackendResourceState currentState)
    {
        if (!data) { MIKU_CORE_ERROR("Readback output pointer is null"); return; }
        *data = nullptr;
        D3D12Device* device = GetGraphicsDevice();
        uint32 index = 0;
        if (!device || !handle || !device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &index) ||
            index >= device->textures.size() || !device->textures[index])
        { MIKU_CORE_ERROR("Invalid D3D12 readback texture"); return; }
        D3D12Texture* texture = device->textures[index];
        const D3D12_RESOURCE_DESC sourceDesc = texture->resource->GetDesc();
        if (sourceDesc.Dimension != D3D12_RESOURCE_DIMENSION_TEXTURE2D || sourceDesc.DepthOrArraySize != 1 || sourceDesc.SampleDesc.Count != 1 ||
            (sourceDesc.Format != DXGI_FORMAT_R8G8B8A8_UNORM && sourceDesc.Format != DXGI_FORMAT_R8G8B8A8_UNORM_SRGB))
        { MIKU_CORE_ERROR("Readback supports single-sample 2D RGBA8 textures only"); return; }
        auto succeeded = [](HRESULT result) {
            if (SUCCEEDED(result)) { return true; }
            MIKU_CORE_ERROR("D3D12 readback failed (HRESULT {:#x})", uint32(result));
            return false;
        };
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint = {};
        UINT64 bytes = 0;
        device->device->GetCopyableFootprints(&sourceDesc, 0, 1, 0, &footprint, nullptr, nullptr, &bytes);
        const CD3DX12_HEAP_PROPERTIES heap(D3D12_HEAP_TYPE_READBACK);
        const CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(bytes);
        Microsoft::WRL::ComPtr<ID3D12Resource> readback;
        if (!succeeded(device->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
            D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback)))) { return; }
        Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocator;
        Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> list;
        if (!succeeded(device->device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)))) { return; }
        if (!succeeded(device->device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr, IID_PPV_ARGS(&list)))) { return; }
        Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList7> list7;
        if (!succeeded(list.As(&list7))) { return; }
        auto transition = [&](RenderBackendResourceState before, RenderBackendResourceState after)
        {
            if (before == after) { return; }
            D3D12_TEXTURE_BARRIER barrier = {};
            ConvertToD3D12TextureBarrier(before, after, barrier.SyncBefore, barrier.SyncAfter,
                barrier.AccessBefore, barrier.AccessAfter, barrier.LayoutBefore, barrier.LayoutAfter, barrier.Flags);
            barrier.pResource = texture->resource.Get();
            barrier.Subresources.NumMipLevels = 1;
            barrier.Subresources.NumArraySlices = 1;
            barrier.Subresources.NumPlanes = 1;
            const CD3DX12_BARRIER_GROUP group(1, &barrier);
            list7->Barrier(1, &group);
        };
        transition(currentState, RenderBackendResourceState::CopySrc);
        const CD3DX12_TEXTURE_COPY_LOCATION source(texture->resource.Get(), 0);
        const CD3DX12_TEXTURE_COPY_LOCATION destination(readback.Get(), footprint);
        list->CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
        transition(RenderBackendResourceState::CopySrc, currentState);
        if (!succeeded(list->Close())) { return; }
        ID3D12CommandList* lists[] = {list.Get()};
        device->GetCommandQueue(D3D12CommandQueueType::Direct)->GetID3D12CommandQueue()->ExecuteCommandLists(1, lists);
        if (!device->WaitIdle()) { return; }
        const size_t rowBytes = static_cast<size_t>(sourceDesc.Width) * 4;
        texture->readbackData.resize(rowBytes * sourceDesc.Height);
        const D3D12_RANGE readRange = {0, static_cast<SIZE_T>(bytes)};
        void* mapped = nullptr;
        if (!succeeded(readback->Map(0, &readRange, &mapped))) { return; }
        for (uint32 row = 0; row < sourceDesc.Height; ++row)
        {
            std::memcpy(texture->readbackData.data() + row * rowBytes,
                static_cast<const uint8*>(mapped) + footprint.Offset + row * footprint.Footprint.RowPitch, rowBytes);
        }
        const D3D12_RANGE writeRange = {0, 0};
        readback->Unmap(0, &writeRange);
        *data = texture->readbackData.data();
    }


    RenderBackendTextureViewHandle D3D12RenderBackend::CreateTextureView(
        RenderBackendTextureHandle textureHandle,
        const RenderBackendTextureViewDesc* desc,
        int32* descriptor
    )
    {
        D3D12Device* device = devices[0];
        D3D12Texture* texture = device->GetTexture(textureHandle);

        if (desc->IsRenderTargetView())
        {
            const RenderBackendTextureSubresourceRange& range = desc->subresourceRange;
            if (range.firstLayer == 0 && range.arrayLayers == RenderBackendTextureSubresourceRange::RemainingArrayLayers &&
                range.firstLevel < texture->mipLevels && range.firstLevel < texture->renderTargetViews.size())
            { return reinterpret_cast<RenderBackendTextureViewHandle>(texture->GetRenderTargetView(range.firstLevel)); }
            // Default mip views occupy the first entries. Additional slice views share the texture's lifetime.
            texture->renderTargetViews.reserve(texture->renderTargetViews.size() + 1);
            std::unique_ptr<D3D12RenderTargetView> textureView = std::make_unique<D3D12RenderTargetView>();
            textureView->descriptor = device->rtvDescriptorAllocator.Allocate();

            D3D12_RENDER_TARGET_VIEW_DESC rtvDesc = {};
            rtvDesc.Format = texture->format;

            switch (texture->t)
            {
            case RenderBackendTextureType::Texture1D:
            {
                if (texture->arraySize == 1)
                {
                    rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE1D;
                    rtvDesc.Texture1D.MipSlice = desc->subresourceRange.firstLevel;

                }
                else
                {
                    rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE1DARRAY;
                    rtvDesc.Texture1DArray.MipSlice = desc->subresourceRange.firstLevel;
                    rtvDesc.Texture1DArray.FirstArraySlice = desc->subresourceRange.firstLayer;
                    rtvDesc.Texture1DArray.ArraySize = desc->subresourceRange.arrayLayers;
                }
            }break;
            case RenderBackendTextureType::Texture2D:
            {
                if (texture->arraySize == 1)
                {
                    rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
                    rtvDesc.Texture2D.MipSlice = desc->subresourceRange.firstLevel;
                    rtvDesc.Texture2D.PlaneSlice = 0;
                }
                else
                {
                    rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
                    rtvDesc.Texture2DArray.MipSlice = desc->subresourceRange.firstLevel;
                    rtvDesc.Texture2DArray.FirstArraySlice = desc->subresourceRange.firstLayer;
                    rtvDesc.Texture2DArray.ArraySize = desc->subresourceRange.arrayLayers;
                    rtvDesc.Texture2DArray.PlaneSlice = 0;
                }
            }break;
            case RenderBackendTextureType::Texture3D:
            {
                rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE3D;
                rtvDesc.Texture3D.MipSlice = desc->subresourceRange.firstLevel;
                rtvDesc.Texture3D.FirstWSlice = 0;
                rtvDesc.Texture3D.WSize = -1;//使用从 FirstWSlice 到该 mip 深度末尾的所有 slice

            }break;
            default:
                std::abort();
                break;
            }

            device->GetID3D12Device()->CreateRenderTargetView(texture->GetID3D12Resource(),&rtvDesc, textureView->descriptor);
            const RenderBackendTextureViewHandle handle = reinterpret_cast<RenderBackendTextureViewHandle>(textureView.get());
            texture->renderTargetViews.push_back(textureView.release());
            return handle;
        }

        return nullptr;

    }

    int32 D3D12RenderBackend::GetTextureSRVBindlessResourceDescriptorIndex(RenderBackendTextureHandle handle)
    {
        D3D12Device* device = GetGraphicsDevice();
        if (!device) { return -1; }
        uint32 textureIndex = 0;
        // The graphics device occupies bit zero in the RHI device mask.
        if (!handle || (handle.GetDeviceMask() & 1u) == 0 ||
            !device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &textureIndex) ||
            textureIndex >= device->textures.size() || !device->textures[textureIndex])
        {
            MIKU_CORE_ERROR("Invalid D3D12 texture for default SRV lookup");
            return -1;
        }
        const D3D12ShaderResourceView* view = device->textures[textureIndex]->shaderResourceView;
        if (!view || view->bindlessIndex < 0)
        {
            MIKU_CORE_ERROR("D3D12 texture has no default bindless SRV");
            return -1;
        }
        return view->bindlessIndex;
    }

    int32 D3D12RenderBackend::GetTextureSRVBindlessResourceDescriptorIndex(RenderBackendTextureHandle handle,uint32 mipLevel)
    {
        D3D12Device* device = devices[0];
        uint32 textureIndex = 0;
        if (!device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &textureIndex))
        {
            return 0;
        }
        D3D12Texture* texture = device->textures[textureIndex];
        return texture->shaderResourceViews[mipLevel]->bindlessIndex;
    }

    int32 D3D12RenderBackend::GetTextureUAVBindlessResourceDescriptorIndex(RenderBackendTextureHandle handle,uint32 mipLevel)
    {
        D3D12Device* device = devices[0];
        uint32 textureIndex = 0;
        if (!device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &textureIndex))
        {
            return 0;
        }
        D3D12Texture* texture = device->textures[textureIndex];
        return texture->GetUnorderedAccessView(mipLevel)->bindlessIndex;
    }

    int32 D3D12RenderBackend::GetBufferCBVBindlessResourceDescriptorIndex(RenderBackendBufferHandle handle)
    {
        D3D12Device* device = devices[0];
        uint32 bufferIndex = 0;
        if (!device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &bufferIndex))
        {
            return 0;
        }
        D3D12Buffer* buffer = device->buffers[bufferIndex];
        return buffer->bindlessResourceDescriptorIndexCBV;
    }

    int32 D3D12RenderBackend::GetBufferSRVBindlessResourceDescriptorIndex(RenderBackendBufferHandle handle)
    {
        D3D12Device* device = devices[0];
        uint32 bufferIndex = 0;
        if (!device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &bufferIndex))
        {
            return 0;
        }

        D3D12Buffer* buffer = device->buffers[bufferIndex];
        return buffer->bindlessResourceDescriptorIndexSRV;
    }

    int32 D3D12RenderBackend::GetBufferUAVBindlessResourceDescriptorIndex(RenderBackendBufferHandle handle)
    {
        D3D12Device* device = devices[0];
        uint32 bufferIndex = 0;
        if (!device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &bufferIndex))
        {
            return 0;
        }
        D3D12Buffer* buffer = device->buffers[bufferIndex];
        return buffer->bindlessResourceDescriptorIndexUAV;
    }


   /* int32 D3D12RenderBackend::GetAccelerationStructureSRVBindlessResourceDescriptorIndex(RenderBackendRayTracingAccelerationStructureHandle handle)
    {
        D3D12Device* device = devices[0];
        uint32 index = 0;
        if (!device->TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &index))
        {
            return 0;
        }
        D3D12RayTracingAccelerationStructure* accelerationStructure = device->accelerationStructures[index];
        return accelerationStructure->bindlessIndex;
    }*/

    RenderBackendSamplerHandle D3D12RenderBackend::CreateSampler(const RenderBackendSamplerDesc* desc , const char* name)
    {
        RenderBackendSamplerHandle handle = handleManager.Allocate<RenderBackendSamplerHandle>();
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12Sampler(desc,name);
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(),index);
        return handle;
    }

    void D3D12RenderBackend::DestroySampler(RenderBackendSamplerHandle sampler)
    {

    }

    RenderBackendShaderHandle D3D12RenderBackend::CreateShader(const RenderBackendShaderDesc* desc, const char* name)
    {
        RenderBackendShaderHandle handle = handleManager.Allocate<RenderBackendShaderHandle>();
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12Shader(desc,name);
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(),index);
        return handle;
    }

    bool D3D12RenderBackend::ValidateGraphicsShaders(RenderBackendShaderHandle vertex, RenderBackendShaderHandle pixel,
                                                      RenderBackendTextureFormat color, RenderBackendTextureFormat depth)
    {
        if (!vertex || !pixel) { return false; }
        D3D12RenderPass pass{};
        pass.numRenderTargets = 1;
        pass.renderTargetFormats[0] = ConvertToDXGIFormat(color);
        pass.hasDepthStencil = true;
        pass.depthStencilViewFormat = ConvertToDXGIFormat(depth);
        D3D12Device* device = devices[0];
        // User-authored bytecode can legitimately fail validation. Keep the diagnostic and return it to the editor.
        ID3D12InfoQueue1* queue = device->debugQueue.Get();
        const bool breakOnError = queue && queue->GetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR);
        if (breakOnError) { queue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, false); }
        const bool compatible = device->FindOrCreateGraphicsPipelineState(device->GetShader(vertex), device->GetShader(pixel),
            nullptr, nullptr, {}, &pass, RenderBackendPrimitiveTopology::TriangleList) != nullptr;
        if (breakOnError) { queue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true); }
        return compatible;
    }

    void D3D12RenderBackend::DestroyShader(RenderBackendShaderHandle shader)
    {
        if (!shader) { return; }
        D3D12Device* device = devices[0];
        if (!device->WaitIdle()) { return; }
        const uint32 index = device->handleRepresentations.at(shader.GetIndex());
        delete device->shaders[index];
        device->shaders[index] = nullptr;
        device->handleRepresentations.erase(shader.GetIndex());
        handleManager.Free(shader);
    }

    RenderBackendTimingQueryHeapHandle D3D12RenderBackend::CreateTimingQueryHeap(const RenderBackendTimingQueryHeapDesc* desc, const char* name)
    {
        RenderBackendTimingQueryHeapHandle handle = handleManager.Allocate<RenderBackendTimingQueryHeapHandle>();
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12QueryHeap(desc, name);
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(), index);
        return handle;
    }

    void D3D12RenderBackend::DestroyTimingQueryHeap(RenderBackendTimingQueryHeapHandle timingQueryHeap)
    {

    }

   /* RenderBackendRayTracingAccelerationStructureHandle D3D12RenderBackend::CreateRayTracingBottomLevelAccelerationStructure(const RenderBackendRayTracingBottomLevelAccelerationStructureDesc* desc, const char* name)
    {
        RenderBackendRayTracingAccelerationStructureHandle handle = handleManager.Allocate<RenderBackendRayTracingAccelerationStructureHandle>();
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12RayTracingBottomLevelAccelerationStructure(desc, name);
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(), index);
        return handle;
    }*/

    //RenderBackendRayTracingAccelerationStructureHandle D3D12RenderBackend::CreateRayTracingTopLevelAccelerationStructure(const RenderBackendRayTracingTopLevelAccelerationStructureDesc* desc, const char* name)
    //{
    //    RenderBackendRayTracingAccelerationStructureHandle handle = handleManager.Allocate<RenderBackendRayTracingAccelerationStructureHandle>();
    //    D3D12Device* device = devices[0];
    //    uint32 index = device->CreateD3D12RayTracingTopLevelAccelerationStructure(desc, name);
    //    device->SetRenderBackendHandleRepresentation(handle.GetIndex(), index);
    //    return handle;
    //}

   /* RenderBackendRayTracingPipelineStateHandle D3D12RenderBackend::CreateRayTracingPipelineState(const RenderBackendRayTracingPipelineStateDesc* desc, const char* name)
    {
        RenderBackendRayTracingPipelineStateHandle handle = handleManager.Allocate<RenderBackendRayTracingPipelineStateHandle>();
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12RayTracingPipelineState(desc, name);
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(), index);
        return handle;
    }

    RenderBackendBufferHandle D3D12RenderBackend::CreateRayTracingShaderBindingTable(const RenderBackendRayTracingShaderBindingTableDesc* desc, const char* name)
    {
        RenderBackendBufferHandle handle = handleManager.Allocate<RenderBackendBufferHandle>();
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12ShaderBindingTable(desc, name);
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(), index);
        return handle;
    }*/

    void D3D12Device::ReleaseBuffer(uint32 index)
    {
        D3D12Buffer* buffer = buffers[index];
        if (!buffer) { return; }
        for (int descriptor : {buffer->bindlessResourceDescriptorIndexCBV, buffer->bindlessResourceDescriptorIndexSRV, buffer->bindlessResourceDescriptorIndexUAV})
        {
            if (descriptor >= 0) { freeResourceDescriptorIndices.push_back(descriptor); }
        }
        for (D3D12_CPU_DESCRIPTOR_HANDLE descriptor : buffer->descriptors) { resourceDescriptorAllocator.Release(descriptor); }
        buffer->resource.Reset();
        buffer->allocation.Reset();
        delete buffer;
        buffers[index] = nullptr;
        freeBuffers.push_back(index);
    }

    void D3D12Device::ReleaseTexture(uint32 index)
    {
        D3D12Texture* texture = textures[index];
        if (!texture) { return; }
        auto releaseResourceView = [&](auto* view)
        {
            if (!view) { return; }
            resourceDescriptorAllocator.Release(view->descriptor);
            if (view->bindlessIndex >= 0) { freeResourceDescriptorIndices.push_back(view->bindlessIndex); }
            delete view;
        };
        releaseResourceView(texture->shaderResourceView);
        for (D3D12ShaderResourceView* view : texture->shaderResourceViews) { releaseResourceView(view); }
        for (D3D12UnorderedAccessView* view : texture->unorderedAccessViews) { releaseResourceView(view); }
        for (D3D12RenderTargetView* view : texture->renderTargetViews)
        {
            if (view) { rtvDescriptorAllocator.Release(view->descriptor); delete view; }
        }
        for (D3D12DepthStencilView* view : texture->depthStencilViews)
        {
            if (view) { dsvDescriptorAllocator.Release(view->descriptor); delete view; }
        }
        texture->resource.Reset();
        texture->allocation.Reset();
        delete texture;
        textures[index] = nullptr;
        freeTextures.push_back(index);
    }
}
