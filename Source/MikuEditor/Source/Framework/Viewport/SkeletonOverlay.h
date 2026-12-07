#pragma once
#include <glm/glm.hpp>
#include <imgui.h>
#include <string_view>

namespace MIKU
{
    struct SkeletonPoseView;
    void DrawSkeletonOverlay(ImDrawList& drawList, const SkeletonPoseView& pose, const glm::mat4& modelToClip,
                             ImVec2 origin, ImVec2 size, std::string_view selectedBone);
}
