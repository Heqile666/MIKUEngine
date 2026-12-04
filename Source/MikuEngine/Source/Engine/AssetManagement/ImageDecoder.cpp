#include "mikupch.h"
#include "ImageDecoder.h"
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_TGA
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#define STBI_WINDOWS_UTF8
#include <stb_image.h>
#include <limits>

namespace MIKU
{
    DecodedImage::DecodedImage(const std::filesystem::path& path)
    {
        if (path.empty()) { return; }
        const std::string filename = path.u8string();
        pixels.reset(stbi_load(filename.c_str(), &width, &height, nullptr, STBI_rgb_alpha));
        if (!pixels)
        {
            width = height = 0;
            Log::Error("Cannot load texture " + filename + ": " + stbi_failure_reason(), &error);
        }
    }

    const unsigned char* DecodedImage::Data() const
    {
        static constexpr unsigned char white[] = {255, 255, 255, 255};
        if (pixels) { return pixels.get(); }
        return error.empty() ? white : nullptr;
    }

    DecodedImage::DecodedImage(const std::uint8_t* encoded, std::size_t size)
    {
        if (!encoded || !size || size > static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        {
            width = height = 0;
            Log::Error("Invalid embedded texture size", &error);
            return;
        }
        pixels.reset(stbi_load_from_memory(encoded, static_cast<int>(size), &width, &height, nullptr, STBI_rgb_alpha));
        if (!pixels)
        {
            width = height = 0;
            Log::Error(std::string("Cannot decode embedded texture: ") + stbi_failure_reason(), &error);
        }
    }

    void DecodedImage::PixelDeleter::operator()(unsigned char* data) const
    {
        stbi_image_free(data);
    }
}
