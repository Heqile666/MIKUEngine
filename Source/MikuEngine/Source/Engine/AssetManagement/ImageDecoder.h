#pragma once
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

namespace MIKU
{
    // RGBA8 pixels in source order. An empty material path denotes opaque white.
    class DecodedImage
    {
    public:
        explicit DecodedImage(const std::filesystem::path& path);
        DecodedImage(const std::uint8_t* encoded, std::size_t size);
        const unsigned char* Data() const;
        const std::string& GetError() const { return error; }
        int GetWidth() const { return width; }
        int GetHeight() const { return height; }

    private:
        struct PixelDeleter { void operator()(unsigned char* data) const; };
        std::unique_ptr<unsigned char, PixelDeleter> pixels;
        std::string error;
        int width = 1;
        int height = 1;
    };
}
