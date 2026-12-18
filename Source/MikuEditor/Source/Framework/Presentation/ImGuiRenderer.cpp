#include "ImGuiRenderer.h"
#include "Framework/UI/EditorTheme.h"
#include "Rendering/Renderer/Renderer.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include "Rendering/RenderGraph/RenderGraphResourcePool.h"
#include "Rendering/RenderBackend/Interop/D3D12GraphicsInterop.h"
#include <imgui.h>
#include <backends/imgui_impl_dx12.h>
#include <backends/imgui_impl_glfw.h>
#include <GLFW/glfw3.h>
#include "Rendering/RenderBackend/RenderBackendInterface.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <utility>
#include "Foundation/Log/Log.h"

namespace MIKU
{
    uint64 ImGuiRenderer::GraphicsTimestampFrequency(RenderBackend& backend, RenderBackendTextureFormat format)
    {
        const D3D12GraphicsInterop graphics = GetD3D12GraphicsInterop(backend, format);
        UINT64 frequency = 0;
        return graphics.queue && SUCCEEDED(graphics.queue->GetTimestampFrequency(&frequency)) ? frequency : 0;
    }

    ImGuiRenderer::ImGuiRenderer(GLFWwindow* window, Renderer& renderer, uint32 framesInFlight, RenderBackendTextureFormat targetFormat)
        : renderer(renderer), backend(renderer.GetRenderBackend()), window(window), previousContext(ImGui::GetCurrentContext())
    {
        if (!backend) { Log::Error("ImGui requires an initialized renderer"); return; }
        if (!window || !framesInFlight || framesInFlight > static_cast<uint32>((std::numeric_limits<int>::max)()))
        { Log::Error("ImGui requires a window and a valid frame slot count"); return; }
        // The secondary flip-model swap chains require at least two buffers, even
        // when the engine is configured to wait after every submitted frame.
        bufferedFrames = (std::max)(2, static_cast<int>(framesInFlight));
        const D3D12GraphicsInterop graphics = GetD3D12GraphicsInterop(*backend, targetFormat);
        if (!graphics.device || !graphics.queue || !graphics.resourceHeap) { Log::Error("DX12 graphics interop is unavailable"); return; }
        IMGUI_CHECKVERSION();
        context = ImGui::CreateContext();
        ImGui::SetCurrentContext(context);
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigWindowsMoveFromTitleBarOnly = true;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_ViewportsEnable;
        io.ConfigDpiScaleFonts = true;
        io.ConfigDpiScaleViewports = true;
        io.IniFilename = nullptr;
        LoadEditorFonts(io);

        platformInitialized = ImGui_ImplGlfw_InitForOther(window, true);
        if (!platformInitialized) { Log::Error("Cannot initialize the ImGui GLFW backend"); return; }

        ImGui_ImplDX12_InitInfo init;
        init.Device = graphics.device;
        init.CommandQueue = graphics.queue;
        init.NumFramesInFlight = bufferedFrames;
        init.RTVFormat = graphics.targetFormat;
        init.DSVFormat = DXGI_FORMAT_UNKNOWN;
        init.SrvDescriptorHeap = graphics.resourceHeap;
        init.UserData = this;
        init.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* cpu, D3D12_GPU_DESCRIPTOR_HANDLE* gpu)
        {
            ImGuiRenderer& uiRenderer = *static_cast<ImGuiRenderer*>(info->UserData);
            cpu->ptr = std::exchange(uiRenderer.reservedSrvCpu, uintptr_t{});
            gpu->ptr = std::exchange(uiRenderer.reservedSrvGpu, uint64{});
        };
        init.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE)
        {
            ReleaseD3D12ResourceDescriptor(*static_cast<ImGuiRenderer*>(info->UserData)->backend, cpu);
        };
        rendererInitialized = ImGui_ImplDX12_Init(&init);
        if (!rendererInitialized || !ImGui_ImplDX12_CreateDeviceObjects())
        { Log::Error("Cannot initialize the ImGui DX12 renderer"); return; }
        ready = true;
    }

    ImGuiRenderer::~ImGuiRenderer() { Shutdown(); }

    bool ImGuiRenderer::HasVisibleSecondaryWindow() const
    {
        ImGui::SetCurrentContext(context);
        const ImVector<ImGuiViewport*>& viewports = ImGui::GetPlatformIO().Viewports;
        for (int i = 1; i < viewports.Size; ++i)
        {
            GLFWwindow* platformWindow = static_cast<GLFWwindow*>(viewports[i]->PlatformHandle);
            if (platformWindow && glfwGetWindowAttrib(platformWindow, GLFW_VISIBLE) &&
                !glfwGetWindowAttrib(platformWindow, GLFW_ICONIFIED)) { return true; }
        }
        return false;
    }

    void ImGuiRenderer::Shutdown()
    {
        if (!context) { return; }
        ImGui::SetCurrentContext(context);
        if (rendererInitialized)
        {
            for (const std::unique_ptr<ImTextureData>& image : uploadedImages) { DestroyImage(*image); }
            for (const std::pair<const uint64, RenderBackendTextureHandle>& entry : renderedThumbnails)
            { backend->DestroyTexture(entry.second); }
            for (RetiredImage& old : retiredImages) { DestroyRetiredImage(old); }
            ImGui_ImplDX12_Shutdown();
        }
        if (platformInitialized) { ImGui_ImplGlfw_Shutdown(); }
        ImGui::DestroyContext(context);
        ImGui::SetCurrentContext(previousContext);
    }

    void ImGuiRenderer::BeginFrame()
    {
        ImGui::SetCurrentContext(context);
        CollectRetiredImages();
        const float dpi = ImGui_ImplGlfw_GetContentScaleForWindow(window);
        if (dpi > 0 && dpi != currentDpi)
        {
            ApplyEditorTheme(ImGui::GetStyle(), dpi);
            currentDpi = dpi;
        }
        ImGui_ImplDX12_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    ImTextureRef ImGuiRenderer::GetSceneImage(const RenderTarget& target) const
    {
        return ready && target.IsValid() ? ImTextureRef(GetD3D12TextureSRV(*backend, target.GetHandle()).ptr) : ImTextureRef{};
    }

    std::unique_ptr<ImTextureData> ImGuiRenderer::UploadImage(const unsigned char* rgba, int width, int height)
    {
        ImGui::SetCurrentContext(context);
        if (!rgba || width <= 0 || height <= 0 || width > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION ||
            height > D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION || width > (std::numeric_limits<int>::max)() / 4 / height)
        { Log::Error("Invalid RGBA preview dimensions"); return nullptr; }
        std::unique_ptr<ImTextureData> image = std::make_unique<ImTextureData>();
        image->Create(ImTextureFormat_RGBA32, width, height);
        std::memcpy(image->GetPixels(), rgba, static_cast<size_t>(width) * height * 4);
        if (!CreateTexture(*image))
        {
            DestroyImage(*image);
            Log::Error("Cannot upload ImGui preview texture");
            return nullptr;
        }
        return image;
    }

    bool ImGuiRenderer::CreateTexture(ImTextureData& image)
    {
        // ImGui's allocation callback cannot signal exhaustion. Reserve the SRV before entering its DX12 upload.
        D3D12_CPU_DESCRIPTOR_HANDLE cpu{};
        D3D12_GPU_DESCRIPTOR_HANDLE gpu{};
        if (!AllocateD3D12ResourceDescriptor(*backend, cpu, gpu)) { return false; }
        reservedSrvCpu = cpu.ptr;
        reservedSrvGpu = gpu.ptr;
        ImGui_ImplDX12_UpdateTexture(&image);
        if (reservedSrvCpu)
        {
            ReleaseD3D12ResourceDescriptor(*backend, cpu);
            reservedSrvCpu = 0;
            reservedSrvGpu = 0;
            return false;
        }
        return image.Status == ImTextureStatus_OK;
    }

    ImTextureRef ImGuiRenderer::CreateImage(const unsigned char* rgba, int width, int height)
    {
        if (!ready) { return {}; }
        std::unique_ptr<ImTextureData> image = UploadImage(rgba, width, height);
        if (!image) { return {}; }
        uploadedImages.push_back(std::move(image));
        return uploadedImages.back()->GetTexRef();
    }

    ImTextureRef ImGuiRenderer::CreateTextureThumbnail(const TextureSource& source)
    {
        if (!ready || source.type != TextureDimension::Texture2D) { return {}; }
        auto texture = renderer.GetResources().Texture("Texture thumbnail", source);
        if (!texture) { return {}; }
        const ImTextureRef reference(GetD3D12TextureSRV(*backend, texture->view->GetHandle()).ptr);
        if (reference.GetTexID() == ImTextureID_Invalid) { return {}; }
        textureThumbnails.emplace(reference.GetTexID(), std::move(texture));
        return reference;
    }

    ImTextureRef ImGuiRenderer::CreateMeshThumbnail(const MeshThumbnailGeometry& geometry, std::uint32_t size)
    {
        if (!ready) { return {}; }
        const RenderBackendTextureHandle texture = renderer.RenderMeshThumbnail(geometry, size);
        if (!texture) { return {}; }
        const ImTextureRef reference(GetD3D12TextureSRV(*backend, texture).ptr);
        if (reference.GetTexID() == ImTextureID_Invalid)
        {
            retiredImages.push_back({nullptr, std::nullopt, texture});
            Log::Error("Cannot sample the rendered mesh thumbnail");
            return {};
        }
        renderedThumbnails.emplace(reference.GetTexID(), texture);
        return reference;
    }

    void ImGuiRenderer::ReleaseImage(ImTextureRef texture)
    {
        if (!texture._TexData)
        {
            const auto thumbnail = textureThumbnails.find(texture.GetTexID());
            if (thumbnail != textureThumbnails.end())
            {
                retiredImages.push_back({nullptr, std::nullopt, {}, std::move(thumbnail->second)});
                textureThumbnails.erase(thumbnail);
                return;
            }
            const auto found = renderedThumbnails.find(texture.GetTexID());
            if (found != renderedThumbnails.end())
            {
                retiredImages.push_back({nullptr, std::nullopt, found->second});
                renderedThumbnails.erase(found);
            }
            return;
        }
        const std::vector<std::unique_ptr<ImTextureData>>::iterator it = std::find_if(
            uploadedImages.begin(), uploadedImages.end(), [&](const std::unique_ptr<ImTextureData>& image) { return image.get() == texture._TexData; });
        if (it == uploadedImages.end()) { return; }
        retiredImages.reserve(retiredImages.size() + 1);
        retiredImages.push_back({std::move(*it), std::nullopt, {}});
        uploadedImages.erase(it);
    }

    void ImGuiRenderer::DestroyImage(ImTextureData& image)
    {
        if (!image.BackendUserData) { return; }
        // Only called after the final draw's fence, or after the editor's shutdown flush.
        image.UnusedFrames = bufferedFrames;
        image.SetStatus(ImTextureStatus_WantDestroy);
        ImGui_ImplDX12_UpdateTexture(&image);
    }

    void ImGuiRenderer::DestroyRetiredImage(RetiredImage& retired)
    {
        if (retired.image) { DestroyImage(*retired.image); }
        if (retired.rendered) { backend->DestroyTexture(retired.rendered); }
    }

    void ImGuiRenderer::CollectRetiredImages()
    {
        for (std::vector<RetiredImage>::iterator it = retiredImages.begin(); it != retiredImages.end();)
        {
            if (!it->completion || !backend->IsFrameComplete(*it->completion)) { ++it; continue; }
            DestroyRetiredImage(*it);
            it = retiredImages.erase(it);
        }
    }

    struct ViewportDrawCount
    {
        ImGuiViewport* viewport;
        uint64* total;
    };

    // The DX12 backend issues one indexed draw for each ordinary command with a
    // nonempty framebuffer clip rectangle. Running at the end of its draw stream
    // also handles a skipped frame or a failed vertex/index-buffer upload.
    static void CountRenderedUiCommands(const ImDrawList*, const ImDrawCmd* callback)
    {
        const ViewportDrawCount& frame = *static_cast<const ViewportDrawCount*>(callback->UserCallbackData);
        const ImDrawData& data = *frame.viewport->DrawData;
        for (const ImDrawList* list : data.CmdLists)
        {
            for (const ImDrawCmd& command : list->CmdBuffer)
            {
                const ImVec4& clip = command.ClipRect;
                const float left = (clip.x - data.DisplayPos.x) * data.FramebufferScale.x;
                const float top = (clip.y - data.DisplayPos.y) * data.FramebufferScale.y;
                const float right = (clip.z - data.DisplayPos.x) * data.FramebufferScale.x;
                const float bottom = (clip.w - data.DisplayPos.y) * data.FramebufferScale.y;
                if (!command.UserCallback && right > left && bottom > top) { ++*frame.total; }
            }
        }
    }

    bool ImGuiRenderer::Render(RenderBackendTextureHandle backBuffer)
    {
        ImGui::SetCurrentContext(context);
        // EndFrame publishes this frame's active viewports, including windows detached by a drag.
        ImGui::EndFrame();
        uint64 drawCalls = 0;
        for (ImGuiViewport* viewport : ImGui::GetPlatformIO().Viewports)
        {
            ViewportDrawCount counter{viewport, &drawCalls};
            ImGui::GetForegroundDrawList(viewport)->AddCallback(CountRenderedUiCommands, &counter, sizeof(counter));
        }
        ImGui::Render();
        for (ImTextureData* image : ImGui::GetPlatformIO().Textures)
        {
            if (image->Status == ImTextureStatus_WantCreate && !CreateTexture(*image))
            { return Log::Error("Cannot upload an ImGui atlas texture"); }
        }
        // The secondary DX12 swap chains submit to the same graphics queue as the
        // main window. Its submission fence therefore covers every UI texture use.
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        ImDrawData* data = ImGui::GetDrawData();
        if (backBuffer && data && data->DisplaySize.x > 0.0f && data->DisplaySize.y > 0.0f)
        {
            const ImVec4& background = ImGui::GetStyleColorVec4(ImGuiCol_DockingEmptyBg);
            const float clearColor[]{background.x, background.y, background.z, 1.0f};
            lastDrawCompletion = DrawD3D12BackBuffer(*backend, backBuffer, clearColor, [](ID3D12GraphicsCommandList* commands, void* drawData)
            {
                ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commands);
                return *static_cast<uint64*>(drawData);
            }, &drawCalls);
        }
        else { lastDrawCompletion = FinishD3D12ExternalDraws(*backend, drawCalls); }
        if (!lastDrawCompletion) { return Log::Error("Cannot submit the ImGui draw"); }
        for (RetiredImage& old : retiredImages)
        {
            if (!old.completion) { old.completion = lastDrawCompletion; }
        }
        return true;
    }
}
