#include "mikupch.h"
#include "ImageDecoder.h"
#include "AssetFileExtensions.h"
#include "DdsTexture.h"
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
        if (AssetFileExtensions::Equals(path.extension().u8string(), AssetFileExtensions::Dds))
        {
            // CPU thumbnails need only the first mip. GPU uploads keep their native DDS format.
            width = height = 0;
            const auto dds = LoadDdsTexture(path, &error);
            if (!dds) { return; }
            const auto& desc = *dds;
            using Format = PixelFormat;
            const bool bgra = desc.format == Format::B8G8R8A8Unorm || desc.format == Format::B8G8R8A8UnormSrgb;
            const bool rgba = desc.format == Format::R8G8B8A8Unorm || desc.format == Format::R8G8B8A8UnormSrgb;
            const auto texels = uint64(desc.width) * desc.height;
            if ((!bgra && !rgba) || desc.type != TextureDimension::Texture2D ||
                desc.arrayLayerCount != 1 || texels > dds->pixels.size() / 4)
            { error = "CPU preview requires a single RGBA8 or BGRA8 DDS image"; return; }
            const size_t size = size_t(texels) * 4;
            pixels.reset(static_cast<unsigned char*>(STBI_MALLOC(size)));
            if (!pixels) { error = "Cannot allocate DDS preview"; return; }
            std::memcpy(pixels.get(), dds->pixels.data(), size);
            if (bgra)
            {
                for (size_t i = 0; i < size; i += 4) { std::swap(pixels.get()[i], pixels.get()[i + 2]); }
            }
            width = int(desc.width);
            height = int(desc.height);
            return;
        }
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
