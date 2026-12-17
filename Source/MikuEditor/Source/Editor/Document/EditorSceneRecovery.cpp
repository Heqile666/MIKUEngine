#include "Editor/MikuEditorPrivate.h"
#include "Framework/UI/EditorDocumentDialog.h"
#include "Framework/UI/EditorIcons.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Framework/Platform/FileDialogs.h"
#include "EditorDocumentCommands.h"
#include "Framework/UI/EditorTheme.h"
#include <imgui.h>

namespace MIKU
{
    namespace
    {
        void DrawRecoveryFile(const RecoveryFile& file, const std::filesystem::path& content, std::string& error)
        {
            const float font = ImGui::GetFontSize();
            const std::string name = file.original.empty() ? "Untitled scene" : file.original.filename().u8string();
            const std::string folder = file.original.empty() ? "Unsaved scene" :
                (content.filename() / file.original.parent_path().lexically_relative(content)).lexically_normal().generic_u8string();
            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {font * .8f, font * .68f});
            if (ImGui::BeginChild("##BackupFile", {0, 0}, ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysAutoResize |
                                  ImGuiChildFlags_AutoResizeY, ImGuiWindowFlags_NoScrollbar))
            {
                const float iconSize = font * 2.4f;
                const ImVec2 pos = ImGui::GetCursorScreenPos();
                ImDrawList& draw = *ImGui::GetWindowDrawList();
                draw.AddRectFilled(pos, {pos.x + iconSize, pos.y + iconSize}, ImGui::GetColorU32(ImGuiCol_Header), font * .2f);
                EditorIcons::Draw(draw, EditorIcons::Icon::Scene, {pos.x + iconSize * .5f, pos.y + iconSize * .5f},
                                  font * 1.45f, ImGui::GetColorU32(ImGuiCol_CheckMark));
                ImGui::Dummy({iconSize, iconSize});
                ImGui::SameLine(0, font * .7f);
                if (ImGui::BeginTable("##FileInfo", 2, ImGuiTableFlags_SizingStretchProp))
                {
                    ImGui::TableSetupColumn("Scene", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Location", ImGuiTableColumnFlags_WidthFixed, font + 2.f * ImGui::GetStyle().FramePadding.x);
                    ImGui::TableNextColumn();
                    ImGui::PushFont(GetEditorHeadingFont(), 0.f);
                    ImGui::TextWrapped("%s", name.c_str());
                    ImGui::PopFont();
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("%s", folder.c_str());
                    ImGui::PopStyleColor();
                    ImGui::TableNextColumn();
                    if (EditorIcons::ToolButton("##LocateBackup", EditorIcons::Icon::Browse, nullptr, "Show autosave in File Explorer"))
                    { ShowInFileExplorer(file.backup, error); }
                    ImGui::EndTable();
                }
                if (!file.savedAtLocal.empty())
                {
                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::TextDisabled("Autosaved");
                    ImGui::SameLine(0, font * .6f);
                    ImGui::TextUnformatted(file.savedAtLocal.c_str());
                }
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor();
        }
    }

    void MikuEditor::Impl::ClearSceneRecovery()
    {
        session.ClearCurrentBackup();
        if (recoveredBackup.empty()) { return; }
        std::error_code ec;
        std::filesystem::remove(recoveredBackup, ec);
        if (!ec) { recoveredBackup.clear(); }
    }

    void MikuEditor::Impl::DrawSceneRecovery()
    {
        const RecoveryFile* file = session.NextRecovery();
        if (!file || pendingChange != SceneFileAction::None || sceneHistory.IsDirty()) { return; }
        constexpr const char* title = "Recover autosaved scene###SceneRecovery";
        if (!BeginDocumentDialog(title, "Recover autosaved scene", "Open the autosaved copy to review your changes before saving.")) { return; }
        DrawRecoveryFile(*file, document->GetContentRoot(), recoveryError);
        if (!recoveryError.empty())
        {
            ImGui::Spacing();
            ImGui::TextWrapped("%s", recoveryError.c_str());
        }
        const DocumentDialogAction action = DrawDocumentDialogActions(
            {"Restore scene###RestoreBackup", "Open the autosaved copy."}, {"Discard copy###DiscardBackup", "Delete this autosave from disk."},
            {"Later###Later", "Keep this copy for the next time you open the project."});
        bool handled = false;
        if (action == DocumentDialogAction::Confirm)
        {
            if (document->RestoreRecoveryCopy(file->backup, file->original))
            {
                recoveredBackup = file->backup;
                if (ResetSceneSession(false)) { handled = session.DismissRecovery(false); }
                else { recoveryError = "The scene opened, but its edit history could not be initialized."; }
            }
            else { recoveryError = document->GetLastError(); }
        }
        else if (action == DocumentDialogAction::Cancel || action == DocumentDialogAction::Discard)
        { handled = session.DismissRecovery(action == DocumentDialogAction::Discard, &recoveryError); }
        if (handled) { recoveryError.clear(); ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
}
