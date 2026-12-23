#include "AnimationEditor.h"
#include "Editor/AssetTools/AnimationHeader.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Engine/World/World.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include "Framework/UI/AssetDragDrop.h"
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>
#include <algorithm>
#include <chrono>

namespace MIKU
{
    SceneEntity AnimationEditor::FindCharacter(SceneEntity preferred, const AnimationClip* requested,
                                               const std::string& requestedKey) const
    {
        const EntityRegistry& registry = world.GetEntityRegistry();
        preferred = world.GetPoseSource(preferred);
        SceneEntity firstCharacter = NullSceneEntity, preferredCharacter = NullSceneEntity, firstWithClip = NullSceneEntity;
        for (SceneEntity entity : registry.GetEntities())
        {
            const SkeletalMeshComponent* mesh = registry.TryGet<SkeletalMeshComponent>(entity);
            if (!mesh) { continue; }
            const MeshAssetInfo* info = world.GetAssetManager().FindMeshAsset(mesh->asset);
            if (!info || info->boneNames.empty() || world.GetPoseSource(entity) != entity) { continue; }
            if (requested && !world.IsAnimationCompatible(mesh->asset, *requested)) { continue; }
            const bool hasClip = requested ? mesh->animationClip == requestedKey : !mesh->animationClip.empty();
            if (entity == preferred)
            {
                if (!requested || hasClip) { return entity; }
                preferredCharacter = entity;
            }
            if (firstCharacter == NullSceneEntity) { firstCharacter = entity; }
            if (firstWithClip == NullSceneEntity && hasClip) { firstWithClip = entity; }
        }
        if (firstWithClip != NullSceneEntity) { return firstWithClip; }
        return preferredCharacter != NullSceneEntity ? preferredCharacter : firstCharacter;
    }

    SceneEntity AnimationEditor::ResolveCharacter(SceneEntity selection)
    {
        if (dirty) { return target; }
        const EntityRegistry& registry = world.GetEntityRegistry();
        if (selection != lastOutlinerSelection)
        {
            lastOutlinerSelection = selection;
            if (registry.TryGet<SkeletalMeshComponent>(selection)) { chosenCharacter = selection; }
        }
        chosenCharacter = world.GetPoseSource(chosenCharacter);
        const SkeletalMeshComponent* mesh = registry.TryGet<SkeletalMeshComponent>(chosenCharacter);
        const MeshAssetInfo* info = mesh ? world.GetAssetManager().FindMeshAsset(mesh->asset) : nullptr;
        if (!info || info->boneNames.empty()) { chosenCharacter = FindCharacter(selection); }
        return chosenCharacter;
    }

    bool AnimationEditor::OpenClipPreview(const std::filesystem::path& file, SceneEntity character, bool findCompatible)
    {
        if (dirty || importJob.valid()) { status = "Save or discard your clip edits and finish any import before opening another animation."; return false; }
        std::filesystem::path path;
        AnimationClip next;
        if (!CheckDestination(file, path) || !next.Load(path, &status)) { return false; }
        const std::string key = path.lexically_relative(document.GetContentRoot()).generic_u8string();
        if (findCompatible) { character = FindCharacter(character, &next, key); }
        const SkeletalMeshComponent* mesh = world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(character);
        if (!mesh)
        {
            status = "Cannot preview " + path.filename().u8string() + ". Add a character with a compatible skeleton to the scene, then open the animation again.";
            return false;
        }
        if (!world.IsAnimationCompatible(mesh->asset, next, &status)) { return false; }

        CharacterPlayback before{mesh->animationClip, world.GetAnimationTime(character), world.IsAnimationPlaying(character)};
        const bool replacingPreview = character == target && mesh->asset == meshKey && assetPreviewPlayback &&
                                      mesh->animationClip == assetPreviewPlayback->assignedClip;
        if (replacingPreview) { before = *assetPreviewPlayback; }
        // PreviewAnimationClip compiles first. Only release the previous character after the new clip is ready.
        if (!world.PreviewAnimationClip(character, next, &status)) { return false; }
        if (character != target) { ClearPreview(); }
        preview = true;
        assetPreviewPlayback = std::move(before);
        target = chosenCharacter = character;
        meshKey = mesh->asset;
        clipKey = key;
        clip = std::move(next);
        loaded = true;
        resumePreview = false;
        durationInput = clip.duration;
        fieldTime = -1.f;
        bone.clear();
        inspectedSkeleton.clear();
        world.SetAnimationTime(character, 0.f);
        if (previewLoop.has_value()) { world.SetAnimationPreviewLoop(character, *previewLoop); }
        world.SetAnimationPlaying(character, previewAutoPlay);
        status.clear();
        return true;
    }

    SceneEntity AnimationEditor::DrawCharacterPicker(SceneEntity character)
    {
        const EntityRegistry& registry = world.GetEntityRegistry();
        const NameComponent* name = registry.TryGet<NameComponent>(character);
        ImGui::BeginDisabled(dirty || importJob.valid());
        if (ImGui::BeginCombo("Character", name ? name->name.c_str() : "Choose character"))
        {
            if (ImGui::IsWindowAppearing()) { characterCompatibility.clear(); }
            for (SceneEntity entity : registry.GetEntities())
            {
                const SkeletalMeshComponent* mesh = registry.TryGet<SkeletalMeshComponent>(entity);
                const MeshAssetInfo* info = mesh ? world.GetAssetManager().FindMeshAsset(mesh->asset) : nullptr;
                if (!info || info->boneNames.empty() || world.GetPoseSource(entity) != entity) { continue; }
                const NameComponent* label = registry.TryGet<NameComponent>(entity);
                std::string reason;
                if (assetPreviewPlayback)
                {
                    std::map<std::string, std::string>::iterator found = characterCompatibility.find(mesh->asset);
                    if (found == characterCompatibility.end())
                    {
                        world.IsAnimationCompatible(mesh->asset, clip, &reason);
                        characterCompatibility.emplace(mesh->asset, reason);
                    }
                    else { reason = found->second; }
                }
                const bool compatible = reason.empty();
                ImGui::PushID(static_cast<int>(entity));
                ImGui::BeginDisabled(!compatible);
                if (ImGui::Selectable(label ? label->name.c_str() : mesh->asset.c_str(), entity == character) && entity != character)
                {
                    if (!assetPreviewPlayback || OpenClipPreview(std::filesystem::u8path(clipKey), entity, false))
                    { chosenCharacter = character = entity; }
                }
                ImGui::EndDisabled();
                if (!compatible && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) { ImGui::SetTooltip("%s", reason.c_str()); }
                ImGui::PopID();
            }
            ImGui::EndCombo();
        }
        ImGui::EndDisabled();
        return character;
    }

    const std::vector<std::string>& AnimationEditor::EditableBones(const MeshAssetInfo& mesh)
    {
        if (clip.skeletonAsset.empty()) { return mesh.boneNames; }
        if (inspectedSkeleton == clip.skeletonAsset) { return skeletonBones; }
        inspectedSkeleton = clip.skeletonAsset;
        skeletonBones.clear();
        SkeletonAsset source;
        if (source.Load(document.GetContentRoot() / std::filesystem::u8path(inspectedSkeleton), &status))
        {
            for (const std::string& name : mesh.boneNames)
            {
                if (source.bones.count(name)) { skeletonBones.push_back(name); }
            }
        }
        return skeletonBones;
    }

    void AnimationEditor::InspectClip(ClipChoice& choice)
    {
        const auto path = document.GetContentRoot() / choice.file;
        nlohmann::json header;
        AnimationClip candidate;
        if (TryReadAnimationHeader(path, header))
        {
            candidate.skeletonAsset = header["skeleton"].get<std::string>();
            // Only a skeleton match is needed to populate the list. The
            // selected clip and all its tracks are checked again when binding or previewing.
            if (!candidate.skeletonAsset.empty())
            {
                choice.hasSkeleton = true;
                auto [it, inserted] = skeletonCompatibility.try_emplace(candidate.skeletonAsset);
                if (inserted) { world.IsAnimationCompatible(pickerMesh, candidate, &it->second); }
                choice.reason = it->second;
                choice.compatible = choice.reason.empty();
                return;
            }
        }
        if (candidate.Load(path, &choice.reason))
        {
            choice.compatible = world.IsAnimationCompatible(pickerMesh, candidate, &choice.reason);
            choice.hasSkeleton = !candidate.skeletonAsset.empty();
        }
    }

    void AnimationEditor::DrawClipPicker(SceneEntity entity)
    {
        if (ImGui::Button("Open clip...")) { ImGui::OpenPopup("Choose animation"); }
        if (!ImGui::BeginPopup("Choose animation")) { return; }
        const auto selected = DrawClipChoices(meshKey, clipKey, false);
        ImGui::EndPopup();
        if (selected) { OpenClipPreview(*selected, entity, false); }
    }

    bool AnimationEditor::DrawAssignment(SceneEntity entity)
    {
        const auto* mesh = world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        if (!mesh) { return false; }
        if (assignmentTarget != entity) { assignmentTarget = entity; assignmentError.clear(); }
        const auto& key = mesh->animationClip;
        const auto label = key.empty() ? "None" : std::filesystem::u8path(key).filename().u8string();
        std::optional<std::filesystem::path> selected;
        ImGui::BeginGroup();
        const float wrap = ImGui::GetCursorPosX() + ImGui::CalcItemWidth();
        if (ImGui::BeginCombo("##AssignedAnimation", label.c_str(), ImGuiComboFlags_HeightLargest))
        {
            assignmentError.clear();
            selected = DrawClipChoices(mesh->asset, key, true);
            ImGui::EndCombo();
        }
        else
        {
            ImGui::SetItemTooltip("%s", key.empty() ? "Choose an animation or drop a .anim file here" : key.c_str());
            const auto dropped = AcceptAssetDrop(AnimationAssetPayloadType);
            if (!dropped.empty()) { selected = std::filesystem::u8path(dropped); }
        }
        bool changed = false;
        if (selected)
        {
            const bool importing = importJob.valid();
            changed = Assign(entity, *selected);
            const bool startedImport = !importing && importJob.valid();
            assignmentError = changed || startedImport ? std::string{} : status;
        }
        if (!assignmentError.empty())
        {
            ImGui::PushTextWrapPos(wrap);
            ImGui::TextColored({1.f, .56f, .35f, 1.f}, "%s", assignmentError.c_str());
            ImGui::PopTextWrapPos();
        }
        ImGui::EndGroup();
        return changed;
    }

    std::optional<std::filesystem::path> AnimationEditor::DrawClipChoices(const std::string& meshAsset,
                                                                          const std::string& current, bool allowClear)
    {
        if (ImGui::IsWindowAppearing() || pickerMesh != meshAsset)
        {
            pickerMesh = meshAsset;
            clipChoices.clear();
            clipFilter.clear();
            skeletonCompatibility.clear();
            inspectedChoices = 0;
            for (const std::filesystem::path& file : browser.GetAssets(AssetFileKind::Animation))
            {
                ClipChoice& choice = clipChoices.emplace_back();
                choice.file = file;
                choice.key = file.generic_u8string();
                choice.label = file.filename().u8string();
            }
            std::stable_sort(clipChoices.begin(), clipChoices.end(), [](const ClipChoice& a, const ClipChoice& b) {
                return a.key.size() < b.key.size();
            });
        }
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(3);
        while (inspectedChoices < clipChoices.size() && std::chrono::steady_clock::now() < deadline)
        {
            InspectClip(clipChoices[inspectedChoices++]);
        }
        std::optional<std::filesystem::path> selected;
        if (ImGui::IsWindowAppearing()) { ImGui::SetKeyboardFocusHere(); }
        ImGui::SetNextItemWidth(-1.f);
        ImGui::InputTextWithHint("##ClipFilter", "Find animation", &clipFilter);
        ImGui::Checkbox("Show incompatible clips", &showIncompatible);
        if (allowClear && ImGui::Selectable("None", current.empty())) { selected.emplace(); }
        ImGui::Separator();
        std::vector<const ClipChoice*> matches;
        for (std::size_t i = 0; i < inspectedChoices; ++i)
        {
            const ClipChoice& choice = clipChoices[i];
            if ((!choice.compatible && !showIncompatible) ||
                (!clipFilter.empty() && !ImStristr(choice.key.c_str(), nullptr, clipFilter.c_str(), nullptr))) { continue; }
            matches.push_back(&choice);
        }
        const bool scanning = inspectedChoices < clipChoices.size();
        if (scanning) { ImGui::TextDisabled("Checking skeletons  %zu / %zu", inspectedChoices, clipChoices.size()); }
        const float width = allowClear ? std::max(ImGui::GetContentRegionAvail().x, ImGui::GetFontSize() * 29.f) :
                                         ImGui::GetFontSize() * 25.f;
        ImGui::BeginChild("##Clips", {width, ImGui::GetTextLineHeightWithSpacing() * 9.f});
        ImGuiListClipper rows;
        rows.Begin(static_cast<int>(matches.size()));
        while (rows.Step())
        {
            for (int row = rows.DisplayStart; row < rows.DisplayEnd; ++row)
            {
                const ClipChoice& choice = *matches[row];
                ImGui::PushID(choice.key.c_str());
                ImGui::BeginDisabled(!choice.compatible);
                if (ImGui::Selectable(choice.label.c_str(), choice.key == current)) { selected = choice.file; }
                ImGui::EndDisabled();
                if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                {
                    const char* description = choice.hasSkeleton ? "Skeleton matches" : "Unassigned skeleton; track names match";
                    ImGui::SetTooltip("%s\n%s", choice.key.c_str(), choice.compatible ? description : choice.reason.c_str());
                }
                if (allowClear)
                {
                    ImGui::SameLine();
                    ImGui::TextDisabled("%s", choice.file.parent_path().generic_u8string().c_str());
                }
                ImGui::PopID();
            }
        }
        if (matches.empty() && !scanning) { ImGui::TextDisabled("No matching clips"); }
        ImGui::EndChild();
        if (selected) { ImGui::CloseCurrentPopup(); }
        return selected;
    }
}
