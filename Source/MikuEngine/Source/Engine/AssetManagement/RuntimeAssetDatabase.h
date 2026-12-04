#pragma once
#include "SceneAsset.h"
#include <map>
#include <memory>

namespace MIKU
{
    class RuntimeAssetDatabase
    {
    public:
        const SceneAsset* ImportAsset(const std::filesystem::path& path, std::string* error = nullptr);
        void ReplaceCachedAsset(const std::filesystem::path& resolvedFile, SceneAsset asset);
    private:
        using AssetMap = std::map<std::filesystem::path, std::unique_ptr<SceneAsset>>;
        AssetMap scenes;
    };
}
