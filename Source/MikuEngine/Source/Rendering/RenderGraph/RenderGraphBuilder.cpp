#include "mikupch.h"
#include "RenderGraphBuilder.h"
#include "RenderGraph.h"
#include "Private/RenderGraphPass.h"
#include "Private/RenderGraphResources.h"

namespace MIKU
{
    RenderGraphTextureHandle RenderGraphBuilder::CreateTransientTexture(const RenderGraphTextureDescription& desc, const char* name)
    {
        return renderGraph->CreateTexture(desc, name);
    }

    RenderGraphBufferHandle RenderGraphBuilder::CreateTransientBuffer(const RenderGraphBufferDescription& desc, const char* name)
    {
        return renderGraph->CreateBuffer(desc, name);
    }

    RenderGraphTextureHandle RenderGraphBuilder::ReadTexture(RenderGraphTextureHandle handle, RenderBackendResourceState initialState)
    {
        if (!renderGraph->Validate(handle)) { return RenderGraphTextureHandle::Null; }
        pass->textureStates.push_back(RenderGraphPass::TextureState{
            renderGraph->textures[handle.GetIndex()],
            initialState,
            initialState,
        });
        pass->inputs.push_back(renderGraph->textures[handle.GetIndex()]);
        renderGraph->textures[handle.GetIndex()]->referenceCount++;
        return handle;
    }

    RenderGraphTextureHandle RenderGraphBuilder::WriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState initialState)
    {
        if (!renderGraph->Validate(handle)) { return RenderGraphTextureHandle::Null; }
        pass->textureStates.push_back(RenderGraphPass::TextureState{
            renderGraph->textures[handle.GetIndex()],
            initialState,
            initialState,
        });
        pass->outputs.push_back(renderGraph->textures[handle.GetIndex()]);
        pass->referenceCount++;
        return handle;
    }

    RenderGraphTextureHandle RenderGraphBuilder::WriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState initialState, RenderBackendResourceState finalState)
    {
        if (!renderGraph->Validate(handle)) { return RenderGraphTextureHandle::Null; }
        pass->textureStates.push_back(RenderGraphPass::TextureState{
           renderGraph->textures[handle.GetIndex()],
           initialState,
           finalState,
        });
        pass->outputs.push_back(renderGraph->textures[handle.GetIndex()]);
        pass->referenceCount++;
        return handle;
    }

    RenderGraphTextureHandle RenderGraphBuilder::ReadWriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState initialState)
    {
        if (!renderGraph->Validate(handle)) { return RenderGraphTextureHandle::Null; }
        pass->textureStates.push_back(RenderGraphPass::TextureState{
            renderGraph->textures[handle.GetIndex()],
            initialState,
            initialState,
        });
        pass->inputs.push_back(renderGraph->textures[handle.GetIndex()]);
        pass->outputs.push_back(renderGraph->textures[handle.GetIndex()]);
        pass->referenceCount++;
        return handle;
    }

    RenderGraphBufferHandle RenderGraphBuilder::ReadBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState initialState)
    {
        if (!renderGraph->Validate(handle)) { return RenderGraphBufferHandle::Null; }
        pass->bufferStates.push_back(RenderGraphPass::BufferState{
            renderGraph->buffers[handle.GetIndex()],
            initialState,
        });
        pass->inputs.push_back(renderGraph->buffers[handle.GetIndex()]);
        pass->referenceCount++;
        return handle;
    }

    RenderGraphBufferHandle RenderGraphBuilder::WriteBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState initialState)
    {
        if (!renderGraph->Validate(handle)) { return RenderGraphBufferHandle::Null; }
        pass->bufferStates.push_back(RenderGraphPass::BufferState{
            renderGraph->buffers[handle.GetIndex()],
            initialState,
        });
        pass->outputs.push_back(renderGraph->buffers[handle.GetIndex()]);
        pass->referenceCount++;
        return handle;
    }

    RenderGraphBufferHandle RenderGraphBuilder::ReadWriteBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState initialState)
    {
        if (!renderGraph->Validate(handle)) { return RenderGraphBufferHandle::Null; }
        ReadBuffer(handle, initialState);
        pass->outputs.push_back(renderGraph->buffers[handle.GetIndex()]);
        return handle;
    }

    void RenderGraphBuilder::SetBindlessResourceSRV(uint32 slot, RenderBackendBufferHandle buffer)
    {
        pass->BindUntrackedResource(slot, renderGraph->renderBackend->GetBufferSRVBindlessResourceDescriptorIndex(buffer));
    }

    void RenderGraphBuilder::SetBindlessResourceUAV(uint32 slot, RenderBackendBufferHandle buffer)
    {
        pass->BindUntrackedResource(slot, renderGraph->renderBackend->GetBufferUAVBindlessResourceDescriptorIndex(buffer));
    }

    void RenderGraphBuilder::SetBindlessResourceSRV(uint32 slot, RenderGraphBufferHandle buffer)
    {
        if (!renderGraph->Validate(buffer)) { return; }
        pass->bufferStates.push_back(RenderGraphPass::BufferState{
            renderGraph->buffers[buffer.GetIndex()],
            RenderBackendResourceState::ShaderResource });
        pass->inputs.push_back(renderGraph->buffers[buffer.GetIndex()]);
        pass->referenceCount++;

        pass->BindBufferSRV(slot, buffer);
    }

    void RenderGraphBuilder::SetBindlessResourceUAV(uint32 slot, RenderGraphBufferHandle buffer)
    {
        if (!renderGraph->Validate(buffer)) { return; }
        pass->bufferStates.push_back(RenderGraphPass::BufferState{
            renderGraph->buffers[buffer.GetIndex()],
            RenderBackendResourceState::UnorderedAccess });
        pass->outputs.push_back(renderGraph->buffers[buffer.GetIndex()]);
        pass->referenceCount++;

        pass->BindBufferUAV(slot, buffer);
    }

    void RenderGraphBuilder::SetBindlessResourceSRV(uint32 slot, RenderGraphTextureHandle texture)
    {
        if (texture && renderGraph->Validate(texture))
        {
            pass->textureStates.push_back(RenderGraphPass::TextureState{
            renderGraph->textures[texture.GetIndex()],
            RenderBackendResourceState::ShaderResource,
            RenderBackendResourceState::ShaderResource });
            pass->inputs.push_back(renderGraph->textures[texture.GetIndex()]);
            renderGraph->textures[texture.GetIndex()]->referenceCount++;

            pass->BindTextureSRV(slot, texture);
        }
    }

    void RenderGraphBuilder::SetBindlessResourceUAV(uint32 slot, RenderGraphTextureHandle texture, uint32 mipLevel)
    {
        if (texture && renderGraph->Validate(texture))
        {
            pass->textureStates.push_back(RenderGraphPass::TextureState{
            renderGraph->textures[texture.GetIndex()],
            RenderBackendResourceState::UnorderedAccess,
            RenderBackendResourceState::UnorderedAccess });
            pass->outputs.push_back(renderGraph->textures[texture.GetIndex()]);
            pass->referenceCount++;

            pass->BindTextureUAV(slot, texture, mipLevel);
        }
    }

    void RenderGraphBuilder::SetShaderConstantValue(uint32 slot, int32 value)
    {
        pass->BindScalar(slot, value);
    }

    void RenderGraphBuilder::SetShaderConstantValue(uint32 slot, uint32 value)
    {
        pass->BindScalar(slot, value);
    }

    void RenderGraphBuilder::SetShaderConstantValue(uint32 slot, float value)
    {
        pass->BindScalar(slot, value);
    }

    void RenderGraphBuilder::SetRenderTargetBinding(
        uint32 slot,
        RenderGraphTextureHandle handle,
        RenderBackendRenderPassLoadOperation loadOperation,
        RenderBackendRenderPassStoreOperation storeOperation,
        uint32 mipLevel)
    {
        if (!renderGraph->Validate(handle)) { return; }
        pass->SetRenderTargetBinding(slot, handle, mipLevel, loadOperation, storeOperation);
        WriteTexture(handle, RenderBackendResourceState::RenderTarget);
    }

    void RenderGraphBuilder::SetDepthStencilBinding(
        RenderGraphTextureHandle handle,
        RenderBackendRenderPassLoadOperation depthLoadOperation,
        RenderBackendRenderPassStoreOperation depthStoreOperation,
        RenderBackendRenderPassLoadOperation stencilLoadOperation,
        RenderBackendRenderPassStoreOperation stencilStoreOperation,
        RenderBackendDepthStencilAccessType depthStencilAccessType)
    {
        if (!renderGraph->Validate(handle)) { return; }
        pass->SetDepthStencilBinding(handle, depthLoadOperation, depthStoreOperation, stencilLoadOperation, stencilStoreOperation, depthStencilAccessType);

        if (depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess ||
            depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthReadOnly_StencilWrite ||
            depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthReadOnly_StencilReadOnly)
        {
            ReadTexture(handle, RenderBackendResourceState::DepthStencilReadOnly);
        }
        else if (depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess ||
            depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthWrite_StencilReadOnly ||
            depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthWrite_StencilWrite)
        {
            WriteTexture(handle, RenderBackendResourceState::DepthStencil);
        }
    }

    void RenderGraphBuilder::SetRenderArea(int32 x, int32 y, uint32 width, uint32 height)
    {
        assert(EnumClassHasFlags(pass->GetFlags(), RenderGraphPassFlags::Graphics));

        pass->renderArea =
        {
            x,
            y,
            width,
            height
        };
    }

    void RenderGraphBuilder::SetAllowUAVWrites(bool value)
    {
        assert(EnumClassHasFlags(pass->GetFlags(), RenderGraphPassFlags::Graphics));

        pass->allowUAVWrites = value;
    }
}
