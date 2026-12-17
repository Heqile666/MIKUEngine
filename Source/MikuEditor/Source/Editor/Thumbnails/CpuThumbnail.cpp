#include "CpuThumbnail.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Foundation/Mathematics/MathUtility.h"
#include <cmath>
#include <cstring>

namespace MIKU
{
    CpuThumbnail CpuThumbnail::Load(const std::filesystem::path& file, int maxDimension)
    {
        return FromImage(DecodedImage(file), maxDimension);
    }

    CpuThumbnail CpuThumbnail::FromImage(const DecodedImage& image, int maxDimension)
    {
        CpuThumbnail result;
        if (!image.Data() || maxDimension <= 0) { result.error = image.GetError(); return result; }
        result.originalWidth = image.GetWidth();
        result.originalHeight = image.GetHeight();
        const float scale = Math::Min(1.0f, float(maxDimension) / Math::Max(result.originalWidth, result.originalHeight));
        result.width = Math::Max(1, int(std::round(result.originalWidth * scale)));
        result.height = Math::Max(1, int(std::round(result.originalHeight * scale)));
        result.rgba.resize(size_t(result.width) * result.height * 4);
        for (int y = 0; y < result.height; ++y)
        {
            const size_t row = (size_t(y) * result.originalHeight / result.height) * result.originalWidth;
            for (int x = 0; x < result.width; ++x)
            {
                const size_t column = size_t(x) * result.originalWidth / result.width;
                std::memcpy(&result.rgba[(size_t(y) * result.width + x) * 4], image.Data() + (row + column) * 4, 4);
            }
        }
        return result;
    }
}
