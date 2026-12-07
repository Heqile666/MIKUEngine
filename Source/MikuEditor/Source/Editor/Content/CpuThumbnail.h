#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace MIKU
{
    class DecodedImage;

    struct CpuThumbnail
    {
        int width = 0, height = 0;
        int originalWidth = 0, originalHeight = 0;
        std::vector<unsigned char> rgba;
        std::string error;
        static CpuThumbnail Load(const std::filesystem::path& file, int maxDimension);
        static CpuThumbnail FromImage(const DecodedImage& image, int maxDimension);
    };
}
