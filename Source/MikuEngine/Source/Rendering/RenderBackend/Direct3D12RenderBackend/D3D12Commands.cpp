#include "mikupch.h"
#include "Direct3D12RenderBackendPrivate.h"
#include "D3D12GraphicsInterop.h"
#include <system_error>
#include <pix.h>

namespace MIKU
{
	static uint32 GetDepthStencilViewIndex(RenderBackendDepthStencilAccessType accessType)
	{
		switch (accessType)
		{
		case RenderBackendDepthStencilAccessType::DepthNoAccess_StencilNoAccess:
		case RenderBackendDepthStencilAccessType::DepthNoAccess_StencilWrite:
		case RenderBackendDepthStencilAccessType::DepthWrite_StencilNoAccess:
		case RenderBackendDepthStencilAccessType::DepthWrite_StencilWrite:
			return 0u;
		case RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess:
		case RenderBackendDepthStencilAccessType::DepthReadOnly_StencilWrite:
			return 1u;
		case RenderBackendDepthStencilAccessType::DepthNoAccess_StencilReadOnly:
		case RenderBackendDepthStencilAccessType::DepthWrite_StencilReadOnly:
			return 2u;
		case RenderBackendDepthStencilAccessType::DepthReadOnly_StencilReadOnly:
			return 3u;
		default:
			assert(false && "Unknown D3D12DepthStencilAccessType");
			return ~0u;
		}

	}

#define COMPILE_RENDER_COMMAND(command,RenderBackendCommandStruct)\
    case RenderBackendCommandStruct::Type:\
        if (!CompileRenderBackendCommand(*reinterpret_cast<const RenderBackendCommandStruct*>(command)))    \
        {                                                                                                   \
            return false;                                                                                   \
        }                                                                                                   \
        break


    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommands(const RenderBackendCommandContainer& container)
    {
        for (uint32 i = 0; i < container.numCommands; i++)
        {
            switch (container.types[i])
            {
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandCopyBuffer);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandCopyTexture);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandUpdateBuffer);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandUpdateTexture);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandClearBufferUAV);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandClearTextureUAV);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBarriers);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBeginTimingQuery);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandEndTimingQuery);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandResolveTimingQueryResults);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDispatch);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDispatchIndirect);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandSetViewport);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandSetScissor);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandSetStencilReference);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBeginRenderPass);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandEndRenderPass);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDraw);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDrawIndirect);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDispatchMesh);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDispatchMeshIndirect);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBeginDebugLabel);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandEndDebugLabel);
                //COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBuildRayTracingBottomLevelAccelerationStructure);
                //COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBuildRayTracingTopLevelAccelerationStructure);
                //COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDispatchRays);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDispatchSuperSampling);
            default:std::abort(); break;
            }

        }

        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommandsAsynchronous(const RenderBackendCommandContainer& container)
    {
        for (uint32 i = 0; i < container.numCommands; i++)
        {
            switch (container.types[i])
            {
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandClearBufferUAV);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandClearTextureUAV);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBarriers);
                //COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBeginTimingQuery);
                //COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandEndTimingQuery);
                //COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandResolveTimingQueryResults);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDispatch);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandDispatchIndirect);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBeginDebugLabel);
                COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandEndDebugLabel);
                //COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBuildRayTracingBottomLevelAccelerationStructure);
                //COMPILE_RENDER_COMMAND(container.commands[i], RenderBackendCommandBuildRayTracingTopLevelAccelerationStructure);
            default: std::abort(); break;
            }
        }
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandCopyBuffer& command)
    {
        D3D12Buffer* srcBuffer = device->GetBuffer(command.srcBuffer);
        D3D12Buffer* dstBuffer = device->GetBuffer(command.dstBuffer);
        commandList->GetID3D12GraphicsCommandList6()->CopyBufferRegion(dstBuffer->GetID3D12Resource(), command.dstOffset, srcBuffer->GetID3D12Resource(), command.srcOffset, command.bytes);
        return true;

    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandCopyTexture& command)
    {
        D3D12Texture* srcTexture = device->GetTexture(command.srcTexture);
        D3D12Texture* dstTexture = device->GetTexture(command.dstTexture);


        /*
        constexpr UINT D3D12CalcSubresource(
        UINT MipSlice, 哪一层mipmap
        UINT ArraySlice, 数组中的哪一个纹理
        UINT PlaneSlice, 哪个数据平面:比如deepstencil就有两个数据平面
        UINT MipLevels, mipmap层数
        UINT ArraySize 数组大小
        ) noexcept
        */
        D3D12_TEXTURE_COPY_LOCATION dstLocation =
        {
            dstTexture->GetID3D12Resource(),
            D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,//索引方式用子资源定位
            D3D12CalcSubresource(
                command.dstSubresourceLayers.mipLevel,
                command.dstSubresourceLayers.firstLayer,
                0,
                1,
                command.dstSubresourceLayers.arrayLayers)
        };


        D3D12_TEXTURE_COPY_LOCATION srcLocation =
        {
            srcTexture->GetID3D12Resource(),
            D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX,
            D3D12CalcSubresource(
                command.srcSubresourceLayers.mipLevel,
                command.srcSubresourceLayers.firstLayer,
                0,
                1,
                command.srcSubresourceLayers.arrayLayers)
        };

        D3D12_BOX srcBox =
        {
            (UINT)command.srcOffset.x,
            (UINT)command.srcOffset.y,
            (UINT)command.srcOffset.z,
            (UINT)command.srcOffset.x + command.extent.width,
            (UINT)command.srcOffset.y + command.extent.height,
            (UINT)command.srcOffset.z + command.extent.depth
        };

        commandList->GetID3D12GraphicsCommandList6()->CopyTextureRegion(&dstLocation, command.dstOffset.x, command.dstOffset.y, command.dstOffset.z, &srcLocation, &srcBox);

        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandUpdateBuffer& command)
    {
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandUpdateTexture& command)
    {
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandClearBufferUAV& command)
    {
        D3D12Buffer* buffer = device->GetBuffer(command.buffer);

        const UINT clearValue[4] =
        {
            command.data,
            command.data,
            command.data,
            command.data
        };

        D3D12_GPU_DESCRIPTOR_HANDLE viewGPUHandle = device->resourceDescriptorHeap->gpuDescriptorHandle;
        viewGPUHandle.ptr += buffer->bindlessResourceDescriptorIndexUAV * device->device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

        D3D12_CPU_DESCRIPTOR_HANDLE viewCPUHandle = buffer->descriptor;

        commandList->GetID3D12GraphicsCommandList()->ClearUnorderedAccessViewUint(viewGPUHandle, viewCPUHandle, buffer->GetID3D12Resource(), clearValue, 0, nullptr);

        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandClearTextureUAV& command)
    {
        D3D12Texture* texture = device->GetTexture(command.uav.texture);

        const UINT clearValue[4] =
        {
            command.clearValue.colorValue.uint32[0],
            command.clearValue.colorValue.uint32[1],
            command.clearValue.colorValue.uint32[2],
            command.clearValue.colorValue.uint32[3]
        };

        if (!command.clearValue.test)
        {
            D3D12UnorderedAccessView* uav = texture->GetUnorderedAccessView(command.uav.mipLevel);
            D3D12_GPU_DESCRIPTOR_HANDLE viewGPUHandle = device->resourceDescriptorHeap->gpuDescriptorHandle;
            viewGPUHandle.ptr += uav->bindlessIndex * device->device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
            D3D12_CPU_DESCRIPTOR_HANDLE viewCPUHandle = uav->descriptor;

            commandList->GetID3D12GraphicsCommandList()->ClearUnorderedAccessViewUint(viewGPUHandle, viewCPUHandle, texture->GetID3D12Resource(), clearValue, 0, nullptr);

        }
        else
        {
            const FLOAT clearRGBA[4] =
            {
                command.clearValue.colorValue.float32[0],
                command.clearValue.colorValue.float32[1],
                command.clearValue.colorValue.float32[2],
                command.clearValue.colorValue.float32[3]
            };

            D3D12RenderTargetView* rtv = texture->GetRenderTargetView(0);
            D3D12_CPU_DESCRIPTOR_HANDLE viewCPUHandle = rtv->descriptor;
            D3D12_RECT rect =
            {
                0,
                0,
                LONG(texture->width),
                LONG(texture->height)
            };
            commandList->GetID3D12GraphicsCommandList()->ClearRenderTargetView(viewCPUHandle, clearRGBA, 1, &rect);
        }
        return true;

    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandBarriers& command)
    {

        std::vector<D3D12_GLOBAL_BARRIER> globalBarriers;
        std::vector<D3D12_TEXTURE_BARRIER> textureBarriers;
        std::vector<D3D12_BUFFER_BARRIER> bufferBarriers;

        for (uint32 i = 0; i < command.barrierCount; i++)
        {
            const RenderBackendBarrier& barrier = command.barriers[i];

            switch (barrier.type)
            {
            case RenderBackendBarrier::Type::Global:
            {

            }break;
            case RenderBackendBarrier::Type::Texture:
            {
                D3D12Texture* texture = device->GetTexture(barrier.texture);
                D3D12_BARRIER_SUBRESOURCE_RANGE subresourceRange = {};
                subresourceRange.IndexOrFirstMipLevel = barrier.textureRange.firstLevel;
                subresourceRange.NumMipLevels = (barrier.textureRange.mipLevels == RenderBackendTextureSubresourceRange::RemainingMipLevels) ? (texture->mipLevels - barrier.textureRange.firstLevel) : barrier.textureRange.mipLevels;
                subresourceRange.FirstArraySlice = barrier.textureRange.firstLayer;
                subresourceRange.NumArraySlices = (barrier.textureRange.arrayLayers == RenderBackendTextureSubresourceRange::RemainingArrayLayers) ? (texture->arraySize - barrier.textureRange.firstLayer) : barrier.textureRange.arrayLayers;
                subresourceRange.FirstPlane = 0;
                subresourceRange.NumPlanes = 1; // @todo

                D3D12_BARRIER_SYNC syncBefore = D3D12_BARRIER_SYNC_ALL; //屏障之前需要等待完成的 GPU 工作阶段
                D3D12_BARRIER_SYNC syncAfter = D3D12_BARRIER_SYNC_ALL; //屏障之后需要阻塞直到屏障完成的 GPU 工作阶段
                D3D12_BARRIER_ACCESS accessBefore = D3D12_BARRIER_ACCESS_COMMON;
                D3D12_BARRIER_ACCESS accessAfter = D3D12_BARRIER_ACCESS_COMMON;
                D3D12_BARRIER_LAYOUT layoutBefore = D3D12_BARRIER_LAYOUT_UNDEFINED;
                D3D12_BARRIER_LAYOUT layoutAfter = D3D12_BARRIER_LAYOUT_UNDEFINED;
                D3D12_TEXTURE_BARRIER_FLAGS flags = D3D12_TEXTURE_BARRIER_FLAG_NONE;

                ConvertToD3D12TextureBarrier(
                    barrier.stateBefore,
                    barrier.stateAfter,
                    syncBefore,
                    syncAfter,
                    accessBefore,
                    accessAfter,
                    layoutBefore,
                    layoutAfter,
                    flags
                );

                D3D12_TEXTURE_BARRIER& textureBarrier = textureBarriers.emplace_back();
                textureBarrier.SyncBefore = syncBefore;
                textureBarrier.SyncAfter = syncAfter;
                textureBarrier.AccessBefore = accessBefore;
                textureBarrier.AccessAfter = accessAfter;
                textureBarrier.LayoutBefore = layoutBefore;
                textureBarrier.LayoutAfter = layoutAfter;
                textureBarrier.pResource = texture->GetID3D12Resource();
                textureBarrier.Subresources = subresourceRange;
                textureBarrier.Flags = flags;
            }break;
            case RenderBackendBarrier::Type::Buffer:
            {
                D3D12Buffer* buffer = device->GetBuffer(barrier.buffer);

                D3D12_BARRIER_SYNC syncBefore = D3D12_BARRIER_SYNC_ALL;
                D3D12_BARRIER_SYNC syncAfter = D3D12_BARRIER_SYNC_ALL;
                D3D12_BARRIER_ACCESS accessBefore = D3D12_BARRIER_ACCESS_COMMON;
                D3D12_BARRIER_ACCESS accessAfter = D3D12_BARRIER_ACCESS_COMMON;

                ConvertToD3D12BufferBarrier(
                    barrier.stateBefore,
                    barrier.stateAfter,
                    syncBefore,
                    syncAfter,
                    accessBefore,
                    accessAfter);
                D3D12_BUFFER_BARRIER& bufferBarrier = bufferBarriers.emplace_back();
                bufferBarrier.SyncBefore = syncBefore;
                bufferBarrier.SyncAfter = syncAfter;
                bufferBarrier.AccessBefore = accessBefore;
                bufferBarrier.AccessAfter = accessAfter;
                bufferBarrier.pResource = buffer->GetID3D12Resource();
                bufferBarrier.Offset = barrier.bufferRange.offset;
                bufferBarrier.Size = barrier.bufferRange.size;

            }break;
            default: std::abort(); break;

            }
        }

        std::vector<D3D12_BARRIER_GROUP> barrierGroups;
        if (!globalBarriers.empty())
        {
            D3D12_BARRIER_GROUP& group = barrierGroups.emplace_back();
            group.Type = D3D12_BARRIER_TYPE_GLOBAL;
            group.NumBarriers = (UINT32)globalBarriers.size();
            group.pGlobalBarriers = globalBarriers.data();
        }
        if (!textureBarriers.empty())
        {
            D3D12_BARRIER_GROUP& group = barrierGroups.emplace_back();
            group.Type = D3D12_BARRIER_TYPE_TEXTURE;
            group.NumBarriers = (UINT32)textureBarriers.size();
            group.pTextureBarriers = textureBarriers.data();
        }
        if (!bufferBarriers.empty())
        {
            D3D12_BARRIER_GROUP& group = barrierGroups.emplace_back();
            group.Type = D3D12_BARRIER_TYPE_BUFFER;
            group.NumBarriers = (UINT32)bufferBarriers.size();
            group.pBufferBarriers = bufferBarriers.data();
        }

        if (!barrierGroups.empty())
        {
            commandList->GetID3D12GraphicsCommandList7()->Barrier((UINT)barrierGroups.size(), barrierGroups.data());
        }

        return true;

    }


    //通过两次EndQuery来记录时间,做差值来测GPU时间
    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandBeginTimingQuery& command)
    {
        D3D12TimingQueryHeap* const timingQueryHeap = device->GetTimingQueryHeap(command.timingQueryHeap);

        uint32 queryIndex = command.region * 2 + 0;//偶数槽位
        assert(queryIndex < timingQueryHeap->maxQueryCount);

        commandList->GetID3D12GraphicsCommandList6()->EndQuery(timingQueryHeap->GetID3D12QueryHeap(), D3D12_QUERY_TYPE_TIMESTAMP, queryIndex);

        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandEndTimingQuery& command)
    {
        D3D12TimingQueryHeap* const timingQueryHeap = device->GetTimingQueryHeap(command.timingQueryHeap);

        uint32 queryIndex = command.region * 2 + 1;//奇数槽位
        assert(queryIndex < timingQueryHeap->maxQueryCount);

        commandList->GetID3D12GraphicsCommandList6()->EndQuery(timingQueryHeap->GetID3D12QueryHeap(), D3D12_QUERY_TYPE_TIMESTAMP, queryIndex);

        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandResolveTimingQueryResults& command)
    {
        //todo
        // OPTICK_EVENT();
        D3D12TimingQueryHeap* const timingQueryHeap = device->GetTimingQueryHeap(command.timingQueryHeap);
        //复制查询结果到缓冲区
        D3D12Buffer* const buffer = device->GetBuffer(command.buffer);

        //一个region代表两个查询时间戳,起始查询时间戳和结束查询时间戳,region是引擎上层的概念
        //底层dx12需要的是时间戳
        //regionStart代表起始时间戳的索引
        //regionCount代表查询时间戳的个数
        //这里乘*2是将时间戳转成region
        uint32 queryStart = 2 * command.regionStart;
        uint32 queryCount = 2 * command.regionCount;

        commandList->GetID3D12GraphicsCommandList6()->ResolveQueryData(
            timingQueryHeap->GetID3D12QueryHeap(),
            D3D12_QUERY_TYPE_TIMESTAMP,
            queryStart,
            queryCount,
            buffer->GetID3D12Resource(),
            command.offset
        );
        return true;
    }

    bool D3D12RenderBackendCommandListContext::PrepareForDispatch(RenderBackendShaderHandle computerShader, const RenderBackendPushConstantValues& pushConstantValues)
    {
        D3D12Shader* d3d12Shader = device->GetShader(computerShader);
        D3D12ComputePipelineState* pipelineState = device->FindOrCreateComputePipelineState(d3d12Shader);
        if (!pipelineState) { return false; }
        if (pipelineState->GetID3D12PipelineState() != activeComputePipeline)
        {
            ID3D12RootSignature* rootSignature = device->GetID3D12RootSignature();

            commandList->GetID3D12GraphicsCommandList6()->SetPipelineState(pipelineState->GetID3D12PipelineState());

            activeComputePipeline = pipelineState->GetID3D12PipelineState();
        }

        if (RenderBackendPushConstantsBytes > 0)
        {
            const void* pushConstantData = &pushConstantValues.data;
            commandList->GetID3D12GraphicsCommandList6()->SetComputeRoot32BitConstants(
                0,//根签名的第几个参数
                RenderBackendPushConstantsBytes / 4,//写入几个32位值
                pushConstantData,//传入的数据
                0
            );

        }
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDispatch& command)
    {
        //todo
        //OPTICK_EVENT();
        if (!PrepareForDispatch(command.computeShader, command.pushConstantValues))
        {
            return false;
        }
        commandList->GetID3D12GraphicsCommandList6()->Dispatch(command.threadGroupCountX, command.threadGroupCountY, command.threadGroupCountZ);
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDispatchIndirect& command)
    {
        //OPTICK_EVENT();
        if (!PrepareForDispatch(command.computeShader, command.pushConstantValues))
        {
            return false;
        }
        commandList->GetID3D12GraphicsCommandList6()->ExecuteIndirect(
            device->GetDispatchIndirectCommandSignature(),//命令签名,用于描述pArgumentBuffer中各个参数的具体含义
            1,//最大命令数
            device->GetBuffer(command.argumentBuffer)->GetID3D12Resource(),//参数pArgumentBuffer,上一个cs写入的数据到pArgumentBuffer
            command.argumentBufferOffset,//参数pArgumentBuffer偏移
            nullptr,//计数buffer，动态控制实际执行的命令数，如果不填，执行参数2指定的命令数
            0//和参数5配合使用，参数5为nullptr时，该参数无效
        );
        return true;
    }

    //bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandBuildRayTracingBottomLevelAccelerationStructure& command)

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandSetViewport& command)
    {
        D3D12_VIEWPORT viewports[RenderBackendMaxViewportCount];
        for (uint32 i = 0; i < command.viewportCount; i++)
        {
            viewports[i] =
            {
                command.viewports[i].x,
                command.viewports[i].y,
                command.viewports[i].width,
                command.viewports[i].height,
                command.viewports[i].minDepth,
                command.viewports[i].maxDepth
            };

        }

        commandList->GetID3D12GraphicsCommandList6()->RSSetViewports(command.viewportCount, viewports);
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandSetScissor& command)
    {
        D3D12_RECT scissors[RenderBackendMaxViewportCount];
        for (uint32 i = 0; i < command.scissorCount; i++)
        {
            scissors[i] =
            {
                command.scissors[i].left,
                command.scissors[i].top,
                command.scissors[i].left + (int32)command.scissors[i].width,
                command.scissors[i].top + (int32)command.scissors[i].height
            };
        }

        commandList->GetID3D12GraphicsCommandList6()->RSSetScissorRects(command.scissorCount, scissors);
        return true;
    }


    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandSetStencilReference& command)
    {
        commandList->GetID3D12GraphicsCommandList6()->OMSetStencilRef(command.stencilReference);
        return true;
    }


    //D3D12_RENDER_BACKEND_USE_RENDER_PASS告诉DX12接下来的一组Draw 调用都画到哪些RenderTarget 上，开始前怎样处理旧数据，结束后如何保存结果
    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandBeginRenderPass& command)
    {
#if D3D12_RENDER_BACKEND_USE_RENDER_PASS

        // TODO: optimize this, to avoid recreate PSOs.
        memset(&activeRenderPass, 0, sizeof(activeRenderPass));

        activeRenderPass.numRenderTargets = 0;
        activeRenderPass.hasDepthStencil = false;

        UINT numRenderTargets = 0;
        bool hasDepthStencil = false;

        D3D12_RENDER_PASS_RENDER_TARGET_DESC renderTargetDescs[RenderBackendMaxRenderTargetCount] = {};
        D3D12_RENDER_PASS_DEPTH_STENCIL_DESC depthStencilDesc = {};

        for (uint32 index = 0; index < RenderBackendMaxRenderTargetCount; index++)
        {
            const RenderBackendRenderTargetBinding& renderTarget = command.renderPassInfo.renderTargets[index];

            // TODO: remove this
            if (!renderTarget.texture)
            {
                continue;
            }

            D3D12Texture* texture = device->GetTexture(renderTarget.texture);

            D3D12_RENDER_PASS_RENDER_TARGET_DESC& renderTargetDesc = renderTargetDescs[numRenderTargets];
            renderTargetDesc.cpuDescriptor = texture->GetRenderTargetView(renderTarget.mipLevel)->descriptor;
            renderTargetDesc.BeginningAccess.Type = ConvertToD3D12RenderPassBeginningAccessType(renderTarget.loadOperation);
            renderTargetDesc.BeginningAccess.Clear.ClearValue = texture->clearValue;
            renderTargetDesc.EndingAccess.Type = ConvertToD3D12RenderPassEndingAccessType(renderTarget.storeOperation);

            numRenderTargets++;
            activeRenderPass.numRenderTargets = numRenderTargets;
            activeRenderPass.renderTargetFormats[numRenderTargets - 1] = texture->format;
        }

        if (command.renderPassInfo.depthStencil.texture)
        {
            const RenderBackendDepthStencilBinding& depthStencil = command.renderPassInfo.depthStencil;

            D3D12Texture* texture = device->GetTexture(depthStencil.texture);

            depthStencilDesc.cpuDescriptor = texture->GetDepthStencilView(GetDepthStencilViewIndex(depthStencil.depthStencilAccessType))->descriptor;
            depthStencilDesc.DepthBeginningAccess.Type = ConvertToD3D12RenderPassBeginningAccessType(depthStencil.depthLoadOperation);
            depthStencilDesc.DepthBeginningAccess.Clear.ClearValue = texture->clearValue;
            depthStencilDesc.DepthEndingAccess.Type = ConvertToD3D12RenderPassEndingAccessType(depthStencil.depthStoreOperation);
            depthStencilDesc.StencilBeginningAccess.Type = ConvertToD3D12RenderPassBeginningAccessType(depthStencil.stencilLoadOperation);
            depthStencilDesc.StencilEndingAccess.Type = ConvertToD3D12RenderPassEndingAccessType(depthStencil.stencilStoreOperation);

            hasDepthStencil = true;
            activeRenderPass.hasDepthStencil = true;
            activeRenderPass.depthStencilViewFormat = texture->format;
        }

        D3D12_RENDER_PASS_FLAGS flags = D3D12_RENDER_PASS_FLAG_NONE;
        if (command.renderPassInfo.depthStencil.depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthReadOnly_StencilNoAccess ||
            command.renderPassInfo.depthStencil.depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthReadOnly_StencilWrite ||
            command.renderPassInfo.depthStencil.depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthReadOnly_StencilReadOnly)
        {
            flags |= D3D12_RENDER_PASS_FLAG_BIND_READ_ONLY_DEPTH;
        }
        if (command.renderPassInfo.depthStencil.depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthNoAccess_StencilReadOnly ||
            command.renderPassInfo.depthStencil.depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthWrite_StencilReadOnly ||
            command.renderPassInfo.depthStencil.depthStencilAccessType == RenderBackendDepthStencilAccessType::DepthReadOnly_StencilReadOnly)
        {
            flags |= D3D12_RENDER_PASS_FLAG_BIND_READ_ONLY_STENCIL;
        }

        commandList->GetID3D12GraphicsCommandList6()->BeginRenderPass(numRenderTargets, renderTargetDescs, hasDepthStencil ? &depthStencilDesc : nullptr, flags);
#else
        activeRenderPass.numRenderTargets = 0;
        activeRenderPass.hasDepthStencil = false;

        UINT numRenderTargets = 0;
        bool hasDepthStencil = false;

        D3D12_CPU_DESCRIPTOR_HANDLE renderTargetViews[D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
        D3D12_CPU_DESCRIPTOR_HANDLE depthStencilView = {};

        for (uint32 index = 0; index < RenderBackendMaxRenderTargetCount; index++)
        {
            const RenderBackendRenderTargetBinding& renderTarget = command.renderPassInfo.renderTargets[index];
            // TODO: remove this
            if (!renderTarget.texture)
            {
                continue;
            }

            D3D12Texture* texture = device->GetTexture(renderTarget.texture);

            renderTargetViews[index] = texture->GetRenderTargetView(renderTarget.mipLevel)->descriptor;

            numRenderTargets++;
            activeRenderPass.numRenderTargets = numRenderTargets;
            activeRenderPass.renderTargetFormats[numRenderTargets - 1] = texture->format;

            if (renderTarget.loadOp == RenderBackendRenderPassLoadOperation::Clear)
            {
                D3D12_RECT clearRect = {};
                clearRect.left = 0;
                clearRect.top = 0;
                clearRect.right = texture->width - 1;
                clearRect.bottom = texture->height - 1;

                commandList->GetID3D12GraphicsCommandList6()->ClearRenderTargetView(renderTargetViews[index], texture->clearValue.Color, 1, &clearRect);
            }
        }

        if (command.renderPassInfo.depthStencil.texture)
        {
            const RenderBackendDepthStencilBinding& depthStencil = command.renderPassInfo.depthStencil;

            D3D12Texture* texture = device->GetTexture(depthStencil.texture);

            depthStencilView = texture->GetDepthStencilView(GetDepthStencilViewIndex(depthStencil.depthStencilAccessType))->descriptor;

            hasDepthStencil = true;
            activeRenderPass.hasDepthStencil = true;
            activeRenderPass.depthStencilViewFormat = texture->format;

            D3D12_CLEAR_FLAGS clearFlags = D3D12_CLEAR_FLAGS(0);

            if (depthStencil.depthLoadOp == RenderBackendRenderPassLoadOperation::Clear)
            {
                clearFlags |= D3D12_CLEAR_FLAG_DEPTH;
            }

            if (depthStencil.stencilLoadOp == RenderBackendRenderPassLoadOperation::Clear)
            {
                clearFlags |= D3D12_CLEAR_FLAG_STENCIL;
            }

            if (clearFlags != 0)
            {
                D3D12_RECT clearRect = {};
                clearRect.left = 0;
                clearRect.top = 0;
                clearRect.right = texture->width - 1;
                clearRect.bottom = texture->height - 1;

                commandList->GetID3D12GraphicsCommandList6()->ClearDepthStencilView(depthStencilView, clearFlags, texture->clearValue.DepthStencil.Depth, texture->clearValue.DepthStencil.Stencil, 1, &clearRect);
            }
        }

        commandList->GetID3D12GraphicsCommandList6()->OMSetRenderTargets(numRenderTargets, renderTargetViews, FALSE, hasDepthStencil ? &depthStencilView : nullptr);
#endif

        insideRenderPass = true;
        return true;

    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandEndRenderPass& command)
    {
#if D3D12_RENDER_BACKEND_USE_RENDER_PASS
        commandList->GetID3D12GraphicsCommandList6()->EndRenderPass();
#endif
        insideRenderPass = false;
        return true;
    }

    bool D3D12RenderBackendCommandListContext::PrepareForDraw(RenderBackendShaderHandle vertexShader, RenderBackendShaderHandle pixelShader, const RenderBackendGraphicsPipelineStateDescription& pipelineStateDesc, RenderBackendPrimitiveTopology topology, RenderBackendBufferHandle indexBuffer, const RenderBackendPushConstantValues& pushConstantValues)
    {
        assert(insideRenderPass);
        D3D12GraphicsPipelineState* pipelineState = device->FindOrCreateGraphicsPipelineState(device->GetShader(vertexShader), device->GetShader(pixelShader), nullptr, nullptr, pipelineStateDesc, &activeRenderPass, topology);
        if (pipelineState->GetID3D12PipelineState() != activeGraphicsPipeline)
        {
            ID3D12RootSignature* rootSignature = device->rootSignature.Get();
            commandList->GetID3D12GraphicsCommandList6()->SetPipelineState(pipelineState->GetID3D12PipelineState());

            D3D_PRIMITIVE_TOPOLOGY primitiveTopology = ConvertToD3D12PrimitiveTopology(topology);
            commandList->GetID3D12GraphicsCommandList6()->IASetPrimitiveTopology(primitiveTopology);

            activeGraphicsPipeline = pipelineState->GetID3D12PipelineState();
        }

        if (indexBuffer)
        {
            const D3D12Buffer* buffer = device->GetBuffer(indexBuffer);
            D3D12_INDEX_BUFFER_VIEW indexBufferView =
            {
                buffer->gpuAddress,
                (UINT)buffer->size,
                DXGI_FORMAT_R32_UINT
            };
            commandList->GetID3D12GraphicsCommandList6()->IASetIndexBuffer(&indexBufferView);
        }

        if (RenderBackendPushConstantsBytes > 0)
        {
            const void* pushConstantsData = &pushConstantValues.data;
            commandList->GetID3D12GraphicsCommandList6()->SetGraphicsRoot32BitConstants(
                0,
                RenderBackendPushConstantsBytes / 4,
                pushConstantsData,
                0
            );
        }

        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDraw& command)
    {
        //todo
        //OPTICK_EVENT();

        if (!PrepareForDraw(command.vertexShader, command.pixelShader, command.pipelineState, command.topology, command.indexBuffer, command.pushConstantValues))
        {
            return false;
        }
        if (!command.indexBuffer)
        {
            commandList->GetID3D12GraphicsCommandList6()->DrawInstanced(
                command.draw.vertexCount,
                command.draw.instanceCount,
                command.draw.firstVertex,
                command.draw.firstInstance
            );
        }
        else
        {
            commandList->GetID3D12GraphicsCommandList6()->DrawIndexedInstanced(
                command.drawIndexed.indexCount,
                command.drawIndexed.instanceCount,
                command.drawIndexed.firstIndex,
                command.drawIndexed.vertexOffset,
                command.drawIndexed.firstInstance
            );
        }
        ++drawCalls;
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDrawIndirect& command)
    {
        if (!PrepareForDraw(command.vertexShader, command.pixelShader, command.pipelineState, command.topology, command.indexBuffer, command.pushConstantValues))
        {
            return false;
        }

        if (!command.indexBuffer)
        {
            commandList->GetID3D12GraphicsCommandList6()->ExecuteIndirect(
                device->GetDrawIndirectCommandSignature(),
                command.drawCount,
                device->GetBuffer(command.argumentBuffer)->GetID3D12Resource(),
                command.argumentBufferOffset,
                nullptr,//执行此命令的数量，与command.drawCount比较取最小值
                0//在CountBuffer中的偏移量
            );
        }
        else
        {
            commandList->GetID3D12GraphicsCommandList6()->ExecuteIndirect(
                device->GetDrawIndexedIndirectCommandSignature(),
                command.drawCount,
                device->GetBuffer(command.argumentBuffer)->GetID3D12Resource(),
                command.argumentBufferOffset,
                nullptr,
                0
            );

        }
        drawCalls += command.drawCount;
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDispatchMesh& command)
    {
        // if (!PrepareForMeshShading(command.amplificationShader, command.meshShader, command.pixelShader, command.pipelineStateObject, command.topology, command.pushConstantValues))
        // {
        //     return false;
        // }
        // commandList->GetID3D12GraphicsCommandList6()->DispatchMesh(
        //     command.threadGroupCountX,
        //     command.threadGroupCountY,
        //     command.threadGroupCountZ);
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDispatchMeshIndirect& command)
    {
        // if (!PrepareForMeshShading(command.amplificationShader, command.meshShader, command.pixelShader, command.pipelineStateObject, command.topology, command.pushConstantValues))
        // {
        //     return false;
        // }
        // commandList->GetID3D12GraphicsCommandList6()->ExecuteIndirect(
        //     device->GetDispatchMeshIndirectCommandSignature(),
        //     command.numDraws,
        //     device->GetBuffer(command.argumentBuffer)->GetID3D12Resource(),
        //     command.argumentBufferOffset,
        //     nullptr,
        //     0);
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandBeginDebugLabel& command)
    {
        PIXBeginEvent(commandList->GetID3D12GraphicsCommandList6(),0xFF000000,UTF8ToUTF16(command.labelName).c_str());
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandEndDebugLabel& command)
    {
        PIXEndEvent(commandList->GetID3D12GraphicsCommandList6());
        return true;
    }

    bool D3D12RenderBackendCommandListContext::CompileRenderBackendCommand(const RenderBackendCommandDispatchSuperSampling& command)
    {
        // todo
        // OPTICK_EVENT();
        D3D12Texture* outputTexture = device->GetTexture(command.output);
        D3D12Texture* colorTexture = device->GetTexture(command.color);
        D3D12Texture* depthTexture = device->GetTexture(command.depth);
        D3D12Texture* motionVectorTexture = device->GetTexture(command.motionVectors);
        D3D12Texture* exposureTexture = device->GetTexture(command.exposure);

        auto GetRenderBackendTextureResourceD3D12 = [](D3D12Texture* texture, D3D12_RESOURCE_STATES state)
        {
                RenderBackendTextureResource textureResource = {};
                textureResource.texture = texture->resource.Get();
                textureResource.info = nullptr;
                textureResource.memory = nullptr;
                textureResource.view = nullptr;
                textureResource.width = texture->width;
                textureResource.height = texture->height;
                textureResource.mipLevels = texture->mipLevels;
                textureResource.arrayLayers = texture->arraySize;
                textureResource.format = texture->format;
                textureResource.state = state;
                textureResource.flags = 0;
                textureResource.usage = 0;
                return textureResource;

        };

        RenderBackendTextureResource output = GetRenderBackendTextureResourceD3D12(outputTexture, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
        RenderBackendTextureResource color = GetRenderBackendTextureResourceD3D12(colorTexture, D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);
        RenderBackendTextureResource depth = GetRenderBackendTextureResourceD3D12(depthTexture, D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);
        RenderBackendTextureResource motionVectors = GetRenderBackendTextureResourceD3D12(motionVectorTexture, D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);
        RenderBackendTextureResource exposure = GetRenderBackendTextureResourceD3D12(exposureTexture, D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE);

        bool succeed = command.callback(static_cast<void*>(commandList->commandList.Get()), command.context, output, color, depth, motionVectors, exposure);

        // TODO: restore pipeline stateObject
        ID3D12DescriptorHeap* descriptorHeaps[] =
        {
            device->resourceDescriptorHeap->GetID3D12DescriptorHeap(),
            device->samplerDescriptorHeap->GetID3D12DescriptorHeap()
        };

        commandList->GetID3D12GraphicsCommandList()->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);


        commandList->GetID3D12GraphicsCommandList6()->SetGraphicsRootSignature(device->GetID3D12RootSignature());
        commandList->GetID3D12GraphicsCommandList6()->SetComputeRootSignature(device->GetID3D12RootSignature());
       /* if (device->backend->enableHardwareRayTracing)
        {
            commandList->GetID3D12GraphicsCommandList4()->SetComputeRootSignature(device->GetID3D12RootSignature());
        }*/

        return true;
    }

    static D3D12SubmissionWorkload BeginGraphicsCommands(D3D12Device& device)
    {
        D3D12SubmissionWorkload work;
        work.allocator.reset(device.AllocateCommandAllocator(D3D12CommandQueueType::Direct));
        work.commandList.reset(device.AllocateCommandList(work.allocator.get()));
        return work;
    }

    static uint64 SubmitGraphicsCommands(D3D12Device& device, D3D12SubmissionWorkload work, uint64 drawCalls)
    {
        const HRESULT result = work.commandList->GetID3D12GraphicsCommandList()->Close();
        if (FAILED(result)) { MIKU_CORE_ERROR("Cannot close D3D12 command list (HRESULT {:#x})", uint32(result)); return 0; }

        // Register ownership before Execute so a failed queue signal cannot recycle live objects.
        ID3D12CommandList* nativeList = work.commandList->GetID3D12CommandList();
        D3D12CommandQueue* queue = device.GetCommandQueue(D3D12CommandQueueType::Direct);
        device.workloads.push_back(std::move(work));
        queue->GetID3D12CommandQueue()->ExecuteCommandLists(1, &nativeList);
        device.submittedDrawCalls += drawCalls;
        return device.SignalGraphicsCompletion();
    }

    bool D3D12RenderBackend::SubmitCommandLists(RenderBackendCommandList** commandLists, uint32 numCommandLists, RenderBackendSwapChainHandle)
    {
        //todo
        //OPTICK_EVENT();

        if (!numCommandLists) { return true; }
        if (!numDevices || !commandLists) { return Log::Error("Invalid D3D12 command submission"); }
        for (uint32 i = 0; i < numCommandLists; ++i)
        {
            if (!commandLists[i] || !commandLists[i]->IsValid()) { return Log::Error("Cannot submit an invalid command list"); }
        }
        D3D12Device* device = devices[0];
        D3D12CommandQueueType queueType = D3D12CommandQueueType::Direct;

        D3D12SubmissionWorkload work = BeginGraphicsCommands(*device);
        if (!work.commandList) { return false; }
        D3D12CommandList* commandList = work.commandList.get();

        ID3D12GraphicsCommandList6* graphicsCommandList6 = commandList->GetID3D12GraphicsCommandList6();

        ID3D12DescriptorHeap* descriptorHeaps[] =
        {
            device->resourceDescriptorHeap->GetID3D12DescriptorHeap(),
            device->samplerDescriptorHeap->GetID3D12DescriptorHeap(),
        };

        graphicsCommandList6->SetDescriptorHeaps(_countof(descriptorHeaps), descriptorHeaps);

        commandList->GetID3D12GraphicsCommandList6()->SetGraphicsRootSignature(device->GetID3D12RootSignature());
        commandList->GetID3D12GraphicsCommandList6()->SetComputeRootSignature(device->GetID3D12RootSignature());
        /* if (device->backend->enableHardwareRayTracing)
         {
             commandList->GetID3D12GraphicsCommandList4()->SetComputeRootSignature(device->GetID3D12RootSignature());
         }*/

        uint64 drawsInSubmission = 0;
        for (uint32 i = 0; i < numCommandLists; i++)
        {
            D3D12RenderBackendCommandListContext context(device, queueType, commandList);
            if (!context.CompileRenderBackendCommands(*commandLists[i]->GetCommandContainer()))
            { return Log::Error("Cannot record D3D12 command list"); }
            drawsInSubmission += context.drawCalls;
        }

        return SubmitGraphicsCommands(*device, std::move(work), drawsInSubmission) != 0;
    }

    uint64 D3D12Device::SignalGraphicsCompletion()
    {
        const uint64 completion = GetCommandQueue(D3D12CommandQueueType::Direct)->SignalFence();
        if (!completion) { return 0; }
        // A later successful signal on this queue also covers submissions whose own signal failed.
        for (std::deque<D3D12SubmissionWorkload>::reverse_iterator it = workloads.rbegin();
             it != workloads.rend() && it->completionFenceValue == UINT64_MAX; ++it)
        {
            it->completionFenceValue = completion;
        }
        return completion;
    }

    uint64 D3D12CommandQueue::SignalFence()
    {
        // The render thread orders submissions and signals on this queue.
        if (lastSignaledValue == UINT64_MAX - 1) { MIKU_CORE_ERROR("D3D12 queue fence exhausted"); return 0; }
        const uint64 value = lastSignaledValue + 1;
        const HRESULT result = queue->Signal(fence.Get(), value);
        if (FAILED(result)) { MIKU_CORE_ERROR("Cannot signal D3D12 fence (HRESULT {:#x})", uint32(result)); return 0; }
        lastSignaledValue = value;
        return value;
    }

    uint64 D3D12CommandQueue::GetCompletedFenceValue() const
    {
        const uint64 value = fence->GetCompletedValue();
        if (value == UINT64_MAX) { MIKU_CORE_ERROR("D3D12 device removed while checking queue fence"); }
        return value;
    }

    bool D3D12CommandQueue::WaitForFenceValue(uint64 value) const
    {
        const uint64 completed = GetCompletedFenceValue();
        if (completed == UINT64_MAX || !value) { return false; }
        if (completed >= value) { return true; }
        const HRESULT result = fence->SetEventOnCompletion(value, nullptr);
        if (FAILED(result)) { MIKU_CORE_ERROR("Cannot wait for D3D12 fence (HRESULT {:#x})", uint32(result)); return false; }
        const uint64 afterWait = GetCompletedFenceValue();
        return (afterWait != UINT64_MAX && afterWait >= value) || Log::Error("D3D12 fence wait did not complete");
    }

    void D3D12Device::Tick()
    {
        if (workloads.empty()) { return; }
        const uint64 completed = GetCommandQueue(D3D12CommandQueueType::Direct)->GetCompletedFenceValue();
        if (completed == UINT64_MAX) { return; }
        while (!workloads.empty() && workloads.front().completionFenceValue <= completed)
        {
            D3D12SubmissionWorkload finished = std::move(workloads.front());
            workloads.pop_front();
            ReleaseCommandList(finished.commandList.get());
            finished.commandList.release();
            ReleaseCommandAllocator(finished.allocator.get());
            finished.allocator.release();
        }
    }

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
        uint32 index = 0;
        if (!texture || !device->TryGetRenderBackendHandleRepresentation(texture.GetIndex(), &index) ||
            index >= device->textures.size() || !device->textures[index])
        { MIKU_CORE_ERROR("Invalid D3D12 texture"); return {}; }
        const D3D12ShaderResourceView* view = device->textures[index]->shaderResourceView;
        if (!view || view->bindlessIndex < 0) { MIKU_CORE_ERROR("D3D12 texture has no shader resource view"); return {}; }
        return {device->resourceDescriptorHeap->gpuDescriptorHandle.ptr +
                UINT64(view->bindlessIndex) * device->resourceDescriptorAllocator.descriptorHandleIncrementSize};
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
        D3D12SubmissionWorkload work = BeginGraphicsCommands(*device);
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
        return SubmitGraphicsCommands(*device, std::move(work), drawCalls);
    }
}
