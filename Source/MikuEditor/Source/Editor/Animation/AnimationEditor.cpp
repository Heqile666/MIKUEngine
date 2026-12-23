#include "AnimationEditor.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Import/MmdMotionImport.h"
#include "Editor/AssetTools/ProjectContent.h"
#include "Framework/Platform/FileDialogs.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/World/World.h"
#include <imgui.h>
#include <algorithm>
#include <chrono>

namespace MIKU
{
    namespace fs = std::filesystem;
    AnimationEditor::AnimationEditor(World& scene, EditorSceneDocument& sceneDocument, AssetBrowser& assets, void* handle)
        : world(scene), document(sceneDocument), browser(assets), owner(handle), sourceRoot(sceneDocument.GetProjectRoot() / "SourceAssets") {}

    void AnimationEditor::Open(SceneEntity character)
    {
        if (character != NullSceneEntity)
        {
            chosenCharacter = character;
            if (character == target && assetPreviewPlayback && !dirty && !importJob.valid())
            { LoadSelection(character, world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(character)); }
        }
        else if (!open) { lastOutlinerSelection = NullSceneEntity; }
        open = focus = true;
    }

    AnimationEditor::~AnimationEditor() { cancelImport.store(true); ClearPreview(); }

    void AnimationEditor::ClearPreview()
    {
        const SkeletalMeshComponent* mesh = world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(target);
        if (preview && mesh) { world.ClearAnimationPreview(target); }
        if (assetPreviewPlayback && mesh && mesh->asset == meshKey && mesh->animationClip == assetPreviewPlayback->assignedClip)
        {
            world.SetAnimationTime(target, assetPreviewPlayback->time);
            world.SetAnimationPlaying(target, assetPreviewPlayback->playing);
        }
        assetPreviewPlayback.reset();
        preview = false;
    }

    void AnimationEditor::ResetDocument()
    {
        ClearPreview();
        target = importTarget = chosenCharacter = lastOutlinerSelection = NullSceneEntity;
        assignmentTarget = NullSceneEntity;
        assignmentError.clear();
        meshKey.clear();
        clipKey.clear();
        loaded = dirty = resumePreview = false;
        clip = {};
        bone.clear();
        inspectedSkeleton.clear();
        status.clear();
        fieldTime = -1.f;
    }

    bool AnimationEditor::CheckDestination(const fs::path& file, fs::path& path)
    {
        path = ResolveContentPath(document.GetContentRoot(), file, status);
        if (path.empty()) { return false; }
        return AssetFileExtensions::Equals(path.extension().u8string(), AnimationClipExtension) ||
            Log::Error("Choose a project animation with the .anim extension.", &status);
    }

    void AnimationEditor::LoadSelection(SceneEntity entity, const SkeletalMeshComponent* mesh)
    {
        ClearPreview();
        inspectedSkeleton.clear();
        target = chosenCharacter = entity;
        meshKey = mesh ? mesh->asset : std::string{};
        clipKey = mesh ? mesh->animationClip : std::string{};
        clip = {};
        bone.clear();
        fieldTime = -1.f;
        loaded = false;
        resumePreview = false;
        status.clear();
        if (!clipKey.empty())
        {
            fs::path path;
            loaded = CheckDestination(fs::u8path(clipKey), path) && clip.Load(path, &status);
        }
        durationInput = clip.duration;
    }

    bool AnimationEditor::Bind(SceneEntity entity, const fs::path& file, const AnimationClip& source, bool saveNew)
    {
        SkeletalMeshComponent* mesh = world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        if (!mesh) { return Log::Error("Select a skeletal mesh to assign this animation.", &status); }
        const std::string key = file.lexically_relative(document.GetContentRoot()).generic_u8string();
        const bool registered = saveNew ? world.SaveAnimationClip(file, mesh->asset, key, source, &status) :
                                          world.RegisterAnimationClip(mesh->asset, key, source, &status);
        if (!registered) { return false; }
        // The inspector may target a different character while this window previews another one.
        if (open && entity != target)
        {
            const bool changed = mesh->animationClip != key;
            mesh->animationClip = key;
            if (changed) { world.SetAnimationTime(entity, 0.f); }
            return changed;
        }
        return SelectClip(entity, *mesh, key, source);
    }

    bool AnimationEditor::SelectClip(SceneEntity entity, SkeletalMeshComponent& mesh, const std::string& key, const AnimationClip& source)
    {
        ClearPreview();
        const bool changed = mesh.animationClip != key;
        mesh.animationClip = clipKey = key;
        meshKey = mesh.asset;
        target = chosenCharacter = entity;
        clip = source;
        bone.clear();
        inspectedSkeleton.clear();
        durationInput = clip.duration;
        loaded = true;
        dirty = resumePreview = false;
        fieldTime = -1.f;
        world.SetAnimationTime(entity, 0.f);
        world.SetAnimationPlaying(entity, false);
        status.clear();
        return changed;
    }

    bool AnimationEditor::Assign(SceneEntity entity, const fs::path& file)
    {
        entity = world.GetPoseSource(entity);
        status.clear();
        if (dirty) { return Log::Error("Save or discard the current clip edits before changing the animation.", &status); }
        if (importJob.valid()) { return Log::Error("An MMD import is already running.", &status); }
        auto* mesh = world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(entity);
        if (!mesh) { return Log::Error("Select a skeletal mesh to assign this animation.", &status); }
        if (file.empty())
        {
            const bool changed = !mesh->animationClip.empty();
            mesh->animationClip.clear();
            if (target == entity && (changed || assetPreviewPlayback)) { LoadSelection(entity, mesh); }
            if (changed) { world.ResetSecondaryMotion(entity); }
            return changed;
        }
        if (AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::MmdMotion))
        {
            const fs::path motion = ResolveContentPath(document.GetContentRoot(), file, status);
            if (!motion.empty()) { Open(entity); StartImport(entity, *mesh, motion); }
            return false;
        }
        fs::path path;
        AnimationClip next;
        if (!CheckDestination(file, path)) { return false; }
        if (path.lexically_relative(document.GetContentRoot()).generic_u8string() == mesh->animationClip)
        {
            if (target == entity && assetPreviewPlayback) { LoadSelection(entity, mesh); }
            return false;
        }
        // RegisterAnimationClip compiles against the actual rig before Bind replaces the old clip.
        if (!next.Load(path, &status) || !Bind(entity, path, next)) { return false; }
        world.SetAnimationPlaying(entity, mesh->animationAutoPlay);
        return true;
    }

    bool AnimationEditor::Save()
    {
        if (!dirty) { return true; }
        if (!world.SaveAnimationClip(document.GetContentRoot() / fs::u8path(clipKey), meshKey, clipKey, clip, &status)) { return false; }
        const MeshAssetInfo* info = world.GetAssetManager().FindMeshAsset(meshKey);
        if (clip.skeletonAsset.empty() && info) { clip.skeletonAsset = info->skeletonAsset; }
        dirty = false;
        if (!assetPreviewPlayback) { ClearPreview(); }
        status = "Saved " + clipKey;
        return true;
    }

    void AnimationEditor::PreviewEdits()
    {
        dirty = true;
        const float time = world.GetAnimationTime(target);
        world.SetAnimationPlaying(target, false);
        if (world.PreviewAnimationClip(target, clip, &status))
        {
            preview = true;
            world.SetAnimationTime(target, std::min(time, clip.duration));
            status.clear();
        }
        fieldTime = -1.f;
    }

    fs::path AnimationEditor::ModelPath(const SkeletalMeshComponent& mesh) const
    {
        return document.GetContentRoot() / fs::u8path(mesh.asset);
    }

    fs::path AnimationEditor::SourceDirectory(const fs::path& targetModel) const
    {
        const fs::path relative = targetModel.lexically_relative(document.GetContentRoot());
        if (relative.empty() || relative.is_absolute() || *relative.begin() == "..") { return sourceRoot; }
        return sourceRoot / relative.parent_path();
    }

    void AnimationEditor::DrawMmdSourceMenu(const SkeletalMeshComponent& mesh)
    {
        ImGui::SameLine();
        if (ImGui::ArrowButton("##SourceModel", ImGuiDir_Down)) { ImGui::OpenPopup("MMD source model"); }
        ImGui::SetItemTooltip("MMD source model");
        if (!ImGui::BeginPopup("MMD source model")) { return; }
        const fs::path targetModel = ModelPath(mesh);
        const fs::path directory = SourceDirectory(targetModel);
        const std::map<fs::path, fs::path>::const_iterator selected = sourceOverrides.find(targetModel);
        const bool automatic = selected == sourceOverrides.end();
        if (ImGui::IsWindowAppearing()) { suggestedSource = FindSourcePmx(directory, targetModel); }
        const fs::path& source = automatic ? suggestedSource : selected->second;
        ImGui::TextDisabled("%s", source.empty() ? "Choose PMX when importing" : source.filename().u8string().c_str());
        if (!source.empty()) { ImGui::SetItemTooltip("%s", source.u8string().c_str()); }
        if (ImGui::MenuItem("Choose source PMX..."))
        {
            const fs::path chosen = ChooseMmdModel(owner, source.empty() ? directory : source.parent_path());
            if (!chosen.empty()) { sourceOverrides[targetModel] = chosen; }
        }
        if (ImGui::MenuItem("Use project source", nullptr, automatic)) { sourceOverrides.erase(targetModel); }
        ImGui::SeparatorText("Bake sample rate");
        for (const std::uint32_t rate : {30u, 60u, 120u})
        {
            if (ImGui::MenuItem((std::to_string(rate) + " fps").c_str(), nullptr, bakeRate == rate)) { bakeRate = rate; }
        }
        ImGui::EndPopup();
    }

    void AnimationEditor::StartImport(SceneEntity entity, const SkeletalMeshComponent& mesh, const fs::path& sourceMotion)
    {
        std::error_code ec;
        const fs::path& importer = document.GetMotionImporter();
        if (!fs::is_regular_file(importer, ec))
        {
            Log::Error("Motion importer is missing from " + importer.u8string() + ". Build it with Tools/MmdMotion/Build.ps1.", &status);
            return;
        }
        const fs::path targetModel = ModelPath(mesh);
        if (!AssetFileExtensions::IsGltf(targetModel.extension().u8string()))
        { Log::Error("The MMD converter requires a .gltf or .glb skeletal mesh.", &status); return; }
        const fs::path directory = SourceDirectory(targetModel);
        const std::map<fs::path, fs::path>::const_iterator selected = sourceOverrides.find(targetModel);
        fs::path model = selected == sourceOverrides.end() ? FindSourcePmx(directory, targetModel) : selected->second;
        if (!fs::is_regular_file(model, ec)) { model = ChooseMmdModel(owner, directory); }
        if (model.empty()) { return; }
        const fs::path motion = sourceMotion.empty() ? ChooseMmdMotion(owner, model.parent_path()) : sourceMotion;
        if (motion.empty()) { return; }
        fs::path suggested = motion.filename();
        suggested.replace_extension(AnimationClipExtension);
        const fs::path chosen = ChooseAnimationFile(owner, document.GetContentRoot(), suggested, true);
        fs::path file;
        if (chosen.empty() || !CheckDestination(chosen, file)) { return; }
        const MmdImportRequest request{model, motion, targetModel, document.GetProjectRoot(), document.GetContentRoot(), bakeRate};
        if (!StartImportJob(request, file, {})) { return; }
        importTarget = entity;
        importMeshKey = mesh.asset;
        importPreviousClip = mesh.animationClip;
    }

    bool AnimationEditor::StartImportJob(const MmdImportRequest& request, const fs::path& file, std::string previousSkeleton)
    {
        if (importJob.valid()) { return Log::Error("An MMD import is already running.", &status); }
        if (!ReadAnimationFileTime(file, importFileTime, status)) { return false; }
        importFile = file;
        importModel = request.targetMesh;
        importPreviousSkeleton = std::move(previousSkeleton);
        importTarget = NullSceneEntity;
        status = "Baking " + request.motion.filename().u8string();
        cancelImport.store(false);
        importJob = std::async(std::launch::async, ImportMmdMotion, document.GetMotionImporter(), request, std::cref(cancelImport));
        return true;
    }

    void AnimationEditor::StartReimport(const fs::path& file)
    {
        fs::path path;
        if (!CheckDestination(file, path)) { return; }
        if (dirty && path == document.GetContentRoot() / fs::u8path(clipKey))
        { Log::Error("Save or discard this clip's edits before reimporting.", &status); return; }
        AnimationClip saved;
        MmdImportRequest request;
        if (!saved.Load(path, &status)) { return; }
        if (!ResolveMmdReimport(saved, document.GetProjectRoot(), document.GetContentRoot(), request, status))
        { MIKU_CORE_ERROR("{}", status); return; }
        StartImportJob(request, path, saved.skeletonAsset);
    }

    bool AnimationEditor::PollImport(SceneEntity selection)
    {
        if (!importJob.valid() || importJob.wait_for(std::chrono::seconds(0)) != std::future_status::ready) { return false; }
        MmdImportResult outcome = importJob.get();
        if (!outcome.error.empty()) { return Log::Error(outcome.error, &status); }
        if (cancelImport.load()) { status = "MMD import cancelled."; return false; }
        std::optional<fs::file_time_type> currentFileTime;
        if (!ReadAnimationFileTime(importFile, currentFileTime, status)) { return false; }
        if (currentFileTime != importFileTime)
        { return Log::Error("The animation file changed while baking. Retry the import: " + importFile.u8string(), &status); }
        const std::string key = importFile.lexically_relative(document.GetContentRoot()).generic_u8string();
        if (!document.SaveBakedMotion(importFile, importModel, outcome.clip, importPreviousSkeleton))
        { status = document.GetLastError(); return false; }
        browser.Refresh();
        SkeletalMeshComponent* mesh = world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(selection);
        if (mesh && selection == importTarget && mesh->asset == importMeshKey && mesh->animationClip == importPreviousClip && !dirty)
        {
            Open();
            return SelectClip(selection, *mesh, key, outcome.clip);
        }
        if (loaded && !dirty && clipKey == key)
        {
            if (assetPreviewPlayback && !world.PreviewAnimationClip(target, outcome.clip, &status)) { return false; }
            clip = std::move(outcome.clip);
            durationInput = clip.duration;
            fieldTime = -1.f;
        }
        status = "Imported " + key;
        MIKU_CORE_INFO("{}", status);
        return false;
    }

    static bool BeginAnimationWindow(const char* name, bool* open, ImGuiWindowFlags flags)
    {
        // Keep collapse beside the title, reserving the right-hand pair for maximize and close.
        ImGuiStyle& style = ImGui::GetStyle();
        const ImGuiDir previous = style.WindowMenuButtonPosition;
        style.WindowMenuButtonPosition = ImGuiDir_Left;
        ImGui::SetNextWindowSizeConstraints({ImGui::GetFontSize() * 14.f, 0.f}, {FLT_MAX, FLT_MAX});
        const bool visible = ImGui::Begin(name, open, flags);
        style.WindowMenuButtonPosition = previous;
        return visible;
    }

    bool AnimationEditor::Draw(SceneEntity selection, const PreviewDrawer& drawPreview)
    {
        const fs::path requestedClip = browser.ConsumeAnimationToOpen();
        if (!requestedClip.empty()) { Open(); }
        if (open || importJob.valid()) { selection = ResolveCharacter(selection); }
        if (!requestedClip.empty() && OpenClipPreview(requestedClip, selection, true)) { selection = chosenCharacter; }
        bool changed = PollImport(selection);
        const AnimationReloadRequest reload = browser.ConsumeAnimationReload();
        if (!reload.file.empty())
        {
            Open();
            const bool current = reload.file.lexically_relative(document.GetContentRoot()).generic_u8string() == clipKey;
            if (importJob.valid()) { status = "Finish or cancel the current MMD import first."; }
            else if (current && dirty) { status = "Save or discard the clip edits before reloading."; }
            else if (reload.fromSource) { StartReimport(reload.file); }
            else if (!document.ReloadSavedAnimation(reload.file)) { status = document.GetLastError(); }
            else if (current)
            {
                if (assetPreviewPlayback) { OpenClipPreview(reload.file, target, false); }
                else { loaded = clip.Load(reload.file, &status); }
                durationInput = clip.duration;
                fieldTime = -1.f;
            }
            else { status = "Reloaded " + reload.file.filename().u8string(); }
        }
        if (!open) { return changed; }
        const float font = ImGui::GetFontSize();
        const ImGuiViewport& viewport = *ImGui::GetMainViewport();
        const ImVec2 workspaceSize(std::min(font * 55.f, viewport.WorkSize.x * .92f),
                                   std::min(font * 39.f, viewport.WorkSize.y * .90f));
        ImGui::SetNextWindowSize(workspaceSize, ImGuiCond_FirstUseEver);
        if (focus && !expandedWorkspace) { ImGui::SetNextWindowFocus(); }
        const ImGuiWindowFlags panelFlags = ImGuiWindowFlags_MenuBar | (dirty ? ImGuiWindowFlags_UnsavedDocument : 0);
        const ImGuiWindowFlags sizeFlags = expandedWorkspace ? 0 : ApplyWindowSize();
        const bool visible = BeginAnimationWindow("Animation", &open, panelFlags | sizeFlags);
        if (!open && dirty) { open = true; status = "Save or discard the clip edits before closing."; }
        if (!open && assetPreviewPlayback) { LoadSelection(target, world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(target)); }
        if (!open)
        {
            if (expandedWorkspace) { maximized.reset(); }
            else if (maximized) { maximized->restore = true; }
            expandedWorkspace = false;
        }
        if (!open || (!visible && !expandedWorkspace)) { ImGui::End(); return changed; }
        bool compact = ImGui::GetWindowHeight() < font * 16.f;
        if (visible) { DrawWindowBar(selection, compact, false); }
        if (expandedWorkspace)
        {
            // Keep the existing dock tab alive while the artist uses the larger view.
            const ImVec2 panelCenter = ImGui::GetWindowViewport()->GetWorkCenter();
            ImGui::End();
            ImGui::SetNextWindowSize(workspaceSize, ImGuiCond_Appearing);
            ImGui::SetNextWindowPos(panelCenter, ImGuiCond_Appearing, {.5f, .5f});
            if (focus) { ImGui::SetNextWindowFocus(); }
            const bool expandedVisible = BeginAnimationWindow("Animation workspace###AnimationWorkspaceWindow", &expandedWorkspace,
                ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings | panelFlags | ApplyWindowSize());
            if (expandedVisible && expandedWorkspace) { DrawWindowBar(selection, false, true); }
            if (!expandedWorkspace) { maximized.reset(); focus = true; }
            if (!expandedVisible || !expandedWorkspace) { ImGui::End(); return changed; }
            compact = false;
        }
        focus = false;
        SkeletalMeshComponent* mesh = world.GetEntityRegistry().TryGet<SkeletalMeshComponent>(selection);
        const std::string& assignedClip = assetPreviewPlayback ? assetPreviewPlayback->assignedClip : clipKey;
        const bool switched = selection != target || (mesh && (meshKey != mesh->asset || assignedClip != mesh->animationClip)) ||
                              (!mesh && !clipKey.empty());
        if (switched && !dirty)
        {
            const std::string operationStatus = reload.file.empty() && requestedClip.empty() ? std::string{} : status;
            LoadSelection(selection, mesh);
            if (!operationStatus.empty()) { status = operationStatus; }
        }
        if (switched && dirty && preview) { ClearPreview(); resumePreview = true; }
        if (!switched && dirty && resumePreview && mesh) { resumePreview = false; PreviewEdits(); }
        if (dirty && !compact)
        {
            ImGui::TextUnformatted(clipKey.c_str());
            if (ImGui::Button("Save clip")) { Save(); }
            ImGui::SameLine();
            if (ImGui::Button("Discard edits"))
            {
                dirty = false;
                if (assetPreviewPlayback) { OpenClipPreview(fs::u8path(clipKey), selection, false); }
                else { LoadSelection(selection, mesh); }
            }
            if (switched) { ImGui::TextWrapped("Save or discard these edits to switch to the selected character."); }
            ImGui::Separator();
        }
        const MeshAssetInfo* info = mesh ? world.GetAssetManager().FindMeshAsset(mesh->asset) : nullptr;
        if ((!switched || !dirty) && mesh && info && target == selection)
        {
            if (loaded && bone.empty() && !clip.tracks.empty()) { bone = clip.tracks.front().bone; }
            if (compact)
            {
                const float rightEdge = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
                const float spacing = ImGui::GetStyle().ItemSpacing.x;
                if (loaded)
                {
                    const bool playing = world.IsAnimationPlaying(target);
                    if (ImGui::Button(playing ? "Pause" : "Play")) { world.SetAnimationPlaying(target, !playing); }
                }
                if (rightEdge - ImGui::GetItemRectMax().x > font * 14.f)
                {
                    ImGui::SameLine();
                }
                DrawPreviewModePicker();
                if (loaded)
                {
                    const std::string filename = fs::u8path(clipKey).filename().u8string();
                    if (ImGui::GetItemRectMax().x + spacing + ImGui::CalcTextSize(filename.c_str()).x < rightEdge)
                    {
                        ImGui::SameLine();
                        ImGui::TextUnformatted(filename.c_str());
                    }
                    DrawTimeRuler();
                }
                if (!status.empty()) { ImGui::TextWrapped("%s", status.c_str()); }
                const ImVec2 size = ImGui::GetContentRegionAvail();
                if (drawPreview && size.x > 0.f && size.y > 0.f) { drawPreview(target, size, previewMode, bone); }
                ImGui::End();
                return changed;
            }
            ImGui::BeginDisabled(dirty || importJob.valid());
            if (ImGui::Button("New clip..."))
            {
                const fs::path file = ChooseAnimationFile(owner, document.GetContentRoot(), "Untitled.anim", true);
                fs::path path;
                AnimationClip next;
                next.skeletonAsset = info->skeletonAsset;
                if (!file.empty() && CheckDestination(file, path)) { changed |= Bind(selection, path, next, true); browser.Refresh(); }
            }
            ImGui::SameLine();
            DrawClipPicker(selection);
            ImGui::SameLine();
            if (ImGui::Button("Import VMD...")) { StartImport(selection, *mesh); }
            DrawMmdSourceMenu(*mesh);
            if (assetPreviewPlayback && mesh->animationClip != clipKey)
            {
                if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 11.f) { ImGui::SameLine(); }
                if (ImGui::Button("Assign to character")) { changed |= Bind(selection, document.GetContentRoot() / fs::u8path(clipKey), clip); }
                ImGui::SetItemTooltip("Use this clip on the scene character. Save the scene to keep the assignment.");
            }
            const std::string label = clipKey.empty() ? "Drop an animation clip or VMD" : fs::u8path(clipKey).filename().u8string();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted("Clip");
            ImGui::SameLine();
            ImGui::Button((label + "###Clip").c_str(), {-1.f, 0.f});
            ImGui::SetItemTooltip("%s", clipKey.empty() ? "Drop a clip from the Content Browser" : clipKey.c_str());
            const std::string dropped = AcceptAssetDrop(AnimationAssetPayloadType);
            if (!dirty && !importJob.valid() && !dropped.empty())
            {
                const fs::path file = fs::u8path(dropped);
                if (AssetFileExtensions::Equals(file.extension().u8string(), AnimationClipExtension)) { OpenClipPreview(file, selection, false); }
                else { changed |= Assign(selection, file); }
            }
            if (!clipKey.empty() && ImGui::BeginPopupContextItem("Clip actions"))
            {
                if (loaded && clip.skeletonAsset.empty() && !info->skeletonAsset.empty() &&
                    ImGui::MenuItem("Assign character skeleton to clip"))
                {
                    AnimationClip bound = clip;
                    bound.skeletonAsset = info->skeletonAsset;
                    if (world.IsAnimationCompatible(meshKey, bound, &status))
                    {
                        clip = std::move(bound);
                        PreviewEdits();
                    }
                }
                if (ImGui::MenuItem("Reimport from source", nullptr, false, clip.importSource.has_value()))
                { StartReimport(document.GetContentRoot() / fs::u8path(clipKey)); }
                if (ImGui::MenuItem("Locate in Content Browser")) { browser.Reveal(fs::u8path(clipKey)); }
                if (assetPreviewPlayback && ImGui::MenuItem("Return to assigned clip")) { LoadSelection(selection, mesh); }
                else if (!assetPreviewPlayback && ImGui::MenuItem("Remove clip from this character"))
                { changed |= Assign(selection, {}); }
                ImGui::EndPopup();
            }
            ImGui::EndDisabled();
            if (importJob.valid())
            {
                ImGui::TextDisabled("Importing MMD motion...");
                ImGui::SameLine();
                if (ImGui::SmallButton("Cancel import")) { cancelImport.store(true); }
            }
            // Keep the ruler within reach when the track list sits below the preview.
            const bool sideBySide = loaded && ImGui::GetContentRegionAvail().x >= font * 29.f;
            if (loaded && !sideBySide)
            {
                ImGui::SeparatorText("Timeline");
                DrawTransport(*mesh, changed);
            }
            DrawPreviewWorkspace(*info, drawPreview, sideBySide);
            if (loaded)
            {
                if (sideBySide)
                {
                    ImGui::SeparatorText("Timeline");
                    DrawTransport(*mesh, changed);
                }
                if (revealKeyEditor) { ImGui::SetNextItemOpen(true); revealKeyEditor = false; }
                if (ImGui::CollapsingHeader("Bone keys")) { DrawKeyEditor(*info); }
            }
            else if (clipKey.empty()) { ImGui::TextWrapped("Choose a clip to play this character, or create a new clip to record bone keys."); }
        }
        else if (!dirty) { ImGui::TextWrapped("Add a skeletal mesh to the scene to preview an animation."); }
        if (!status.empty()) { ImGui::TextWrapped("%s", status.c_str()); }
        ImGui::End();
        return changed;
    }
}
