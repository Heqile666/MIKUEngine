#include "AnimationEditor.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Engine/World/World.h"
#include "Engine/AssetManagement/SkeletonAsset.h"
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

namespace MIKU
{
    SceneEntity AnimationEditor::FindCharacter(SceneEntity preferred, const AnimationClip* requested,
                                               const std::string& requestedKey) const
    {
        const EntityRegistry& registry = world.GetEntityRegistry();
        SceneEntity firstCharacter = NullSceneEntity, preferredCharacter = NullSceneEntity, firstWithClip = NullSceneEntity;
        for (SceneEntity entity : registry.GetEntities())
        {
            const SkeletalMeshComponent* mesh = registry.TryGet<SkeletalMeshComponent>(entity);
            if (!mesh) { continue; }
            const MeshAssetInfo* info = world.GetAssetManager().FindMeshAsset(mesh->asset);
            if (!info || info->boneNames.empty()) { continue; }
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
                if (!info || info->boneNames.empty()) { continue; }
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

    void AnimationEditor::DrawClipPicker(SceneEntity entity)
    {
        if (ImGui::Button("Open clip..."))
        {
            clipChoices.clear();
            clipFilter.clear();
            for (const std::filesystem::path& file : browser.GetAssets(AssetFileKind::Animation))
            {
                ClipChoice choice;
                choice.file = file;
                AnimationClip candidate;
                if (candidate.Load(document.GetContentRoot() / file, &choice.reason))
                {
                    choice.compatible = world.IsAnimationCompatible(meshKey, candidate, &choice.reason);
                    choice.hasSkeleton = !candidate.skeletonAsset.empty();
                }
                clipChoices.push_back(std::move(choice));
            }
            ImGui::OpenPopup("Choose animation");
        }
        if (!ImGui::BeginPopup("Choose animation")) { return; }
        if (ImGui::IsWindowAppearing()) { ImGui::SetKeyboardFocusHere(); }
        ImGui::InputTextWithHint("##ClipFilter", "Find animation", &clipFilter);
        ImGui::Checkbox("Show incompatible clips", &showIncompatible);
        ImGui::Separator();
        std::filesystem::path selected;
        bool anyMatch = false;
        ImGui::BeginChild("##Clips", {ImGui::GetFontSize() * 25.f, ImGui::GetTextLineHeightWithSpacing() * 9.f});
        for (const ClipChoice& choice : clipChoices)
        {
            const std::string key = choice.file.generic_u8string();
            if ((!choice.compatible && !showIncompatible) || key.find(clipFilter) == std::string::npos) { continue; }
            anyMatch = true;
            ImGui::PushID(key.c_str());
            ImGui::BeginDisabled(!choice.compatible);
            if (ImGui::Selectable(key.c_str(), key == clipKey)) { selected = choice.file; }
            ImGui::EndDisabled();
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
            {
                const char* description = choice.hasSkeleton ? "Skeleton verified" : "Unassigned skeleton; track names match";
                ImGui::SetTooltip("%s", choice.compatible ? description : choice.reason.c_str());
            }
            ImGui::PopID();
        }
        if (!anyMatch) { ImGui::TextDisabled("No matching clips"); }
        ImGui::EndChild();
        if (!selected.empty()) { ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
        if (!selected.empty()) { OpenClipPreview(selected, entity, false); }
    }
}
