#pragma once
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <memory>

namespace MIKU
{
    class RenderGraphPersistentTexture;
    class RenderGraphResourcePool;
    class RenderSystem;
    struct SceneViewDescription;
    class SceneViewState;

    // Owns an opaque scene output while its RenderSystem is alive. Intermediate alpha is private.
    // Reset before shutting the renderer down.
    class SceneRenderTarget
    {
    public:
        SceneRenderTarget();
        ~SceneRenderTarget();
        SceneRenderTarget(const SceneRenderTarget&) = delete;
        SceneRenderTarget& operator=(const SceneRenderTarget&) = delete;

        bool IsValid() const { return texture != nullptr; }
        uint32 GetWidth() const;
        uint32 GetHeight() const;
        RenderBackendTextureHandle GetHandle() const;
        void Reset();

    private:
        friend class RenderSystem;
        friend struct SceneViewDescription;
        bool Resize(RenderGraphResourcePool& pool, uint32 width, uint32 height, const char* name);
        RenderGraphResourcePool* owner = nullptr;
        RenderGraphPersistentTexture* texture = nullptr;
        std::unique_ptr<SceneViewState> viewState;
    };
}
