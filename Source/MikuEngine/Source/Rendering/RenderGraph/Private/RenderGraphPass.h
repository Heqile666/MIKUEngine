#pragma once

#include "RenderGraphNode.h"
#include "Rendering/RenderGraph/RenderGraphHandles.h"
#include "Rendering/RenderGraph/RenderGraphTypes.h"

namespace MIKU
{
    enum class RenderGraphPassType
    {
        Copy,
        Compute,
        AsyncCompute,
        Graphics,
        MeshShading,
    };

    struct RenderGraphRenderTargetBinding
    {
        RenderGraphTextureHandle texture;
        uint32 mipLevel;
        RenderBackendRenderPassLoadOperation loadOperation;
        RenderBackendRenderPassStoreOperation storeOperation;
    };

    struct RenderGraphDepthStencilBinding
    {
        RenderGraphTextureHandle texture;
        RenderBackendRenderPassLoadOperation depthLoadOperation;
        RenderBackendRenderPassStoreOperation depthStoreOperation;
        RenderBackendRenderPassLoadOperation stencilLoadOperation;
        RenderBackendRenderPassStoreOperation stencilStoreOperation;
        RenderBackendDepthStencilAccessType depthStencilAccessType;
    };

    class RenderGraphPass final : public RenderGraphNode
    {
    public:
        RenderGraphPass(const std::string& name, RenderGraphPassFlags flags)
            : RenderGraphNode(name, RenderGraphNodeType::Pass)
            , flags(flags) {}
        bool IsAsyncCompute() const
        {
            return EnumClassHasFlags(flags, RenderGraphPassFlags::AsyncCompute);
        }
        RenderGraphPassFlags GetFlags() const
        {
            return flags;
        }
        void Graphviz(std::stringstream& stream) const;

        const RenderGraphRenderTargetBinding& GetRenderTargetBinding(uint32 slot) const;

        const RenderGraphDepthStencilBinding& GetDepthStencilBinding() const;

        void SetRenderTargetBinding(
            uint32 slot,
            RenderGraphTextureHandle handle,
            uint32 mipLevel,
            RenderBackendRenderPassLoadOperation loadOperation,
            RenderBackendRenderPassStoreOperation storeOperation);

        void SetDepthStencilBinding(
            RenderGraphTextureHandle handle,
            RenderBackendRenderPassLoadOperation depthLoadOperation,
            RenderBackendRenderPassStoreOperation depthStoreOperation,
            RenderBackendRenderPassLoadOperation stencilLoadOperation,
            RenderBackendRenderPassStoreOperation stencilStoreOperation,
            RenderBackendDepthStencilAccessType depthStencilAccessType);

    private:
        friend class RenderGraph;
        friend class RenderGraphBuilder;
        friend class RenderGraphResourceRegistry;

        RenderGraphPassFlags flags;
        RenderGraphExecuteCallback executeCallback;

        struct TextureState
        {
            RenderGraphTexture* texture;
            RenderBackendResourceState initialState;
            RenderBackendResourceState finalState;
        };

        struct BufferState
        {
            RenderGraphBuffer* buffer;
            RenderBackendResourceState state;
        };

        std::vector<TextureState> textureStates;
        std::vector<BufferState> bufferStates;

        std::vector<RenderBackendBarrier> barriers;

        bool allowUAVWrites = false;
        Rect renderArea = {};

        RenderGraphRenderTargetBinding renderTargetBindings[RenderBackendMaxRenderTargetCount] = {};
        RenderGraphDepthStencilBinding depthStencilBinding = {};
    };
}
