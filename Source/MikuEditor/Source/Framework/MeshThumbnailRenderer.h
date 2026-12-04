#pragma once
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include <vector>

namespace MIKU
{
    class RenderBackend;
    class ShaderCollection;
    struct MeshThumbnailGeometry;

    class MeshThumbnailRenderer
    {
    public:
        MeshThumbnailRenderer(RenderBackend& backend, ShaderCollection& shaders);
        ~MeshThumbnailRenderer();
        MeshThumbnailRenderer(const MeshThumbnailRenderer&) = delete;
        MeshThumbnailRenderer& operator=(const MeshThumbnailRenderer&) = delete;

        // Submit on the render thread. The caller owns the returned shader-readable color target.
        RenderBackendTextureHandle Render(const MeshThumbnailGeometry& geometry, uint32 size);
        void CollectCompleted();

    private:
        struct Submission
        {
            RenderBackendBufferHandle vertices;
            RenderBackendTextureHandle depth, color;
            uint64 completion = 0;
        };
        void Destroy(const Submission& submission);
        RenderBackend& backend;
        ShaderCollection& shaders;
        std::vector<Submission> pending;
    };
}
