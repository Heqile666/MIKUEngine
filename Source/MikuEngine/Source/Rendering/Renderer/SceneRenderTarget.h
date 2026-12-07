#pragma once
#include "Rendering/RenderBackend/RenderBackendHandles.h"

namespace MIKU
{
    class RenderGraphPersistentTexture;
    class RenderGraphResourcePool;
    class RenderSystem;
    struct SceneViewDescription;

    // Owns a scene output while its RenderSystem is alive. Reset before shutting the renderer down.
    class SceneRenderTarget
    {
    public:
        SceneRenderTarget() = default;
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
    };
}
