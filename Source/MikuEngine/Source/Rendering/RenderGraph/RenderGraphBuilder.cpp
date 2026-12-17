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

    // Track a single state per physical resource. A load or in-place operation explicitly
    // reads the previous version; declaring an independent SRV and writer is a hazard.
    RenderGraphTextureHandle RenderGraphBuilder::UseTexture(RenderGraphTextureHandle handle, Access access,
        RenderBackendResourceState state, RenderBackendResourceState finalState)
    {
        if (!renderGraph->Validate(handle)) { return {}; }
        auto* texture = renderGraph->textures[handle.GetIndex()];
        for (const auto& previous : pass->textureStates)
        {
            if (previous.texture != texture) { continue; }
            if (access == Access::Read && previous.initialState == state && previous.finalState == finalState &&
                std::find(pass->outputs.begin(), pass->outputs.end(), texture) == pass->outputs.end()) { return handle; }
            renderGraph->valid = Log::Error("Conflicting texture access in " + pass->name + ": " + texture->name);
            return {};
        }
        pass->textureStates.push_back({texture, state, finalState});
        if (access != Access::Write) { pass->inputs.push_back(texture); }
        if (access != Access::Read) { pass->outputs.push_back(texture); }
        return handle;
    }

    RenderGraphBufferHandle RenderGraphBuilder::UseBuffer(RenderGraphBufferHandle handle, Access access,
        RenderBackendResourceState state)
    {
        if (!renderGraph->Validate(handle)) { return {}; }
        auto* buffer = renderGraph->buffers[handle.GetIndex()];
        for (const auto& previous : pass->bufferStates)
        {
            if (previous.buffer != buffer) { continue; }
            if (access == Access::Read && previous.state == state &&
                std::find(pass->outputs.begin(), pass->outputs.end(), buffer) == pass->outputs.end()) { return handle; }
            renderGraph->valid = Log::Error("Conflicting buffer access in " + pass->name + ": " + buffer->name);
            return {};
        }
        pass->bufferStates.push_back({buffer, state});
        if (access != Access::Write) { pass->inputs.push_back(buffer); }
        if (access != Access::Read) { pass->outputs.push_back(buffer); }
        if (buffer->parameters)
        {
            if (access != Access::Read)
            { renderGraph->valid = Log::Error("Cannot write parameter buffer " + buffer->name); return {}; }
            for (const auto& binding : buffer->parameters->bindings)
            {
                if (binding.access == RenderGraphParameters::Access::ReadOnlyDepth)
                { ReadTexture(binding.texture, RenderBackendResourceState::DepthStencilReadOnly); }
                else if (binding.access == RenderGraphParameters::Access::SRV ||
                         binding.access == RenderGraphParameters::Access::StencilSRV)
                {
                    if (binding.texture) { ReadTexture(binding.texture, RenderBackendResourceState::ShaderResource); }
                    else { ReadBuffer(binding.buffer, RenderBackendResourceState::ShaderResource); }
                }
                else if (binding.access == RenderGraphParameters::Access::ReadWriteUAV)
                {
                    if (binding.texture) { ReadWriteTexture(binding.texture, RenderBackendResourceState::UnorderedAccess); }
                    else { ReadWriteBuffer(binding.buffer, RenderBackendResourceState::UnorderedAccess); }
                }
                else
                {
                    if (binding.texture) { WriteTexture(binding.texture, RenderBackendResourceState::UnorderedAccess); }
                    else { WriteBuffer(binding.buffer, RenderBackendResourceState::UnorderedAccess); }
                }
            }
        }
        return handle;
    }

    RenderGraphTextureHandle RenderGraphBuilder::ReadTexture(RenderGraphTextureHandle handle, RenderBackendResourceState state)
    { return UseTexture(handle, Access::Read, state, state); }

    RenderGraphTextureHandle RenderGraphBuilder::WriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState state)
    { return UseTexture(handle, Access::Write, state, state); }

    RenderGraphTextureHandle RenderGraphBuilder::WriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState state,
        RenderBackendResourceState finalState)
    { return UseTexture(handle, Access::Write, state, finalState); }

    RenderGraphTextureHandle RenderGraphBuilder::ReadWriteTexture(RenderGraphTextureHandle handle, RenderBackendResourceState state)
    { return UseTexture(handle, Access::ReadWrite, state, state); }

    RenderGraphBufferHandle RenderGraphBuilder::ReadBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState state)
    { return UseBuffer(handle, Access::Read, state); }

    RenderGraphBufferHandle RenderGraphBuilder::WriteBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState state)
    { return UseBuffer(handle, Access::Write, state); }

    RenderGraphBufferHandle RenderGraphBuilder::ReadWriteBuffer(RenderGraphBufferHandle handle, RenderBackendResourceState state)
    { return UseBuffer(handle, Access::ReadWrite, state); }

    void RenderGraphBuilder::SetRenderTargetBinding(
        uint32 slot,
        RenderGraphTextureHandle handle,
        RenderBackendRenderPassLoadOperation loadOperation,
        RenderBackendRenderPassStoreOperation storeOperation,
        uint32 mipLevel)
    {
        if (!renderGraph->Validate(handle)) { return; }
        if (slot >= RenderBackendMaxRenderTargetCount || mipLevel >= renderGraph->GetTextureDesc(handle).mipLevelCount ||
            pass->renderTargetBindings[slot].texture)
        { renderGraph->valid = Log::Error("Invalid color attachment in " + pass->name); return; }
        pass->SetRenderTargetBinding(slot, handle, mipLevel, loadOperation, storeOperation);
        const auto state = RenderBackendResourceState::RenderTarget;
        UseTexture(handle, loadOperation == RenderBackendRenderPassLoadOperation::Load ? Access::ReadWrite : Access::Write,
                   state, state);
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

        using DepthAccess = RenderBackendDepthStencilAccessType;
        using LoadOp = RenderBackendRenderPassLoadOperation;
        const bool readOnly = depthStencilAccessType == DepthAccess::DepthReadOnly_StencilNoAccess ||
                              depthStencilAccessType == DepthAccess::DepthReadOnly_StencilReadOnly;
        if (readOnly) { ReadTexture(handle, RenderBackendResourceState::DepthStencilReadOnly); }
        else if (depthLoadOperation == LoadOp::Load || stencilLoadOperation == LoadOp::Load)
        { ReadWriteTexture(handle, RenderBackendResourceState::DepthStencil); }
        else { WriteTexture(handle, RenderBackendResourceState::DepthStencil); }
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
