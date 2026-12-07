#pragma once
#include "Engine/AssetManagement/SceneAsset.h"

namespace MIKU
{
    std::optional<SceneAsset> LoadGltfScene(const std::filesystem::path& path, std::string* error);
}
