#pragma once

#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <filesystem>
#include <memory>

namespace MIKU
{
    namespace Video { class Encoder; }
    class EditorImages;
    class ImGuiRenderer;
    class RenderBackend;
    class Renderer;
    class RenderTarget;
    class Window;
    enum class RenderBackendResourceState;

    // Owns the main window's swap chain and optional UI compositor.
    class EditorPresentation
    {
    public:
        static std::unique_ptr<EditorPresentation> Open(Window& window, Renderer& renderer,
                                                        uint32 framesInFlight, bool withUi, bool profile = false);
        ~EditorPresentation();
        bool HasUi() const { return ui != nullptr; }
        EditorImages* GetImages() const;
        uint32 GetWidth() const { return width; }
        uint32 GetHeight() const { return height; }
        bool HasVisibleSecondaryWindow() const;
        bool WaitForSceneFrames() const;
        bool BeginFrame();
        bool DrawUi();
        bool CopyScene(const RenderTarget& scene);
        bool CaptureScene(const RenderTarget& scene, const std::filesystem::path& path) const;
        bool CaptureScene(const RenderTarget& scene, Video::Encoder& encoder) const;
        bool CaptureWindow(const std::filesystem::path& path) const;
        bool Present();

    private:
        EditorPresentation(Window& window, Renderer& renderer, RenderBackend& backend);
        bool WriteCapture(RenderBackendTextureHandle texture, RenderBackendResourceState state,
                          uint32 imageWidth, uint32 imageHeight, const std::filesystem::path& path) const;
        Window& window;
        Renderer& renderer;
        RenderBackend& backend;
        std::unique_ptr<ImGuiRenderer> ui;
        RenderBackendSwapChainHandle swapChain;
        RenderBackendTextureHandle backBuffer;
        uint32 width = 0;
        uint32 height = 0;
    };
}
