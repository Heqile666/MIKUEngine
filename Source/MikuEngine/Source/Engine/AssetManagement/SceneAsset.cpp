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
        if (AssetFileExtensions::Equals(extension, ".gltf") || AssetFileExtensions::Equals(extension, ".glb"))
        {
            return LoadGltfScene(path, diagnostic);
        }
        return LoadFbxSceneManifest(path, diagnostic);
    }
}
