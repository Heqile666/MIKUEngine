#pragma once
#include "Rendering/Renderer/Resources/TextureSource.h"
#include <filesystem>
#include <optional>
#include <string>

namespace MIKU
{
    std::optional<TextureSource> LoadDdsTexture(const std::filesystem::path& file, std::string* error = nullptr);
}
