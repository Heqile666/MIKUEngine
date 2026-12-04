#include "mikupch.h"
#include "Direct3D12RenderBackendPrivate.h"

//D3D12 调试层调用
static void D3D12MessageCallback(
	D3D12_MESSAGE_CATEGORY Category,// 消息分类
	D3D12_MESSAGE_SEVERITY Severity, // 严重程度）
	D3D12_MESSAGE_ID ID,// 消息ID（具体是哪个问题）
	LPCSTR pDescription, // 人类可读的描述文字
	void* pContext // 用户自定义数据（注册时传入）
)
{
    switch (Severity)
    {
    case D3D12_MESSAGE_SEVERITY_CORRUPTION:
        MIKU_CORE_FATAL("D3D12 Corruption: ID: {}, Description: {}", (int)ID, pDescription);
        break;
    case D3D12_MESSAGE_SEVERITY_ERROR:
        MIKU_CORE_ERROR("D3D12 Error: ID: {}, Description: {}", (int)ID, pDescription);
        break;
    case D3D12_MESSAGE_SEVERITY_WARNING:
        MIKU_CORE_WARN("D3D12 Warning: ID: {}, Description: {}", (int)ID, pDescription);
        break;
    case D3D12_MESSAGE_SEVERITY_INFO:
        // Ordinary command list allocation and release can otherwise evict every useful editor message in seconds.
        if (ID == D3D12_MESSAGE_ID_CREATE_COMMANDLIST12 || ID == D3D12_MESSAGE_ID_DESTROY_COMMANDLIST12) { break; }
        MIKU_CORE_INFO("D3D12 Info: ID: {}, Description: {}", (int)ID, pDescription);
        break;
    case D3D12_MESSAGE_SEVERITY_MESSAGE:
        MIKU_CORE_TRACE("D3D12 Message: ID: {}, Description: {}", (int)ID, pDescription);
        break;
    }
}

namespace MIKU
{
    D3D12Device::~D3D12Device()
    {
        if (debugQueue) { debugQueue->UnregisterMessageCallback(messageCallbackCookie); }
    }

    bool D3D12Device::Init(D3D12RenderBackend* backend, D3D12Adapter* adapter)
    {
        D3D_FEATURE_LEVEL minimumFeatureLevel = D3D_FEATURE_LEVEL_12_0;

        /*
            开始：D3D12 Device 对象（内部包含 InfoQueue 功能）
            device 被创建时：
            refCount = 1     （创建者持有一个引用）
        */
        HRESULT hr = D3D12CreateDevice(adapter->GetIDXGIAdapter(), minimumFeatureLevel, IID_PPV_ARGS(&device));
        if (FAILED(hr))
        {
            MIKU_CORE_ERROR("Error: Failed to create D3D12 device.");
            return false;
        }

        mask = { 0U };

        CD3DX12FeatureSupport features;
        D3D12_CHECK(features.Init(device.Get()));
        if (features.HighestShaderModel() < D3D_SHADER_MODEL_6_6 ||
            features.ResourceBindingTier() < D3D12_RESOURCE_BINDING_TIER_3 || !features.EnhancedBarriersSupported())
        {
            MIKU_CORE_ERROR("DX12 requires Shader Model 6.6, resource binding tier 3, and enhanced barriers");
            return false;
        }

        if (backend->useDebugLayers)
        {
            Microsoft::WRL::ComPtr<ID3D12InfoQueue1> queue;
            if (SUCCEEDED(device.As(&queue)))
            {
                queue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, true);
                queue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, true);
                D3D12_CHECK(queue->RegisterMessageCallback(D3D12MessageCallback, D3D12_MESSAGE_CALLBACK_IGNORE_FILTERS,
                    nullptr, &messageCallbackCookie));
                debugQueue = std::move(queue);
            }
        }

        D3D_FEATURE_LEVEL maxSupportedFeatureLevel = minimumFeatureLevel;

        constexpr D3D_FEATURE_LEVEL allFeatureLevels[] =
        {
            D3D_FEATURE_LEVEL_12_2,
            D3D_FEATURE_LEVEL_12_1,
            D3D_FEATURE_LEVEL_12_0,
            D3D_FEATURE_LEVEL_11_1,
            D3D_FEATURE_LEVEL_11_0,
            D3D_FEATURE_LEVEL_10_1,
            D3D_FEATURE_LEVEL_10_0,
            D3D_FEATURE_LEVEL_9_3,
            D3D_FEATURE_LEVEL_9_2,
            D3D_FEATURE_LEVEL_9_1,
            D3D_FEATURE_LEVEL_1_0_CORE,
            D3D_FEATURE_LEVEL_1_0_GENERIC
        };

        D3D12_FEATURE_DATA_FEATURE_LEVELS  featureDataFeatureLevels =
        {
            _countof(allFeatureLevels),
            allFeatureLevels,
        };

        /*
            D3D12_FEATURE_FEATURE_LEVELS  要查询的特性类别（枚举值）
        */
        if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_FEATURE_LEVELS, &featureDataFeatureLevels, sizeof(featureDataFeatureLevels))))
        {
            maxSupportedFeatureLevel = featureDataFeatureLevels.MaxSupportedFeatureLevel;
        }

        MIKU_CORE_INFO("Max supported feature level {0}.", GetD3DFeatureLevel(maxSupportedFeatureLevel));

        ///询问 GPU 的内存架构类型
        D3D12_FEATURE_DATA_ARCHITECTURE featureDataArchitecture = {};
        if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_ARCHITECTURE,&featureDataArchitecture,sizeof(featureDataArchitecture))))
        {


        }

        D3D12_FEATURE_DATA_SHADER_MODEL featureDataShaderModel =
        {
            D3D_SHADER_MODEL_NONE
        };

        constexpr D3D_SHADER_MODEL allShaderModels[] =
        {
            D3D_SHADER_MODEL_6_9,
            D3D_SHADER_MODEL_6_8,
            D3D_SHADER_MODEL_6_7,
            D3D_SHADER_MODEL_6_6,
            //D3D_SHADER_MODEL_6_5,
            //D3D_SHADER_MODEL_6_4,
            //D3D_SHADER_MODEL_6_3,
            //D3D_SHADER_MODEL_6_2,
            //D3D_SHADER_MODEL_6_1,
            //D3D_SHADER_MODEL_6_0,
            //D3D_SHADER_MODEL_5_1,
        };

        for (const D3D_SHADER_MODEL shaderModel : allShaderModels)
        {
            featureDataShaderModel.HighestShaderModel = shaderModel;
            if (SUCCEEDED(device->CheckFeatureSupport(D3D12_FEATURE_SHADER_MODEL, &featureDataShaderModel, sizeof(featureDataShaderModel))))
            {
                break;
            }
        }

        if (featureDataShaderModel.HighestShaderModel == D3D_SHADER_MODEL_NONE)
        {
            // TODO
        }

        MIKU_CORE_INFO("Max supported shader model{}.", GetD3DShaderModel(featureDataShaderModel.HighestShaderModel));

        D3D12_FEATURE_DATA_D3D12_OPTIONS options = {};
        D3D12_CHECK(device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options)));

        // See: https://microsoft.github.io/DirectX-Specs/d3d/HLSL_SM_6_6_DynamicResources.html
       // ResourceDescriptorHeap/SamplerDescriptorHeap must be supported on devices that support both D3D12_RESOURCE_BINDING_TIER_3 and D3D_SHADER_MODEL_6_6
        if (options.ResourceBindingTier >= D3D12_RESOURCE_BINDING_TIER_3 && featureDataShaderModel.HighestShaderModel >= D3D_SHADER_MODEL_6_6)
        {
            MIKU_CORE_INFO("Bindless resources are supported.");
        }

        D3D12_FEATURE_DATA_D3D12_OPTIONS5 options5 = {};
        device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS5, &options5, sizeof(options5));

        if (options5.RaytracingTier == D3D12_RAYTRACING_TIER_NOT_SUPPORTED)
        {
            MIKU_CORE_INFO("DirectX Raytracing (DXR) is not supported.");
        }
        else
        {
            MIKU_CORE_INFO("DirectX Raytracing (DXR) is supported. Tier: {}.", (int)options5.RaytracingTier);

            device->QueryInterface(IID_PPV_ARGS(&device5));
        }


        D3D12_FEATURE_DATA_D3D12_OPTIONS7 options7 = {};
        device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS7, &options7, sizeof(options7));

        if (options7.MeshShaderTier == D3D12_MESH_SHADER_TIER_NOT_SUPPORTED)
        {
            MIKU_CORE_INFO("Mesh shader is not supported.");
        }
        else
        {
            MIKU_CORE_INFO("Mesh shader is supported. Tier: {}.", (int)options7.MeshShaderTier);
            // dispatchRaysIndirect = true;
        }

        D3D12_FEATURE_DATA_D3D12_OPTIONS9 options9 = {};
        device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS9, &options9, sizeof(options9));

        D3D12_FEATURE_DATA_D3D12_OPTIONS11 options11 = {};
        device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS11, &options11, sizeof(options11));

        D3D12_FEATURE_DATA_D3D12_OPTIONS12 options12 = {};
        device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS12, &options12, sizeof(options12));

        if (options12.EnhancedBarriersSupported != TRUE)
        {
            return Log::Error("Enhanced barriers are unavailable");
        }
        else
        {
            MIKU_CORE_INFO("Enhanced Barriers are supported.");

            if (FAILED(device.As(&device10))) { return Log::Error("D3D12 enhanced barriers require ID3D12Device10"); }
        }

        D3D12_FEATURE_DATA_D3D12_OPTIONS18 options18 = {};
        device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS18, &options18, sizeof(options18));

        if (options18.RenderPassesValid != TRUE)
        {
            MIKU_CORE_INFO("Render Pass is not supported.");
        }
        else
        {
            MIKU_CORE_INFO("Render Pass is supported. Tier: {}.", GetD3D12RenderPassesTierName(options5.RenderPassesTier));
        }

        D3D12_FEATURE_DATA_D3D12_OPTIONS21 options21 = {};
        device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS21, &options21, sizeof(options21));

        if (options21.WorkGraphsTier == D3D12_WORK_GRAPHS_TIER_NOT_SUPPORTED)
        {
            MIKU_CORE_INFO("Work graphs are not supported.");
        }
        else
        {
            MIKU_CORE_INFO("Work graphs are supported. Tier: {}.", (int)options21.WorkGraphsTier);
        }

        for (uint32 i = 0 ; i < (uint32)D3D12CommandQueueType::Count;i++)
        {
            commandQueues[i] = nullptr;
        }

        {
            D3D12CommandQueueType queueType = D3D12CommandQueueType::Direct;

            D3D12CommandQueue* commandQueue = new D3D12CommandQueue();
            commandQueue->queueType = queueType;

            D3D12_COMMAND_QUEUE_DESC commandQueueDesc = {};
            commandQueueDesc.Type = GetD3D12CommandListType(queueType);
            commandQueueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL; //此对列的渲染优先级
            commandQueueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
            commandQueueDesc.NodeMask = mask.Get();

            D3D12_CHECK(device->CreateCommandQueue(&commandQueueDesc,IID_PPV_ARGS(&commandQueue->queue)));
            D3D12_CHECK(commandQueue->queue->SetName(L"3D Queue"));

            D3D12_CHECK(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&commandQueue->fence)));
            D3D12_CHECK(commandQueue->fence->SetName(L"3D Queue Fence"));

            commandQueue->lastSignaledValue = 0;

            commandQueues[(uint32)queueType] = commandQueue;
        }
        {
            D3D12CommandQueueType queueType = D3D12CommandQueueType::Compute;

            D3D12CommandQueue* commandQueue = new D3D12CommandQueue();
            commandQueue->queueType = queueType;


            D3D12_COMMAND_QUEUE_DESC commandQueueDesc = {
                GetD3D12CommandListType(queueType),
                D3D12_COMMAND_QUEUE_PRIORITY_NORMAL,
                D3D12_COMMAND_QUEUE_FLAG_NONE,
                mask.Get(),
            };
            D3D12_CHECK(device->CreateCommandQueue(&commandQueueDesc, IID_PPV_ARGS(&commandQueue->queue)));
            D3D12_CHECK(commandQueue->queue->SetName(L"Compute Queue"));

            D3D12_CHECK(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&commandQueue->fence)));
            D3D12_CHECK(commandQueue->fence->SetName(L"Compute Queue Fence"));

            commandQueue->lastSignaledValue = 0;

            commandQueues[(uint32)queueType] = commandQueue;
        }

        {
            D3D12CommandQueueType queueType = D3D12CommandQueueType::Copy;

            D3D12CommandQueue* commandQueue = new D3D12CommandQueue();
            commandQueue->queueType = queueType;

            D3D12_COMMAND_QUEUE_DESC commandQueueDesc =
            {
               GetD3D12CommandListType(queueType),
               D3D12_COMMAND_QUEUE_PRIORITY_NORMAL,
               D3D12_COMMAND_QUEUE_FLAG_NONE,
               mask.Get(),
            };

            D3D12_CHECK(device->CreateCommandQueue(&commandQueueDesc, IID_PPV_ARGS(&commandQueue->queue)));
            D3D12_CHECK(commandQueue->queue->SetName(L"Copy Queue"));

            D3D12_CHECK(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&commandQueue->fence)));
            D3D12_CHECK(commandQueue->fence->SetName(L"Copy Queue Fence"));

            commandQueue->lastSignaledValue = 0;

            commandQueues[(uint32)queueType] = commandQueue;
        }
            //Create command signatures
        {
                D3D12_INDIRECT_ARGUMENT_DESC drawIndirectArgumentDesc = {};
                drawIndirectArgumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW;

                D3D12_COMMAND_SIGNATURE_DESC commandSignatureDesc = {};
                commandSignatureDesc.ByteStride = sizeof(D3D12_DRAW_ARGUMENTS);
                commandSignatureDesc.NumArgumentDescs = 1;
                commandSignatureDesc.pArgumentDescs = &drawIndirectArgumentDesc;
                commandSignatureDesc.NodeMask = 0;
                D3D12_CHECK(device->CreateCommandSignature(&commandSignatureDesc,nullptr, IID_PPV_ARGS(&drawIndirectCommandSignature)));
        }

        {
                D3D12_INDIRECT_ARGUMENT_DESC drawIndexedIndirectArgumentDesc = {};
                drawIndexedIndirectArgumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED;

                D3D12_COMMAND_SIGNATURE_DESC commandSignatureDesc = {};
                commandSignatureDesc.ByteStride = sizeof(D3D12_DRAW_INDEXED_ARGUMENTS);
                commandSignatureDesc.NumArgumentDescs = 1;
                commandSignatureDesc.pArgumentDescs = &drawIndexedIndirectArgumentDesc;
                commandSignatureDesc.NodeMask = 0;
                D3D12_CHECK(device->CreateCommandSignature(&commandSignatureDesc, nullptr, IID_PPV_ARGS(&drawIndexedIndirectCommandSignature)));

        }

        {
                D3D12_INDIRECT_ARGUMENT_DESC dispatchIndirectArgumentDesc = {};
                dispatchIndirectArgumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;

                D3D12_COMMAND_SIGNATURE_DESC commandSignatureDesc = {};
                commandSignatureDesc.ByteStride = sizeof(D3D12_DISPATCH_ARGUMENTS);
                commandSignatureDesc.NumArgumentDescs = 1;
                commandSignatureDesc.pArgumentDescs = &dispatchIndirectArgumentDesc;
                commandSignatureDesc.NodeMask = 0;
                D3D12_CHECK(device->CreateCommandSignature(&commandSignatureDesc, nullptr, IID_PPV_ARGS(&dispatchIndirectCommandSignature)));
        }
            // TODO: if (supportDispatchRaysIndirect)
        {
                D3D12_INDIRECT_ARGUMENT_DESC dispatchRaysIndirectArgumentDesc = {};
                dispatchRaysIndirectArgumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_RAYS;

                D3D12_COMMAND_SIGNATURE_DESC commandSignatureDesc = {};
                commandSignatureDesc.ByteStride = sizeof(D3D12_DISPATCH_RAYS_DESC);
                commandSignatureDesc.NumArgumentDescs = 1;
                commandSignatureDesc.pArgumentDescs = &dispatchRaysIndirectArgumentDesc;
                commandSignatureDesc.NodeMask = 0;
                D3D12_CHECK(device->CreateCommandSignature(&commandSignatureDesc, nullptr, IID_PPV_ARGS(&dispatchRaysIndirectCommandSignature)));
        }
            //  TODO: if (supportMeshShading)
        {
                D3D12_INDIRECT_ARGUMENT_DESC dispatchMeshIndirectArgumentDesc = {};
                dispatchMeshIndirectArgumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH_MESH;

                D3D12_COMMAND_SIGNATURE_DESC commandSignatureDesc = {};
                commandSignatureDesc.ByteStride = sizeof(D3D12_DISPATCH_ARGUMENTS);
                commandSignatureDesc.NumArgumentDescs = 1;
                commandSignatureDesc.pArgumentDescs = &dispatchMeshIndirectArgumentDesc;
                commandSignatureDesc.NodeMask = 0;
                D3D12_CHECK(device->CreateCommandSignature(&commandSignatureDesc, nullptr, IID_PPV_ARGS(&dispatchMeshIndirectCommandSignature)));
        }

            resourceDescriptorAllocator.Init(this, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 8192);
            samplerDescriptorAllocator.Init(this, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 256);
            rtvDescriptorAllocator.Init(this, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, 1024);
            dsvDescriptorAllocator.Init(this, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, 128);

            // Resource descriptor heap
        {
                resourceDescriptorHeap = new D3D12DescriptorHeap();

                D3D12_DESCRIPTOR_HEAP_DESC heapDesc =
                {
                    D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV,
                    1000000,
                    D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
                    mask.Get()

                };

                D3D12_CHECK(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&resourceDescriptorHeap->descriptorHeap)));
                D3D12_CHECK(resourceDescriptorHeap->descriptorHeap->SetName(L"BindlessResourceDescriptorHeap"));

                resourceDescriptorHeap->cpuDescriptorHandle = resourceDescriptorHeap->GetID3D12DescriptorHeap()->GetCPUDescriptorHandleForHeapStart();
                resourceDescriptorHeap->gpuDescriptorHandle = resourceDescriptorHeap->GetID3D12DescriptorHeap()->GetGPUDescriptorHandleForHeapStart();

                for (int i = 0; i < D3D12_RENDER_BACKEND_BINDLESS_MAX_NUM_RESOURCE_DESCRIPTORS; i++)
                {
                    freeResourceDescriptorIndices.push_back(D3D12_RENDER_BACKEND_BINDLESS_MAX_NUM_RESOURCE_DESCRIPTORS - i - 1);
                }
        }

            // Sampler descriptor heap
        {

                samplerDescriptorHeap = new D3D12DescriptorHeap();
                D3D12_DESCRIPTOR_HEAP_DESC heapDesc =
                {
                    D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER,
                    2048,
                    D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE,
                    mask.Get(),
                };

                D3D12_CHECK(device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&samplerDescriptorHeap->descriptorHeap)));
                D3D12_CHECK(samplerDescriptorHeap->descriptorHeap->SetName(L"BindlessSamplerDescriptorHeap"));

                samplerDescriptorHeap->cpuDescriptorHandle = samplerDescriptorHeap->GetID3D12DescriptorHeap()->GetCPUDescriptorHandleForHeapStart();
                samplerDescriptorHeap->gpuDescriptorHandle = samplerDescriptorHeap->GetID3D12DescriptorHeap()->GetGPUDescriptorHandleForHeapStart();

                for (int i = 0; i < D3D12_RENDER_BACKEND_BINDLESS_MAX_NUM_SAMPLER_DESCRIPTORS; i++)
                {
                    freeSamplerDescriptorIndices.push_back(D3D12_RENDER_BACKEND_BINDLESS_MAX_NUM_SAMPLER_DESCRIPTORS - i - 1);
                }
        }
        CD3DX12_DESCRIPTOR_RANGE1 descriptorRanges[2] = {};
        descriptorRanges[0].Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, -1, 0, 1, D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE, 0);
        descriptorRanges[1].Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, -1, 0, 2, D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE, 0);

        CD3DX12_ROOT_PARAMETER1 rootParameters[2] = {};
        rootParameters[0].InitAsConstants(RenderBackendPushConstantsBytes / 4, 999, 0, D3D12_SHADER_VISIBILITY_ALL);
        rootParameters[1].InitAsDescriptorTable(2, &descriptorRanges[0], D3D12_SHADER_VISIBILITY_ALL);

        //D3D12 SM6.6 Bindless（无绑定）资源访问 模式的根签名标志。
        D3D12_ROOT_SIGNATURE_FLAGS rootSignatureFlags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
        //允许着色器通过索引直接访问 CBV/SRV/UAV 描述符堆中的任意资源。
        rootSignatureFlags |= D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED;
        //允许着色器通过索引直接访问 Sampler 描述符堆中的任意采样器。
        rootSignatureFlags |= D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED;

        D3D12_STATIC_SAMPLER_DESC staticSamplers[9] = {};
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreatePointWarp(0.0f, -FLT_MAX, FLT_MAX, 1);
            staticSamplers[0].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[0].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[0].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[0].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[0].MipLODBias = desc.mipLodBias;
            staticSamplers[0].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[0].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[0].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[0].MinLOD = desc.minLod;
            staticSamplers[0].MaxLOD = desc.maxLod;
            staticSamplers[0].ShaderRegister = 100;
            staticSamplers[0].RegisterSpace = 0;
            staticSamplers[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreatePointClamp(0.0f, -FLT_MAX, FLT_MAX, 1);
            staticSamplers[1].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[1].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[1].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[1].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[1].MipLODBias = desc.mipLodBias;
            staticSamplers[1].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[1].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[1].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[1].MinLOD = desc.minLod;
            staticSamplers[1].MaxLOD = desc.maxLod;
            staticSamplers[1].ShaderRegister = 101;
            staticSamplers[1].RegisterSpace = 0;
            staticSamplers[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreatePointBorder(0.0f, -FLT_MAX, FLT_MAX, 1);
            staticSamplers[2].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[2].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[2].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[2].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[2].MipLODBias = desc.mipLodBias;
            staticSamplers[2].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[2].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[2].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[2].MinLOD = desc.minLod;
            staticSamplers[2].MaxLOD = desc.maxLod;
            staticSamplers[2].ShaderRegister = 102;
            staticSamplers[2].RegisterSpace = 0;
            staticSamplers[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreateLinearWarp(0.0f, -FLT_MAX, FLT_MAX, 1);
            staticSamplers[3].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[3].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[3].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[3].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[3].MipLODBias = desc.mipLodBias;
            staticSamplers[3].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[3].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[3].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[3].MinLOD = desc.minLod;
            staticSamplers[3].MaxLOD = desc.maxLod;
            staticSamplers[3].ShaderRegister = 103;
            staticSamplers[3].RegisterSpace = 0;
            staticSamplers[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreateLinearClamp(0.0f, -FLT_MAX, FLT_MAX, 1);
            staticSamplers[4].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[4].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[4].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[4].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[4].MipLODBias = desc.mipLodBias;
            staticSamplers[4].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[4].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[4].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[4].MinLOD = desc.minLod;
            staticSamplers[4].MaxLOD = desc.maxLod;
            staticSamplers[4].ShaderRegister = 104;
            staticSamplers[4].RegisterSpace = 0;
            staticSamplers[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreateLinearBorder(0.0f, -FLT_MAX, FLT_MAX, 1);
            staticSamplers[5].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[5].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[5].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[5].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[5].MipLODBias = desc.mipLodBias;
            staticSamplers[5].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[5].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[5].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[5].MinLOD = desc.minLod;
            staticSamplers[5].MaxLOD = desc.maxLod;
            staticSamplers[5].ShaderRegister = 105;
            staticSamplers[5].RegisterSpace = 0;
            staticSamplers[5].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreateLinearMirror(0.0f, -FLT_MAX, FLT_MAX, 1);
            staticSamplers[6].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[6].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[6].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[6].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[6].MipLODBias = desc.mipLodBias;
            staticSamplers[6].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[6].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[6].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[6].MinLOD = desc.minLod;
            staticSamplers[6].MaxLOD = desc.maxLod;
            staticSamplers[6].ShaderRegister = 106;
            staticSamplers[6].RegisterSpace = 0;
            staticSamplers[6].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreateComparisonLinearClamp(0.0f, -FLT_MAX, FLT_MAX, 0, RenderBackendCompareOp::Greater);
            staticSamplers[7].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[7].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[7].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[7].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[7].MipLODBias = desc.mipLodBias;
            staticSamplers[7].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[7].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[7].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[7].MinLOD = desc.minLod;
            staticSamplers[7].MaxLOD = desc.maxLod;
            staticSamplers[7].ShaderRegister = 107;
            staticSamplers[7].RegisterSpace = 0;
            staticSamplers[7].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }
        {
            RenderBackendSamplerDesc desc = RenderBackendSamplerDesc::CreateComparisonLinearClamp(0.0f, -FLT_MAX, FLT_MAX, 1, RenderBackendCompareOp::Less);
            staticSamplers[8].Filter = ConvertToD3D12Filter(desc.filter);
            staticSamplers[8].AddressU = ConvertToD3D12TextureAddressMode(desc.addressModeU);
            staticSamplers[8].AddressV = ConvertToD3D12TextureAddressMode(desc.addressModeV);
            staticSamplers[8].AddressW = ConvertToD3D12TextureAddressMode(desc.addressModeW);
            staticSamplers[8].MipLODBias = desc.mipLodBias;
            staticSamplers[8].MaxAnisotropy = desc.maxAnisotropy;
            staticSamplers[8].ComparisonFunc = ConvertToD3D12ComparisonFunc(desc.compareOp);
            staticSamplers[8].BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
            staticSamplers[8].MinLOD = desc.minLod;
            staticSamplers[8].MaxLOD = desc.maxLod;
            staticSamplers[8].ShaderRegister = 108;
            staticSamplers[8].RegisterSpace = 0;
            staticSamplers[8].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        }

        CD3DX12_VERSIONED_ROOT_SIGNATURE_DESC versionedRootSignatureDesc;
        versionedRootSignatureDesc.Init_1_1(_countof(rootParameters),rootParameters,_countof(staticSamplers),staticSamplers,rootSignatureFlags);

        Microsoft::WRL::ComPtr<ID3DBlob> serializedRootSignature;
        D3D12_CHECK(D3D12SerializeVersionedRootSignature(&versionedRootSignatureDesc, &serializedRootSignature, nullptr));

        D3D12_CHECK(
            device->CreateRootSignature(
              0,
			  serializedRootSignature->GetBufferPointer(),
			  serializedRootSignature->GetBufferSize(),
			  IID_PPV_ARGS(&rootSignature)
            )
        );

        D3D12_CHECK(rootSignature->SetName(L"BindlessRootSignature"));

        D3D12MA::ALLOCATOR_DESC allocatorDesc = {};

        allocatorDesc.pDevice = device.Get();
        allocatorDesc.pAdapter = adapter->GetIDXGIAdapter();
        //ALLOCATOR_FLAG_DEFAULT_POOLS_NOT_ZEROED: 默认池不零化,ALLOCATOR_FLAG_MSAA_TEXTURES_ALWAYS_COMMITTED: MSAA纹理总是创建Committed资源
        allocatorDesc.Flags = D3D12MA::ALLOCATOR_FLAGS(D3D12MA::ALLOCATOR_FLAG_DEFAULT_POOLS_NOT_ZEROED | D3D12MA::ALLOCATOR_FLAG_MSAA_TEXTURES_ALWAYS_COMMITTED);

        D3D12_CHECK(D3D12MA::CreateAllocator(&allocatorDesc, &allocator));

        return true;

    }

    bool D3D12Device::WaitIdle() const
    {
        if (FAILED(device->GetDeviceRemovedReason())) { return Log::Error("D3D12 device has been removed"); }
        for (D3D12CommandQueue* queue : commandQueues)
        {
            if (!queue) { continue; }
            const uint64 fence = queue->SignalFence();
            if (!fence || !queue->WaitForFenceValue(fence))
            {
                // Pending work has no observable completion. Stop the device before releasing its resources.
                if (SUCCEEDED(device->GetDeviceRemovedReason())) { device10->RemoveDevice(); }
                return false;
            }
        }
        return true;
    }

    void D3D12Device::Exit()
    {
        WaitIdle();
        workloads.clear();
        copyWorkLoadFreeList.clear();
        for (uint32 i = 0; i < textures.size(); ++i) { ReleaseTexture(i); }
        for (uint32 i = 0; i < buffers.size(); ++i) { ReleaseBuffer(i); }
        for (D3D12SwapChain* item : swapChains) { delete item; }
        for (D3D12Shader* item : shaders) { delete item; }
        for (D3D12Sampler* item : samplers) { delete item; }
        for (D3D12TimingQueryHeap* item : queryHeaps) { delete item; }
        for (const std::pair<const uint64, D3D12GraphicsPipelineState*>& item : graphicsPipelineStateMap) { delete item.second; }
        for (const std::pair<const uint64, D3D12ComputePipelineState*>& item : computePipelineStateMap) { delete item.second; }
        for (const std::vector<D3D12CommandList*>& pool : commandLists) { for (D3D12CommandList* item : pool) { delete item; } }
        for (const std::vector<D3D12CommandAllocator*>& pool : commandAllocators) { for (D3D12CommandAllocator* item : pool) { delete item; } }
        allocator.Reset();

        delete resourceDescriptorHeap;
        delete samplerDescriptorHeap;

        for (uint32 index = 0; index < (uint32)D3D12CommandQueueType::Count; index++)
        {
            if (commandQueues[(uint32)index])
            {
                delete commandQueues[(uint32)index];
            }
        }
    }
}
