#include "EditorDocumentCommands.h"
#include "Editor/MikuEditorPrivate.h"
#include "Framework/UI/EditorDocumentDialog.h"
#include "Framework/UI/EditorTheme.h"
#include "Editor/Animation/AnimationEditor.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Framework/UI/EditorIcons.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Workspace/EditorWorkspace.h"
#include "Editor/Scene/ScenePanels.h"
#include "Framework/Platform/FileDialogs.h"
#include "Engine/World/World.h"
#include "Framework/Platform/WindowSystem.h"
#include <imgui.h>

namespace MIKU
{
    bool MikuEditor::Impl::ResetSceneSession(bool clean)
    {
        if (animationEditor) { animationEditor->ResetDocument(); }
        EntityRegistry& registry = world->GetEntityRegistry();
        scenePanels->ResetForScene(registry);
        UpdateFrameBounds(FrameTarget::Scene);
        viewport.camera.ResetNavigation();
        viewportTools.ResetForScene();
        cameraFramePending = true;
        return sceneHistory.Reset(registry, scenePanels->GetSelection(), clean);
    }

    bool MikuEditor::Impl::SaveDocument(bool choosePath)
    {
        if (!sceneHistory.Commit(world->GetEntityRegistry(), scenePanels->GetSelection()))
        { sceneFileStatus = "Could not record the current scene edits."; return false; }
        bool saved;
        if (choosePath || document->GetPath().empty())
        {
            const std::filesystem::path target = ChooseSceneFile(reinterpret_cast<void*>(window->GetNativeHandle()),
                document->GetContentRoot(), document->GetPath(), true);
            if (target.empty()) { sceneFileStatus = "Choose a file to save this scene."; return false; }
            saved = document->SaveAs(target);
        }
        else { saved = document->Save(); }
        if (!saved) { sceneFileStatus = document->GetLastError(); return false; }
        session.RememberScene(document->GetPath(), document->GetContentRoot());
        sceneHistory.MarkSaved();
        ClearSceneRecovery();
        sceneFileStatus = "Saved " + document->GetPath().filename().u8string();
        MIKU_CORE_INFO("{}", sceneFileStatus);
        return true;
    }

    void MikuEditor::Impl::ApplySceneFileAction(SceneFileAction action)
    {
        if (action == SceneFileAction::Save || action == SceneFileAction::SaveAs)
        {
            SaveDocument(action == SceneFileAction::SaveAs);
        }
        else if (action == SceneFileAction::Undo || action == SceneFileAction::Redo)
        {
            std::vector<SceneEntity> selection = scenePanels->GetSelection();
            const bool undo = action == SceneFileAction::Undo;
            if (undo ? sceneHistory.Undo(*world, selection) : sceneHistory.Redo(*world, selection))
            {
                scenePanels->SetSelection(selection);
                const SceneEntity camera = scenePanels->GetViewportCamera();
                if (!world->GetEntityRegistry().TryGet<CameraComponent>(camera)) { scenePanels->SetViewportCamera(NullSceneEntity); }
                sceneFileStatus = undo ? "Edit undone" : "Edit redone";
            }
        }
        else if (action == SceneFileAction::Open)
        {
            const std::filesystem::path target = ChooseSceneFile(reinterpret_cast<void*>(window->GetNativeHandle()),
                document->GetContentRoot(), document->GetPath(), false);
            if (!target.empty()) { RequestSceneChange(action, target); }
        }
        else { RequestSceneChange(action); }
    }

    void MikuEditor::Impl::RequestSceneChange(SceneFileAction action, const std::filesystem::path& path)
    {
        if (action == SceneFileAction::None || pendingChange != SceneFileAction::None || queuedMap) { return; }
        if (action == SceneFileAction::Close) { pendingShaderPath = assetBrowser->ModifiedShader(); }
        if (pendingShaderPath.empty() && !sceneHistory.IsDirty() && !animationEditor->IsDirty())
        { ExecuteSceneChange(action, path); return; }
        pendingChange = action;
        pendingScenePath = path;
        discardAnimationOnChange = false;
        pendingSaveError.clear();
    }

    void MikuEditor::Impl::ExecuteSceneChange(SceneFileAction action, const std::filesystem::path& path, bool clearRecovery)
    {
        switch (action)
        {
        case SceneFileAction::New:
            if (!document->NewWorld() || !ResetSceneSession(true)) { sceneFileStatus = document->GetLastError(); return; }
            sceneFileStatus = "New scene";
            break;
        case SceneFileAction::Open:
        case SceneFileAction::Reload:
        {
            // Finish presenting the current frame before giving the importer exclusive access to the renderer.
            const bool reload = action == SceneFileAction::Reload;
            queuedMap = MapRequest{reload ? document->GetPath() : path, reload, clearRecovery};
            return;
        }
        case SceneFileAction::Close: exitRequested = true; break;
        default: return;
        }
        if (clearRecovery) { ClearSceneRecovery(); }
    }

    void MikuEditor::Impl::OpenQueuedMap()
    {
        if (!queuedMap) { return; }
        const auto request = std::move(*queuedMap);
        queuedMap.reset();
        const std::string name = request.file.filename().u8string();
        mapLoadError.clear();
        if (!LoadSceneWithProgress(request.file, false))
        {
            sceneFileStatus = "Could not open " + name;
            if (mapLoadError.empty()) { mapLoadError = sceneFileStatus + "\n" + document->GetLastError(); }
            return;
        }
        if (!ResetSceneSession(true))
        {
            mapLoadError = sceneFileStatus = "Opened " + name + " but could not initialize its edit history.";
            return;
        }
        if (request.clearRecovery) { ClearSceneRecovery(); }
        session.RememberScene(document->GetPath(), document->GetContentRoot());
        sceneFileStatus = (request.reload ? "Reloaded " : "Opened ") + name;
    }

    namespace
    {
        const char* SaveHeading(SceneFileAction action)
        {
            switch (action)
            {
            case SceneFileAction::Close: return "Save before closing?";
            case SceneFileAction::Open: return "Save before opening another scene?";
            case SceneFileAction::Reload: return "Save before reloading?";
            case SceneFileAction::New: return "Save before creating a scene?";
            default: return "Save changes?";
            }
        }

        void DrawUnsavedFile(const std::filesystem::path& file, EditorIcons::Icon icon)
        {
            const std::string name = file.empty() ? "Untitled scene" : file.filename().u8string();
            const std::string folder = file.parent_path().generic_u8string();
            const float font = ImGui::GetFontSize();
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {font * .8f, font * .65f});
            if (ImGui::BeginChild("##ChangedDocument", {0, 0}, ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY |
                                  ImGuiChildFlags_AlwaysAutoResize))
            {
                const ImVec2 p = ImGui::GetCursorScreenPos();
                const float size = font * 2.f;
                ImDrawList& draw = *ImGui::GetWindowDrawList();
                draw.AddRectFilled(p, {p.x + size, p.y + size}, ImGui::GetColorU32(ImGuiCol_Header), font * .2f);
                EditorIcons::Draw(draw, icon,
                                  {p.x + size * .5f, p.y + size * .5f}, font * 1.25f, ImGui::GetColorU32(ImGuiCol_CheckMark));
                ImGui::Dummy({size, size});
                ImGui::SameLine(0, font * .7f);
                ImGui::BeginGroup();
                ImGui::PushFont(GetEditorHeadingFont(), 0);
                ImGui::TextWrapped("%s", name.c_str());
                ImGui::PopFont();
                const std::string location = file.empty() ? "Unsaved scene" : folder;
                if (!location.empty())
                {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("%s", location.c_str());
                    ImGui::PopStyleColor();
                }
                ImGui::EndGroup();
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor();
        }
    }

    void MikuEditor::Impl::DrawDocumentDialogs()
    {
        if (!mapLoadError.empty())
        {
            if (!BeginDocumentDialog("Map load error", "Map loading failed", mapLoadError.c_str())) { return; }
            if (ImGui::Button("OK", {-1.f, 0.f}) || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            {
                mapLoadError.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
            return;
        }
        if (pendingChange == SceneFileAction::None) { return; }
        const std::filesystem::path& root = document->GetContentRoot();
        if (!pendingShaderPath.empty())
        {
            if (!BeginDocumentDialog("Unsaved shader", SaveHeading(pendingChange),
                "Discarding changes will lose the edits to this shader when you exit.")) { return; }
            DrawUnsavedFile(root.filename() / pendingShaderPath.lexically_relative(root), EditorIcons::Icon::Layers);
            const DocumentDialogAction choice = DrawDocumentDialogActions(
                {"Save & Compile", "Save this shader, compile it and continue."},
                {"Discard changes", "Discard this shader's edits on exit."},
                {"Cancel", "Keep editing."});
            if (choice == DocumentDialogAction::None) { ImGui::EndPopup(); return; }
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();

            const auto shader = std::exchange(pendingShaderPath, {});
            // Open the draft before saving so a compiler diagnostic stays in the active editor.
            if (choice == DocumentDialogAction::Confirm) { assetBrowser->Select(shader); }
            if (choice == DocumentDialogAction::Cancel ||
                (choice == DocumentDialogAction::Confirm && !assetBrowser->SaveShader(shader)))
            {
                pendingChange = SceneFileAction::None;
                return;
            }
            // Skip discarded drafts without deleting them. A later dialog may still cancel the exit.
            pendingShaderPath = assetBrowser->ModifiedShader(shader);
            if (pendingShaderPath.empty() && !animationEditor->IsDirty() && !sceneHistory.IsDirty())
            { ExecuteSceneChange(std::exchange(pendingChange, SceneFileAction::None), {}, true); }
            return;
        }
        const bool animation = animationEditor->IsDirty() && !discardAnimationOnChange;
        const bool untitled = !animation && document->GetPath().empty();
        const char* message = animation ? "Discarding changes will lose the edits to this animation clip." :
                              untitled ? "Discarding changes will lose this unsaved scene." :
                                         "Discarding changes will lose the edits made since the last scene save.";
        if (!BeginDocumentDialog(animation ? "Unsaved animation" : "Unsaved scene", SaveHeading(pendingChange), message)) { return; }

        const std::filesystem::path file = animation ? root.filename() / std::filesystem::u8path(animationEditor->GetClipKey()) :
            untitled ? std::filesystem::path{} : root.filename() / document->GetPath().lexically_relative(root);
        DrawUnsavedFile(file, animation ? EditorIcons::Icon::SkeletalMesh : EditorIcons::Icon::Scene);
        if (!pendingSaveError.empty()) { ImGui::TextWrapped("%s", pendingSaveError.c_str()); }
        const DocumentDialogAction choice = DrawDocumentDialogActions(
            {animation ? "Save clip" : "Save", "Save the displayed file and continue."},
            {animation ? "Discard clip edits" : "Discard changes", "Continue with the last saved version."},
            {"Cancel", "Keep editing."});
        if (choice == DocumentDialogAction::None) { ImGui::EndPopup(); return; }
        if (choice == DocumentDialogAction::Confirm && !(animation ? animationEditor->Save() : SaveDocument(false)))
        {
            pendingSaveError = animation ? animationEditor->GetStatus() : sceneFileStatus;
            ImGui::EndPopup();
            return;
        }
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        pendingSaveError.clear();
        if (animation && choice != DocumentDialogAction::Cancel && sceneHistory.IsDirty())
        {
            // Keep the live clip intact until the scene change succeeds. Cancel in the next dialog keeps both documents.
            discardAnimationOnChange = choice == DocumentDialogAction::Discard;
            return;
        }
        const SceneFileAction action = std::exchange(pendingChange, SceneFileAction::None);
        const std::filesystem::path path = std::exchange(pendingScenePath, {});
        discardAnimationOnChange = false;
        if (choice != DocumentDialogAction::Cancel) { ExecuteSceneChange(action, path, true); }
    }
}
