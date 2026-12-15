#pragma once
#include "Foundation/FundamentalTypes.h"
#include <vector>

namespace MIKU
{
    enum class TextureColorSpace { Linear, Srgb };

    // Decoded mip data in layer-major order. The renderer chooses usage flags and upload state.
    enum class TextureDimension { Texture2D, Texture3D, TextureCube };
    enum class PixelFormat
    {
        Unknown,
        R8Unorm, R8G8Unorm, R8G8B8A8Unorm, R8G8B8A8UnormSrgb, B8G8R8A8Unorm,
        B8G8R8A8UnormSrgb, R16Float, R16G16Float, R16G16B16A16Float, R32Float,
        R32G32Float, R32G32B32A32Float, R11G11B10Float, BC1Unorm, BC1UnormSrgb,
        BC2Unorm, BC2UnormSrgb, BC3Unorm, BC3UnormSrgb, BC4Unorm,
        BC4Snorm, BC5Unorm, BC5Snorm, BC6HUF, BC6HSF,
        BC7Unorm, BC7UnormSrgb,
    };

    struct TextureSource
    {
        uint32 width = 0, height = 0, depth = 1;
        uint32 arrayLayerCount = 1, mipLevelCount = 1;
        TextureDimension type = TextureDimension::Texture2D;
        PixelFormat format = PixelFormat::Unknown;
        std::vector<uint8> pixels;
    };
}
