#include "mikupch.h"
#include "Direct3D12RenderBackendPrivate.h"

namespace MIKU
{
    namespace
    {
        using Pipeline = D3D12RayTracingPipelineStateObject;
        using GroupType = RenderBackendRayTracingShaderGroupType;
        using Stage = RenderBackendShaderStage;
        constexpr uint32 Unused = RenderBackendRayTracingShaderGroupDesc::ShaderUnused;

        bool AddLocalConstants(D3D12Device& device, Pipeline& pipeline, CD3DX12_STATE_OBJECT_DESC& state)
        {
            if (!pipeline.localConstantCount) { return true; }
            CD3DX12_ROOT_PARAMETER1 parameter;
            parameter.InitAsConstants(pipeline.localConstantCount, 0, 1);
            CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC signature;
            signature.Init_1_1(1, &parameter, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_LOCAL_ROOT_SIGNATURE);
            Microsoft::WRL::ComPtr<ID3DBlob> binary;
            if (FAILED(D3D12SerializeVersionedRootSignature(&signature, &binary, nullptr)) ||
                FAILED(device.device->CreateRootSignature(0, binary->GetBufferPointer(), binary->GetBufferSize(),
                    IID_PPV_ARGS(&pipeline.localRootSignature)))) { return false; }
            state.CreateSubobject<CD3DX12_LOCAL_ROOT_SIGNATURE_SUBOBJECT>()->SetRootSignature(pipeline.localRootSignature.Get());
            return true;
        }

        bool AddShaderGroups(D3D12Device& device, const RenderBackendRayTracingPipelineStateDesc& desc,
            CD3DX12_STATE_OBJECT_DESC& state, std::vector<std::wstring>& exports)
        {
            // Give each export a private name so separate libraries can both declare e.g. "ClosestHit".
            std::vector<std::wstring> names;
            std::vector<Stage> stages;
            for (auto handle : desc.shaders)
            {
                uint32 index;
                if (!device.TryGetRenderBackendHandleRepresentation(handle.GetIndex(), &index) ||
                    index >= device.shaders.size() || !device.shaders[index]) { return false; }
                auto& shader = *device.shaders[index];
                if (shader.stage < Stage::RayGen || shader.stage >= Stage::Count || shader.entryFunctionName.empty()) { return false; }
                auto* library = state.CreateSubobject<CD3DX12_DXIL_LIBRARY_SUBOBJECT>();
                library->SetDXILLibrary(&shader.bytecode);
                names.emplace_back(L"RayShader" + std::to_wstring(names.size()));
                library->DefineExport(names.back().c_str(), shader.entryFunctionName.c_str());
                stages.push_back(shader.stage);
            }

            auto matches = [&](uint32 index, Stage stage) { return index < stages.size() && stages[index] == stage; };
            bool hasRayGen = false;
            for (const auto& group : desc.shaderGroupDescs)
            {
                switch (group.type)
                {
                case GroupType::RayGen:
                    if (!matches(group.rayGenerationShader, Stage::RayGen)) { return false; }
                    exports.push_back(names[group.rayGenerationShader]);
                    hasRayGen = true;
                    break;
                case GroupType::Miss:
                    if (!matches(group.missShader, Stage::Miss)) { return false; }
                    exports.push_back(names[group.missShader]);
                    break;
                case GroupType::TrianglesHitGroup:
                case GroupType::ProceduralHitGroup:
                {
                    const bool procedural = group.type == GroupType::ProceduralHitGroup;
                    if ((group.closestHitShader != Unused && !matches(group.closestHitShader, Stage::ClosestHit)) ||
                        (group.anyHitShader != Unused && !matches(group.anyHitShader, Stage::AnyHit)) ||
                        (procedural ? !matches(group.intersectionShader, Stage::Intersection) : group.intersectionShader != Unused)) { return false; }
                    exports.emplace_back(L"HitGroup" + std::to_wstring(exports.size()));
                    auto* hit = state.CreateSubobject<CD3DX12_HIT_GROUP_SUBOBJECT>();
                    hit->SetHitGroupExport(exports.back().c_str());
                    hit->SetHitGroupType(procedural ? D3D12_HIT_GROUP_TYPE_PROCEDURAL_PRIMITIVE : D3D12_HIT_GROUP_TYPE_TRIANGLES);
                    if (group.closestHitShader != Unused) { hit->SetClosestHitShaderImport(names[group.closestHitShader].c_str()); }
                    if (group.anyHitShader != Unused) { hit->SetAnyHitShaderImport(names[group.anyHitShader].c_str()); }
                    if (procedural) { hit->SetIntersectionShaderImport(names[group.intersectionShader].c_str()); }
                    break;
                }
                default: return false;
                }
            }
            return hasRayGen;
        }

        constexpr uint64 AlignSize(uint64 bytes, uint64 alignment)
        {
            return (bytes + alignment - 1) & ~(alignment - 1);
        }
    }

    RenderBackendRayTracingPipelineStateHandle D3D12RenderBackend::CreateRayTracingPipelineState(
        const RenderBackendRayTracingPipelineStateDesc* desc, const char* name)
    {
        if (GetRayTracingTier() == RenderBackendRayTracingTier::Unsupported || !desc ||
            desc->maxRayRecursionDepth > D3D12_RAYTRACING_MAX_DECLARABLE_TRACE_RECURSION_DEPTH ||
            desc->maxAttributeBytes > D3D12_RAYTRACING_MAX_ATTRIBUTE_SIZE_IN_BYTES ||
            desc->localConstantCount > D3D12_MAX_ROOT_COST) { return {}; }

        D3D12Device& device = *devices[0];
        Pipeline pipeline;
        pipeline.localConstantCount = desc->localConstantCount;
        CD3DX12_STATE_OBJECT_DESC state(D3D12_STATE_OBJECT_TYPE_RAYTRACING_PIPELINE);
        std::vector<std::wstring> exports;
        if (!AddShaderGroups(device, *desc, state, exports) || !AddLocalConstants(device, pipeline, state)) { return {}; }
        state.CreateSubobject<CD3DX12_GLOBAL_ROOT_SIGNATURE_SUBOBJECT>()->SetRootSignature(device.GetID3D12RootSignature());
        state.CreateSubobject<CD3DX12_RAYTRACING_SHADER_CONFIG_SUBOBJECT>()->Config(desc->maxPayloadBytes, desc->maxAttributeBytes);
        state.CreateSubobject<CD3DX12_RAYTRACING_PIPELINE_CONFIG_SUBOBJECT>()->Config(desc->maxRayRecursionDepth);

        const D3D12_STATE_OBJECT_DESC& native = state;
        HRESULT hr = device.GetDXRDevice()->CreateStateObject(&native, IID_PPV_ARGS(&pipeline.stateObject));
        if (FAILED(hr))
        {
            MIKU_CORE_ERROR("Cannot create DXR pipeline (HRESULT {:#x})", uint32(hr));
            return {};
        }
        if (name) { pipeline.stateObject->SetName(UTF8ToUTF16(name).c_str()); }
        Microsoft::WRL::ComPtr<ID3D12StateObjectProperties> properties;
        if (FAILED(pipeline.stateObject.As(&properties))) { return {}; }
        for (size_t i = 0; i < exports.size(); ++i)
        {
            const void* identifier = properties->GetShaderIdentifier(exports[i].c_str());
            if (!identifier) { return {}; }
            Pipeline::ShaderGroup group = {};
            group.type = desc->shaderGroupDescs[i].type;
            memcpy(group.identifier, identifier, sizeof(group.identifier));
            pipeline.groups.push_back(group);
        }
        // Resource handle slots can be reused while an older table is still alive.
        pipeline.id = device.nextRayTracingPipelineId++;
        auto handle = handleManager.Allocate<RenderBackendRayTracingPipelineStateHandle>();
        device.rayTracingPipelineStateObjects.emplace(handle.GetIndex(), std::move(pipeline));
        return handle;
    }

    void D3D12RenderBackend::DestroyRayTracingPipelineState(RenderBackendRayTracingPipelineStateHandle handle)
    {
        if (!numDevices || !devices[0]->GetRayTracingPipelineStateObject(handle) || !devices[0]->WaitIdle()) { return; }
        devices[0]->rayTracingPipelineStateObjects.erase(handle.GetIndex());
        handleManager.Free(handle);
    }

    RenderBackendBufferHandle D3D12RenderBackend::CreateRayTracingShaderBindingTable(
        const RenderBackendRayTracingShaderBindingTableDesc* desc, const char* name)
    {
        if (!numDevices || !desc) { return {}; }
        auto& device = *devices[0];
        auto* pipeline = device.GetRayTracingPipelineStateObject(desc->rayTracingPipelineState);
        if (!pipeline) { return {}; }
        const uint64 stride = AlignSize(D3D12_SHADER_IDENTIFIER_SIZE_IN_BYTES + pipeline->localConstantCount * sizeof(uint32),
            D3D12_RAYTRACING_SHADER_RECORD_BYTE_ALIGNMENT);
        size_t rayGenCount = 0, missCount = 0, hitCount = 0;
        for (const auto& record : desc->records)
        {
            if (record.shaderGroupIndex >= pipeline->groups.size() || record.localConstants.size() > pipeline->localConstantCount) { return {}; }
            switch (pipeline->groups[record.shaderGroupIndex].type)
            {
            case GroupType::RayGen: ++rayGenCount; break;
            case GroupType::Miss: ++missCount; break;
            default: ++hitCount; break;
            }
        }
        if (rayGenCount != 1) { return {}; }

        // The prefix supplies invariant GPU addresses for ExecuteIndirect. Each table starts at a 64-byte boundary.
        constexpr uint64 alignment = D3D12_RAYTRACING_SHADER_TABLE_BYTE_ALIGNMENT;
        const uint64 rayGen = AlignSize(sizeof(D3D12_DISPATCH_RAYS_DESC), alignment);
        const uint64 miss = AlignSize(rayGen + stride, alignment);
        const uint64 hit = AlignSize(miss + stride * missCount, alignment);
        const uint64 bytes = hit + stride * hitCount;
        if (bytes > UINT32_MAX) { return {}; }
        auto bufferDesc = RenderBackendBufferDescription::CreateShaderBindingTable(bytes);
        auto table = CreateBuffer(&bufferDesc, nullptr, name ? name : "Shader Binding Table");
        if (!table) { return {}; }
        auto* buffer = device.GetBuffer(table);
        auto& sbt = buffer->shaderBindingTable;
        sbt.pipelineId = pipeline->id;
        sbt.dispatch.RayGenerationShaderRecord = { buffer->gpuAddress + rayGen, stride };
        if (missCount) { sbt.dispatch.MissShaderTable = { buffer->gpuAddress + miss, stride * missCount, stride }; }
        if (hitCount) { sbt.dispatch.HitGroupTable = { buffer->gpuAddress + hit, stride * hitCount, stride }; }

        auto* data = static_cast<uint8*>(buffer->mappedData);
        memset(data, 0, size_t(bytes));
        memcpy(data, &sbt.dispatch, sizeof(sbt.dispatch));
        uint64 nextMiss = miss, nextHit = hit;
        for (const auto& record : desc->records)
        {
            const auto& group = pipeline->groups[record.shaderGroupIndex];
            uint64 offset = rayGen;
            if (group.type == GroupType::Miss) { offset = nextMiss; nextMiss += stride; }
            else if (group.type != GroupType::RayGen) { offset = nextHit; nextHit += stride; }
            memcpy(data + offset, group.identifier, sizeof(group.identifier));
            if (!record.localConstants.empty())
            {
                memcpy(data + offset + sizeof(group.identifier), record.localConstants.data(), record.localConstants.size() * sizeof(uint32));
            }
        }
        return table;
    }
}
