#pragma once
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

struct GLFWwindow;
struct ImGuiContext;
struct ImTextureData;
struct ImTextureRef;

namespace MIKU
{
    class RenderBackend;
    enum class RenderBackendTextureFormat;

    class ImGuiRenderer
    {
    public:
        ImGuiRenderer(GLFWwindow* window, RenderBackend& backend, uint32 framesInFlight, RenderBackendTextureFormat targetFormat);
        // The editor drains its graphics work before destroying the renderer or GLFW window.
        ~ImGuiRenderer();
        ImGuiRenderer(const ImGuiRenderer&) = delete;
        ImGuiRenderer& operator=(const ImGuiRenderer&) = delete;
        void BeginFrame();
        ImTextureRef GetSceneTexture(RenderBackendTextureHandle texture) const;
        ImTextureRef SetPreviewImage(const unsigned char* rgba, int width, int height);
        ImTextureRef CreateThumbnail(const unsigned char* rgba, int width, int height);
        // Takes ownership of an offscreen texture already submitted on the graphics queue.
        ImTextureRef AdoptThumbnail(RenderBackendTextureHandle texture);
        void ReleaseThumbnail(ImTextureRef texture);
        bool IsReady() const { return ready; }
        bool HasVisibleSecondaryWindow() const;
        bool Render(RenderBackendTextureHandle backBuffer);

    private:
        struct RetiredPreview
        {
            std::unique_ptr<ImTextureData> image;
            std::optional<uint64> completion;
            RenderBackendTextureHandle rendered;
        };
        void Shutdown();
        std::unique_ptr<ImTextureData> UploadImage(const unsigned char* rgba, int width, int height);
        bool CreateTexture(ImTextureData& image);
        void DestroyPreview(ImTextureData& image);
        void DestroyRetiredPreview(RetiredPreview& retired);
        void CollectPreviews();
        RenderBackend& backend;
        GLFWwindow* window;
        float currentDpi = 0.0f;
        int bufferedFrames = 0;
        uint64 lastDrawCompletion = 0;
        uintptr_t reservedSrvCpu = 0;
        uint64 reservedSrvGpu = 0;
        std::unique_ptr<ImTextureData> preview;
        std::vector<std::unique_ptr<ImTextureData>> thumbnails;
        std::unordered_map<uint64, RenderBackendTextureHandle> renderedThumbnails;
        std::vector<RetiredPreview> retiredPreviews;
        ImGuiContext* previousContext = nullptr;
        ImGuiContext* context = nullptr;
        bool platformInitialized = false;
        bool ready = false;
        bool rendererInitialized = false;
    };
}
