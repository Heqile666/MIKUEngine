#pragma once

#include "RenderGraphCommon.h"
#include "RenderGraphHandles.h"
#include "RenderGraphTypes.h"

namespace MIKU
{
    class RenderGraph;
    class RenderGraphPass;

    class RenderGraphBuilder
    {
    public:
        RenderGraphBuilder(RenderGraph* renderGraph, RenderGraphPass* pass)
            : renderGraph(renderGraph), pass(pass) {}
        ~RenderGraphBuilder() = default;
        RenderGraphTextureHandle CreateTransientTexture(const RenderGraphTextureDescription& desc, const char* name);
        RenderGraphBufferHandle CreateTransientBuffer(const RenderGraphBufferDescription& desc, const char* name);
        RenderGraphTextureHandle ReadTexture(RenderGraphTextureHandle handle, RenderBackendResourceState initialState);
        RenderGraphTextureHandle WriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState initialState);
        RenderGraphTextureHandle WriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState initialState, RenderBackendResourceState finalState);
        RenderGraphTextureHandle ReadWriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState initialState);
        RenderGraphBufferHandle ReadBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState initialState);
        RenderGraphBufferHandle WriteBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState initialState);
        RenderGraphBufferHandle ReadWriteBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState initialState);

        void SetRenderTargetBinding(
            uint32 slot,
            RenderGraphTextureHandle handle,
            RenderBackendRenderPassLoadOperation loadOperation,
            RenderBackendRenderPassStoreOperation storeOperation,
            uint32 mipLevel = 0);

        void SetDepthStencilBinding(
            RenderGraphTextureHandle handle,
            RenderBackendRenderPassLoadOperation depthLoadOperation,
            RenderBackendRenderPassStoreOperation depthStoreOperation,
            RenderBackendRenderPassLoadOperation stencilLoadOperation,
            RenderBackendRenderPassStoreOperation stencilStoreOperation,
            RenderBackendDepthStencilAccessType depthStencilAccessType);

        void SetRenderArea(int32 x, int32 y, uint32 width, uint32 height);

        void SetAllowUAVWrites(bool value);

    private:
        enum class Access { Read, Write, ReadWrite };
        RenderGraphTextureHandle UseTexture(RenderGraphTextureHandle handle, Access access,
            RenderBackendResourceState state, RenderBackendResourceState finalState);
        RenderGraphBufferHandle UseBuffer(RenderGraphBufferHandle handle, Access access, RenderBackendResourceState state);
        RenderGraph* const renderGraph;
        RenderGraphPass* const pass;
    };
}
