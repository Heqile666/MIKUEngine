#pragma once
#include "Rendering/Renderer/Resources/RenderResources.h"

namespace MIKU
{
    class DecodedImage;
    struct AlphaMask
    {
        int width, height;
        std::vector<std::uint8_t> values;
        static std::shared_ptr<const AlphaMask> FromImage(const DecodedImage& image);
        float Sample(glm::vec2 uv) const;
    };

    struct TextureAsset
    {
        TextureRef resource;
        std::shared_ptr<const AlphaMask> alpha;
    };
}
