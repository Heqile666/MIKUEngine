#pragma once

#include <string>

namespace MIKU
{
    bool IsValidMeshAssetKey(const std::string& key);
    bool IsValidShaderAssetKey(const std::string& key);
    bool IsValidAnimationAssetKey(const std::string& key);
}
