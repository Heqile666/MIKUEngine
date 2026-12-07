#pragma once

#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <filesystem>
#include <memory>

namespace MIKU
{
    class EditorImages;
    class ImGuiRenderer;
    class RenderBackend;
    class RenderSystem;
    class SceneRenderTarget;
    class Window;
    enum class RenderBackendResourceState;

    // Owns the main window's swap chain and optional UI compositor.
    class EditorPresentation
    {
    public:
        static std::unique_ptr<EditorPresentation> Open(Window& window, RenderSystem& renderer,
                                                        uint32 framesInFlight, bool withUi);
        ~EditorPresentation();
        bool HasUi() const { return ui != nullptr; }
        EditorImages* GetImages() const;
        uint32 GetWidth() const { return width; }
        uint32 GetHeight() const { return height; }
        bool HasVisibleSecondaryWindow() const;
        bool BeginFrame();
        bool DrawUi();
        bool CopyScene(const SceneRenderTarget& scene);
        bool CaptureScene(const SceneRenderTarget& scene, const std::filesystem::path& path) const;
        bool CaptureWindow(const std::filesystem::path& path) const;
        bool Present();

    private:
        EditorPresentation(Window& window, RenderSystem& renderer, RenderBackend& backend);
        bool WriteCapture(RenderBackendTextureHandle texture, RenderBackendResourceState state,
                          uint32 imageWidth, uint32 imageHeight, const std::filesystem::path& path) const;
        Window& window;
        RenderSystem& renderer;
        RenderBackend& backend;
        std::unique_ptr<ImGuiRenderer> ui;
        RenderBackendSwapChainHandle swapChain;
        RenderBackendTextureHandle backBuffer;
        uint32 width = 0;
        uint32 height = 0;
    };
}
