#include "mikupch.h"
#include "Direct3D12RenderBackend.h"
#include "Direct3D12RenderBackendPrivate.h"

#pragma comment(lib, "d3d12.lib")//链接库

//
static constexpr GUID DXGI_DEBUG_ID_ALL = { 0xe48ae283, 0xda80, 0x490b, { 0x87, 0xe6, 0x43, 0xe9, 0xa9, 0xcf, 0xda, 0x8 } }; // DXGI_DEBUG_ALL

//这段代码定义了一个编译期常量 GUID，用于标识 DXGI 调试系统中的 DXGI 组件。
static constexpr GUID DXGI_DEBUG_ID_DXGI = { 0x25cddaa4, 0xb1c6, 0x47e1, { 0xac, 0x3e, 0x98, 0x87, 0x5b, 0x5a, 0x2e, 0x2a } }; // DXGI_DEBUG_DXGI


namespace MIKU
{
#define EXPORT_D3D12_REDIST_CONSTANT_DATA (_WIN64 && 1)

#if EXPORT_D3D12_REDIST_CONSTANT_DATA
    //导出参数告诉windows使用项目自带的d3d12
    // D3D12SDKVersion declares the SDK version of the D3D12 redistributable that the Application is targeting.
    extern "C" {_declspec(dllexport) extern const UINT D3D12SDKVersion = 614; }

    //todo
    /**
    C++ 规则：
    const int x = 10;          // 内部链接（只在本文件可见）
    int y = 20;                // 外部链接（其他文件可见）

    extern 覆盖 const 的默认行为：
    extern const int x = 10;   // 外部链接（其他文件也能看到）
    **/
    // D3D12SDKPath is a UTF-8 string that declares that D3D12Core.dll, D3D12SDKLayers.dll, and other D3D12 redist binaries are located in the subfolder D3D12 relative to the exe.
    extern "C" {_declspec(dllexport) extern const char* D3D12SDKPath = ".\\D3D12\\"; }
#endif

    bool D3D12RenderBackend::Init(const RenderBackendDesc* desc)
    {
        if (false)
        {
            //todo
#if !MIKU_CONFIGURATION_RELEASE
            const GUID experimentalFeatures[] =
            {
                D3D12ExperimentalShaderModels

            };

            if (SUCCEEDED(D3D12EnableExperimentalFeatures(_countof(experimentalFeatures), experimentalFeatures, nullptr, nullptr)))
            {
                MIKU_CORE_INFO("Agility SDK not foud");

            }

#else
            MIKU_CORE_WARN("Try to enable experimental features in the release build, ignored.");
#endif

        }
        DWORD dxgiFactoryFlags = 0;

        useDebugLayers = desc->enableDebugLayer;
        useGPUBasedValidation = useDebugLayers && desc->enableGpuValidation;
        pipelineCacheDirectory = desc->pipelineCacheDirectory ? std::filesystem::u8path(desc->pipelineCacheDirectory) : std::filesystem::path{};

        if (desc->featureCount && !desc->features) { return Log::Error("Missing required device features"); }
        for (uint32 i = 0; i < desc->featureCount; ++i)
        {
            if (desc->features[i] == RenderBackendFeature::HardwareRayTracing) { requireHardwareRayTracing = true; }
        }


        if (useDebugLayers)
        {
            Microsoft::WRL::ComPtr<ID3D12Debug> debugInterface;
            if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface))))
            {
                debugInterface->EnableDebugLayer();
                MIKU_CORE_INFO("D3D12 debug validation layer enabled");
                if (useGPUBasedValidation)
                {
                    Microsoft::WRL::ComPtr<ID3D12Debug1> debugInterface1;
                    if (SUCCEEDED(debugInterface->QueryInterface(IID_PPV_ARGS(&debugInterface1))))
                    {
                        debugInterface1->SetEnableGPUBasedValidation(true);
                        MIKU_CORE_INFO("D3D12 GPU based debug validation layer enabled");

                    }
                    else
                    {
                        MIKU_CORE_WARN("Unable to enable D3D12 GPU based debug validation layer");

                    }

                }


                /*
                    获取 DXGI 调试消息
                    读取/过滤 debug message queue
                */
                Microsoft::WRL::ComPtr<IDXGIInfoQueue> dxgiInfoQueue;
                if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(dxgiInfoQueue.GetAddressOf()))))
                {
                    /*
                        DXGI_CREATE_FACTORY_DEBUG是获取
                        swap chain 相关问题
                        adapter/factory 相关问题
                        DXGI 层错误信息
                    */
                    dxgiFactoryFlags = DXGI_CREATE_FACTORY_DEBUG;

                    /*
                        告诉 DXGI：
                        如果出现 Corruption
                        或 Error
                        或 Warning
                        那么在调试器下就触发中断。
                        DXGI_DEBUG_ID_ALL
                        表示对所有 DXGI 调试生产者生效。
                        也就是不只针对某一个模块，而是所有 DXGI 相关消息源。
                    */
                    dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ID_ALL,DXGI_INFO_QUEUE_MESSAGE_SEVERITY_CORRUPTION,true);
                    dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ID_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_ERROR, true);
                    dxgiInfoQueue->SetBreakOnSeverity(DXGI_DEBUG_ID_ALL, DXGI_INFO_QUEUE_MESSAGE_SEVERITY_WARNING, true);


                    //需要屏蔽的DXGI消息ID
                    DXGI_INFO_QUEUE_MESSAGE_ID hide[] =
                    {
                        80 /* IDXGISwapChain::GetContainingOutput: The swap chain's adapter does not control the output on which the swap chain's window resides.
                            这个 swap chain 所属的适配器，并不控制该 swap chain 窗口当前所在的输出设备（output/显示器）。
                           */,
                    };

                    /*
                    给 DXGI producer 配一个过滤规则，

                    把某些指定 ID 的消息加入 拒绝列表（DenyList），

                    从而让这些消息不要被存进 DXGI Info Queue。
                    */
                    DXGI_INFO_QUEUE_FILTER filter = {};
                    filter.DenyList.NumIDs =  _countof(hide);
                    filter.DenyList.pIDList = hide;

                    dxgiInfoQueue->AddStorageFilterEntries(DXGI_DEBUG_ID_DXGI, &filter);
                }
            }
            else
            {
                MIKU_CORE_WARN("Unable to enable D3D12 debug validation layer");

            }

        }

        dxgiLibraryHandle = LoadLibraryW(L"dxgi.dll");

        /*
            int add(int a,int b);正常函数声明
            int (*pfnAdd)(int,int)函数指针
            pfnAdd = &add;

            typedef int INT,类型是 int ,别名是 INT
            typedef int(* pfn_ADD)(int,int) ,类型是int(*)(int,int),别名是pfn_ADD

            WINAPI:
            它指定这个函数使用 Windows API 的调用约定。
            主要意义：
            参数怎么传
            谁负责清理栈
            二进制接口怎么兼容

            _COM_Outptr_ 不是 C++ 语法关键字，
            它是一个 SAL 注解（Source Annotation Language），也就是“源代码注解”。

            它主要给：
            编译器静态分析,做一些检查，如_COM_Outptr_ void 传入空指针告警等
            IDE 提示
            代码阅读者
            看用的。
            _COM_Outptr_ 只是告诉工具和程序员：
            这是一个 COM 风格的输出参数，函数会通过它返回一个接口指针。
        */
        typedef HRESULT(WINAPI* PFN_CreateDXGIFactory2)(UINT, REFIID, _COM_Outptr_ void**);

        /*
            在已经加载的 DLL 中
            按函数名字查找导出函数
            返回这个函数的地址
        */
        PFN_CreateDXGIFactory2 pfnCreateDXGIFactory2 = reinterpret_cast<PFN_CreateDXGIFactory2>(reinterpret_cast<void*>(GetProcAddress(dxgiLibraryHandle, "CreateDXGIFactory2")));
        assert(pfnCreateDXGIFactory2);

        HRESULT hr = pfnCreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&dxgiFactory));
        if (FAILED(hr))
        {
            MIKU_CORE_WARN("Error: CreateDXGIFactory2 failed!");
            return false;
        }

        Microsoft::WRL::ComPtr<IDXGIFactory5> dxgiFactory5;
        if (SUCCEEDED(dxgiFactory.As(&dxgiFactory5)))
        {
            BOOL allowTearing = FALSE;
            /*
            DXGI_FEATURE_PRESENT_ALLOW_TEARING是否可以支持无垂直同步
            */
            if (SUCCEEDED(dxgiFactory5->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof(allowTearing))))
            {
                tearingSupported = (allowTearing != FALSE)? true:false;
            }

        }
        Microsoft::WRL::ComPtr<IDXGIAdapter1> currentAdapter;
        for (uint32 adpeterIndex = 0; dxgiFactory5->EnumAdapters1(adpeterIndex, &currentAdapter) != DXGI_ERROR_NOT_FOUND ;adpeterIndex++)
        {
            if (currentAdapter)
            {
                {
                    DXGI_ADAPTER_DESC1 dxgiAdapterDesc;
                    //获取物理显卡的相关信息
                    D3D12_CHECK(currentAdapter->GetDesc1(&dxgiAdapterDesc));

                    // Description 为 WCHAR[128]（宽字符），窄字符 logger 不能直接格式化宽字符，先转成 UTF-8 窄字符串
                    char adapterName[256] = {};
                    WideCharToMultiByte(CP_UTF8, 0, dxgiAdapterDesc.Description, -1, adapterName, sizeof(adapterName), nullptr, nullptr);

                    MIKU_CORE_INFO("Found D3D12 Adapter {}: {}", adpeterIndex, adapterName);

                    MIKU_CORE_INFO("Adapter has {} MB of dedicated video memory, {}MB of dedicated system memory, and {}MB of shared system memory",
                        (uint32)(dxgiAdapterDesc.DedicatedVideoMemory / (1024 * 1024)),
                        (uint32)(dxgiAdapterDesc.DedicatedSystemMemory / (1024 * 1024)),
                        (uint32)(dxgiAdapterDesc.SharedSystemMemory / (1024 * 1024)));

                    D3D12Adapter* newAdapter = new D3D12Adapter();
                    newAdapter->adapterIndex = adpeterIndex;
                    newAdapter->desc = dxgiAdapterDesc;
                    newAdapter->dxgiAdapter = currentAdapter;

                    adapters.push_back(newAdapter);
                    numAdapters++;

                }

            }

        }
        return true;
    }

    void D3D12RenderBackend::Exit()
    {
        DestroyRenderDevices();

        // Drop our DXGI references before asking the debug layer for live objects.
        for (D3D12Adapter* adapter : adapters) { delete adapter; }
        adapters.clear();
        numAdapters = 0;
        dxgiFactory.Reset();

        if (useDebugLayers && dxgiLibraryHandle)
        {
            typedef HRESULT(WINAPI* PFN_DXGIGetDebugInterface1)(UINT, REFIID, _COM_Outptr_ void**);
            PFN_DXGIGetDebugInterface1 pfnDXGIGetDebugInterface1 = reinterpret_cast<PFN_DXGIGetDebugInterface1>(reinterpret_cast<void*>(GetProcAddress(dxgiLibraryHandle, "DXGIGetDebugInterface1")));
            if (pfnDXGIGetDebugInterface1 != nullptr)
            {
                Microsoft::WRL::ComPtr<IDXGIDebug1> debug;
                if (SUCCEEDED(pfnDXGIGetDebugInterface1(0, IID_PPV_ARGS(&debug))))
                {
                    // Report after releasing the device, command queues and factory.
                    debug->ReportLiveObjects(DXGI_DEBUG_ID_ALL, static_cast<DXGI_DEBUG_RLO_FLAGS>(
                        DXGI_DEBUG_RLO_DETAIL | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
                }
            }
        }
        if (dxgiLibraryHandle) { FreeLibrary(dxgiLibraryHandle); }
        dxgiLibraryHandle = nullptr;

    }

    void D3D12RenderBackend::Tick()
    {
        for (uint32 deviceIndex = 0; deviceIndex < numDevices; deviceIndex++)
        {
            D3D12Device* device = devices[deviceIndex];
            device->Tick();
        }
    }

    bool D3D12RenderBackend::CreateRenderDevices(PhysicalDeviceID* physicalDeviceIDs, uint32 numDevices, uint32* outDeviceMask)
    {
        if (outDeviceMask) { *outDeviceMask = 0; }
        if (adapters.empty()) { return Log::Error("No compatible DX12 adapter found"); }
        if (this->numDevices || numDevices != 1) { return Log::Error("Only one render device is supported"); }
        {
            D3D12Adapter* adapter = adapters[0];
            std::unique_ptr<D3D12Device> pendingDevice = std::make_unique<D3D12Device>(this);
            D3D12Device* device = pendingDevice.get();
            if (!device->Init(this,adapter)) { return Log::Error("D3D12 device initialization failed"); }
            devices[0] = pendingDevice.release();
            if (outDeviceMask) { *outDeviceMask = 1; }
            this->numDevices++;
        }
        return true;
    }

    void D3D12RenderBackend::DestroyRenderDevices()
    {
        for (uint32 index = 0; index < numDevices; ++index)
        {
            devices[index]->Exit();
            delete devices[index];
            devices[index] = nullptr;
        }
        numDevices = 0;
    }

    bool D3D12RenderBackend::FlushRenderDevices()
    {
        for (uint32 index = 0; index < numDevices; ++index)
        {
            if (!devices[index]->WaitIdle()) { return false; }
        }
        return true;
    }

    D3D12Device* D3D12RenderBackend::GetGraphicsDevice() const
    {
        if (!numDevices) { MIKU_CORE_ERROR("D3D12 graphics requires a render device"); return nullptr; }
        return devices[0];
    }

    D3D12CommandQueue* D3D12RenderBackend::GetGraphicsQueue() const
    {
        D3D12Device* device = GetGraphicsDevice();
        return device ? device->GetCommandQueue(D3D12CommandQueueType::Direct) : nullptr;
    }

    uint64 D3D12RenderBackend::SignalFrameCompletion()
    {
        D3D12Device* device = GetGraphicsDevice();
        return device ? device->SignalGraphicsCompletion() : 0;
    }

    bool D3D12RenderBackend::IsFrameComplete(uint64 value)
    {
        if (!value) { return true; }
        D3D12CommandQueue* queue = GetGraphicsQueue();
        if (!queue) { return false; }
        if (value > queue->lastSignaledValue) { return Log::Error("Unknown D3D12 frame completion value"); }
        const uint64 completed = queue->GetCompletedFenceValue();
        return completed != UINT64_MAX && completed >= value;
    }

    bool D3D12RenderBackend::WaitForFrameCompletion(uint64 value)
    {
        if (!value) { return true; }
        D3D12CommandQueue* queue = GetGraphicsQueue();
        if (!queue) { return false; }
        if (value > queue->lastSignaledValue) { return Log::Error("Unknown D3D12 frame completion value"); }
        return queue->WaitForFenceValue(value);
    }

    RenderBackendDeviceContext D3D12RenderBackend::GetNativeDevice()
    {
        D3D12Device* graphicsDevice = GetGraphicsDevice();
        RenderBackendDeviceContext context{};
        if (graphicsDevice) { context.device = graphicsDevice->GetID3D12Device(); }
        return context;
    }

    RenderBackend* RenderBackendCreateDirect3D12(const RenderBackendDesc* desc)
    {

        D3D12RenderBackend* d3d12Backend = new D3D12RenderBackend();
        if (!d3d12Backend->Init(desc))
        {
            delete d3d12Backend;
            return nullptr;
        }

        return d3d12Backend;

    }

    void RenderBackendDestroyDirect3D12(RenderBackend* backend)
	{
		D3D12RenderBackend* d3d12Backend = (D3D12RenderBackend*)backend;
		d3d12Backend->Exit();
		delete d3d12Backend;
	}
}
