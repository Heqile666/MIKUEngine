#include "mikupch.h"
#include "SceneAsset.h"
#include "AssetFileExtensions.h"
#include "Importers/FbxSceneImporter.h"
#include "Importers/GltfSceneImporter.h"

namespace MIKU
{
    std::optional<SceneAsset> SceneAsset::Load(const std::filesystem::path& path, std::string* diagnostic)
    {
        if (diagnostic) { diagnostic->clear(); }
        const std::string extension = path.extension().u8string();
        if (AssetFileExtensions::IsGltf(extension))
        {
            return LoadGltfScene(path, diagnostic);
        }
        if (AssetFileExtensions::Equals(extension, AssetFileExtensions::Json)) { return LoadFbxSceneManifest(path, diagnostic); }
        if (diagnostic) { *diagnostic = "Unsupported mesh asset format: " + path.u8string(); }
        return std::nullopt;
    }
}
