#include "AnimationEditor.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Engine/Scene/World.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>

namespace MIKU
{
    void AnimationEditor::DrawPreviewModePicker()
    {
        struct ViewOption { AnimationPreviewMode mode; const char* label; };
        constexpr ViewOption options[] = {
            {AnimationPreviewMode::Character, "Character"},
            {AnimationPreviewMode::CharacterWithBones, "Character + bones"},
            {AnimationPreviewMode::BonesOnly, "Bones only"}
        };
        const char* current = options[0].label;
        for (const ViewOption& option : options)
        {
            if (option.mode == previewMode) { current = option.label; break; }
        }
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10.f);
        if (ImGui::BeginCombo("View##AnimationPreviewMode", current))
        {
            for (const ViewOption& option : options)
            {
                if (ImGui::Selectable(option.label, previewMode == option.mode)) { previewMode = option.mode; }
            }
            ImGui::EndCombo();
        }
    }

    void AnimationEditor::SelectBone(const std::string& name)
    {
        bone = name;
        fieldTime = -1.f;
        if (previewMode == AnimationPreviewMode::Character) { previewMode = AnimationPreviewMode::CharacterWithBones; }
    }

    void AnimationEditor::DrawPreviewWorkspace(const MeshAssetInfo& info, const PreviewDrawer& drawPreview, bool sideBySide)
    {
        const float font = ImGui::GetFontSize();
        const ImVec2 available = ImGui::GetContentRegionAvail();
        const float height = std::clamp(available.y - font * 10.f, font * 9.f, font * 24.f);
        const int columns = sideBySide ? 2 : 1;
        if (!ImGui::BeginTable("##AnimationWorkspace", columns, ImGuiTableFlags_SizingStretchProp)) { return; }
        ImGui::TableSetupColumn("Character preview", ImGuiTableColumnFlags_WidthStretch, 1.f);
        if (sideBySide) { ImGui::TableSetupColumn("Track list", ImGuiTableColumnFlags_WidthStretch, 1.12f); }
        ImGui::TableNextColumn();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Preview");
        ImGui::SameLine();
        DrawPreviewModePicker();
        const ImVec2 size(std::max(1.f, ImGui::GetContentRegionAvail().x), height);
        if (drawPreview) { drawPreview(target, size, previewMode, bone); }
        if (loaded)
        {
            ImGui::TableNextColumn();
            DrawTrackBindings(info, sideBySide ? height : font * 7.f);
        }
        ImGui::EndTable();
    }

    void AnimationEditor::DrawTrackBindings(const MeshAssetInfo& info, float height)
    {
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Bone bindings");
        const std::string& skeleton = clip.skeletonAsset.empty() ? info.skeletonAsset : clip.skeletonAsset;
        if (!skeleton.empty())
        {
            const std::filesystem::path file = std::filesystem::u8path(skeleton);
            if (ImGui::SmallButton(file.filename().u8string().c_str())) { browser.Reveal(file); }
            ImGui::SetItemTooltip("%s", skeleton.c_str());
        }
        else { ImGui::TextDisabled("Matched by bone name"); }
        if (clip.tracks.empty())
        {
            ImGui::TextWrapped("No tracks yet. Open Bone keys, choose a bone and add its first key.");
            return;
        }
        const CompiledAnimation* animation = world.GetBoundAnimation(target);
        if (!animation) { ImGui::TextWrapped("This clip has no playback binding on the character."); return; }
        const std::vector<std::size_t>& joints = animation->TargetBoneIndices();
        const ImGuiTableFlags flags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV |
                                      ImGuiTableFlags_SizingStretchProp;
        if (!ImGui::BeginTable("##BoundTracks", 3, flags, {0.f, std::max(height - ImGui::GetFrameHeightWithSpacing(), ImGui::GetTextLineHeightWithSpacing() * 3.f)})) { return; }
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Track", ImGuiTableColumnFlags_WidthStretch, 1.f);
        ImGui::TableSetupColumn("Target bone", ImGuiTableColumnFlags_WidthStretch, 1.15f);
        ImGui::TableSetupColumn("Keys", ImGuiTableColumnFlags_WidthFixed, ImGui::CalcTextSize("9999").x);
        ImGui::TableHeadersRow();
        ImGuiListClipper rows;
        rows.Begin(static_cast<int>(clip.tracks.size()));
        while (rows.Step())
        {
            for (int row = rows.DisplayStart; row < rows.DisplayEnd; ++row)
            {
                const BoneTrack& track = clip.tracks[row];
                const std::string displayName = GetBoneDisplayName(track.bone);
                const std::string trackLabel = displayName + "###BoneTrack";
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::PushID(row);
                if (ImGui::Selectable(trackLabel.c_str(), bone == track.bone, ImGuiSelectableFlags_SpanAllColumns))
                {
                    SelectBone(track.bone);
                    revealKeyEditor = true;
                }
                const bool bound = static_cast<std::size_t>(row) < joints.size() && joints[row] < info.boneNames.size() &&
                                   info.boneNames[joints[row]] == track.bone;
                if (bound) { ImGui::SetItemTooltip("%s drives joint %zu. Click to inspect its keys.", displayName.c_str(), joints[row]); }
                ImGui::PopID();
                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(bound ? displayName.c_str() : "Unbound");
                ImGui::TableSetColumnIndex(2);
                ImGui::Text("%zu", track.keys.size());
            }
        }
        ImGui::EndTable();
    }

    void AnimationEditor::DrawKeyEditor(const MeshAssetInfo& info)
    {
        const bool replacingClip = importJob.valid() && importFile.lexically_relative(document.GetContentRoot()).generic_u8string() == clipKey;
        ImGui::BeginDisabled(replacingClip);
        DrawKeys(info);
        ImGui::BeginDisabled(world.IsAnimationPlaying(target));
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.f);
        ImGui::InputFloat("Duration (s)", &durationInput, 0.f, 0.f, "%.3f");
        if (ImGui::IsItemDeactivatedAfterEdit())
        {
            float lastKey = 0.f;
            for (const BoneTrack& track : clip.tracks)
            {
                if (!track.keys.empty()) { lastKey = std::max(lastKey, track.keys.back().time); }
            }
            if (std::isfinite(durationInput) && durationInput > 0.f && durationInput >= lastKey)
            { clip.duration = durationInput; PreviewEdits(); }
            else { durationInput = clip.duration; status = "Duration must be positive and include every key."; }
        }
        ImGui::EndDisabled();
        ImGui::EndDisabled();
    }
}
