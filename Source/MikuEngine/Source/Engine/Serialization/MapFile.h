#pragma once
#include "Engine/World/EntityRegistry.h"
#include <filesystem>

namespace MIKU
{
    // Low-level reads only publish into detached candidates. Live worlds load through World::OpenMap.
    bool LoadMap(const std::filesystem::path& path, EntityRegistry& candidate, std::string* error = nullptr,
                 const std::filesystem::path& contentRoot = {}, bool recovery = false);
    bool SaveMap(const std::filesystem::path& path, const EntityRegistry& world, std::string* error = nullptr);
    bool SaveWorldMap(const std::filesystem::path& path, const EntityRegistry& world,
                      const std::filesystem::path& contentRoot, std::string* error = nullptr, bool recovery = false);
    bool IsLevelSaved(const EntityRegistry& world, LevelId id, std::string* error = nullptr);
}
