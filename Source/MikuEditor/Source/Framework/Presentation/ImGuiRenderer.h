#pragma once
#include "Framework/UI/EditorImages.h"
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <memory>
#include <optional>
#include <unordered_map>
#include <vector>

struct GLFWwindow;

namespace MIKU
{
    class RenderBackend;
    class Renderer;
    struct TextureResource;
    enum class RenderBackendTextureFormat;

    class ImGuiRenderer final : public EditorImages
    {
    public:
        ImGuiRenderer(GLFWwindow* window, Renderer& renderer, uint32 framesInFlight, RenderBackendTextureFormat targetFormat);
        static uint64 GraphicsTimestampFrequency(RenderBackend& backend, RenderBackendTextureFormat format);
        // The editor drains its graphics work before destroying the renderer or GLFW window.
        ~ImGuiRenderer() override;
        ImGuiRenderer(const ImGuiRenderer&) = delete;
        ImGuiRenderer& operator=(const ImGuiRenderer&) = delete;
        void BeginFrame();
        ImTextureRef GetSceneImage(const RenderTarget& target) const override;
        ImTextureRef CreateImage(const unsigned char* rgba, int width, int height) override;
        ImTextureRef CreateTextureThumbnail(const TextureSource& source) override;
        ImTextureRef CreateMeshThumbnail(const MeshThumbnailGeometry& geometry, std::uint32_t size) override;
        void ReleaseImage(ImTextureRef image) override;
        bool IsReady() const { return ready; }
        bool HasVisibleSecondaryWindow() const;
        bool Render(RenderBackendTextureHandle backBuffer);

    private:
        struct RetiredImage
        {
            std::unique_ptr<ImTextureData> image;
            std::optional<uint64> completion;
            RenderBackendTextureHandle rendered;
            std::shared_ptr<const TextureResource> texture;
        };
        void Shutdown();
        std::unique_ptr<ImTextureData> UploadImage(const unsigned char* rgba, int width, int height);
        bool CreateTexture(ImTextureData& image);
        void DestroyImage(ImTextureData& image);
        void DestroyRetiredImage(RetiredImage& retired);
        void CollectRetiredImages();
        Renderer& renderer;
        RenderBackend* backend;
        GLFWwindow* window;
        float currentDpi = 0.0f;
        int bufferedFrames = 0;
        uint64 lastDrawCompletion = 0;
        uintptr_t reservedSrvCpu = 0;
        uint64 reservedSrvGpu = 0;
        std::vector<std::unique_ptr<ImTextureData>> uploadedImages;
        std::unordered_map<uint64, RenderBackendTextureHandle> renderedThumbnails;
        // Identical mip payloads can share a descriptor. Keep one reference per cache entry.
        std::unordered_multimap<uint64, std::shared_ptr<const TextureResource>> textureThumbnails;
        std::vector<RetiredImage> retiredImages;
        ImGuiContext* previousContext = nullptr;
        ImGuiContext* context = nullptr;
        bool platformInitialized = false;
        bool ready = false;
        bool rendererInitialized = false;
    };
}
