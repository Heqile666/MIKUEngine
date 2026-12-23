#include "AnimationEditor.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Engine/World/World.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>

namespace MIKU
{
    namespace
    {
        // Keep the user's proportion when the panel is resized or moved to another monitor.
        // The separator line is thinner than the hit area, which fills the entire gutter.
        float PreviewSplit(const char* id, ImGuiAxis axis, ImVec2 origin, float length, float gap,
                           float extent, float minimum, float otherMinimum, float initial, float& fraction)
        {
            float first = std::clamp(std::round(extent * (fraction > 0.f ? fraction : initial)), minimum, extent - otherMinimum);
            float second = extent - first;
            const float stroke = std::max(1.f, std::round(gap * .25f));
            const float padding = .5f * (gap - stroke);
            ImRect rect(origin, origin);
            rect.Min[axis] += first + padding;
            rect.Max[axis] = rect.Min[axis] + stroke;
            rect.Max[axis == ImGuiAxis_X ? ImGuiAxis_Y : ImGuiAxis_X] += length;
            if (ImGui::SplitterBehavior(rect, ImGui::GetID(id), axis, &first, &second, minimum, otherMinimum, padding))
            {
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    fraction = 0.f;
                    ImGui::ClearActiveID();
                }
                else { fraction = first / extent; }
            }
            ImGui::SetItemTooltip("Drag to resize the preview. Double-click to reset.");
            return first;
        }
    }

    void AnimationEditor::DrawPreviewModePicker(float width)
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
        const float font = ImGui::GetFontSize();
        ImGui::SetNextItemWidth(width > 0.f ? std::clamp(width, font * 3.f, font * 10.f) : font * 10.f);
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
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const ImVec2 available = ImGui::GetContentRegionAvail();
        const float gap = std::ceil(font * .55f);
        const float header = ImGui::GetFrameHeightWithSpacing();
        // The narrow layout already places transport above the preview and bindings below it.
        const float reserve = sideBySide ? header * 3.f : (loaded ? font * 7.f : header);
        const float maxHeight = std::max(font * 12.f, available.y - header - gap - reserve);
        const float height = PreviewSplit("##AnimationPreviewHeight", ImGuiAxis_Y, {origin.x, origin.y + header},
                                          available.x, gap, maxHeight, font * 7.f, 0.f, .78f, previewSplit.y);
        const float width = sideBySide ?
            PreviewSplit("##AnimationPreviewWidth", ImGuiAxis_X, origin, header + height, gap, available.x - gap,
                         font * 12.f, font * 11.f, .47f, previewSplit.x) : std::max(1.f, available.x);

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Preview");
        ImGui::SameLine();
        const float picker = origin.x + width - ImGui::GetCursorScreenPos().x -
                             ImGui::CalcTextSize("View").x - ImGui::GetStyle().ItemInnerSpacing.x;
        DrawPreviewModePicker(std::max(1.f, picker));
        if (drawPreview) { drawPreview(target, {width, height}, previewMode, bone); }
        else { ImGui::Dummy({width, height}); }
        if (sideBySide)
        {
            ImGui::SetCursorScreenPos({origin.x + width + gap, origin.y});
            ImGui::BeginGroup();
            DrawTrackBindings(info, height);
            ImGui::EndGroup();
        }
        ImGui::SetCursorScreenPos({origin.x, origin.y + header + height});
        ImGui::Dummy({available.x, gap});
        if (loaded && !sideBySide) { DrawTrackBindings(info, font * 7.f); }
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
            if (clip.TrySetDuration(durationInput, &status)) { PreviewEdits(); }
            else { durationInput = clip.duration; }
        }
        ImGui::EndDisabled();
        ImGui::EndDisabled();
    }
}
