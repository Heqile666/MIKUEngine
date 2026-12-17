#pragma once
#include "Rendering/Renderer/Thumbnails/MeshThumbnailGeometry.h"
#include <filesystem>
#include <optional>
#include <string>

namespace MIKU
{
    // Selects surface triangles from the imported asset in its reference pose.
    std::optional<MeshThumbnailGeometry> LoadMeshThumbnailGeometry(const std::filesystem::path& file, std::string* error = nullptr);
}
