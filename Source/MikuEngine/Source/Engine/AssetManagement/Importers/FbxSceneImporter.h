#pragma once

#include "Engine/AssetManagement/SceneAsset.h"
#include <nlohmann/json.hpp>

namespace MIKU
{
    bool IsFbxSceneManifest(const nlohmann::json& document);
    std::optional<SceneAsset> LoadFbxSceneManifest(const std::filesystem::path& manifestPath, std::string* diagnostic);
}
