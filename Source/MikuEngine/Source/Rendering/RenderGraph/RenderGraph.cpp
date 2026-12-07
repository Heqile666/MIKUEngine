#include "mikupch.h"
#include "RenderGraph.h"
#include "Private/RenderGraphPass.h"
#include "Private/RenderGraphResources.h"



namespace MIKU
{
    RenderGraph::RenderGraph(MemoryArena* arena, RenderGraphResourcePool* pool, RenderBackendGPUProfiler* gpuProfiler)
        : blackboard(arena)
        , arena(arena)
        , renderBackend(pool ? pool->backend : nullptr)
        , resourcePool(pool)
        , gpuProfiler(gpuProfiler)
    {
        if (!arena || !pool || !pool->IsValid()) { valid = Log::Error("Invalid render graph arena or resource pool"); }
    }

    RenderGraph::~RenderGraph()
    {
        Clear();
    }

    RenderGraphPass* RenderGraph::CreatePass(const std::string& name, RenderGraphPassFlags flags)
    {
        return valid ? AllocObject<RenderGraphPass>(name, flags) : nullptr;
    }

    void RenderGraph::RegisterPass(RenderGraphPass* pass, RenderGraphExecuteCallback execute)
    {
        pass->executeCallback = std::move(execute);
        passes.push_back(pass);
        nodes.push_back(pass);
    }

    std::string RenderGraph::Graphviz() const
    {
        std::stringstream stream;
        stream << "digraph render_graph {\n\trankdir = LR;\n"
               << "\tsubgraph cluster_0 {\n"
               << "\t\tstyle=filled;\n"
               << "\t\tcolor = lightgrey;\n"
               << "\t\tlabel = \"Graphics\"\n"
               << "\t\tnode[shape = rect, style = filled, color = white];\n";
        for (const RenderGraphPass* pass : passes)
        {
            if (pass->IsCulled())
            {
                continue;
            }
            pass->Graphviz(stream);
        }
        stream << "\t}\n}\n";
        return std::move(stream.str());
    }

    RenderGraphTextureHandle RenderGraph::CreateTexture(const RenderGraphTextureDescription& desc, const char* name)
    {
        uint32 index = (uint32)textures.size();
        RenderGraphTextureHandle handle = RenderGraphTextureHandle(index, 0);
        RenderGraphTexture* texture = AllocObject<RenderGraphTexture>(name, desc);
        if (!texture) { return RenderGraphTextureHandle::Null; }
        textures.push_back(texture);
        nodes.push_back(texture);
        return handle;
    }

    RenderGraphBufferHandle RenderGraph::CreateBuffer(const RenderGraphBufferDescription& desc, const char* name)
    {
        uint32 index = uint32(buffers.size());
        RenderGraphBufferHandle handle = RenderGraphBufferHandle(index, 0);
        RenderGraphBuffer* buffer = AllocObject<RenderGraphBuffer>(name, desc);
        if (!buffer) { return RenderGraphBufferHandle::Null; }
        buffers.push_back(buffer);
        nodes.push_back(buffer);
        return handle;
    }

    void RenderGraph::UploadBufferDeferred(RenderGraphBufferHandle buffer, const void* data, uint64 size,
                                          RenderGraphSourceDataLifetimeHint hint, uint64 destinationOffset)
    {
        if (data == nullptr || size == 0) { return; }
        if (!Validate(buffer)) { return; }
        RenderGraphBuffer* destination = buffers[buffer.GetIndex()];
        if (destinationOffset > destination->GetDesc().size || size > destination->GetDesc().size - destinationOffset)
        {
            valid = Log::Error("RenderGraph buffer upload exceeds destination"); return;
        }
        if (hint == RenderGraphSourceDataLifetimeHint::OnlyValidNow)
        {
            void* copy = arena->Alloc(size, 16);
            if (!copy) { valid = Log::Error("Render graph upload arena exhausted"); return; }
            std::memcpy(copy, data, size);
            data = copy;
        }
        bufferUploadJobs.push_back({destination, data, size, destinationOffset});
    }

    bool RenderGraph::ExecuteBufferUploadJobs(RenderBackendCommandList& commandList)
    {
        commandList.BeginDebugLabel("UploadBuffers", Vector4f(1.0f, 1.0f, 1.0f, 1.0f));

        // @todo Adapt to UMA devices to avoid extra copying overhead.
        for (size_t first = 0; first < bufferUploadJobs.size();)
        {
            RenderGraphBuffer* destination = bufferUploadJobs[first].buffer;
            size_t end = first + 1;
            uint64 packedBytes = bufferUploadJobs[first].size;
            while (end < bufferUploadJobs.size() && bufferUploadJobs[end].buffer == destination &&
                   packedBytes <= RenderGraphResourcePool::MaxStagingBytes &&
                   bufferUploadJobs[end].size <= RenderGraphResourcePool::MaxStagingBytes - packedBytes)
            {
                packedBytes += bufferUploadJobs[end++].size;
            }
            RenderGraphStagingBuffer* staging = resourcePool->AllocateStagingBuffer(packedBytes);
            if (!staging) { return false; }
            void* mapped = nullptr;
            renderBackend->MapBuffer(staging->GetHandle(), &mapped);
            if (!mapped) { return Log::Error("Cannot map render graph staging buffer"); }
            const RenderBackendBufferHandle target = destination->GetRenderBackendBufferHandle();
            if (destination->intermediateState != RenderBackendResourceState::CopyDst)
            {
                RenderBackendBarrier before(target, RenderBackendBufferSubresourceRange::Whole,
                    destination->intermediateState, RenderBackendResourceState::CopyDst);
                commandList.Barriers(&before, 1);
            }
            uint64 sourceOffset = 0;
            for (size_t index = first; index < end; ++index)
            {
                const RenderGraphBufferUploadJobDescription& job = bufferUploadJobs[index];
                std::memcpy(static_cast<uint8*>(mapped) + sourceOffset, job.data, job.size);
                commandList.CopyBuffer(staging->GetHandle(), sourceOffset, target, job.destinationOffset, job.size);
                sourceOffset += job.size;
            }
            renderBackend->UnmapBuffer(staging->GetHandle());
            if (destination->finalState != RenderBackendResourceState::CopyDst)
            {
                RenderBackendBarrier after(target, RenderBackendBufferSubresourceRange::Whole,
                    RenderBackendResourceState::CopyDst, destination->finalState);
                commandList.Barriers(&after, 1);
            }
            destination->intermediateState = destination->finalState;
            first = end;
        }
        bufferUploadJobs.clear();
        commandList.EndDebugLabel();
        return commandList.IsValid();
    }

    //RenderGraphTextureSRVHandle RenderGraph::CreateSRV(RenderGraphTextureHandle texture, const RenderGraphTextureSRVDesc& desc)
    //{
    //    uint32 index = (uint32)textureSRVs.size();
    //    RenderGraphTextureSRVHandle handle = RenderGraphTextureSRVHandle(index, 0);
    //    RenderGraphTextureSRV* srv = AllocObject<RenderGraphTextureSRV>(texture, desc);
    //    textureSRVs.push_back(srv);
    //    return handle;
    //}
    //
    //RenderGraphTextureUAVHandle RenderGraph::CreateUAV(RenderGraphTextureHandle texture, uint32 mipLevel)
    //{
    //    uint32 index = (uint32)textureUAVs.size();
    //    RenderGraphTextureUAVHandle handle = RenderGraphTextureUAVHandle(index, 0);
    //    RenderGraphTextureUAV* uav = AllocObject<RenderGraphTextureUAV>(texture, mipLevel);
    //    textureUAVs.push_back(uav);
    //    return handle;
    //}
    //
    //RenderGraphBufferUAVHandle RenderGraph::CreateUAV(RenderGraphBufferHandle buffer)
    //{
    //    uint32 index = (uint32)bufferUAVs.size();
    //    RenderGraphBufferUAVHandle handle = RenderGraphBufferUAVHandle(index, 0);
    //    RenderGraphBufferUAV* uav = AllocObject<RenderGraphBufferUAV>(buffer);
    //    bufferUAVs.push_back(uav);
    //    return handle;
    //}

    RenderGraphTextureHandle RenderGraph::FindExternalTexture(RenderBackendTextureHandle renderBackendTexture)
    {
        const std::map<uint64, RenderGraphTextureHandle>::const_iterator found = importedTextures.find(renderBackendTexture.ToUnit64());
        if (found != importedTextures.end())
        {
            return found->second;
        }
        return RenderGraphTextureHandle::Null;
    }

    RenderGraphBufferHandle RenderGraph::FindExternalBuffer(RenderBackendBufferHandle renderBackendBuffer)
    {
        const std::map<uint64, RenderGraphBufferHandle>::const_iterator found = importedBuffers.find(renderBackendBuffer.ToUnit64());
        if (found != importedBuffers.end())
        {
            return found->second;
        }
        return RenderGraphBufferHandle::Null;
    }

    RenderGraphTextureHandle RenderGraph::ImportExternalTexture(RenderGraphPersistentTexture* externalTexture, char const* name)
    {
        if (!externalTexture) { return RenderGraphTextureHandle::Null; }
        return ImportExternalTexture(externalTexture, name, externalTexture->state, RenderBackendResourceState::ShaderResource);
    }

    RenderGraphTextureHandle RenderGraph::ImportExternalTexture(RenderGraphPersistentTexture* externalTexture, char const* name,
        RenderBackendResourceState initialState, RenderBackendResourceState finalState)
    {
        if (!externalTexture)
        {
            return RenderGraphTextureHandle::Null;
        }

        RenderBackendTextureHandle renderBackendTextureHandle = externalTexture->GetHandle();

        renderBackend->SetObjectName(renderBackendTextureHandle, name);

        RenderGraphTextureHandle found = FindExternalTexture(renderBackendTextureHandle);
        if (found)
        {
            return found;
        }

        uint32 index = (uint32)textures.size();
        RenderGraphTextureHandle handle = RenderGraphTextureHandle(index, 0);

        RenderGraphTexture* texture = AllocObject<RenderGraphTexture>(name, externalTexture->GetDesc());
        if (!texture) { return RenderGraphTextureHandle::Null; }
        texture->imported = true;
        texture->SetInternalTexture(externalTexture, initialState);
        texture->finalState = finalState;

        nodes.push_back(texture);
        textures.push_back(texture);
        importedTextures.emplace(renderBackendTextureHandle.ToUnit64(), handle);

        return handle;
    }

    RenderGraphBufferHandle RenderGraph::ImportExternalBuffer(RenderGraphPersistentBuffer* externalBuffer, char const* name)
    {
        if (!externalBuffer)
        {
            return RenderGraphBufferHandle::Null;
        }

        RenderBackendBufferHandle renderBackendBufferHandle = externalBuffer->GetHandle();
        RenderGraphBufferHandle found = FindExternalBuffer(renderBackendBufferHandle);
        if (found)
        {
            return found;
        }

        uint32 index = (uint32)buffers.size();
        RenderGraphBufferHandle handle = RenderGraphBufferHandle(index, 0);

        const RenderBackendBufferDescription& bufferDesc = externalBuffer->GetDesc();

        RenderBackendResourceState state = RenderBackendResourceState::ShaderResource;
        if (EnumClassHasFlags(bufferDesc.flags, RenderBackendBufferCreateFlags::Readback))
        {
            state = RenderBackendResourceState::CopyDst;
        }

        RenderGraphBuffer* buffer = AllocObject<RenderGraphBuffer>(name, bufferDesc);
        if (!buffer) { return RenderGraphBufferHandle::Null; }
        buffer->imported = true;
        buffer->SetInternalBuffer(externalBuffer, externalBuffer->state);
        buffer->finalState = state;

        nodes.push_back(buffer);
        buffers.push_back(buffer);
        importedBuffers.emplace(renderBackendBufferHandle.ToUnit64(), handle);

        return handle;
    }

    void RenderGraph::ExportTextureDeferred(RenderGraphTextureHandle handle, RenderGraphPersistentTexture** persistentTexture)
    {
        if (persistentTexture && Validate(handle))
        {
            RenderGraphTexture* texture = textures[handle.GetIndex()];
            texture->exported = true;
            texture->NeverCull();

            assert(!texture->IsImported());

            RenderGraphExportedTexture exportedTexture =
            {
                texture,
                persistentTexture,
            };
            exportedTextures.emplace_back(exportedTexture);
        }
    }

    void RenderGraph::ExportBufferDeferred(RenderGraphBufferHandle handle, RenderGraphPersistentBuffer** persistentBuffer)
    {
        if (persistentBuffer && Validate(handle))
        {
            RenderGraphBuffer* buffer = buffers[handle.GetIndex()];
            buffer->exported = true;
            buffer->NeverCull();

            assert(!buffer->IsImported());

            RenderGraphExportedBuffer exportedBuffer =
            {
                buffer,
                persistentBuffer,
            };
            exportedBuffers.emplace_back(exportedBuffer);
        }
    }

    const RenderGraphTextureDescription& RenderGraph::GetTextureDesc(RenderGraphTextureHandle handle) const
    {
        return textures[handle.GetIndex()]->GetDesc();
    }

    const RenderGraphBufferDescription& RenderGraph::GetBufferDesc(RenderGraphBufferHandle handle) const
    {
        return buffers[handle.GetIndex()]->GetDesc();
    }

    bool RenderGraph::Compile()
    {
        if (passes.empty())
        {
            return false;
        }

        // Push nodes with a 0 reference count on a stack.
        std::vector<RenderGraphNode*> nodesToCull;
        for (RenderGraphNode* node : nodes)
        {
            if (node->GetReferenceCount() == 0)
            {
                nodesToCull.push_back(node);
            }
        }

        while (!nodesToCull.empty())
        {
            RenderGraphNode* node = nodesToCull.back();
            nodesToCull.pop_back();
            for (RenderGraphNode* input : node->inputs)
            {
                input->referenceCount--;
                if (input->GetReferenceCount() == 0)
                {
                    nodesToCull.push_back(input);
                }
            }
        }

        return true;
    }

    void RenderGraph::Clear()
    {
        for (RenderGraphPass* pass : passes)
        {
            std::destroy_at(pass);
        }

        for (RenderGraphTexture* texture : textures)
        {
            if (!texture->IsImported() && texture->internalTexture)
            {
                resourcePool->ReleaseTexture(texture->internalTexture);
            }
            std::destroy_at(texture);
        }

        for (RenderGraphBuffer* buffer : buffers)
        {
            if (!buffer->IsImported() && buffer->internalBuffer)
            {
                resourcePool->ReleaseBuffer(buffer->internalBuffer);
            }
            std::destroy_at(buffer);
        }

        nodes.clear();
        passes.clear();
        textures.clear();
        buffers.clear();
        importedTextures.clear();
        importedBuffers.clear();
        exportedTextures.clear();
        exportedBuffers.clear();
        bufferUploadJobs.clear();
        blackboard.Clear();
        valid = arena && resourcePool && resourcePool->IsValid();
    }

    bool RenderGraph::Execute(RenderBackendCommandList& commandList)
    {
        

        if (!valid || !commandList.IsValid()) { return false; }

        //if (!Compile())
        //{
        //    return;
        //}

        for (RenderGraphTexture* texture : textures)
        {
            if (/* !texture->IsCulled() && */!texture->IsImported() && !texture->HasInternalTexture())
            {
                RenderGraphPersistentTexture* newTexture = resourcePool->AllocateTexture(texture->GetDesc(), texture->GetName());
                if (!newTexture) { valid = false; return false; }
                renderBackend->SetObjectName(newTexture->GetHandle(), newTexture->GetName());
                texture->SetInternalTexture(newTexture, newTexture->state);
                texture->finalState = RenderBackendResourceState::ShaderResource;
            }
        }

        for (RenderGraphBuffer* buffer : buffers)
        {
            if (/* !buffer->IsCulled() && */!buffer->IsImported() && !buffer->HasInternalBuffer())
            {
                RenderGraphPersistentBuffer* newBuffer = resourcePool->AllocateBuffer(buffer->GetDesc(), buffer->GetName());
                if (!newBuffer) { valid = false; return false; }
                renderBackend->SetObjectName(newBuffer->GetHandle(), newBuffer->GetName());
                buffer->SetInternalBuffer(newBuffer, newBuffer->state);
                buffer->finalState = EnumClassHasFlags(newBuffer->GetDesc().flags, RenderBackendBufferCreateFlags::Readback)
                    ? RenderBackendResourceState::CopyDst : RenderBackendResourceState::ShaderResource;
            }
        }

        if (!ExecuteBufferUploadJobs(commandList)) { valid = false; return false; }

        for (RenderGraphPass* pass : passes)
        {
            //if (pass->IsCulled())
            //{
            //    continue;
            //}

            RenderGraphPassFlags passFlags = pass->GetFlags();
            pass->barriers.clear();
            RenderGraphResourceRegistry resourceRegistry(this, pass);

            uint32 currentPassTimingQueryRegion = 0;

            if (!EnumClassHasFlags(passFlags, RenderGraphPassFlags::DebugLabelRegion_DEPRECATED))
            {
                commandList.BeginDebugLabel(pass->GetName(), Vector4f(1.0f, 1.0f, 1.0f, 1.0f));
                if (gpuProfiler) { currentPassTimingQueryRegion = gpuProfiler->BeginRegion(&commandList, pass->GetName()); }
            }

            for (RenderGraphPass::TextureState& state : pass->textureStates)
            {
                RenderGraphTexture* texture = state.texture;
                if (state.initialState != texture->intermediateState)
                {
                    RenderBackendBarrier barrier = RenderBackendBarrier(
                        texture->GetRenderBackendTextureHandle(),
                        RenderBackendTextureSubresourceRange::All,
                        texture->intermediateState,
                        state.initialState);
                    texture->intermediateState = state.initialState;
                    pass->barriers.push_back(barrier);

                    // LogVerbose(GLogger, std::format("Render Graph: Texture State Transition: {}, initial state: {}, state before: {}, state after: {}",
                    //     texture->GetName(),
                    //     int(texture->initialState),
                    //     int(texture->intermediateState),
                    //     int(state.initialState)));
                }
                // TODO: mark write/read
                else if ((state.initialState == RenderBackendResourceState::UnorderedAccess) && (texture->intermediateState == RenderBackendResourceState::UnorderedAccess))
                {
                    RenderBackendBarrier barrier = RenderBackendBarrier(
                        texture->GetRenderBackendTextureHandle(),
                        RenderBackendTextureSubresourceRange::All,
                        RenderBackendResourceState::UnorderedAccess,
                        RenderBackendResourceState::UnorderedAccess);
                    texture->intermediateState = state.initialState;
                    pass->barriers.push_back(barrier);
                }

            }

            for (RenderGraphPass::BufferState& state : pass->bufferStates)
            {
                RenderGraphBuffer* buffer = state.buffer;
                if (state.state != buffer->intermediateState)
                {
                    RenderBackendBarrier barrier = RenderBackendBarrier(
                        buffer->GetRenderBackendBufferHandle(),
                        RenderBackendBufferSubresourceRange::Whole,
                        buffer->intermediateState,
                        state.state);
                    buffer->intermediateState = state.state;
                    pass->barriers.push_back(barrier);
                }
                // TODO: mark write/read
                else if ((state.state == RenderBackendResourceState::UnorderedAccess) && (buffer->intermediateState == RenderBackendResourceState::UnorderedAccess))
                {
                    RenderBackendBarrier barrier = RenderBackendBarrier(
                        buffer->GetRenderBackendBufferHandle(),
                        RenderBackendBufferSubresourceRange::Whole,
                        RenderBackendResourceState::UnorderedAccess,
                        RenderBackendResourceState::UnorderedAccess);
                    buffer->intermediateState = state.state;
                    pass->barriers.push_back(barrier);
                }
            }

            if (!pass->barriers.empty())
            {
                commandList.Barriers(pass->barriers.data(), (uint32)pass->barriers.size());
            }

            if (EnumClassHasFlags(passFlags, RenderGraphPassFlags::Graphics) && !EnumClassHasFlags(passFlags, RenderGraphPassFlags::SkipRenderPass))
            {
                RenderBackendRenderPassInfo renderPass = {};

                renderPass.renderArea = pass->renderArea;
                renderPass.renderPassFlags.allowUAVWrites = pass->allowUAVWrites;

                for (uint32 slot = 0; slot < RenderBackendMaxRenderTargetCount; slot++)
                {
                    const RenderGraphRenderTargetBinding& renderTargetBinding = pass->GetRenderTargetBinding(slot);

                    if (renderTargetBinding.texture)
                    {
                        renderPass.renderTargets[slot] =
                        {
                            resourceRegistry.GetRenderBackendTextureHandle(renderTargetBinding.texture),
                            renderTargetBinding.mipLevel,
                            renderTargetBinding.loadOperation,
                            renderTargetBinding.storeOperation,
                        };
                    }
                }

                const RenderGraphDepthStencilBinding& depthStencilBinding = pass->GetDepthStencilBinding();

                if (depthStencilBinding.texture)
                {
                    renderPass.depthStencil =
                    {
                        resourceRegistry.GetRenderBackendTextureHandle(depthStencilBinding.texture),
                        0,
                        depthStencilBinding.depthLoadOperation,
                        depthStencilBinding.depthStoreOperation,
                        depthStencilBinding.stencilLoadOperation,
                        depthStencilBinding.stencilStoreOperation,
                        depthStencilBinding.depthStencilAccessType,
                    };
                }

                commandList.BeginRenderPass(renderPass);
            }

            pass->executeCallback(commandList, resourceRegistry);

            if (EnumClassHasFlags(passFlags, RenderGraphPassFlags::Graphics) && !EnumClassHasFlags(passFlags, RenderGraphPassFlags::SkipRenderPass))
            {
                commandList.EndRenderPass();
            }

            if (!EnumClassHasFlags(passFlags, RenderGraphPassFlags::DebugLabelRegion_DEPRECATED))
            {
                if (gpuProfiler) { gpuProfiler->EndRegion(currentPassTimingQueryRegion); }
                commandList.EndDebugLabel();
            }
            for (const RenderGraphPass::TextureState& state : pass->textureStates)
            {
                RenderGraphTexture* texture = state.texture;
                if (texture->intermediateState != state.finalState)
                {
                    RenderBackendBarrier barrier(texture->GetRenderBackendTextureHandle(),
                        RenderBackendTextureSubresourceRange::All, texture->intermediateState, state.finalState);
                    commandList.Barriers(&barrier, 1);
                    texture->intermediateState = state.finalState;
                }
            }
        }

        for (RenderGraphTexture* texture : textures)
        {
            if (texture->intermediateState != texture->finalState)
            {
                std::array<RenderBackendBarrier, 1> barriers =
                {
                    RenderBackendBarrier(texture->GetRenderBackendTextureHandle(), RenderBackendTextureSubresourceRange::All, texture->intermediateState, texture->finalState)
                };
                commandList.Barriers(barriers.data(), (uint32)barriers.size());
                texture->intermediateState = texture->finalState;

                // LogVerbose(GLogger, std::format("Render Graph: Texture State Transition: {}, initial state: {}, state before: {}, state after: {}",
                //     texture->GetName(),
                //     int(texture->initialState),
                //     int(texture->intermediateState),
                //     int(texture->finalState)));
            }
        }

        for (RenderGraphBuffer* buffer : buffers)
        {
            if (buffer->intermediateState != buffer->finalState)
            {
                RenderBackendBarrier barrier(buffer->GetRenderBackendBufferHandle(),
                    RenderBackendBufferSubresourceRange::Whole, buffer->intermediateState, buffer->finalState);
                commandList.Barriers(&barrier, 1);
                buffer->intermediateState = buffer->finalState;
            }
        }

        if (!commandList.IsValid()) { valid = false; return false; }
        for (RenderGraphTexture* texture : textures) { texture->internalTexture->state = texture->intermediateState; }
        for (RenderGraphBuffer* buffer : buffers) { buffer->internalBuffer->state = buffer->intermediateState; }

        for (RenderGraphExportedTexture& textureToExport : exportedTextures)
        {
            if (*textureToExport.target != nullptr)
            {
                resourcePool->ReleaseTexture(*textureToExport.target);
            }
            *textureToExport.target = textureToExport.source->internalTexture;
            textureToExport.source->internalTexture = nullptr;
        }

        for (RenderGraphExportedBuffer& bufferToExport : exportedBuffers)
        {
            if (*bufferToExport.target != nullptr)
            {
                resourcePool->ReleaseBuffer(*bufferToExport.target);
            }
            *bufferToExport.target = bufferToExport.source->internalBuffer;
            bufferToExport.source->internalBuffer = nullptr;
        }
        return true;
    }

    RenderGraphDebugLabelRegion::RenderGraphDebugLabelRegion(RenderGraph& renderGraph, const char* name)
       : renderGraph(&renderGraph)
       , name(name)
    {
        this->renderGraph->AddPass(
            "DebugLabelRegionBegin",
            RenderGraphPassFlags::DebugLabelRegion_DEPRECATED | RenderGraphPassFlags::NeverGetCulled,
            [&](RenderGraphBuilder& builder)
            {
                return [=](RenderBackendCommandList& commandList, const RenderGraphResourceRegistry& resourceRegistry)
                {
                    commandList.BeginDebugLabel(name, Vector4f(1.0f, 1.0f, 1.0f, 1.0f));
                };
            });
    }

    RenderGraphDebugLabelRegion::~RenderGraphDebugLabelRegion()
    {
        this->renderGraph->AddPass(
            "DebugLabelRegionEnd",
            RenderGraphPassFlags::DebugLabelRegion_DEPRECATED | RenderGraphPassFlags::NeverGetCulled,
            [&](RenderGraphBuilder& builder)
            {
                return [=](RenderBackendCommandList& commandList, const RenderGraphResourceRegistry& resourceRegistry)
                {
                    commandList.EndDebugLabel();
                };
            });
    }
}
