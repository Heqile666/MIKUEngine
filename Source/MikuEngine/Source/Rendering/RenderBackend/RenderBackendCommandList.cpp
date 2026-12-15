#include "mikupch.h"
#include "RenderBackendCommandList.h"
#include "RenderBackendCommands.h"


namespace MIKU 
{
	void RenderBackendCommandList::CopyBuffer(
		RenderBackendBufferHandle srcBuffer,
		uint64 srcOffset,
		RenderBackendBufferHandle dstBuffer,
		uint64 dstOffset,
		uint64 bytes)
	{
		RenderBackendCommandCopyBuffer* command = AllocateCommand<RenderBackendCommandCopyBuffer>(RenderBackendCommandCopyBuffer::Type);
		if (!command) { return; }
		command->srcBuffer = srcBuffer;
		command->srcOffset = srcOffset;
		command->dstBuffer = dstBuffer;
		command->dstOffset = dstOffset;
		command->bytes = bytes;
	}

	void RenderBackendCommandList::CopyTexture2D(
		RenderBackendTextureHandle srcTexture,
		const Offset2D& srcOffset,
		uint32 srcMipLevel,
		RenderBackendTextureHandle dstTexture,
		const Offset2D& dstOffset,
		uint32 dstMipLevel,
		const Extent2D extent) 
	{
		RenderBackendCommandCopyTexture* command = AllocateCommand<RenderBackendCommandCopyTexture>(RenderBackendCommandCopyTexture::Type);
		if (!command) { return; }
		command->srcTexture = srcTexture;
		command->srcOffset = { srcOffset.x, srcOffset.y, 0 };
		command->srcSubresourceLayers = { srcMipLevel,0,1 };
		command->dstTexture = dstTexture;
		command->dstOffset = { dstOffset.x, dstOffset.y,0 };
		command->dstSubresourceLayers = { dstMipLevel,0,1 };
		command->extent = { extent.width,extent.height,1 };

	}

	void RenderBackendCommandList::ClearBufferUAV(
		RenderBackendBufferHandle buffer,
		uint32 data) 
	{
		RenderBackendCommandClearBufferUAV* command = AllocateCommand<RenderBackendCommandClearBufferUAV>(RenderBackendCommandClearBufferUAV::Type);
		if (!command) { return; }
		command->buffer = buffer;
		command->data = data;
	}

	void RenderBackendCommandList::ClearTextureUAV(
		const RenderBackendTextureUAVDesc& uav,
		const RenderBackendTextureClearValue& clearColor) 
	{
		RenderBackendCommandClearTextureUAV* command = AllocateCommand<RenderBackendCommandClearTextureUAV>(RenderBackendCommandClearTextureUAV::Type);
		if (!command) { return; }
		command->uav = uav;
		command->clearValue = clearColor;
	
	}

	void RenderBackendCommandList::Barriers(
		const RenderBackendBarrier* barriers,
		uint32 barrierCount
	)
	{
		RenderBackendCommandBarriers* command = AllocateCommand<RenderBackendCommandBarriers>(RenderBackendCommandBarriers::Type, sizeof(RenderBackendCommandBarriers) + barrierCount * sizeof(RenderBackendBarrier));
		if (!command) { return; }
		command->barrierCount = barrierCount;
		command->barriers = (RenderBackendBarrier*)(((uint8*)command) + sizeof(RenderBackendCommandBarriers));
		memcpy(command->barriers, barriers, barrierCount * sizeof(RenderBackendBarrier));
	}

	void RenderBackendCommandList::BeginTimingQuery(
		RenderBackendTimingQueryHeapHandle timingQueryHeap,
		uint32 region
	)
	{
		RenderBackendCommandBeginTimingQuery* command = AllocateCommand<RenderBackendCommandBeginTimingQuery>(RenderBackendCommandBeginTimingQuery::Type);
		if (!command) { return; }
		command->timingQueryHeap = timingQueryHeap;
		command->region = region;
	}

	void RenderBackendCommandList::EndTimingQuery(
		RenderBackendTimingQueryHeapHandle timingQueryHeap,
		uint32 region) 
	{
		RenderBackendCommandEndTimingQuery* command = AllocateCommand<RenderBackendCommandEndTimingQuery>(RenderBackendCommandEndTimingQuery::Type);
		if (!command) { return; }
		command->timingQueryHeap = timingQueryHeap;
		command->region = region;
	}

	void RenderBackendCommandList::ResolveTimingQueryResults(
		RenderBackendTimingQueryHeapHandle timingQueryHeap,
		uint32 regionStart,
		uint32 regionCount,
		RenderBackendBufferHandle buffer,
		uint64 offset
	)
	{
		RenderBackendCommandResolveTimingQueryResults* command = AllocateCommand<RenderBackendCommandResolveTimingQueryResults>(RenderBackendCommandResolveTimingQueryResults::Type);
		if (!command) { return; }
		command->timingQueryHeap = timingQueryHeap;
		command->regionStart = regionStart;
		command->regionCount = regionCount;
		command->buffer = buffer;
		command->offset = offset;
	}

	void RenderBackendCommandList::BeginDebugLabel(
		const char* name,
		const Vector4f& color)
	{
		RenderBackendCommandBeginDebugLabel* command = AllocateCommand<RenderBackendCommandBeginDebugLabel>(RenderBackendCommandBeginDebugLabel::Type);
		if (!command) { return; }
		memcpy(&command->labelName, name, std::min(std::strlen(name) + 1, 255ull));
		command->color[0] = color[0];
		command->color[1] = color[1];
		command->color[2] = color[2];
		command->color[3] = color[3];
	}

	void RenderBackendCommandList::EndDebugLabel()
	{
		RenderBackendCommandEndDebugLabel* command = AllocateCommand<RenderBackendCommandEndDebugLabel>(RenderBackendCommandEndDebugLabel::Type);
		if (!command) { return; }
	}

	void RenderBackendCommandList::SetComputePipelineState(RenderBackendShaderHandle computeShader)
	{

	}

	void RenderBackendCommandList::SetComputePipelineConstants(
		const RenderBackendPushConstantValues& pushConstantValues)
	{

	}

	void RenderBackendCommandList::Dispatch(
		uint32 threadGroupCountX,
		uint32 threadGroupCountY,
		uint32 threadGroupCountZ)
	{

	}

	void RenderBackendCommandList::Dispatch(
		RenderBackendShaderHandle computeShader,
		const RenderBackendPushConstantValues& pushConstantValues,
		uint32 threadGroupCountX,
		uint32 threadGroupCountY,
		uint32 threadGroupCountZ) 
	{
		RenderBackendCommandDispatch* command = AllocateCommand<RenderBackendCommandDispatch>(RenderBackendCommandDispatch::Type);
		if (!command) { return; }
		command->computeShader = computeShader;
		command->threadGroupCountX = threadGroupCountX;
		command->threadGroupCountY = threadGroupCountY;
		command->threadGroupCountZ = threadGroupCountZ;
		memcpy(&command->pushConstantValues, &pushConstantValues, sizeof(RenderBackendPushConstantValues));
	}

	void RenderBackendCommandList::DispatchIndirect(
		RenderBackendBufferHandle argumentBuffer,
		uint64 argumentBufferOffset)
	{

	}

	void RenderBackendCommandList::DispatchIndirect(
		RenderBackendShaderHandle computerShader,
		const RenderBackendPushConstantValues& pushConstantValues,
		RenderBackendBufferHandle argumentBuffer,
		uint64 argumentBufferOffset
	)
	{
		RenderBackendCommandDispatchIndirect* command = AllocateCommand<RenderBackendCommandDispatchIndirect>(RenderBackendCommandDispatchIndirect::Type);
		if (!command) { return; }
		command->computeShader = computerShader;
		command->argumentBuffer = argumentBuffer;
		command->argumentBufferOffset = argumentBufferOffset;
		memcpy(&command->pushConstantValues, &pushConstantValues, sizeof(RenderBackendPushConstantValues));

	}

	void RenderBackendCommandList::SetViewports(
		const RenderBackendViewport* viewports,
		uint32 viewportCount
	)
	{
		RenderBackendCommandSetViewport* command = AllocateCommand<RenderBackendCommandSetViewport>(RenderBackendCommandSetViewport::Type);
		if (!command) { return; }
		command->viewportCount = viewportCount;
		memcpy(command->viewports, viewports, viewportCount * sizeof(RenderBackendViewport));
	}


	void RenderBackendCommandList::SetScissors(
		const RenderBackendScissor* scissors,
		uint32 scissorCount)
	{
		RenderBackendCommandSetScissor* command = AllocateCommand<RenderBackendCommandSetScissor>(RenderBackendCommandSetScissor::Type);
		if (!command) { return; }
		command->scissorCount = scissorCount;
		memcpy(command->scissors, scissors, scissorCount * sizeof(RenderBackendScissor));
	}

	void RenderBackendCommandList::SetStencilReference(
		uint32 stencilReference
	)
	{
		RenderBackendCommandSetStencilReference* command = AllocateCommand<RenderBackendCommandSetStencilReference>(RenderBackendCommandSetStencilReference::Type);
		if (!command) { return; }
		command->stencilReference = stencilReference;
	}

	void RenderBackendCommandList::BeginRenderPass(
		const RenderBackendRenderPassInfo& renderPassInfo
	)
	{
		RenderBackendCommandBeginRenderPass* command = AllocateCommand<RenderBackendCommandBeginRenderPass>(RenderBackendCommandBeginRenderPass::Type);
		if (!command) { return; }
		memcpy(command, &renderPassInfo, sizeof(RenderBackendRenderPassInfo));
	}

	void RenderBackendCommandList::EndRenderPass() 
	{
		RenderBackendCommandEndRenderPass* command = AllocateCommand<RenderBackendCommandEndRenderPass>(RenderBackendCommandEndRenderPass::Type);
		if (!command) { return; }
	}
	
	void RenderBackendCommandList::Draw(
		RenderBackendShaderHandle vertexShader,
		RenderBackendShaderHandle pixelShader,
		const RenderBackendGraphicsPipelineStateDescription& graphicsPipelineState,
		const RenderBackendPushConstantValues& pushConstantValues,
		uint32 vertexCount,
		uint32 instanceCount,
		uint32 firstVertex,
		uint32 firstInstance,
		RenderBackendPrimitiveTopology topology

	)
	{
		RenderBackendCommandDraw* command = AllocateCommand<RenderBackendCommandDraw>(RenderBackendCommandDraw::Type);
		if (!command) { return; }
		command->vertexShader = vertexShader;
		command->pixelShader = pixelShader;
		command->pipelineState = graphicsPipelineState;
		command->draw.vertexCount = vertexCount;
		command->draw.instanceCount = instanceCount;
		command->draw.firstVertex = firstVertex;
		command->draw.firstInstance = firstInstance;
		command->topology = topology;
		command->indexBuffer = RenderBackendBufferHandle::Null;
		memcpy(&command->pushConstantValues, &pushConstantValues, sizeof(RenderBackendPushConstantValues));
	}

	void RenderBackendCommandList::DrawIndexed(
		RenderBackendShaderHandle vertexShader,
		RenderBackendShaderHandle pixelShader,
		const RenderBackendGraphicsPipelineStateDescription& graphicsPipelineState,
		const RenderBackendPushConstantValues& pushConstantValues,
		RenderBackendBufferHandle indexBuffer,
		uint32 indexCount,
		uint32 instanceCount,
		uint32 firstIndex,
		int32 vertexOffset,
		uint32 firstInstance,
		RenderBackendPrimitiveTopology topology
	)
	{
		RenderBackendCommandDraw* command = AllocateCommand<RenderBackendCommandDraw>(RenderBackendCommandDraw::Type);
		if (!command) { return; }
		command->vertexShader = vertexShader;
		command->pixelShader = pixelShader;
		command->pipelineState = graphicsPipelineState;
		command->indexBuffer = indexBuffer;
		command->drawIndexed.indexCount = indexCount;
		command->drawIndexed.instanceCount = instanceCount;
		command->drawIndexed.firstIndex = firstIndex;
		command->drawIndexed.vertexOffset = vertexOffset;
		command->drawIndexed.firstInstance = firstInstance;
		command->topology = topology;
		memcpy(&command->pushConstantValues, &pushConstantValues, sizeof(RenderBackendPushConstantValues));
	}

	void RenderBackendCommandList::DrawIndirect(
		RenderBackendShaderHandle vertexShader,
		RenderBackendShaderHandle pixelShader,
		const RenderBackendGraphicsPipelineStateDescription& graphicsPipelineState,
		const RenderBackendPushConstantValues& pushConstantValues,
		RenderBackendBufferHandle argumentBuffer,
		uint64 argumentBufferOffset,
		uint32 drawCount,
		RenderBackendPrimitiveTopology topology
	)
	{
		RenderBackendCommandDrawIndirect* command = AllocateCommand<RenderBackendCommandDrawIndirect>(RenderBackendCommandDrawIndirect::Type);
		if (!command) { return; }
		command->vertexShader = vertexShader;
		command->pixelShader = pixelShader;
		command->pipelineState = graphicsPipelineState;
		command->indexBuffer = RenderBackendBufferHandle::Null;
		command->argumentBuffer = argumentBuffer;
		command->argumentBufferOffset = argumentBufferOffset;
		command->drawCount = drawCount;
		command->topology = topology;
		memcpy(&command->pushConstantValues, &pushConstantValues, sizeof(RenderBackendPushConstantValues));
	}

	void RenderBackendCommandList::DrawIndexedIndirect(
		RenderBackendShaderHandle vertexShader,
		RenderBackendShaderHandle pixelShader,
		const RenderBackendGraphicsPipelineStateDescription& graphicsPipelineState,
		const RenderBackendPushConstantValues& pushConstantValues,
		RenderBackendBufferHandle indexBuffer,
		RenderBackendBufferHandle argumentBuffer,
		uint64 argumentBufferOffset,
		uint32 drawCount,
		RenderBackendPrimitiveTopology topology
	) 
	{
		RenderBackendCommandDrawIndirect* command = AllocateCommand<RenderBackendCommandDrawIndirect>(RenderBackendCommandDrawIndirect::Type);
		if (!command) { return; }
		command->vertexShader = vertexShader;
		command->pixelShader = pixelShader;
		command->pipelineState = graphicsPipelineState;
		command->indexBuffer = indexBuffer;
		command->argumentBuffer = argumentBuffer;
		command->argumentBufferOffset = argumentBufferOffset;
		command->drawCount = drawCount;
		command->topology = topology;
		memcpy(&command->pushConstantValues, &pushConstantValues, sizeof(RenderBackendPushConstantValues));
	}

	void RenderBackendCommandList::DispatchMesh(
		RenderBackendShaderHandle amplificationShader,
		RenderBackendShaderHandle meshShader,
		RenderBackendShaderHandle pixelShader,
		const RenderBackendGraphicsPipelineStateDescription& graphicsPipelineState,
		const RenderBackendPushConstantValues& pushConstantValues,
		uint32 threadGroupCountX,
		uint32 threadGroupCountY,
		uint32 threadGroupCountZ,
		RenderBackendPrimitiveTopology topology
	)
	{
		RenderBackendCommandDispatchMesh* command = AllocateCommand<RenderBackendCommandDispatchMesh>(RenderBackendCommandDispatchMesh::Type);
		if (!command) { return; }
		command->amplificationShader = amplificationShader;
		command->meshShader = meshShader;
		command->pixelShader = pixelShader;
		command->pipelineState = graphicsPipelineState;
		command->topology = topology;
		command->threadGroupCountX = threadGroupCountX;
		command->threadGroupCountY = threadGroupCountY;
		command->threadGroupCountZ = threadGroupCountZ;
		memcpy(&command->pushConstantValues, &pushConstantValues, sizeof(RenderBackendPushConstantValues));

	}

	void RenderBackendCommandList::DispatchMeshIndirect(
		RenderBackendShaderHandle amplificationShader,
		RenderBackendShaderHandle meshShader,
		RenderBackendShaderHandle pixelShader,
		const RenderBackendGraphicsPipelineStateDescription& graphicsPipelineState,
		const RenderBackendPushConstantValues& pushConstantValues,
		RenderBackendBufferHandle argumentBuffer,
		uint64 argumentBufferOffset,
		uint32 drawCount,
		RenderBackendPrimitiveTopology topology
	)
	{
		RenderBackendCommandDispatchMeshIndirect* command = AllocateCommand<RenderBackendCommandDispatchMeshIndirect>(RenderBackendCommandDispatchMeshIndirect::Type);
		if (!command) { return; }
		command->amplificationShader = amplificationShader;
		command->meshShader = meshShader;
		command->pixelShader = pixelShader;
		command->pipelineState = graphicsPipelineState;
		command->topology = topology;
		command->argumentBuffer = argumentBuffer;
		command->argumentBufferOffset = argumentBufferOffset;
		command->drawCount = drawCount;
		memcpy(&command->pushConstantValues, &pushConstantValues, sizeof(RenderBackendPushConstantValues));
	}

    void RenderBackendCommandList::BuildRayTracingBottomLevelAccelerationStructure(RenderBackendRayTracingAccelerationStructureHandle blas)
    {
        using Command = RenderBackendCommandBuildRayTracingBottomLevelAccelerationStructure;
        if (auto* command = AllocateCommand<Command>(Command::Type)) { command->dstBLAS = blas; }
    }

    void RenderBackendCommandList::BuildRayTracingTopLevelAccelerationStructure(RenderBackendRayTracingAccelerationStructureHandle tlas)
    {
        using Command = RenderBackendCommandBuildRayTracingTopLevelAccelerationStructure;
        if (auto* command = AllocateCommand<Command>(Command::Type)) { command->dstTLAS = tlas; }
    }

    void RenderBackendCommandList::UpdateRayTracingTopLevelAccelerationStructure(
        RenderBackendRayTracingAccelerationStructureHandle srcTLAS, RenderBackendRayTracingAccelerationStructureHandle dstTLAS,
        const RenderBackendRayTracingInstanceDesc* instances, uint32 instanceCount)
    {
        if (!srcTLAS || (instances != nullptr) != (instanceCount != 0) || instanceCount > (1u << 24))
        {
            Invalidate("Invalid TLAS update inputs");
            return;
        }
        using Command = RenderBackendCommandBuildRayTracingTopLevelAccelerationStructure;
        auto* command = AllocateCommand<Command>(Command::Type, sizeof(Command) + instanceCount * sizeof(*instances));
        if (!command) { return; }
        command->srcTLAS = srcTLAS;
        command->dstTLAS = dstTLAS;
        if (instances)
        {
            static_assert(std::is_trivially_copyable_v<RenderBackendRayTracingInstanceDesc>);
            auto* copy = reinterpret_cast<RenderBackendRayTracingInstanceDesc*>(command + 1);
            memcpy(copy, instances, instanceCount * sizeof(*instances));
            command->instances = copy;
            command->instanceCount = instanceCount;
        }
    }

    void RenderBackendCommandList::UpdateRayTracingBottomLevelAccelerationStructure(
        RenderBackendRayTracingAccelerationStructureHandle srcBLAS, RenderBackendRayTracingAccelerationStructureHandle dstBLAS)
    {
        if (!srcBLAS) { Invalidate("Missing BLAS update source"); return; }
        using Command = RenderBackendCommandBuildRayTracingBottomLevelAccelerationStructure;
        if (auto* command = AllocateCommand<Command>(Command::Type))
        {
            command->srcBLAS = srcBLAS;
            command->dstBLAS = dstBLAS;
        }
    }

    void RenderBackendCommandList::DispatchRays(RenderBackendRayTracingPipelineStateHandle pipelineState,
        RenderBackendBufferHandle shaderBindingTable, const RenderBackendPushConstantValues& pushConstantValues,
        uint32 width, uint32 height, uint32 depth)
    {
        using Command = RenderBackendCommandDispatchRays;
        auto* command = AllocateCommand<Command>(Command::Type);
        if (!command) { return; }
        command->pipelineStateObject = pipelineState;
        command->shaderBindingTable = shaderBindingTable;
        command->pushConstantValues = pushConstantValues;
        command->width = width;
        command->height = height;
        command->depth = depth;
    }

    void RenderBackendCommandList::DispatchRaysIndirect(RenderBackendRayTracingPipelineStateHandle pipelineState,
        RenderBackendBufferHandle shaderBindingTable, const RenderBackendPushConstantValues& pushConstantValues,
        RenderBackendBufferHandle argumentBuffer, uint64 argumentOffset)
    {
        using Command = RenderBackendCommandDispatchRaysIndirect;
        auto* command = AllocateCommand<Command>(Command::Type);
        if (!command) { return; }
        command->pipelineStateObject = pipelineState;
        command->shaderBindingTable = shaderBindingTable;
        command->pushConstantValues = pushConstantValues;
        command->argumentBuffer = argumentBuffer;
        command->argumentOffset = argumentOffset;
    }

	void RenderBackendCommandList::DispatchSuperSampling(
		void* context,
		RenderBackendDispatchSuperSamplingCallback callback,
		RenderBackendTextureHandle output,
		RenderBackendTextureHandle color,
		RenderBackendTextureHandle depth,
		RenderBackendTextureHandle motionVectors,
		RenderBackendTextureHandle exposure
	) 
	{
		RenderBackendCommandDispatchSuperSampling* command = AllocateCommand<RenderBackendCommandDispatchSuperSampling>(RenderBackendCommandDispatchSuperSampling::Type);
		if (!command) { return; }
		command->context = context;
		command->callback = callback;
		command->output = output;
		command->color = color;
		command->depth = depth;
		command->motionVectors = motionVectors;
		command->exposure = exposure;
	}
}
