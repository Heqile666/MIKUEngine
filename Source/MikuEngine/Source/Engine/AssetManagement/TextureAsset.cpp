#include "mikupch.h"
#include "TextureAsset.h"
#include "ImageDecoder.h"

namespace MIKU
{
    std::shared_ptr<const AlphaMask> AlphaMask::FromImage(const DecodedImage& image)
    {
        const size_t pixels = size_t(image.GetWidth()) * image.GetHeight();
        const unsigned char* rgba = image.Data();
        size_t pixel = 0;
        while (pixel < pixels && rgba[4 * pixel + 3] == 255) { ++pixel; }
        if (pixel == pixels) { return {}; }
        std::shared_ptr<AlphaMask> mask = std::make_shared<AlphaMask>();
        mask->width = image.GetWidth();
        mask->height = image.GetHeight();
        mask->values.resize(pixels, 255);
        for (; pixel < pixels; ++pixel) { mask->values[pixel] = rgba[4 * pixel + 3]; }
        return mask;
    }

    float AlphaMask::Sample(glm::vec2 uv) const
    {
        const glm::vec2 pixel = glm::fract(uv) * glm::vec2(width, height) - 0.5f;
        const glm::ivec2 base(glm::floor(pixel));
        const glm::vec2 fraction = glm::fract(pixel);
        const auto value = [&](int x, int y)
        { return values[size_t((y + height) % height) * width + (x + width) % width] / 255.0f; };
        return glm::mix(glm::mix(value(base.x, base.y), value(base.x + 1, base.y), fraction.x),
                        glm::mix(value(base.x, base.y + 1), value(base.x + 1, base.y + 1), fraction.x), fraction.y);
    }
}
