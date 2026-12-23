#include "EditorPresentation.h"
#include "Engine/Media/VideoCodec.h"
#include "ImGuiRenderer.h"
#include "Framework/Platform/WindowSystem.h"
#include "Rendering/Renderer/Renderer.h"
#include "Foundation/Log/Log.h"
#include "Rendering/RenderBackend/RenderBackendInterface.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include <stb_image_write.h>
#include <cstdio>

namespace MIKU
{
    EditorPresentation::EditorPresentation(Window& window, Renderer& renderer, RenderBackend& backend)
        : window(window), renderer(renderer), backend(backend) {}

    std::unique_ptr<EditorPresentation> EditorPresentation::Open(Window& window, Renderer& renderer,
                                                               uint32 framesInFlight, bool withUi, bool profile)
    {
        RenderBackend* backend = renderer.GetRenderBackend();
        if (!backend) { Log::Error("Initialize the renderer before opening a presentation window"); return nullptr; }
        std::unique_ptr<EditorPresentation> output(new EditorPresentation(window, renderer, *backend));
        RenderBackendSwapChainDesc desc{};
        desc.width = window.GetWidth();
        desc.height = window.GetHeight();
        desc.windowHandle = window.GetNativeHandle();
        desc.vsync = true;
        desc.format = RenderBackendTextureFormat::R8G8B8A8Unorm;
        output->swapChain = backend->CreateSwapChain(&desc);
        if (!output->swapChain) { Log::Error("Cannot create the editor swap chain"); return nullptr; }
        if (profile) { renderer.EnableViewTiming(ImGuiRenderer::GraphicsTimestampFrequency(*backend, desc.format)); }
        output->width = desc.width;
        output->height = desc.height;
        if (withUi)
        {
            output->ui = std::make_unique<ImGuiRenderer>(window.GetGLFWwindow(), renderer, framesInFlight, desc.format);
            if (!output->ui->IsReady()) { return nullptr; }
        }
        return output;
    }

    EditorPresentation::~EditorPresentation()
    {
        if (!swapChain) { return; }
        // Both the main compositor and detached platform windows use the graphics queue.
        WaitForSceneFrames();
        ui.reset();
        backend.DestroySwapChain(swapChain);
    }

    EditorImages* EditorPresentation::GetImages() const { return ui.get(); }

    bool EditorPresentation::WaitForSceneFrames() const { return backend.FlushRenderDevices(); }

    bool EditorPresentation::HasVisibleSecondaryWindow() const
    {
        return ui && ui->HasVisibleSecondaryWindow();
    }

    bool EditorPresentation::BeginFrame()
    {
        backBuffer = {};
        if (window.GetState() != WindowState::Minimized)
        {
            if (width != window.GetWidth() || height != window.GetHeight())
            {
                width = window.GetWidth();
                height = window.GetHeight();
                backend.ResizeSwapChain(swapChain, &width, &height);
            }
            backBuffer = backend.GetActiveSwapChainBuffer(swapChain);
            if (!backBuffer) { return Log::Error("No active editor swap chain buffer"); }
        }
        if (ui) { ui->BeginFrame(); }
        return true;
    }

    bool EditorPresentation::DrawUi()
    {
        return ui && ui->Render(backBuffer);
    }

    bool EditorPresentation::CopyScene(const RenderTarget& scene)
    {
        return backBuffer && renderer.CopyDisplayToSwapChain(scene, swapChain);
    }

    bool EditorPresentation::Present()
    {
        if (!backBuffer) { return true; } // Only detached windows were drawn.
        if (!backend.PresentSwapChain(swapChain)) { return Log::Error("Editor swap chain presentation failed"); }
        backBuffer = {};
        return true;
    }

    bool EditorPresentation::CaptureScene(const RenderTarget& scene, const std::filesystem::path& path) const
    {
        return scene.IsValid() && WriteCapture(scene.GetHandle(), RenderBackendResourceState::ShaderResource,
                                               scene.GetWidth(), scene.GetHeight(), path);
    }

    bool EditorPresentation::CaptureScene(const RenderTarget& scene, Video::Encoder& encoder) const
    {
        if (!scene.IsValid()) { return Log::Error("Invalid scene target for video capture"); }
        void* pixels = nullptr;
        backend.GetTextureReadbackData(scene.GetHandle(), &pixels, RenderBackendResourceState::ShaderResource);
        if (!pixels) { return Log::Error("Cannot read scene pixels for video capture"); }
        try { encoder.Write(pixels, scene.GetWidth(), scene.GetHeight()); }
        catch (const std::exception& e) { return Log::Error(e.what()); }
        return true;
    }

    bool EditorPresentation::CaptureWindow(const std::filesystem::path& path) const
    {
        return backBuffer && WriteCapture(backBuffer, RenderBackendResourceState::Present, width, height, path);
    }

    bool EditorPresentation::WriteCapture(RenderBackendTextureHandle texture, RenderBackendResourceState state,
                                         uint32 imageWidth, uint32 imageHeight, const std::filesystem::path& path) const
    {
        std::error_code ec;
        if (std::filesystem::exists(path, ec)) { return Log::Error("Capture path already exists: " + path.u8string()); }
        if (ec) { return Log::Error("Cannot inspect capture file: " + ec.message()); }
        if (path.has_parent_path()) { std::filesystem::create_directories(path.parent_path(), ec); }
        if (ec) { return Log::Error("Cannot create capture directory: " + ec.message()); }
        void* pixels = nullptr;
        backend.GetTextureReadbackData(texture, &pixels, state);
        if (!pixels) { return Log::Error("Cannot read pixels for " + path.u8string()); }
        FILE* output = nullptr;
        if (_wfopen_s(&output, path.c_str(), L"wbx") != 0) { return Log::Error("Cannot create capture: " + path.u8string()); }
        stbi_write_func* const write = [](void* target, void* data, int size) {
            std::fwrite(data, 1, static_cast<size_t>(size), static_cast<FILE*>(target));
        };
        const bool encoded = stbi_write_png_to_func(write, output, int(imageWidth), int(imageHeight), 4, pixels, int(imageWidth * 4)) != 0;
        const bool written = !std::ferror(output);
        if (std::fclose(output) != 0 || !encoded || !written)
        {
            std::filesystem::remove(path, ec);
            return Log::Error("Cannot write capture: " + path.u8string());
        }
        MIKU_CORE_INFO("Frame captured: {}", path.u8string());
        return true;
    }
}
