#include "mikupch.h"
#include "Direct3D12RenderBackendPrivate.h"

namespace MIKU
{
    namespace
    {
        using AccelerationStructure = D3D12RayTracingAccelerationStructure;
        using BuildFlags = RenderBackendRayTracingAccelerationStructureBuildFlags;
        using Allocation = Microsoft::WRL::ComPtr<D3D12MA::Allocation>;

        Allocation AllocateBuffer(D3D12Device& device, uint64 size, RenderBackendBufferCreateFlags flags, const char* name)
        {
            D3D12MA::ALLOCATION_DESC allocationDesc = {};
            allocationDesc.HeapType = GetD3D12HeapType(flags);
            auto desc = CD3DX12_RESOURCE_DESC1::Buffer(size, GetD3D12ResourceFlags(flags));
            Allocation allocation;
            HRESULT hr = device.allocator->CreateResource3(&allocationDesc, &desc, D3D12_BARRIER_LAYOUT_UNDEFINED,
                nullptr, 0, nullptr, &allocation, __uuidof(ID3D12Resource), nullptr);
            if (FAILED(hr))
            {
                MIKU_CORE_ERROR("Cannot allocate DXR buffer of {} bytes (HRESULT {:#x})", size, uint32(hr));
                return {};
            }
            if (name) { allocation->GetResource()->SetName(UTF8ToUTF16(name).c_str()); }
            return allocation;
        }

        D3D12Buffer* FindBuffer(D3D12Device& device, RenderBackendBufferHandle handle)
        {
            uint32 index;
            if (!device.TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &index) || index >= device.buffers.size()) { return nullptr; }
            return device.buffers[index];
        }

        D3D12_GPU_VIRTUAL_ADDRESS GeometryAddress(D3D12Device& device, RenderBackendBufferHandle handle,
            uint64 offset, uint32 count, uint32 stride, uint32 elementBytes, uint32 alignment)
        {
            auto* buffer = FindBuffer(device, handle);
            if (!buffer || !count || stride < elementBytes || offset % alignment || stride % alignment ||
                offset >= buffer->size || uint64(count - 1) * stride + elementBytes > buffer->size - offset ||
                EnumClassHasFlags(buffer->flags, RenderBackendBufferCreateFlags::Readback)) { return 0; }
            return buffer->gpuAddress + offset;
        }

        bool GeometryInputs(D3D12Device& device, const AccelerationStructure& blas, std::vector<D3D12_RAYTRACING_GEOMETRY_DESC>& output)
        {
            uint64 primitiveCount = 0;
            for (auto& input : blas.geometries)
            {
                D3D12_RAYTRACING_GEOMETRY_DESC geometry = {};
                geometry.Flags = input.opaque ? D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE : D3D12_RAYTRACING_GEOMETRY_FLAG_NONE;
                if (auto* triangles = std::get_if<RenderBackendRayTracingTriangles>(&input.geometry))
                {
                    geometry.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
                    auto& mesh = geometry.Triangles;
                    mesh.VertexCount = triangles->vertexCount;
                    mesh.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
                    mesh.VertexBuffer.StrideInBytes = triangles->vertexStride;
                    mesh.VertexBuffer.StartAddress = GeometryAddress(device, triangles->vertexBuffer, triangles->vertexOffset,
                        triangles->vertexCount, triangles->vertexStride, 12, 4);
                    if (!mesh.VertexBuffer.StartAddress) { return false; }
                    if (triangles->indexBuffer)
                    {
                        const bool shortIndex = triangles->indexType == RenderBackendIndexType::UINT16;
                        if (!shortIndex && triangles->indexType != RenderBackendIndexType::UINT32) { return false; }
                        const uint32 stride = shortIndex ? 2 : 4;
                        mesh.IndexFormat = shortIndex ? DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT;
                        mesh.IndexCount = triangles->indexCount;
                        mesh.IndexBuffer = GeometryAddress(device, triangles->indexBuffer, triangles->indexOffset, mesh.IndexCount, stride, stride, stride);
                        if (!mesh.IndexBuffer) { return false; }
                    }
                    else if (triangles->indexCount || triangles->indexOffset) { return false; }
                    uint32 count = mesh.IndexCount ? mesh.IndexCount : mesh.VertexCount;
                    if (count % 3) { return false; }
                    primitiveCount += count / 3;
                }
                else
                {
                    auto& boxes = std::get<RenderBackendRayTracingAabbs>(input.geometry);
                    geometry.Type = D3D12_RAYTRACING_GEOMETRY_TYPE_PROCEDURAL_PRIMITIVE_AABBS;
                    geometry.AABBs.AABBCount = boxes.count;
                    geometry.AABBs.AABBs.StrideInBytes = boxes.stride;
                    geometry.AABBs.AABBs.StartAddress = GeometryAddress(device, boxes.buffer, boxes.offset, boxes.count,
                        boxes.stride, sizeof(D3D12_RAYTRACING_AABB), D3D12_RAYTRACING_AABB_BYTE_ALIGNMENT);
                    if (!geometry.AABBs.AABBs.StartAddress) { return false; }
                    primitiveCount += boxes.count;
                }
                if (primitiveCount > D3D12_RAYTRACING_MAX_PRIMITIVES_PER_BOTTOM_LEVEL_ACCELERATION_STRUCTURE) { return false; }
                output.push_back(geometry);
            }
            return !output.empty();
        }

        bool IsBuilt(const D3D12CommandList& list, AccelerationStructure* structure)
        {
            return structure->built || list.pendingBuilds.count(structure) != 0;
        }

        bool ValidInstance(D3D12Device& device, const RenderBackendRayTracingInstanceDesc& instance, const D3D12CommandList* list = nullptr)
        {
            auto* blas = device.GetRayTracingAccelerationStructure(instance.bottomLevel);
            return blas && !blas->IsTopLevel() && instance.instanceId < (1u << 24) && instance.hitGroupOffset < (1u << 24) &&
                (!list || IsBuilt(*list, blas));
        }

        D3D12_GPU_VIRTUAL_ADDRESS UploadInstances(D3D12Device& device, D3D12CommandList& list,
            const RenderBackendRayTracingInstanceDesc* instances, uint32 count)
        {
            for (uint32 i = 0; i < count; ++i)
            {
                if (!ValidInstance(device, instances[i], &list)) { return 0; }
            }
            auto upload = AllocateBuffer(device, sizeof(D3D12_RAYTRACING_INSTANCE_DESC) * count,
                RenderBackendBufferCreateFlags::Upload, "TLAS Instances");
            if (!upload) { return 0; }
            auto* resource = upload->GetResource();
            const D3D12_RANGE noRead = {};
            void* mapped = nullptr;
            if (FAILED(resource->Map(0, &noRead, &mapped))) { return 0; }
            for (uint32 i = 0; i < count; ++i)
            {
                const auto& instance = instances[i];
                D3D12_RAYTRACING_INSTANCE_DESC native = {};
                memcpy(native.Transform, instance.transform, sizeof(native.Transform));
                native.InstanceID = instance.instanceId;
                native.InstanceMask = instance.mask;
                native.InstanceContributionToHitGroupIndex = instance.hitGroupOffset;
                if (instance.disableTriangleCulling) { native.Flags |= D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE; }
                if (instance.frontCounterClockwise) { native.Flags |= D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_FRONT_COUNTERCLOCKWISE; }
                native.AccelerationStructure = device.GetRayTracingAccelerationStructure(instance.bottomLevel)->Address();
                static_cast<D3D12_RAYTRACING_INSTANCE_DESC*>(mapped)[i] = native;
            }
            resource->Unmap(0, nullptr);
            list.transientBuffers.emplace_back(std::move(upload));
            return resource->GetGPUVirtualAddress();
        }

        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS BuildInputs(const AccelerationStructure& structure,
            const std::vector<D3D12_RAYTRACING_GEOMETRY_DESC>& geometries)
        {
            D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS inputs = {};
            inputs.Flags = structure.buildFlags;
            inputs.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
            if (structure.IsTopLevel())
            {
                inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
                inputs.NumDescs = uint32(structure.instances.size());
            }
            else
            {
                inputs.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
                inputs.NumDescs = uint32(geometries.size());
                inputs.pGeometryDescs = geometries.data();
            }
            return inputs;
        }

        bool AllocateStructure(D3D12Device& device, AccelerationStructure& structure, BuildFlags flags, const char* name)
        {
            constexpr auto allowed = uint32(BuildFlags::AllowUpdate) | uint32(BuildFlags::AllowCompaction) |
                uint32(BuildFlags::PreferFastTrace) | uint32(BuildFlags::PreferFastBuild) | uint32(BuildFlags::MinimizeMemory);
            if ((uint32(flags) & ~allowed) ||
                (EnumClassHasFlags(flags, BuildFlags::PreferFastTrace) && EnumClassHasFlags(flags, BuildFlags::PreferFastBuild))) { return false; }
            if (EnumClassHasFlags(flags, BuildFlags::AllowUpdate)) { structure.buildFlags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_ALLOW_UPDATE; }
            if (EnumClassHasFlags(flags, BuildFlags::AllowCompaction)) { structure.buildFlags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_ALLOW_COMPACTION; }
            if (EnumClassHasFlags(flags, BuildFlags::PreferFastTrace)) { structure.buildFlags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_TRACE; }
            if (EnumClassHasFlags(flags, BuildFlags::PreferFastBuild)) { structure.buildFlags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_BUILD; }
            if (EnumClassHasFlags(flags, BuildFlags::MinimizeMemory)) { structure.buildFlags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_MINIMIZE_MEMORY; }
            std::vector<D3D12_RAYTRACING_GEOMETRY_DESC> geometries;
            if (!structure.IsTopLevel() && !GeometryInputs(device, structure, geometries)) { return false; }

            auto inputs = BuildInputs(structure, geometries);
            D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO sizes = {};
            device.GetDXRDevice()->GetRaytracingAccelerationStructurePrebuildInfo(&inputs, &sizes);
            if (!sizes.ResultDataMaxSizeInBytes) { return false; }
            using BufferFlags = RenderBackendBufferCreateFlags;
            structure.result = AllocateBuffer(device, sizes.ResultDataMaxSizeInBytes,
                BufferFlags::RayTracingAccelerationStructure | BufferFlags::UnorderedAccess, name);
            if (!structure.result) { return false; }
            uint64 scratchSize = (std::max)(sizes.ScratchDataSizeInBytes, sizes.UpdateScratchDataSizeInBytes);
            if (scratchSize)
            {
                structure.scratch = AllocateBuffer(device, scratchSize, BufferFlags::UnorderedAccess, "Acceleration Structure Scratch");
                if (!structure.scratch) { return false; }
            }
            return true;
        }

        // A refit may change positions, bounds and transforms. The index topology must stay fixed.
        bool CompatibleForUpdate(const AccelerationStructure& src, const AccelerationStructure& dst)
        {
            if (!(src.buildFlags & D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_ALLOW_UPDATE) ||
                src.buildFlags != dst.buildFlags || src.instances.size() != dst.instances.size() ||
                src.geometries.size() != dst.geometries.size()) { return false; }
            for (size_t i = 0; i < src.geometries.size(); ++i)
            {
                auto& a = src.geometries[i];
                auto& b = dst.geometries[i];
                if (a.opaque != b.opaque || a.geometry.index() != b.geometry.index()) { return false; }
                if (auto* mesh = std::get_if<RenderBackendRayTracingTriangles>(&a.geometry))
                {
                    auto& other = std::get<RenderBackendRayTracingTriangles>(b.geometry);
                    if (mesh->vertexCount != other.vertexCount || mesh->indexBuffer != other.indexBuffer ||
                        mesh->indexCount != other.indexCount || mesh->indexType != other.indexType ||
                        mesh->indexOffset != other.indexOffset) { return false; }
                }
                else if (std::get<RenderBackendRayTracingAabbs>(a.geometry).count !=
                         std::get<RenderBackendRayTracingAabbs>(b.geometry).count) { return false; }
            }
            return true;
        }

        void BufferBarrier(D3D12CommandList& list, ID3D12Resource* buffer, D3D12_BARRIER_SYNC before, D3D12_BARRIER_SYNC after,
            D3D12_BARRIER_ACCESS accessBefore, D3D12_BARRIER_ACCESS accessAfter)
        {
            CD3DX12_BUFFER_BARRIER barrier(before, after, accessBefore, accessAfter, buffer);
            CD3DX12_BARRIER_GROUP group(1, &barrier);
            list.GetID3D12GraphicsCommandList7()->Barrier(1, &group);
        }
    }

    RenderBackendRayTracingTier D3D12RenderBackend::GetRayTracingTier() const
    {
        return numDevices ? devices[0]->rayTracingTier : RenderBackendRayTracingTier::Unsupported;
    }

    RenderBackendRayTracingAccelerationStructureHandle D3D12RenderBackend::CreateRayTracingBottomLevelAccelerationStructure(
        const RenderBackendRayTracingBottomLevelAccelerationStructureDesc* desc, const char* name)
    {
        if (GetRayTracingTier() == RenderBackendRayTracingTier::Unsupported || !desc || desc->geometries.empty() ||
            desc->geometries.size() > D3D12_RAYTRACING_MAX_GEOMETRIES_PER_BOTTOM_LEVEL_ACCELERATION_STRUCTURE) { return {}; }
        auto& device = *devices[0];
        AccelerationStructure structure;
        structure.geometries = desc->geometries;
        if (!AllocateStructure(device, structure, desc->flags, name)) { return {}; }

        auto handle = handleManager.Allocate<RenderBackendRayTracingAccelerationStructureHandle>();
        device.accelerationStructures.emplace(handle.GetIndex(), std::move(structure));
        return handle;
    }

    RenderBackendRayTracingAccelerationStructureHandle D3D12RenderBackend::CreateRayTracingTopLevelAccelerationStructure(
        const RenderBackendRayTracingTopLevelAccelerationStructureDesc* desc, const char* name)
    {
        if (GetRayTracingTier() == RenderBackendRayTracingTier::Unsupported || !desc || desc->instances.empty() ||
            desc->instances.size() > D3D12_RAYTRACING_MAX_INSTANCES_PER_TOP_LEVEL_ACCELERATION_STRUCTURE) { return {}; }
        auto& device = *devices[0];
        for (const auto& instance : desc->instances) { if (!ValidInstance(device, instance)) { return {}; } }

        AccelerationStructure structure;
        structure.instances = desc->instances;
        if (!AllocateStructure(device, structure, desc->flags, name)) { return {}; }
        structure.bindlessIndex = device.AllocateResourceDescriptorIndex();
        if (structure.bindlessIndex < 0) { return {}; }

        D3D12_SHADER_RESOURCE_VIEW_DESC srv = {};
        srv.ViewDimension = D3D12_SRV_DIMENSION_RAYTRACING_ACCELERATION_STRUCTURE;
        srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srv.RaytracingAccelerationStructure.Location = structure.Address();
        CD3DX12_CPU_DESCRIPTOR_HANDLE slot(device.resourceDescriptorHeap->cpuDescriptorHandle, structure.bindlessIndex,
            device.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV));
        device.device->CreateShaderResourceView(nullptr, &srv, slot);
        auto handle = handleManager.Allocate<RenderBackendRayTracingAccelerationStructureHandle>();
        device.accelerationStructures.emplace(handle.GetIndex(), std::move(structure));
        return handle;
    }

    int32 D3D12RenderBackend::GetAccelerationStructureSRVBindlessResourceDescriptorIndex(RenderBackendRayTracingAccelerationStructureHandle handle)
    {
        auto* structure = numDevices ? devices[0]->GetRayTracingAccelerationStructure(handle) : nullptr;
        return structure ? structure->bindlessIndex : -1;
    }

    void D3D12RenderBackend::DestroyRayTracingAccelerationStructure(RenderBackendRayTracingAccelerationStructureHandle handle)
    {
        auto* structure = numDevices ? devices[0]->GetRayTracingAccelerationStructure(handle) : nullptr;
        if (!structure || !devices[0]->WaitIdle()) { return; }
        if (structure->bindlessIndex >= 0) { devices[0]->freeResourceDescriptorIndices.push_back(structure->bindlessIndex); }
        devices[0]->accelerationStructures.erase(handle.GetIndex());
        handleManager.Free(handle);
    }

    bool D3D12RenderBackendCommandListContext::BuildAccelerationStructure(RenderBackendRayTracingAccelerationStructureHandle destination,
        RenderBackendRayTracingAccelerationStructureHandle source, bool topLevel,
        const RenderBackendRayTracingInstanceDesc* instances, uint32 instanceCount)
    {
        auto* dst = device->GetRayTracingAccelerationStructure(destination);
        if (insideRenderPass || !dst || dst->IsTopLevel() != topLevel) { return false; }
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC build = {};
        std::vector<D3D12_RAYTRACING_GEOMETRY_DESC> geometries;
        if (!topLevel && !GeometryInputs(*device, *dst, geometries)) { return false; }
        build.Inputs = BuildInputs(*dst, geometries);
        if (topLevel)
        {
            if (instances && instanceCount != build.Inputs.NumDescs) { return false; }
            build.Inputs.InstanceDescs = UploadInstances(*device, *commandList,
                instances ? instances : dst->instances.data(), build.Inputs.NumDescs);
            if (!build.Inputs.InstanceDescs) { return false; }
        }
        if (source)
        {
            auto* src = device->GetRayTracingAccelerationStructure(source);
            if (!src || !IsBuilt(*commandList, src) || !CompatibleForUpdate(*src, *dst)) { return false; }
            build.SourceAccelerationStructureData = src->Address();
            build.Inputs.Flags |= D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PERFORM_UPDATE;
        }
        build.DestAccelerationStructureData = dst->Address();
        if (dst->scratch) { build.ScratchAccelerationStructureData = dst->scratch->GetResource()->GetGPUVirtualAddress(); }

        constexpr auto buildSync = D3D12_BARRIER_SYNC_BUILD_RAYTRACING_ACCELERATION_STRUCTURE;
        constexpr auto read = D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_READ;
        constexpr auto write = D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_WRITE;
        auto* result = dst->result->GetResource();
        if (IsBuilt(*commandList, dst))
        {
            BufferBarrier(*commandList, result, D3D12_BARRIER_SYNC_ALL, buildSync, read, write);
            if (dst->scratch)
            {
                BufferBarrier(*commandList, dst->scratch->GetResource(), buildSync, buildSync,
                    D3D12_BARRIER_ACCESS_UNORDERED_ACCESS, D3D12_BARRIER_ACCESS_UNORDERED_ACCESS);
            }
        }
        commandList->GetID3D12GraphicsCommandList4()->BuildRaytracingAccelerationStructure(&build, 0, nullptr);
        BufferBarrier(*commandList, result, buildSync, D3D12_BARRIER_SYNC_ALL, write, read);
        if (!dst->built) { commandList->pendingBuilds.insert(dst); }
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandBuildRayTracingBottomLevelAccelerationStructure& command)
    {
        return BuildAccelerationStructure(command.dstBLAS, command.srcBLAS, false);
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandBuildRayTracingTopLevelAccelerationStructure& command)
    {
        return BuildAccelerationStructure(command.dstTLAS, command.srcTLAS, true, command.instances, command.instanceCount);
    }

    D3D12Buffer* D3D12RenderBackendCommandListContext::PrepareForDispatchRays(RenderBackendRayTracingPipelineStateHandle pipeline,
        RenderBackendBufferHandle table, const RenderBackendPushConstantValues& constants)
    {
        auto* state = device->GetRayTracingPipelineStateObject(pipeline);
        auto* buffer = FindBuffer(*device, table);
        if (insideRenderPass || !state || !buffer || buffer->shaderBindingTable.pipelineId != state->id) { return nullptr; }
        auto* list = commandList->GetID3D12GraphicsCommandList4();
        list->SetPipelineState1(state->stateObject.Get());
        list->SetComputeRoot32BitConstants(0, RenderBackendPushConstantsBytes / 4, constants.data, 0);
        activeGraphicsPipeline = nullptr;
        activeComputePipeline = nullptr;
        return buffer;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDispatchRays& command)
    {
        if (!command.width || !command.height || !command.depth ||
            uint64(command.width) * command.height > D3D12_RAYTRACING_MAX_RAY_GENERATION_SHADER_THREADS / command.depth) { return false; }
        auto* table = PrepareForDispatchRays(command.pipelineStateObject, command.shaderBindingTable, command.pushConstantValues);
        if (!table) { return false; }
        auto desc = table->shaderBindingTable.dispatch;
        desc.Width = command.width;
        desc.Height = command.height;
        desc.Depth = command.depth;
        commandList->GetID3D12GraphicsCommandList4()->DispatchRays(&desc);
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDispatchRaysIndirect& command)
    {
        auto* args = FindBuffer(*device, command.argumentBuffer);
        constexpr uint64 size = sizeof(RenderBackendDispatchRaysIndirectArguments);
        if (!device->dispatchRaysIndirectCommandSignature || !args || command.argumentOffset % 4 ||
            !EnumClassHasFlags(args->flags, RenderBackendBufferCreateFlags::IndirectArguments) ||
            command.argumentOffset > args->size || args->size - command.argumentOffset < size) { return false; }
        auto* table = PrepareForDispatchRays(command.pipelineStateObject, command.shaderBindingTable, command.pushConstantValues);
        if (!table) { return false; }

        // DXR consumes a complete dispatch descriptor. Keep backend addresses out of the portable GPU argument buffer.
        auto nativeArgs = AllocateBuffer(*device, sizeof(D3D12_DISPATCH_RAYS_DESC), RenderBackendBufferCreateFlags::IndirectArguments, "DXR Dispatch");
        if (!nativeArgs) { return false; }
        auto* dest = nativeArgs->GetResource();
        auto* list = commandList->GetID3D12GraphicsCommandList4();
        constexpr auto indirect = D3D12_BARRIER_SYNC_EXECUTE_INDIRECT;
        constexpr auto copy = D3D12_BARRIER_SYNC_COPY;
        constexpr auto read = D3D12_BARRIER_ACCESS_INDIRECT_ARGUMENT;
        constexpr auto prefix = offsetof(D3D12_DISPATCH_RAYS_DESC, Width);
        BufferBarrier(*commandList, args->resource.Get(), indirect, copy, read, D3D12_BARRIER_ACCESS_COPY_SOURCE);
        list->CopyBufferRegion(dest, 0, table->resource.Get(), 0, prefix);
        list->CopyBufferRegion(dest, prefix, args->resource.Get(), command.argumentOffset, size);
        BufferBarrier(*commandList, args->resource.Get(), copy, indirect, D3D12_BARRIER_ACCESS_COPY_SOURCE, read);
        BufferBarrier(*commandList, dest, copy, indirect, D3D12_BARRIER_ACCESS_COPY_DEST, read);
        list->ExecuteIndirect(device->dispatchRaysIndirectCommandSignature.Get(), 1, dest, 0, nullptr, 0);
        commandList->transientBuffers.emplace_back(std::move(nativeArgs));
        return true;
    }
}
