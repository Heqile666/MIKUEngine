#pragma once
#include "EntityRegistry.h"
#include <filesystem>

namespace MIKU
{
    // Maps carry explicit Content keys. The world checks section indices against each registered mesh.
    bool SaveMap(const std::filesystem::path& path, const EntityRegistry& world, std::string* error = nullptr);
    bool LoadMap(const std::filesystem::path& path, EntityRegistry& world, std::string* error = nullptr);
}
