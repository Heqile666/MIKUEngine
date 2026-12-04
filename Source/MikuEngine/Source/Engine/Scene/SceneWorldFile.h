#pragma once
#include "EntityRegistry.h"
#include "SceneWorld.h"
#include <cstddef>
#include <filesystem>
#include <string_view>

namespace MIKU
{
    bool SaveSceneWorld(const std::filesystem::path& path, const EntityRegistry& world, std::string_view defaultMeshAsset = {},
                        std::string* error = nullptr);
    // Supplying a startup mesh count checks its section indices while reading. Named assets are validated after registration.
    bool LoadSceneWorld(const std::filesystem::path& path, EntityRegistry& world,
                        std::size_t meshSectionCount = StaticMeshComponent::AllSections, std::string* error = nullptr);
}
