#include "mikupch.h"
#include "DdsTexture.h"
#define TINYDDSLOADER_IMPLEMENTATION
#include <tinyddsloader/tinyddsloader.h>
#include <algorithm>
#include <fstream>
#include <limits>

namespace MIKU
{
    namespace
    {
        PixelFormat TextureFormat(tinyddsloader::DDSFile::DXGIFormat format)
        {
            using Format = tinyddsloader::DDSFile::DXGIFormat;
            switch (format)
            {
#define DDS_FORMAT(source, target) case Format::source: return PixelFormat::target
                DDS_FORMAT(R8_UNorm, R8Unorm);
                DDS_FORMAT(R8G8_UNorm, R8G8Unorm);
                DDS_FORMAT(R8G8B8A8_UNorm, R8G8B8A8Unorm);
                DDS_FORMAT(R8G8B8A8_UNorm_SRGB, R8G8B8A8UnormSrgb);
                DDS_FORMAT(B8G8R8A8_UNorm, B8G8R8A8Unorm);
                DDS_FORMAT(B8G8R8A8_UNorm_SRGB, B8G8R8A8UnormSrgb);
                DDS_FORMAT(R16_Float, R16Float);
                DDS_FORMAT(R16G16_Float, R16G16Float);
                DDS_FORMAT(R16G16B16A16_Float, R16G16B16A16Float);
                DDS_FORMAT(R32_Float, R32Float);
                DDS_FORMAT(R32G32_Float, R32G32Float);
                DDS_FORMAT(R32G32B32A32_Float, R32G32B32A32Float);
                DDS_FORMAT(R11G11B10_Float, R11G11B10Float);
                DDS_FORMAT(BC1_UNorm, BC1Unorm);
                DDS_FORMAT(BC1_UNorm_SRGB, BC1UnormSrgb);
                DDS_FORMAT(BC2_UNorm, BC2Unorm);
                DDS_FORMAT(BC2_UNorm_SRGB, BC2UnormSrgb);
                DDS_FORMAT(BC3_UNorm, BC3Unorm);
                DDS_FORMAT(BC3_UNorm_SRGB, BC3UnormSrgb);
                DDS_FORMAT(BC4_UNorm, BC4Unorm);
                DDS_FORMAT(BC4_SNorm, BC4Snorm);
                DDS_FORMAT(BC5_UNorm, BC5Unorm);
                DDS_FORMAT(BC5_SNorm, BC5Snorm);
                DDS_FORMAT(BC6H_UF16, BC6HUF);
                DDS_FORMAT(BC6H_SF16, BC6HSF);
                DDS_FORMAT(BC7_UNorm, BC7Unorm);
                DDS_FORMAT(BC7_UNorm_SRGB, BC7UnormSrgb);
#undef DDS_FORMAT
            default: return PixelFormat::Unknown;
            }
        }

        // A packed mask may store RGB data with an entirely unused alpha channel.
        // Only change the preview copy, and preserve cutouts if any texel has coverage.
        void ShowTransparentBc3Mask(std::vector<uint8>& pixels)
        {
            constexpr size_t blockSize = sizeof(tinyddsloader::DDSFile::BC3Block);
            if (pixels.size() % blockSize) { return; }
            for (size_t offset = 0; offset < pixels.size(); offset += blockSize)
            {
                const auto* block = pixels.data() + offset;
                const uint8 a = block[0], b = block[1];
                // The 16 three-bit selectors address the endpoints, interpolants,
                // and (in the six-alpha mode) explicit zero and one.
                const bool zero[8] = {a == 0, b == 0, !a && !b, !a && !b, !a && !b, !a && !b, a <= b, false};
                uint64 selectors = 0;
                for (int i = 7; i >= 2; --i) { selectors = (selectors << 8) | block[i]; }
                for (int i = 0; i < 16; ++i, selectors >>= 3)
                {
                    if (!zero[selectors & 7]) { return; }
                }
            }
            for (size_t offset = 0; offset < pixels.size(); offset += blockSize)
            {
                std::fill_n(pixels.data() + offset, 8, uint8(255));
            }
        }
    }

    std::optional<TextureSource> LoadDdsThumbnail(const std::filesystem::path& file, uint32 maxExtent)
    {
        std::ifstream stream(file, std::ios::binary);
        tinyddsloader::DDSFile source;
        if (!stream || source.Load(stream) != tinyddsloader::Result::Success) { return std::nullopt; }
        TextureSource preview;
        // The UI displays encoded RGB values directly, just like its PNG thumbnails.
        preview.format = TextureFormat(source.GetFormat());
        switch (preview.format)
        {
        case PixelFormat::R8G8B8A8UnormSrgb: preview.format = PixelFormat::R8G8B8A8Unorm; break;
        case PixelFormat::B8G8R8A8UnormSrgb: preview.format = PixelFormat::B8G8R8A8Unorm; break;
        case PixelFormat::BC1UnormSrgb: preview.format = PixelFormat::BC1Unorm; break;
        case PixelFormat::BC2UnormSrgb: preview.format = PixelFormat::BC2Unorm; break;
        case PixelFormat::BC3UnormSrgb: preview.format = PixelFormat::BC3Unorm; break;
        case PixelFormat::BC7UnormSrgb: preview.format = PixelFormat::BC7Unorm; break;
        case PixelFormat::Unknown: return std::nullopt;
        default: break;
        }
        for (uint32 mip = 0; mip < source.GetMipCount(); ++mip)
        {
            // The UI samples a single 2D image. Show the first cube face or middle volume slice.
            const auto* image = source.GetImageData(mip, 0);
            if (!image || !image->m_mem || !image->m_width || !image->m_height || !image->m_depth) { return std::nullopt; }
            if (image->m_width > maxExtent || image->m_height > maxExtent) { continue; }
            if (source.IsCompressed(source.GetFormat()) && (image->m_width % 4 || image->m_height % 4)) { continue; }
            preview.width = image->m_width;
            preview.height = image->m_height;
            const auto* bytes = static_cast<const uint8*>(image->m_mem) + size_t(image->m_depth / 2) * image->m_memSlicePitch;
            preview.pixels.assign(bytes, bytes + image->m_memSlicePitch);
            if (preview.format == PixelFormat::BC3Unorm) { ShowTransparentBc3Mask(preview.pixels); }
            return preview;
        }
        return std::nullopt;
    }

    std::optional<TextureSource> LoadDdsTexture(const std::filesystem::path& file, std::string* error)
    {
        std::ifstream stream(file, std::ios::binary);
        tinyddsloader::DDSFile source;
        if (!stream || source.Load(stream) != tinyddsloader::Result::Success)
        { Log::Error("Cannot read DDS texture: " + file.u8string(), error); return std::nullopt; }
        TextureSource texture;
        texture.width = source.GetWidth();
        texture.height = source.GetHeight();
        texture.depth = source.GetDepth();
        texture.arrayLayerCount = source.GetArraySize();
        texture.mipLevelCount = source.GetMipCount();
        texture.format = TextureFormat(source.GetFormat());
        texture.type = source.IsCubemap() ? TextureDimension::TextureCube
            : source.GetTextureDimension() == tinyddsloader::DDSFile::TextureDimension::Texture3D
            ? TextureDimension::Texture3D : TextureDimension::Texture2D;
        if (!texture.width || !texture.height || !texture.depth || !texture.mipLevelCount ||
            !texture.arrayLayerCount || texture.format == PixelFormat::Unknown)
        { Log::Error("Unsupported DDS texture: " + file.u8string(), error); return std::nullopt; }
        for (uint32 layer = 0; layer < texture.arrayLayerCount; ++layer)
        {
            for (uint32 mip = 0; mip < texture.mipLevelCount; ++mip)
            {
                const tinyddsloader::DDSFile::ImageData* image = source.GetImageData(mip, layer);
                const uint64 size = uint64(image->m_memSlicePitch) * image->m_depth;
                if (size > UINT32_MAX || texture.pixels.size() > UINT32_MAX - size)
                { Log::Error("DDS texture exceeds the upload size limit: " + file.u8string(), error); return std::nullopt; }
                const uint8* bytes = static_cast<const uint8*>(image->m_mem);
                texture.pixels.insert(texture.pixels.end(), bytes, bytes + size);
            }
        }
        return texture;
    }
}
