#pragma once
#include <Rendering/RenderBackend/RenderBackendTypes.h>
#include <cstring>
#include <initializer_list>
#include <Rendering/RenderBackend/RenderBackendHandles.h>


namespace MIKU 
{

	class RenderBackendCommandList;

	using PhysicalDeviceID = uint32;

	enum class RenderBackendType 
	{
		Unknown,
		Direct3D12,
		Vulkan,
	};


	enum class RenderBackendFeature
	{
		HardwareRayTracing,
	};

	struct RenderBackendDesc
	{
		RenderBackendType              type;
		const char* applicationName;
		uint32                         applicationVersion;
		const char* engineName;
		uint32                         engineVersion;
		bool                           enableDebugLayer;
		const RenderBackendFeature* features = nullptr;
		uint32                         featureCount = 0;
        bool enableGpuValidation = true;
        const char* pipelineCacheDirectory = nullptr; // Optional UTF-8 path owned by the host for initialization.
	};

	class RenderBackend 
	{
	public:
        /**
        * TBD.
        */
        virtual RenderBackendType GetType() const { return RenderBackendType::Unknown; }

        /**
         * TBD.
         */
        virtual void Tick() = 0;

        /**
         * TBD.
         */
        virtual bool CreateRenderDevices(PhysicalDeviceID* physicalDeviceIDs, uint32 numDevices, uint32* outDeviceMasks) = 0;

        /**
         * TBD.
         */
        virtual void DestroyRenderDevices() = 0;

        /**
         * TBD.
         */
        virtual bool FlushRenderDevices() = 0;

        // Call on the render thread after submitting this frame's graphics work (including Present).
        // A failed signal returns zero. Passing zero to the query/wait functions means no work to wait for.
        virtual uint64 SignalFrameCompletion() = 0;
        virtual bool IsFrameComplete(uint64 value) = 0;
        virtual bool WaitForFrameCompletion(uint64 value) = 0;

        // Compatibility hook for native integrations. Returned pointers are borrowed from the backend.
        virtual RenderBackendDeviceContext GetNativeDevice() = 0;

        /**
         * TBD.
         */
        virtual RenderBackendSwapChainHandle CreateSwapChain(const RenderBackendSwapChainDesc* desc) = 0;

        /**
         * TBD.
         */
        virtual void DestroySwapChain(RenderBackendSwapChainHandle swapChain) = 0;

        /**
         * TBD.
         */
        virtual void ResizeSwapChain(RenderBackendSwapChainHandle swapChain, uint32* width, uint32* height) = 0;

        /**
         * TBD.
         */
        virtual bool PresentSwapChain(RenderBackendSwapChainHandle swapChain) = 0;

        /**
         * TBD.
         */
        virtual RenderBackendTextureHandle GetActiveSwapChainBuffer(RenderBackendSwapChainHandle swapChain) = 0;

        /**
         * TBD.
         */
        virtual RenderBackendBufferHandle CreateBuffer(const RenderBackendBufferDescription* desc, const void* data, const char* name) = 0;

        /**
         * TBD.
         */
        virtual void DestroyBuffer(RenderBackendBufferHandle buffer) = 0;

        /**
         * TBD.
         */
        virtual void ResizeBuffer(RenderBackendBufferHandle buffer, uint64 size) = 0;

        /**
         * TBD.
         */
        virtual void MapBuffer(RenderBackendBufferHandle buffer, void** data) = 0;

        /**
         * TBD.
         */
        virtual void UnmapBuffer(RenderBackendBufferHandle buffer) = 0;

        /**
         * TBD.
         */
        virtual RenderBackendTextureHandle CreateTexture(const RenderBackendTextureDesc* desc, const void* data, const char* name) = 0;

        /**
         * TBD.
         */
        virtual void DestroyTexture(RenderBackendTextureHandle texture) = 0;

        /**
         * TBD.
         */
        virtual void UploadTexture(RenderBackendTextureHandle handle, const RenderBackendTextureUploadDataDesc& data) = 0;

        /**
         * TBD.
         */
        // Synchronous mip-0 RGBA8 readback, restoring the caller-supplied current state.
        // Returns tightly packed rows, valid until the next readback or texture destruction.
        virtual void GetTextureReadbackData(RenderBackendTextureHandle texture, void** data,
            RenderBackendResourceState currentState = RenderBackendResourceState::CopySrc) = 0;

        /** TODO: Do we need to create SRV/UAV explicitly? */
        //virtual RenderBackendTextureSRVHandle CreateTextureSRV(const RenderBackendTextureSRVDesc* desc, const char* name) = 0;
        //virtual RenderBackendTextureUAVHandle CreateTextureUAV(const RenderBackendTextureUAVDesc* desc, const char* name) = 0;

        /**
         * TBD.
         */
        // The default shader resource view uses a nonnegative heap index. Returns -1 if unavailable.
        virtual int32 GetTextureSRVBindlessResourceDescriptorIndex(RenderBackendTextureHandle handle) = 0;
        virtual int32 GetStencilSRVBindlessResourceDescriptorIndex(RenderBackendTextureHandle handle) = 0;

        /**
         * TBD.
         */
        virtual int32 GetTextureSRVBindlessResourceDescriptorIndex(RenderBackendTextureHandle handle, uint32 mipLevel) = 0;

        /**
         * TBD.
         */
        virtual int32 GetTextureUAVBindlessResourceDescriptorIndex(RenderBackendTextureHandle handle, uint32 mipLevel) = 0;

        /**
         * TBD.
         */
        virtual int32 GetBufferCBVBindlessResourceDescriptorIndex(RenderBackendBufferHandle buffer) = 0;

        /**
         * TBD.
         */
        virtual int32 GetBufferSRVBindlessResourceDescriptorIndex(RenderBackendBufferHandle buffer) = 0;

        /**
         * TBD.
         */
        virtual int32 GetBufferUAVBindlessResourceDescriptorIndex(RenderBackendBufferHandle buffer) = 0;

        virtual RenderBackendTextureViewHandle CreateTextureView(RenderBackendTextureHandle textureHandle, const RenderBackendTextureViewDesc* desc, int32* descriptor) = 0;

        /**
         * TBD.
         */
        virtual RenderBackendSamplerHandle CreateSampler(const RenderBackendSamplerDesc* desc, const char* name) = 0;

        /**
         * TBD.
         */
        virtual void DestroySampler(RenderBackendSamplerHandle sampler) = 0;

        /**
         * TBD.
         */
        virtual RenderBackendShaderHandle CreateShader(const RenderBackendShaderDesc* desc, const char* name) = 0;

        /**
         * TBD.
         */
        virtual void DestroyShader(RenderBackendShaderHandle shader) = 0;
        virtual bool ValidateGraphicsShaders(RenderBackendShaderHandle vertex, RenderBackendShaderHandle pixel,
                                             std::initializer_list<RenderBackendTextureFormat> colors, RenderBackendTextureFormat depth) = 0;

#if 0
        /**
         * Experimental.
         */
        virtual RenderBackendShaderModuleHandle CreateShaderModule(const RenderBackendShaderDesc* desc, const char* name) = 0;

        /**
         * Experimental.
         */
        virtual void DestroyShaderModule(RenderBackendShaderModuleHandle shaderModule) = 0;
#endif

        /**
         * TBD.
         */
        virtual RenderBackendTimingQueryHeapHandle CreateTimingQueryHeap(const RenderBackendTimingQueryHeapDesc* desc, const char* name) = 0;

        /**
         * TBD.
         */
        virtual void DestroyTimingQueryHeap(RenderBackendTimingQueryHeapHandle timingQueryHeap) = 0;
        //virtual bool GetTimingQueryHeapResults(RenderBackendTimingQueryHeapHandle timingQueryHeap, uint32 regionStart, uint32 regionCount, void* results) = 0;

        /**
         * TBD.
         */
        virtual bool SubmitCommandLists(RenderBackendCommandList** commandLists, uint32 numCommandLists, RenderBackendSwapChainHandle swapChain) = 0;

        // Monotonic on the submission thread. One instanced draw counts once;
        // a draw-indirect stream contributes the number of draws it executes.
        virtual uint64 GetSubmittedDrawCalls() const = 0;

        // Optional on raster-only backends. Only a TLAS exposes an SRV. Release the shader table via DestroyBuffer.
        virtual RenderBackendRayTracingTier GetRayTracingTier() const { return RenderBackendRayTracingTier::Unsupported; }
        virtual RenderBackendRayTracingAccelerationStructureHandle CreateRayTracingBottomLevelAccelerationStructure(const RenderBackendRayTracingBottomLevelAccelerationStructureDesc*, const char*) { return {}; }
        virtual RenderBackendRayTracingAccelerationStructureHandle CreateRayTracingTopLevelAccelerationStructure(const RenderBackendRayTracingTopLevelAccelerationStructureDesc*, const char*) { return {}; }
        virtual int32 GetAccelerationStructureSRVBindlessResourceDescriptorIndex(RenderBackendRayTracingAccelerationStructureHandle) { return -1; }
        virtual void DestroyRayTracingAccelerationStructure(RenderBackendRayTracingAccelerationStructureHandle) {}
        virtual RenderBackendRayTracingPipelineStateHandle CreateRayTracingPipelineState(const RenderBackendRayTracingPipelineStateDesc*, const char*) { return {}; }
        virtual void DestroyRayTracingPipelineState(RenderBackendRayTracingPipelineStateHandle) {}
        virtual RenderBackendBufferHandle CreateRayTracingShaderBindingTable(const RenderBackendRayTracingShaderBindingTableDesc*, const char*) { return {}; }

        virtual void SetObjectName(RenderBackendTextureHandle handle, const char* name) = 0;

        virtual void SetObjectName(RenderBackendBufferHandle handle, const char* name) = 0;

        // The caller has observed a fence covering every use of this texture and its views.
        virtual void DestroyCompletedTexture(RenderBackendTextureHandle texture) { DestroyTexture(texture); }

        void UpdateBuffer(RenderBackendBufferHandle handle, uint64 offset, const void* data, uint64 size)
        {
            void* bufferAllocation = nullptr;
            MapBuffer(handle, &bufferAllocation);
            memcpy(static_cast<uint8*>(bufferAllocation) + offset, data, size);
            UnmapBuffer(handle);
        }
    };

    RenderBackend* RenderBackendCreateInstance(const RenderBackendDesc* desc);

    void RenderBackendDestroyInstance(RenderBackend* backend);

};

