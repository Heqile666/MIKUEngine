#pragma once
#include "Engine/AssetManagement/SceneAsset.h"

struct cgltf_data;
struct cgltf_skin;

namespace MIKU
{
    bool ImportGltfSkeleton(const cgltf_data& data, const cgltf_skin& skin, MeshSkeleton& skeleton,
                            std::vector<std::uint32_t>& jointToBone, std::string& error);
}
