#pragma once
#include <filesystem>
#include <glm/mat4x4.hpp>
#include <map>
#include <string>

namespace MIKU
{
    struct MeshSkeleton;

    // Shared animation reference. Weights, inverse bind matrices and IK belong to each mesh.
    struct SkeletonAsset
    {
        struct Bone
        {
            std::string parent;
            glm::mat4 localBind{1.f};
        };
        std::map<std::string, Bone> bones;

        static SkeletonAsset FromMesh(const MeshSkeleton& mesh);
        bool Load(const std::filesystem::path& file, std::string* error = nullptr);
        bool Save(const std::filesystem::path& file, std::string* error = nullptr) const;
        // A compatible mesh may add accessory bones outside the shared hierarchy.
        std::string CompatibilityError(const MeshSkeleton& mesh) const;
        std::string CompatibilityError(const SkeletonAsset& target) const;
        bool Matches(const MeshSkeleton& mesh, std::string* error = nullptr) const;
    };
}
