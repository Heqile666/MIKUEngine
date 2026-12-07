#include "SkeletonOverlay.h"
#include "EditorCamera.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Engine/Scene/World.h"
#include <algorithm>

namespace MIKU
{
    void DrawSkeletonOverlay(ImDrawList& draw, const SkeletonPoseView& pose, const glm::mat4& modelToClip,
                             ImVec2 origin, ImVec2 size, std::string_view selectedBone)
    {
        if (!pose.bones || !pose.modelTransforms || pose.bones->size() != pose.modelTransforms->size()) { return; }
        const std::vector<MeshBone>& bones = *pose.bones;
        struct Joint { ImVec2 screen; bool visible; };
        std::vector<Joint> joints(bones.size());
        std::size_t selected = bones.size();
        for (std::size_t i = 0; i < bones.size(); ++i)
        {
            joints[i].visible = ProjectViewportPoint(modelToClip, glm::vec3((*pose.modelTransforms)[i][3]), origin, size, joints[i].screen);
            if (bones[i].name == selectedBone) { selected = i; }
        }
        const float lineWidth = (std::max)(1.f, ImGui::GetFontSize() * .075f);
        const ImU32 outline = IM_COL32(18, 23, 30, 195), line = IM_COL32(127, 207, 235, 210);
        draw.PushClipRect(origin, {origin.x + size.x, origin.y + size.y}, true);
        for (std::size_t i = 0; i < bones.size(); ++i)
        {
            if (!joints[i].visible) { continue; }
            const int parent = bones[i].parent;
            if (parent >= 0 && joints[parent].visible)
            {
                draw.AddLine(joints[parent].screen, joints[i].screen, outline, 2.7f * lineWidth);
                draw.AddLine(joints[parent].screen, joints[i].screen, line, lineWidth);
            }
            draw.AddCircleFilled(joints[i].screen, lineWidth * 1.4f, line, 6);
        }
        if (selected < joints.size() && joints[selected].visible)
        {
            const ImU32 accent = IM_COL32(255, 192, 74, 255);
            const ImVec2 tip = joints[selected].screen;
            for (std::size_t child = 0; child < bones.size(); ++child)
            {
                if (bones[child].parent == static_cast<int>(selected) && joints[child].visible)
                { draw.AddLine(tip, joints[child].screen, accent, 2.4f * lineWidth); }
            }
            draw.AddCircleFilled(tip, 4.f * lineWidth, outline);
            draw.AddCircle(tip, 4.f * lineWidth, accent, 12, 2.f * lineWidth);
            const std::string name = GetBoneDisplayName(bones[selected].name);
            const ImVec2 label = ImGui::CalcTextSize(name.c_str());
            const float padding = 3.f * lineWidth;
            if (size.x >= label.x + 2.f * padding && size.y >= label.y + 2.f * padding &&
                tip.x >= origin.x && tip.x < origin.x + size.x && tip.y >= origin.y && tip.y < origin.y + size.y)
            {
                const ImVec2 pos(std::clamp(tip.x + padding * 3.f, origin.x + padding, origin.x + size.x - label.x - padding),
                                 std::clamp(tip.y - label.y, origin.y + padding, origin.y + size.y - label.y - padding));
                draw.AddRectFilled({pos.x - padding, pos.y - padding}, {pos.x + label.x + padding, pos.y + label.y + padding}, outline, padding);
                draw.AddText(pos, accent, name.c_str());
            }
        }
        draw.PopClipRect();
    }
}
