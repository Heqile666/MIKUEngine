#pragma once
#include "SceneAsset.h"

namespace MIKU
{
    std::optional<SceneAsset> LoadGltfScene(const std::filesystem::path& path, std::string* error);
    // Read the mesh's own bind pose when creating or replacing its shared skeleton link.
    bool LoadGltfReferenceSkeleton(const std::filesystem::path& path, MeshSkeleton& mesh,
                                   std::size_t& skinIndex, std::string* error);
}
