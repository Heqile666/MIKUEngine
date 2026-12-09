#include "mikupch.h"
#include "DdsTexture.h"
#define TINYDDSLOADER_IMPLEMENTATION
#include <tinyddsloader/tinyddsloader.h>
#include <fstream>
#include <limits>

namespace MIKU
{
    namespace
    {
        RenderBackendTextureFormat TextureFormat(tinyddsloader::DDSFile::DXGIFormat format)
        {
            using Format = tinyddsloader::DDSFile::DXGIFormat;
            switch (format)
            {
#define DDS_FORMAT(source, target) case Format::source: return RenderBackendTextureFormat::target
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
            default: return RenderBackendTextureFormat::Unknown;
            }
        }
    }

    std::optional<DdsTexture> DdsTexture::Load(const std::filesystem::path& file, std::string* error)
    {
        std::ifstream stream(file, std::ios::binary);
        tinyddsloader::DDSFile source;
        if (!stream || source.Load(stream) != tinyddsloader::Result::Success)
        { Log::Error("Cannot read DDS texture: " + file.u8string(), error); return std::nullopt; }
        DdsTexture texture;
        RenderBackendTextureDesc& description = texture.description;
        description.width = source.GetWidth();
        description.height = source.GetHeight();
        description.depth = source.GetDepth();
        description.arrayLayerCount = source.GetArraySize();
        description.mipLevelCount = source.GetMipCount();
        description.format = TextureFormat(source.GetFormat());
        description.type = source.IsCubemap() ? RenderBackendTextureType::TextureCube
            : source.GetTextureDimension() == tinyddsloader::DDSFile::TextureDimension::Texture3D
            ? RenderBackendTextureType::Texture3D : RenderBackendTextureType::Texture2D;
        description.flags = RenderBackendTextureCreateFlags::ShaderResource;
        description.initialState = RenderBackendResourceState::ShaderResource;
        if (!description.width || !description.height || !description.depth || !description.mipLevelCount ||
            !description.arrayLayerCount || description.format == RenderBackendTextureFormat::Unknown)
        { Log::Error("Unsupported DDS texture: " + file.u8string(), error); return std::nullopt; }
        for (uint32 layer = 0; layer < description.arrayLayerCount; ++layer)
        {
            for (uint32 mip = 0; mip < description.mipLevelCount; ++mip)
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
