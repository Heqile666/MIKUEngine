#pragma once

#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <d3d12.h>

namespace MIKU
{
    class RenderBackend;
    enum class RenderBackendTextureFormat;

    // Native consumers borrow these objects from the active RHI device for its lifetime.
    struct D3D12GraphicsInterop
    {
        ID3D12Device* device;
        ID3D12CommandQueue* queue;
        ID3D12DescriptorHeap* resourceHeap;
        DXGI_FORMAT targetFormat;
    };

    D3D12GraphicsInterop GetD3D12GraphicsInterop(RenderBackend& backend, RenderBackendTextureFormat targetFormat);
    bool AllocateD3D12ResourceDescriptor(RenderBackend& backend, D3D12_CPU_DESCRIPTOR_HANDLE& cpu, D3D12_GPU_DESCRIPTOR_HANDLE& gpu);
    void ReleaseD3D12ResourceDescriptor(RenderBackend& backend, D3D12_CPU_DESCRIPTOR_HANDLE cpu);
    // Borrows the texture's existing GPU descriptor. Its owner retains the resource through the draw.
    D3D12_GPU_DESCRIPTOR_HANDLE GetD3D12TextureSRV(RenderBackend& backend, RenderBackendTextureHandle texture);
    // Record draws already submitted by a native UI backend on the shared graphics queue.
    uint64 FinishD3D12ExternalDraws(RenderBackend& backend, uint64 drawCalls);

    // Clears the current back buffer and invokes record with its RTV and the shared heap bound.
    // The back buffer enters and leaves in Present state.
    // Return the number of native draws recorded so interop contributes to the frame statistics.
    using D3D12DrawCallback = uint64 (*)(ID3D12GraphicsCommandList*, void*);
    // Returns the graphics completion value for this draw.
    uint64 DrawD3D12BackBuffer(RenderBackend& backend, RenderBackendTextureHandle target, const float (&clearColor)[4],
                               D3D12DrawCallback record, void* userData);
}
