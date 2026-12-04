#include "mikupch.h"
#include "Direct3D12RenderBackendPrivate.h"

namespace MIKU
{
    uint32 D3D12Device::CreateD3D12SwapChain(const RenderBackendSwapChainDesc* desc)
    {
        D3D12SwapChain* swapChain = new D3D12SwapChain();

        ID3D12CommandQueue* commandQueue = GetCommandQueue(D3D12CommandQueueType::Direct)->GetID3D12CommandQueue();

        HWND windowHandle = (HWND)desc->windowHandle;

        /*
        允许应用程序在全屏时切换显示模式（分辨率、刷新率）和硬件显示器相关。
        */
        UINT swapChainFlags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;


        if (backend->IsTearingSupported())
        {
            swapChainFlags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

        }

        DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
        swapChainDesc.Width = desc->width;
        swapChainDesc.Height = desc->height;
        swapChainDesc.Format = ConvertToDXGIFormat(desc->format);
        swapChainDesc.Stereo = false; //是否支持立体3D(VR)
        swapChainDesc.SampleDesc.Count = 1; //MSAA采样次数
        swapChainDesc.SampleDesc.Quality = 0; //MSAA采样点分布，Quality 越高，采样点分布越优化，效果越好
        swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT | DXGI_USAGE_SHADER_INPUT;
        swapChainDesc.BufferCount = desc->numBuffers;
        swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; //交换前后缓冲区的指针用于呈现在显示器上
        swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_IGNORE; //交换链的 Alpha 通道要不要参与与桌面的混合？就是你的桌面画面
        swapChainDesc.Flags = swapChainFlags;
        swapChainDesc.Scaling = DXGI_SCALING_STRETCH;//把画面拉伸填满整个窗口window创建的那个渲染窗口


        //全局描述
        DXGI_SWAP_CHAIN_FULLSCREEN_DESC fullscreenDesc = {};
        fullscreenDesc.Windowed = true;//以窗口模式创建

        D3D12_CHECK(backend->GetIDXGIFactory()->CreateSwapChainForHwnd(
            commandQueue,
            windowHandle,
            &swapChainDesc,
            &fullscreenDesc,
            nullptr,//限制画面输出到哪个显示器
            &swapChain->dxgiSwapChain1
        ));

        swapChain->width = swapChainDesc.Width;
        swapChain->height = swapChainDesc.Height;
        swapChain->format = swapChainDesc.Format;
        swapChain->numBuffers = swapChainDesc.BufferCount;
        swapChain->vsyncEnabled = desc->vsync;
        swapChain->windowed = fullscreenDesc.Windowed;

        if (swapChain->dxgiSwapChain1)
        {
            D3D12_CHECK(swapChain->dxgiSwapChain1->QueryInterface(IID_PPV_ARGS(&swapChain->dxgiSwapChain2)));
            D3D12_CHECK(swapChain->dxgiSwapChain1->QueryInterface(IID_PPV_ARGS(&swapChain->dxgiSwapChain3)));
            D3D12_CHECK(swapChain->dxgiSwapChain1->QueryInterface(IID_PPV_ARGS(&swapChain->dxgiSwapChain4)));
        }

        //设置色彩空间
        DXGI_COLOR_SPACE_TYPE colorSpace = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709;

        UINT colorSpaceSupport = 0;
        if (SUCCEEDED(swapChain->dxgiSwapChain4->CheckColorSpaceSupport(colorSpace, &colorSpaceSupport)))
        {
            //DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT 这个色彩空间可以用于present
            if (colorSpaceSupport& DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT)
            {
                if (SUCCEEDED(swapChain->dxgiSwapChain4->SetColorSpace1(colorSpace)))
                {
                    switch (colorSpace)
                    {
                    default:
                    case DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709:
                        break;
                    case DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709:
                        break;
                    case DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020:
                        break;
                    }

                }

            }

        }

        for (uint32 i = 0; i < desc->numBuffers; i++)
        {
            D3D12Texture* texture = new D3D12Texture();
            texture->width = swapChainDesc.Width;
            texture->height = swapChainDesc.Height;
            texture->depth = 1;
            texture->format = swapChainDesc.Format;
            texture->arraySize = 1;
            texture->mipLevels = 1;
            texture->t = RenderBackendTextureType::Texture2D;
            texture->initialState = RenderBackendResourceState::Present;
            texture->allocation = nullptr;
            texture->isSwapChainBuffer = true;
            texture->clearValue.Format = swapChainDesc.Format;
            texture->clearValue.Color[0] = 0.08f;
            texture->clearValue.Color[1] = 0.10f;
            texture->clearValue.Color[2] = 0.13f;
            texture->clearValue.Color[3] = 1.0f;
            D3D12_CHECK(swapChain->dxgiSwapChain4->GetBuffer(i,IID_PPV_ARGS(&texture->resource)));
            D3D12_CHECK(texture->resource->SetName(L"SwapChainBuffer"));

            texture->renderTargetViews.resize(1);
            texture->renderTargetViews[0] = new D3D12RenderTargetView();
            texture->renderTargetViews[0]->descriptor = rtvDescriptorAllocator.Allocate();
            device->CreateRenderTargetView(
                texture->GetID3D12Resource(),
                nullptr,
                texture->renderTargetViews[0]->descriptor);

            texture->debugName = "SwapChainBuffer";

            uint32 textureIndex = AllocateTexture();
            delete textures[textureIndex];
            textures[textureIndex] = texture;
            swapChain->buffers[i] = backend->handleManager.Allocate<RenderBackendTextureHandle>(~0u);
            SetRenderBackendHandleRepresentation(swapChain->buffers[i].GetIndex(), textureIndex);
        }
        uint32 index = (uint32)swapChains.size();
        swapChains.emplace_back(swapChain);
        return index;
    }

    RenderBackendSwapChainHandle D3D12RenderBackend::CreateSwapChain(const RenderBackendSwapChainDesc *desc)
    {
        D3D12Device* device = devices[0];
        uint32 index = device->CreateD3D12SwapChain(desc);

        RenderBackendSwapChainHandle handle = handleManager.Allocate<RenderBackendSwapChainHandle>();
        device->SetRenderBackendHandleRepresentation(handle.GetIndex(), index);
        return handle;
    }

    void D3D12RenderBackend::DestroySwapChain(RenderBackendSwapChainHandle handle)
    {
        if (!handle || !numDevices) { return; }
        D3D12Device* device = devices[0];
        if (!device->WaitIdle()) { return; }
        uint32 index = device->handleRepresentations.at(handle.GetIndex());
        D3D12SwapChain* swapChain = device->swapChains[index];
        for (uint32 i = 0; i < swapChain->numBuffers; ++i)
        {
            const RenderBackendTextureHandle textureHandle = swapChain->buffers[i];
            device->ReleaseTexture(device->handleRepresentations.at(textureHandle.GetIndex()));
            device->handleRepresentations.erase(textureHandle.GetIndex());
            handleManager.Free(textureHandle);
        }
        delete swapChain;
        device->swapChains[index] = nullptr;
        device->handleRepresentations.erase(handle.GetIndex());
        handleManager.Free(handle);
    }

    void D3D12RenderBackend::ResizeSwapChain(RenderBackendSwapChainHandle hanlde,uint32* width,uint32* height)
    {
        D3D12Device* device = devices[0];
        D3D12SwapChain* swapChain = device->GetSwapChain(hanlde);

        if (!device->WaitIdle()) { return; }

        swapChain->width = *width;
        swapChain->height = *height;

        UINT swapChainFlags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        if (device->backend->IsTearingSupported())
        {
            swapChainFlags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;

        }

        for (uint32 i = 0; i < swapChain->numBuffers; i++)
        {
            D3D12Texture* texture = device->GetTexture(swapChain->buffers[i]);
            texture->resource = nullptr;
        }

        D3D12_CHECK(swapChain->GetIDXGISwapChain4()->ResizeBuffers(
            swapChain->numBuffers,
            swapChain->width,
            swapChain->height,
            swapChain->format,
            swapChainFlags
        ));

        for (uint32 i = 0; i < swapChain->numBuffers; i++)
        {
            D3D12Texture* texture = device->GetTexture(swapChain->buffers[i]);
            texture->width = swapChain->width;
            texture->height = swapChain->height;
            D3D12_CHECK(swapChain->dxgiSwapChain4->GetBuffer(i, IID_PPV_ARGS(&texture->resource)));
            D3D12_CHECK(texture->resource->SetName(L"SwapChainBuffer"));
            device->GetID3D12Device()->CreateRenderTargetView(
                texture->GetID3D12Resource(),
                nullptr,
                texture->GetRenderTargetView(0)->descriptor);
        }
    }

    bool D3D12RenderBackend::PresentSwapChain(RenderBackendSwapChainHandle handle)
    {   //todo
        //OPTICK_EVENT();

        D3D12Device* device = devices[0];
        D3D12SwapChain* swapChain = device->GetSwapChain(handle);

        const UINT presentSyncInterval = swapChain->vsyncEnabled ? 1 : 0;

        UINT presentFlags = 0;
        if (IsTearingSupported() && swapChain->windowed && presentSyncInterval == 0)
        {
            presentFlags |= DXGI_PRESENT_ALLOW_TEARING;
        }

        // DXGI presents on the direct queue supplied to CreateSwapChainForHwnd. The
        // frame ring waits for CPU-owned resources when their slot is acquired again.
        return SUCCEEDED(swapChain->GetIDXGISwapChain4()->Present(presentSyncInterval, presentFlags));
    }

    RenderBackendTextureHandle D3D12RenderBackend::GetActiveSwapChainBuffer(RenderBackendSwapChainHandle handle)
    {
        D3D12Device* device = devices[0];
        D3D12SwapChain* swapChain = device->GetSwapChain(handle);
        return swapChain->buffers[swapChain->GetCurrentBackBufferIndex()];
    }
}
