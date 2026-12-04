#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include <glm/mat4x4.hpp>

namespace saba { class MMDNode; class MMDModel; }

namespace mmdtool
{
    struct TargetBone
    {
        std::string name;
        saba::MMDNode* source = nullptr;
        saba::MMDNode* sourceParent = nullptr;
        glm::mat4 inverseLocalBind{1.f};
    };

    struct TargetSkeleton
    {
        std::vector<TargetBone> bones;
        std::filesystem::path skeletonFile;
        float unitScale = 1.f;
    };

    bool LoadTargetSkeleton(const std::filesystem::path& file, saba::MMDModel& source, TargetSkeleton& target);
}
