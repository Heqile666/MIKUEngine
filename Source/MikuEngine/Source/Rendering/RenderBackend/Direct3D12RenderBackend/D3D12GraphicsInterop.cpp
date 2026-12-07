#include "mikupch.h"
#include "Direct3D12RenderBackendPrivate.h"
#include "Rendering/RenderBackend/Interop/D3D12GraphicsInterop.h"

namespace MIKU
{
    static D3D12Device* GetInteropDevice(RenderBackend& backend)
    {
        if (backend.GetType() != RenderBackendType::Direct3D12)
        { MIKU_CORE_ERROR("Native D3D12 drawing requires a D3D12 backend"); return nullptr; }
        return static_cast<D3D12RenderBackend&>(backend).GetGraphicsDevice();
    }

    D3D12GraphicsInterop GetD3D12GraphicsInterop(RenderBackend& backend, RenderBackendTextureFormat targetFormat)
    {
        D3D12Device* device = GetInteropDevice(backend);
        if (!device) { return {}; }
        return {device->GetID3D12Device(), device->GetCommandQueue(D3D12CommandQueueType::Direct)->GetID3D12CommandQueue(),
                device->resourceDescriptorHeap->GetID3D12DescriptorHeap(), ConvertToDXGIFormat(targetFormat)};
    }

    bool AllocateD3D12ResourceDescriptor(RenderBackend& backend, D3D12_CPU_DESCRIPTOR_HANDLE& cpu, D3D12_GPU_DESCRIPTOR_HANDLE& gpu)
    {
        D3D12Device* device = GetInteropDevice(backend);
        cpu = {}; gpu = {};
        if (!device) { return false; }
        const int index = device->AllocateResourceDescriptorIndex();
        if (index < 0) { return Log::Error("D3D12 resource descriptor heap is full"); }
        const uint32 stride = device->resourceDescriptorAllocator.descriptorHandleIncrementSize;
        const SIZE_T offset = SIZE_T(index) * stride;
        cpu.ptr = device->resourceDescriptorHeap->cpuDescriptorHandle.ptr + offset;
        gpu.ptr = device->resourceDescriptorHeap->gpuDescriptorHandle.ptr + offset;
        return true;
    }

    void ReleaseD3D12ResourceDescriptor(RenderBackend& backend, D3D12_CPU_DESCRIPTOR_HANDLE cpu)
    {
        D3D12Device* device = GetInteropDevice(backend);
        if (!device || !cpu.ptr) { return; }
        const uint32 stride = device->resourceDescriptorAllocator.descriptorHandleIncrementSize;
        const SIZE_T index = (cpu.ptr - device->resourceDescriptorHeap->cpuDescriptorHandle.ptr) / stride;
        assert(index < D3D12_RENDER_BACKEND_BINDLESS_MAX_NUM_RESOURCE_DESCRIPTORS);
        device->freeResourceDescriptorIndices.push_back(static_cast<int>(index));
    }

    D3D12_GPU_DESCRIPTOR_HANDLE GetD3D12TextureSRV(RenderBackend& backend, RenderBackendTextureHandle texture)
    {
        D3D12Device* device = GetInteropDevice(backend);
        if (!device) { return {}; }
        const int32 index = backend.GetTextureSRVBindlessResourceDescriptorIndex(texture);
        if (index < 0) { return {}; }
        return {device->resourceDescriptorHeap->gpuDescriptorHandle.ptr +
                static_cast<UINT64>(index) * device->resourceDescriptorAllocator.descriptorHandleIncrementSize};
    }

    static void TransitionBackBuffer(ID3D12GraphicsCommandList7* list, ID3D12Resource* resource,
                                     RenderBackendResourceState before, RenderBackendResourceState after)
    {
        D3D12_TEXTURE_BARRIER barrier{};
        ConvertToD3D12TextureBarrier(before, after, barrier.SyncBefore, barrier.SyncAfter, barrier.AccessBefore,
                                    barrier.AccessAfter, barrier.LayoutBefore, barrier.LayoutAfter, barrier.Flags);
        barrier.pResource = resource;
        barrier.Subresources = {0, 1, 0, 1, 0, 1};
        D3D12_BARRIER_GROUP group{};
        group.Type = D3D12_BARRIER_TYPE_TEXTURE;
        group.NumBarriers = 1;
        group.pTextureBarriers = &barrier;
        list->Barrier(1, &group);
    }

    uint64 FinishD3D12ExternalDraws(RenderBackend& backend, uint64 drawCalls)
    {
        D3D12Device* device = GetInteropDevice(backend);
        if (!device) { return 0; }
        const uint64 completion = backend.SignalFrameCompletion();
        if (completion) { device->submittedDrawCalls += drawCalls; }
        return completion;
    }

    uint64 DrawD3D12BackBuffer(RenderBackend& backend, RenderBackendTextureHandle target, const float (&clearColor)[4],
                               D3D12DrawCallback record, void* userData)
    {
        D3D12Device* device = GetInteropDevice(backend);
        if (!device) { return 0; }
        uint32 index = 0;
        if (!target || !device->TryGetRenderBackendHandleRepresentation(target.GetIndex(), &index) || index >= device->textures.size())
        { MIKU_CORE_ERROR("Invalid D3D12 back buffer"); return 0; }
        D3D12Texture* texture = device->textures[index];
        if (!texture || !texture->isSwapChainBuffer || !record) { MIKU_CORE_ERROR("Invalid D3D12 back-buffer draw"); return 0; }
        D3D12SubmissionWorkload work = device->BeginGraphicsCommands();
        if (!work.commandList) { return 0; }
        ID3D12GraphicsCommandList7* list = work.commandList->GetID3D12GraphicsCommandList7();
        TransitionBackBuffer(list, texture->GetID3D12Resource(), RenderBackendResourceState::Present, RenderBackendResourceState::RenderTarget);
        ID3D12DescriptorHeap* heap = device->resourceDescriptorHeap->GetID3D12DescriptorHeap();
        list->SetDescriptorHeaps(1, &heap);
        const D3D12_CPU_DESCRIPTOR_HANDLE rtv = texture->GetRenderTargetView(0)->descriptor;
        list->ClearRenderTargetView(rtv, clearColor, 0, nullptr);
        list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
        const uint64 drawCalls = record(list, userData);
        TransitionBackBuffer(list, texture->GetID3D12Resource(), RenderBackendResourceState::RenderTarget, RenderBackendResourceState::Present);
        return device->SubmitGraphicsCommands(std::move(work), drawCalls);
    }
}
