#pragma once

#include <cstdint>
#include <imgui.h>

namespace MIKU
{
    class RenderTarget;
    struct MeshThumbnailGeometry;
    struct TextureSource;

    // Scene images are borrowed from the view. Created images belong to the caller
    // until ReleaseImage, which retires them after the last UI draw has finished.
    class EditorImages
    {
    public:
        virtual ~EditorImages() = default;
        virtual ImTextureRef GetSceneImage(const RenderTarget& target) const = 0;
        virtual ImTextureRef CreateImage(const unsigned char* rgba, int width, int height) = 0;
        virtual ImTextureRef CreateTextureThumbnail(const TextureSource& source) = 0;
        virtual ImTextureRef CreateMeshThumbnail(const MeshThumbnailGeometry& geometry, std::uint32_t size) = 0;
        virtual void ReleaseImage(ImTextureRef image) = 0;
    };
}
