#include "AnimationEditor.h"
#include "AnimationRuler.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Engine/World/World.h"
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>

namespace MIKU
{
    namespace
    {
        constexpr float KeyTimeTolerance = .00001f;

        std::vector<BoneKeyframe>::iterator AtOrAfter(BoneTrack& track, float time)
        {
            return std::lower_bound(track.keys.begin(), track.keys.end(), time - KeyTimeTolerance,
                [](const BoneKeyframe& key, float value) { return key.time < value; });
        }

        bool HasKeyAt(const BoneTrack& track, std::vector<BoneKeyframe>::const_iterator key, float time)
        {
            return key != track.keys.end() && std::abs(key->time - time) <= KeyTimeTolerance;
        }

    }

    AnimationFrameGrid AnimationEditor::FrameGrid() const
    {
        return {clip.duration, sourceFrames && clip.sourceFrameRate ? clip.sourceFrameRate : clip.sampleRate};
    }

    void AnimationEditor::DrawTransport(SkeletalMeshComponent& mesh, bool& changed)
    {
        const bool playing = world.IsAnimationPlaying(target);
        if (ImGui::Button(playing ? "Pause" : "Play"))
        {
            if (!playing && world.GetAnimationTime(target) >= clip.duration) { world.SetAnimationTime(target, 0.f); }
            world.SetAnimationPlaying(target, !playing);
        }
        ImGui::SameLine();
        const bool assetPreview = assetPreviewPlayback.has_value();
        bool loop = assetPreview ? previewLoop.value_or(mesh.animationLoop) : mesh.animationLoop;
        if (ImGui::Checkbox("Loop", &loop))
        {
            if (assetPreview)
            {
                previewLoop = loop;
                world.SetAnimationPreviewLoop(target, loop);
            }
            else
            {
                mesh.animationLoop = loop;
                changed = true;
            }
        }
        ImGui::SetItemTooltip("%s", assetPreview ? "Repeat the animation while previewing assets." :
                                                  "Repeat the animation assigned to this scene character.");
        ImGui::SameLine();
        bool& autoPlay = assetPreview ? previewAutoPlay : mesh.animationAutoPlay;
        if (ImGui::Checkbox("Auto play", &autoPlay) && !assetPreview) { changed = true; }
        ImGui::SetItemTooltip("%s", assetPreview ? "Start playback when opening an animation preview in this session." :
                                                  "Play the assigned animation when the scene opens.");
        if (clip.sourceFrameRate && clip.sourceFrameRate != clip.sampleRate)
        {
            const std::string source = fmt::format("Source ({} fps)", clip.sourceFrameRate);
            const std::string sampled = fmt::format("Sampled ({} fps)", clip.sampleRate);
            if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 31.f) { ImGui::SameLine(); }
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10.f);
            if (ImGui::BeginCombo("Frame grid", sourceFrames ? source.c_str() : sampled.c_str()))
            {
                if (ImGui::Selectable(source.c_str(), sourceFrames)) { sourceFrames = true; }
                if (ImGui::Selectable(sampled.c_str(), !sourceFrames)) { sourceFrames = false; }
                ImGui::EndCombo();
            }
        }
        const AnimationFrameGrid grid = FrameGrid();
        float time = world.GetAnimationTime(target);
        const int last = grid.LastFrame();
        if (last >= 0)
        {
            int frame = grid.Nearest(time);
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 10.f);
            if (ImGui::InputInt("Frame", &frame, 1, 10))
            {
                world.SetAnimationPlaying(target, false);
                time = grid.Time(std::clamp(frame, 0, last));
                world.SetAnimationTime(target, time);
            }
            ImGui::SetItemTooltip("Type a frame to jump to it, or step with the minus and plus buttons.");
            ImGui::SameLine();
            ImGui::TextDisabled("/ %d  (%u fps)", last, grid.rate);
            ImGui::SameLine();
            ImGui::Checkbox("Snap", &snapFrames);
            ImGui::SetItemTooltip("Snap scrubbing, new keys and moved keys to the selected frame grid.");
        }
        if (last >= 0 && ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 26.f) { ImGui::SameLine(); }
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 5.f);
        if (ImGui::InputFloat("s##PlayheadSeconds", &time, 0.f, 0.f, "%.3f") && std::isfinite(time))
        {
            world.SetAnimationPlaying(target, false);
            world.SetAnimationTime(target, std::clamp(time, 0.f, clip.duration));
        }
        ImGui::SetItemTooltip("Enter an exact time in seconds.");
        DrawTimeRuler();
    }

    void AnimationEditor::DrawTimeRuler()
    {
        const std::vector<BoneTrack>::const_iterator selected = std::find_if(clip.tracks.cbegin(), clip.tracks.cend(),
            [this](const BoneTrack& track) { return track.bone == bone; });
        const BoneTrack* track = selected == clip.tracks.cend() ? nullptr : &*selected;
        float time = world.GetAnimationTime(target);
        if (DrawAnimationRuler("##Playhead", FrameGrid(), track, snapFrames, time))
        {
            world.SetAnimationPlaying(target, false);
            world.SetAnimationTime(target, time);
        }
    }

    void AnimationEditor::DrawKeys(const MeshAssetInfo& info)
    {
        const std::vector<std::string>& names = EditableBones(info);
        if (names.empty()) { return; }
        if (std::find(names.begin(), names.end(), bone) == names.end())
        { bone = names.front(); fieldTime = -1.f; }
        const std::string selectedName = GetBoneDisplayName(bone);
        if (ImGui::BeginCombo("Bone", selectedName.c_str()))
        {
            if (ImGui::IsWindowAppearing()) { boneFilter.clear(); ImGui::SetKeyboardFocusHere(); }
            ImGui::InputTextWithHint("##FindBone", u8"搜索中文或原始骨名", &boneFilter);
            for (const std::string& name : names)
            {
                const std::string displayName = GetBoneDisplayName(name);
                if (displayName.find(boneFilter) == std::string::npos && name.find(boneFilter) == std::string::npos) { continue; }
                ImGui::PushID(name.c_str());
                if (ImGui::Selectable((displayName + "###Bone").c_str(), name == bone)) { SelectBone(name); }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        const float time = world.GetAnimationTime(target);
        std::vector<BoneTrack>::iterator track = std::find_if(clip.tracks.begin(), clip.tracks.end(),
            [this](const BoneTrack& item) { return item.bone == bone; });
        const bool hasTrack = track != clip.tracks.end();
        std::vector<BoneKeyframe>::iterator key;
        if (hasTrack) { key = AtOrAfter(*track, time); }
        const bool atKey = hasTrack && HasKeyAt(*track, key, time);
        const AnimationFrameGrid grid = FrameGrid();
        const bool canSnap = snapFrames && grid.LastFrame() >= 0;
        const float insertTime = canSnap ? grid.Time(grid.Nearest(time)) : time;
        const bool occupied = hasTrack && HasKeyAt(*track, AtOrAfter(*track, insertTime), insertTime);
        if (fieldTime != time)
        {
            const BonePose pose = hasTrack ? SampleBoneTrack(*track, time) : BonePose{};
            position = pose.translation;
            localScale = pose.scale;
            eulerDegrees = glm::degrees(glm::eulerAngles(pose.rotation));
            fieldTime = moveTime = time;
        }
        const bool playing = world.IsAnimationPlaying(target);
        ImGui::BeginDisabled(playing || atKey || occupied);
        const bool add = ImGui::Button("Add key");
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(playing || !atKey);
        const bool remove = ImGui::Button("Delete key");
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!hasTrack);
        if (ImGui::BeginCombo("##Keys", "Go to key"))
        {
            ImGuiListClipper list;
            if (hasTrack) { list.Begin(static_cast<int>(track->keys.size())); }
            while (hasTrack && list.Step())
            {
                for (int i = list.DisplayStart; i < list.DisplayEnd; ++i)
                {
                    const float seconds = track->keys[i].time;
                    ImGui::PushID(i);
                    const std::string label = grid.LastFrame() < 0 ? fmt::format("{:.4f} s", seconds) :
                        fmt::format("Frame {}   {:.4f} s", grid.Nearest(seconds), seconds);
                    if (ImGui::Selectable(label.c_str(), atKey && key->time == seconds))
                    { world.SetAnimationPlaying(target, false); world.SetAnimationTime(target, seconds); }
                    ImGui::PopID();
                }
            }
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        if (add)
        {
            const BonePose sampled = hasTrack ? SampleBoneTrack(*track, insertTime) : BonePose{};
            if (!hasTrack)
            {
                clip.tracks.push_back({bone, {{insertTime, sampled}}});
            }
            else { track->keys.insert(AtOrAfter(*track, insertTime), {insertTime, sampled}); }
            PreviewEdits();
            world.SetAnimationTime(target, insertTime);
            return;
        }
        if (remove)
        {
            track->keys.erase(key);
            if (track->keys.empty()) { clip.tracks.erase(track); }
            PreviewEdits();
            return;
        }
        if (playing) { ImGui::TextDisabled("Pause or go to a key to edit this bone."); }
        else if (!atKey) { ImGui::TextDisabled("Add a key at this frame or go to an existing key to edit its pose."); }
        ImGui::BeginDisabled(playing || !atKey);
        ImGui::DragFloat3("Local translation", glm::value_ptr(position), .001f, 0.f, 0.f, "%.4f");
        bool editPose = ImGui::IsItemDeactivatedAfterEdit();
        ImGui::DragFloat3("Local rotation", glm::value_ptr(eulerDegrees), .25f, 0.f, 0.f, "%.2f°");
        editPose |= ImGui::IsItemDeactivatedAfterEdit();
        ImGui::DragFloat3("Local scale", glm::value_ptr(localScale), .001f, 0.f, 0.f, "%.4f");
        editPose |= ImGui::IsItemDeactivatedAfterEdit();
        if (editPose && atKey)
        {
            key->pose = {position, glm::normalize(glm::quat(glm::radians(eulerDegrees))), localScale};
            PreviewEdits();
        }
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 7.f);
        ImGui::InputFloat("##MoveKeyTime", &moveTime, 0.f, 0.f, "%.4f s");
        ImGui::SameLine();
        if (ImGui::Button("Move key") && atKey && std::isfinite(moveTime))
        {
            const float destination = canSnap ? grid.Time(grid.Nearest(moveTime)) : std::clamp(moveTime, 0.f, clip.duration);
            const std::vector<BoneKeyframe>::iterator existing = AtOrAfter(*track, destination);
            if (HasKeyAt(*track, existing, destination) && existing != key) { status = "A key already exists at that time."; }
            else
            {
                const BonePose pose = key->pose;
                track->keys.erase(key);
                track->keys.insert(AtOrAfter(*track, destination), {destination, pose});
                PreviewEdits();
                world.SetAnimationTime(target, destination);
            }
        }
        ImGui::EndDisabled();
    }

}
