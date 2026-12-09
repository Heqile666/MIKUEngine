#pragma once
#include "Rendering/RenderBackend/RenderBackendTypes.h"
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    struct DdsTexture
    {
        RenderBackendTextureDesc description;
        std::vector<uint8> pixels;
        static std::optional<DdsTexture> Load(const std::filesystem::path& file, std::string* error = nullptr);
    };
}
