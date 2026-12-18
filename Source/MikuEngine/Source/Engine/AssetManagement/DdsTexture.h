#pragma once
#include "Rendering/Renderer/Resources/TextureSource.h"
#include <filesystem>
#include <optional>
#include <string>

namespace MIKU
{
    // One display-ready 2D mip, or no value if the file needs CPU resizing.
    std::optional<TextureSource> LoadDdsThumbnail(const std::filesystem::path& file, uint32 maxExtent);
    std::optional<TextureSource> LoadDdsTexture(const std::filesystem::path& file, std::string* error = nullptr);
}
