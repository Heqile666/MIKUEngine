#include "mikupch.h"
#include "RuntimeAssetDatabase.h"

namespace MIKU
{
    const SceneAsset* RuntimeAssetDatabase::ImportAsset(const std::filesystem::path& path, std::string* error)
    {
        if (error) { error->clear(); }
        std::error_code ec;
        const std::filesystem::path key = std::filesystem::canonical(path, ec);
        if (ec)
        {
            Log::Error("Cannot resolve scene asset " + path.u8string() + ": " + ec.message(), error);
            return nullptr;
        }
        const AssetMap::const_iterator found = scenes.find(key);
        if (found != scenes.end()) { return found->second.get(); }
        std::optional<SceneAsset> asset = SceneAsset::Load(key, error);
        if (!asset) { return nullptr; }
        return scenes.emplace(key, std::make_unique<SceneAsset>(std::move(*asset))).first->second.get();
    }
    void RuntimeAssetDatabase::ReplaceCachedAsset(const std::filesystem::path& resolvedFile, SceneAsset asset)
    {
        std::unique_ptr<SceneAsset>& entry = scenes[resolvedFile];
        if (entry) { *entry = std::move(asset); }
        else { entry = std::make_unique<SceneAsset>(std::move(asset)); }
    }
}
