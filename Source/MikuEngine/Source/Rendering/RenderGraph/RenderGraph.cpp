#include "mikupch.h"
#include "RenderGraph.h"
#include <algorithm>
#include <iomanip>
#include <unordered_map>
#include "RenderGraphPass.h"
#include "RenderGraphResources.h"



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
        // Labels may repeat across draws, views and resources. Only the node identifies an edge.
        std::unordered_map<const RenderGraphNode*, size_t> ids;
        auto emit = [&](const RenderGraphNode* node, const char* color) {
            const auto [entry, inserted] = ids.emplace(node, ids.size());
            if (inserted)
            {
                stream << "\t\tn" << entry->second << " [label=" << std::quoted(node->GetName())
                       << ", color=" << color << "];\n";
            }
            return entry->second;
        };
        for (const RenderGraphPass* pass : passes)
        {
            if (pass->IsCulled()) { continue; }
            const auto id = emit(pass, "orange");
            for (const auto* input : pass->GetInputs())
            {
                const auto source = emit(input, "green");
                stream << "\t\tn" << source << " -> n" << id << ";\n";
            }
            for (const auto* output : pass->GetOutputs())
            {
                const auto target = emit(output, "green");
                stream << "\t\tn" << id << " -> n" << target << ";\n";
            }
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
        return handle;
    }

    RenderGraphBufferHandle RenderGraph::CreateBuffer(const RenderGraphBufferDescription& desc, const char* name)
    {
        uint32 index = uint32(buffers.size());
        RenderGraphBufferHandle handle = RenderGraphBufferHandle(index, 0);
        RenderGraphBuffer* buffer = AllocObject<RenderGraphBuffer>(name, desc);
        if (!buffer) { return RenderGraphBufferHandle::Null; }
        buffers.push_back(buffer);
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
            if (destination->IsCulled()) { first = end; continue; }
            uploadBytes += packedBytes;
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

    RenderGraphBufferHandle RenderGraph::CreateParameterBuffer(RenderGraphParameters data, const char* name, uint32 stride)
    {
        const uint64 bytes = data.words.size() * sizeof(uint32);
        if (!bytes || bytes > UINT32_MAX || (stride && (stride % 4 || bytes % stride)))
        { valid = Log::Error(std::string("Invalid parameter block: ") + name); return {}; }
        std::sort(data.bindings.begin(), data.bindings.end(),
            [](const auto& a, const auto& b) { return a.byteOffset < b.byteOffset; });
        uint32 previousOffset = UINT32_MAX;
        for (const auto& binding : data.bindings)
        {
            if (binding.byteOffset % 4 || binding.byteOffset >= bytes || binding.byteOffset == previousOffset ||
                bool(binding.buffer) == bool(binding.texture) ||
                (binding.buffer && (binding.access == RenderGraphParameters::Access::ReadOnlyDepth ||
                                    binding.access == RenderGraphParameters::Access::StencilSRV)))
            { valid = Log::Error(std::string("Invalid binding in ") + name); return {}; }
            previousOffset = binding.byteOffset;
            const bool write = binding.IsUAV();
            if (binding.texture)
            {
                if (!Validate(binding.texture)) { return {}; }
                const auto& desc = GetTextureDesc(binding.texture);
                if (binding.access == RenderGraphParameters::Access::StencilSRV &&
                    (binding.mip != UINT32_MAX || desc.type != RenderBackendTextureType::Texture2D ||
                     (desc.format != RenderBackendTextureFormat::D32FloatS8Uint && desc.format != RenderBackendTextureFormat::D24UnormS8Uint)))
                { valid = Log::Error(std::string("Invalid stencil plane in ") + name); return {}; }
                const auto flag = write ? RenderBackendTextureCreateFlags::UnorderedAccess : RenderBackendTextureCreateFlags::ShaderResource;
                if (!EnumClassHasFlags(desc.flags, flag) || ((write || binding.mip != UINT32_MAX) && binding.mip >= desc.mipLevelCount))
                { valid = Log::Error(std::string("Invalid texture use in ") + name); return {}; }
            }
            else
            {
                if (!Validate(binding.buffer)) { return {}; }
                const auto flag = write ? RenderBackendBufferCreateFlags::UnorderedAccess : RenderBackendBufferCreateFlags::ShaderResource;
                if (!EnumClassHasFlags(GetBufferDesc(binding.buffer).flags, flag))
                { valid = Log::Error(std::string("Invalid buffer use in ") + name); return {}; }
            }
        }
        auto flags = RenderBackendBufferCreateFlags::ShaderResource;
        if (stride) { flags = flags | RenderBackendBufferCreateFlags::StructuredBuffer; }
        else { stride = sizeof(uint32); }
        const auto buffer = CreateBuffer(RenderBackendBufferDescription::Create(stride, uint32(bytes / stride), flags), name);
        if (buffer) { buffers[buffer.GetIndex()]->parameters = std::make_unique<RenderGraphParameters>(std::move(data)); }
        return buffer;
    }

    bool RenderGraph::ResolveParameterBuffers()
    {
        const RenderGraphResourceRegistry registry(this, nullptr);
        for (auto* buffer : buffers)
        {
            if (!buffer->live || !buffer->parameters) { continue; }
            auto& parameters = *buffer->parameters;
            for (const auto& binding : parameters.bindings)
            {
                const bool write = binding.IsUAV();
                int32 index = -1;
                if (binding.texture)
                {
                    index = write ? registry.GetTextureUAVBindlessResourceDescriptorIndex(binding.texture, binding.mip) :
                        binding.access == RenderGraphParameters::Access::StencilSRV ? registry.GetStencilSRVBindlessResourceDescriptorIndex(binding.texture) :
                        binding.mip == UINT32_MAX ? registry.GetTextureSRVBindlessResourceDescriptorIndex(binding.texture) :
                                                   registry.GetTextureSRVBindlessResourceDescriptorIndex(binding.texture, binding.mip);
                }
                else
                {
                    index = write ? registry.GetBufferUAVBindlessResourceDescriptorIndex(binding.buffer) :
                                    registry.GetBufferSRVBindlessResourceDescriptorIndex(binding.buffer);
                }
                if (index < 0) { return Log::Error("Unavailable descriptor in " + buffer->name); }
                parameters.words[binding.byteOffset / sizeof(uint32)] = static_cast<uint32>(index);
            }
            bufferUploadJobs.push_back({buffer, parameters.words.data(), buffer->GetDesc().size, 0});
        }
        return true;
    }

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
        // The most recent writer is the version visible at this point in submission order.
        // Load and in-place operations consume the old version before publishing a new one.
        std::unordered_map<RenderGraphNode*, RenderGraphPass*> version;
        for (auto* texture : textures)
        {
            texture->live = texture->IsImported() || texture->IsExported();
            if (texture->IsImported()) { version.emplace(texture, nullptr); }
        }
        for (auto* buffer : buffers)
        {
            buffer->live = buffer->IsImported() || buffer->IsExported();
            if (buffer->IsImported() || buffer->parameters) { version.emplace(buffer, nullptr); }
        }
        for (const auto& upload : bufferUploadJobs) { version.emplace(upload.buffer, nullptr); }

        std::vector<std::vector<RenderGraphPass*>> producers(passes.size());
        for (size_t i = 0; i < passes.size(); ++i)
        {
            auto* pass = passes[i];
            pass->live = EnumClassHasFlags(pass->flags, RenderGraphPassFlags::NeverGetCulled);
            for (auto* input : pass->inputs)
            {
                const auto prior = version.find(input);
                if (prior == version.end())
                { return valid = Log::Error("Read before write in " + pass->name + ": " + input->name); }
                if (prior->second) { producers[i].push_back(prior->second); }
            }
            for (auto* output : pass->outputs)
            {
                auto* resource = static_cast<RenderGraphResource*>(output);
                if (resource->IsImported()) { pass->live = true; }
                version[output] = pass;
            }
            for (const auto& target : pass->renderTargetBindings)
            {
                if (target.texture && target.storeOperation != RenderBackendRenderPassStoreOperation::Store)
                { version.erase(textures[target.texture.GetIndex()]); }
            }
            const auto& ds = pass->depthStencilBinding;
            if (ds.texture && ds.depthStoreOperation != RenderBackendRenderPassStoreOperation::Store &&
                ds.stencilStoreOperation != RenderBackendRenderPassStoreOperation::Store)
            { version.erase(textures[ds.texture.GetIndex()]); }
        }
        for (const auto& [node, writer] : version)
        {
            if (writer && static_cast<RenderGraphResource*>(node)->IsExported()) { writer->live = true; }
        }

        culledPassCount = 0;
        for (size_t i = passes.size(); i-- > 0;)
        {
            auto* pass = passes[i];
            if (!pass->live) { ++culledPassCount; continue; }
            for (auto* dependency : producers[i]) { dependency->live = true; }
            for (auto* input : pass->inputs) { input->live = true; }
            for (auto* output : pass->outputs) { output->live = true; }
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

        passes.clear();
        textures.clear();
        buffers.clear();
        importedTextures.clear();
        importedBuffers.clear();
        exportedTextures.clear();
        exportedBuffers.clear();
        bufferUploadJobs.clear();
        culledPassCount = 0;
        uploadBytes = 0;
        blackboard.Clear();
        valid = arena && resourcePool && resourcePool->IsValid();
    }

    bool RenderGraph::Execute(RenderBackendCommandList& commandList)
    {
        

        if (!valid || !commandList.IsValid()) { return false; }

        if (!Compile()) { return false; }

        for (RenderGraphTexture* texture : textures)
        {
            if (!texture->IsCulled() && !texture->IsImported() && !texture->HasInternalTexture())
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
            if (!buffer->IsCulled() && !buffer->IsImported() && !buffer->HasInternalBuffer())
            {
                RenderGraphPersistentBuffer* newBuffer = resourcePool->AllocateBuffer(buffer->GetDesc(), buffer->GetName());
                if (!newBuffer) { valid = false; return false; }
                renderBackend->SetObjectName(newBuffer->GetHandle(), newBuffer->GetName());
                buffer->SetInternalBuffer(newBuffer, newBuffer->state);
                buffer->finalState = EnumClassHasFlags(newBuffer->GetDesc().flags, RenderBackendBufferCreateFlags::Readback)
                    ? RenderBackendResourceState::CopyDst : RenderBackendResourceState::ShaderResource;
            }
        }

        if (!ResolveParameterBuffers() || !ExecuteBufferUploadJobs(commandList)) { valid = false; return false; }

        for (RenderGraphPass* pass : passes)
        {
            if (pass->IsCulled()) { continue; }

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
            if (!texture->IsCulled() && texture->intermediateState != texture->finalState)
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
            if (!buffer->IsCulled() && buffer->intermediateState != buffer->finalState)
            {
                RenderBackendBarrier barrier(buffer->GetRenderBackendBufferHandle(),
                    RenderBackendBufferSubresourceRange::Whole, buffer->intermediateState, buffer->finalState);
                commandList.Barriers(&barrier, 1);
                buffer->intermediateState = buffer->finalState;
            }
        }

        if (!commandList.IsValid()) { valid = false; return false; }
        for (RenderGraphTexture* texture : textures) { if (texture->live) { texture->internalTexture->state = texture->intermediateState; } }
        for (RenderGraphBuffer* buffer : buffers) { if (buffer->live) { buffer->internalBuffer->state = buffer->intermediateState; } }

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
