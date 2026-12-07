#pragma once

#include "Engine/AssetManagement/SceneAsset.h"

namespace MIKU
{
    std::optional<SceneAsset> LoadFbxSceneManifest(const std::filesystem::path& manifestPath, std::string* diagnostic);
}
