#include "MikuEditorPrivate.h"
#include "RenderDocBreadPlugin.h"
#include "Editor/Animation/AnimationEditor.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Workspace/EditorWorkspace.h"
#include "Editor/Project/ProjectBrowser.h"
#include "Framework/Platform/SceneFileDialog.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/Scene/World.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/Log/Log.h"
#include "Framework/Presentation/EditorPresentation.h"
#include "Framework/Platform/WindowSystem.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <imgui.h>
#include <imgui_internal.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        fs::path EditorExecutable()
        {
            wchar_t buffer[32768]{};
            const DWORD length = GetModuleFileNameW(nullptr, buffer, DWORD(std::size(buffer)));
            return length && length < std::size(buffer) ? fs::path(buffer) : fs::path{};
        }

    }

    void MikuEditor::Impl::LaunchProject(const fs::path& file)
    {
        if (!ProjectDescriptor::Load(file, &sceneFileStatus)) { return; }
        const fs::path executable = EditorExecutable();
        std::wstring command = L"\"" + executable.wstring() + L"\" --project \"" + file.wstring() + L"\"";
        if (gpuValidation) { command += L" --gpu-validation"; }
        else if (cpuValidation) { command += L" --debug-layer"; }
        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(executable.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW,
                            nullptr, file.parent_path().c_str(), &startup, &process))
        { Log::Error("Cannot launch project: " + std::system_category().message(GetLastError()), &sceneFileStatus); return; }
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        session.AddRecentProject(file);
        sceneFileStatus = "Opened project in a new window";
    }

    void MikuEditor::Impl::ApplyWorkspaceTool(WorkspaceTool tool)
    {
        switch (tool)
        {
        case WorkspaceTool::CaptureViewport:
        case WorkspaceTool::CaptureEditor: pendingCapture = tool; break;
        case WorkspaceTool::OpenRenderDocBread:
        case WorkspaceTool::LaunchRenderDocBreadStandalone:
        {
            const bool opened = tool == WorkspaceTool::LaunchRenderDocBreadStandalone
                ? RenderDocBreadPlugin::LaunchStandalone(EditorExecutable().parent_path(), sceneFileStatus)
                : RenderDocBreadPlugin::Open(sceneFileStatus);
            if (opened) { sceneFileStatus = "Opened RenderDocBread"; }
            else
            {
                MIKU_CORE_ERROR("{}", sceneFileStatus);
                workspacePanels.ShowOutputLog();
                outputLog.Open();
            }
            break;
        }
        case WorkspaceTool::Preferences: showPreferences = true; break;
        case WorkspaceTool::OutputLog: workspacePanels.ShowOutputLog(); outputLog.Open(); break;
        case WorkspaceTool::ToggleContentDrawer: workspacePanels.ToggleDrawer(); break;
        case WorkspaceTool::DockContentBrowser: workspacePanels.SetContentDocked(true); break;
        case WorkspaceTool::ResetLayout:
            workspacePanels = {};
            ImGui::MarkIniSettingsDirty();
            break;
        case WorkspaceTool::ShowAssetViewer: assetBrowser->ShowViewer(); break;
        case WorkspaceTool::Animation: animationEditor->Open(); break;
        case WorkspaceTool::BrowseCurrentScene:
            if (document->HasSavedFile()) { assetBrowser->Reveal(document->GetPath()); }
            break;
        case WorkspaceTool::SaveLayout:
            if (!session.layoutPath.empty()) { ImGui::SaveIniSettingsToDisk(session.layoutPath.c_str()); sceneFileStatus = "Workspace layout saved"; }
            break;
        case WorkspaceTool::LoadLayout:
        {
            std::error_code ec;
            if (fs::is_regular_file(fs::u8path(session.layoutPath), ec))
            { ImGui::LoadIniSettingsFromDisk(session.layoutPath.c_str()); sceneFileStatus = "Workspace layout loaded"; }
            else { sceneFileStatus = "No saved layout for this project"; }
            break;
        }
        case WorkspaceTool::NewProject:
        case WorkspaceTool::OpenProject:
        case WorkspaceTool::RecentProjects:
        {
            const fs::path location = session.projectFile.empty() ? document->GetContentRoot().parent_path() :
                                                                   session.projectFile.parent_path().parent_path();
            const ProjectBrowserPage page = tool == WorkspaceTool::NewProject ? ProjectBrowserPage::New : ProjectBrowserPage::Recent;
            projectBrowser = std::make_unique<ProjectBrowser>(*presentation->GetImages(), session.recentProjects, location,
                EditorExecutable().parent_path() / "EditorContent/Shaders",page);
            break;
        }
        case WorkspaceTool::ProjectSettings:
        {
            if (session.projectFile.empty()) { sceneFileStatus = "Open a project to edit its settings"; break; }
            const std::optional<ProjectDescriptor> project = ProjectDescriptor::Load(session.projectFile, &sceneFileStatus);
            if (!project) { break; }
            std::snprintf(projectName, sizeof(projectName), "%s", project->name.c_str());
            const fs::path startup = project->editorStartupMap.lexically_relative(project->contentDirectory);
            std::snprintf(startupAsset, sizeof(startupAsset), "%s", startup.generic_u8string().c_str());
            showProjectSettings = true;
            break;
        }
        default: break;
        }
    }

    void MikuEditor::Impl::CaptureEditorFrame()
    {
        if (pendingCapture == WorkspaceTool::None) { return; }
        const bool captureUi = pendingCapture == WorkspaceTool::CaptureEditor;
        pendingCapture = WorkspaceTool::None;
        const std::string name = std::to_string(std::chrono::system_clock::now().time_since_epoch().count()) + (captureUi ? "-Editor.png" : "-Viewport.png");
        const fs::path path = session.savedDirectory / "Screenshots" / name;
        const bool success = captureUi ? presentation->CaptureWindow(path) : presentation->CaptureScene(displayTexture, path);
        sceneFileStatus = success ? "Captured " + path.u8string() : "Screenshot failed";
    }

    void MikuEditor::Impl::PlaceBasicShape(PlaceShape shape)
    {
        const char* name = shape == PlaceShape::Cube ? "Cube.glb" : shape == PlaceShape::Sphere ? "Sphere.glb" : "Plane.glb";
        const fs::path source = EditorExecutable().parent_path() / "EditorContent/BasicShapes" / name;
        const fs::path target = document->GetContentRoot() / "BasicShapes" / name;
        std::error_code ec;
        fs::create_directories(target.parent_path(), ec);
        if (!ec) { fs::copy_file(source, target, fs::copy_options::skip_existing, ec); }
        if (ec) { Log::Error("Cannot install basic shape: " + ec.message(), &sceneFileStatus); return; }
        const SceneEntity added = document->AddModel(target);
        if (added == NullSceneEntity) { sceneFileStatus = document->GetLastError(); return; }
        scenePanels->SelectEntity(added);
        NotifySceneEdited();
    }

    void MikuEditor::Impl::ClearSceneRecovery()
    {
        session.ClearCurrentBackup();
        if (recoveredBackup.empty()) { return; }
        std::error_code ec;
        fs::remove(recoveredBackup, ec);
        if (!ec) { recoveredBackup.clear(); }
    }

    void MikuEditor::Impl::DrawEditorTools()
    {
        const bool wasOpen = workspacePanels.outputLogOpen;
        const std::string command = outputLog.Draw(workspacePanels.outputLogOpen);
        if (workspacePanels.outputLogOpen != wasOpen) { ImGui::MarkIniSettingsDirty(); }
        if (!command.empty()) { ExecuteConsoleCommand(command); }
        if (showPreferences)
        {
            if (ImGui::Begin("Editor Preferences", &showPreferences))
            {
                bool changed = ImGui::Checkbox("Autosave modified scenes", &session.autosave);
                ImGui::SetNextItemWidth(ImGui::GetFontSize() * 11);
                changed |= ImGui::SliderInt("Autosave interval", &session.autosaveSeconds, 10, 3600, "%d s", ImGuiSliderFlags_Logarithmic);
                changed |= ImGui::Checkbox("Remember workspace layout", &session.restoreLayout);
                if (ImGui::CollapsingHeader("Keyboard shortcuts")) { DrawShortcutPreferences(); }
                if (changed) { session.SavePreferences(); ImGui::GetIO().IniFilename = session.restoreLayout ? session.layoutPath.c_str() : nullptr; }
            }
            ImGui::End();
        }
        if (projectBrowser)
        {
            const char* title = "Project Browser";
            if (!ImGui::IsPopupOpen(title)) { ImGui::OpenPopup(title); }
            const ImGuiViewport& viewport = *ImGui::GetMainViewport();
            const ImVec2 display = viewport.WorkSize;
            ImGui::SetNextWindowViewport(viewport.ID);
            ImGui::SetNextWindowPos(viewport.GetWorkCenter(), ImGuiCond_Appearing, {.5f, .5f});
            const float f = ImGui::GetFontSize();
            ImGui::SetNextWindowSize({std::min(display.x*.96f,f*65.f),std::min(display.y*.94f,f*39.f)},ImGuiCond_Appearing);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
            bool open = true;
            std::optional<ProjectDescriptor> project;
            if (ImGui::BeginPopupModal(title,&open,ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking))
            {
                if (projectBrowser->Draw(reinterpret_cast<void*>(window->GetNativeHandle()),project))
                { open=false; ImGui::CloseCurrentPopup(); }
                ImGui::EndPopup();
            }
            ImGui::PopStyleVar();
            if (!open)
            {
                projectBrowser.reset();
                if (project) { LaunchProject(project->descriptorPath); }
            }
        }
        if (showProjectSettings)
        {
            if (ImGui::Begin("Project Settings", &showProjectSettings))
            {
                ImGui::TextWrapped("%s", session.projectFile.u8string().c_str());
                ImGui::TextWrapped("Content directory: %s", document->GetContentRoot().u8string().c_str());
                ImGui::InputText("Project name", projectName, sizeof(projectName));
                ImGui::InputText("Editor startup map (Content-relative)", startupAsset, sizeof(startupAsset));
                if (ImGui::Button("Save project settings"))
                {
                    const fs::path relative = fs::u8path(startupAsset).lexically_normal();
                    std::error_code ec;
                    if (!projectName[0] || relative.empty() || relative.has_root_path() || *relative.begin() == ".." ||
                        !fs::is_regular_file(document->GetContentRoot() / relative, ec)) { sceneFileStatus = "Enter a name and an existing asset inside Content"; }
                    else
                    {
                        std::ifstream input(session.projectFile);
                        nlohmann::json data = nlohmann::json::parse(input, nullptr, false);
                        input.close();
                        if (data.is_object())
                        {
                            data["name"] = projectName;
                            data["editorStartupMap"] = relative.generic_u8string();
                            if (WriteTextFileAtomically(session.projectFile, data.dump(2), &sceneFileStatus))
                            { sceneFileStatus = "Project settings saved for the next launch"; }
                        }
                        else { Log::Error("Cannot read project settings", &sceneFileStatus); }
                    }
                }
            }
            ImGui::End();
        }
        DrawSceneRecovery();
    }

    void MikuEditor::Impl::DrawShortcutPreferences()
    {
        constexpr const char* title = "Assign keyboard shortcut";
        for (unsigned i = 0; i < session.shortcuts.entries.size(); ++i)
        {
            const ShortcutBinding& binding = session.shortcuts.entries[i];
            ImGui::PushID(static_cast<int>(i));
            const bool pressed = ImGui::Button(ImGui::GetKeyChordName(binding.chord), {ImGui::GetFontSize() * 8, 0});
            ImGui::SameLine();
            ImGui::TextUnformatted(binding.name);
            ImGui::PopID();
            if (pressed) { rebinding = static_cast<EditorShortcut>(i); ImGui::OpenPopup(title); }
        }
        if (ImGui::Button("Restore default shortcuts")) { session.shortcuts = EditorShortcuts{}; session.SavePreferences(); }
        if (!ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) { return; }
        ImGui::Text("Press a new shortcut for %s.", session.shortcuts.entries[static_cast<unsigned>(rebinding)].name);
        if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) { ImGui::CloseCurrentPopup(); }
        for (int key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_GamepadStart; ++key)
        {
            if (key == ImGuiKey_Escape || !ImGui::IsKeyPressed(static_cast<ImGuiKey>(key), false) ||
                (key >= ImGuiKey_LeftCtrl && key <= ImGuiKey_RightSuper)) { continue; }
            if (session.shortcuts.Assign(rebinding, ImGui::GetIO().KeyMods | key))
            { session.SavePreferences(); ImGui::CloseCurrentPopup(); }
            else { sceneFileStatus = "Shortcut is already assigned"; }
            break;
        }
        ImGui::EndPopup();
    }

    void MikuEditor::Impl::ExecuteConsoleCommand(const std::string& command)
    {
        if (command == "save") { ApplySceneFileAction(SceneFileAction::Save); }
        else if (command == "undo") { ApplySceneFileAction(SceneFileAction::Undo); }
        else if (command == "redo") { ApplySceneFileAction(SceneFileAction::Redo); }
        else if (command == "frame") { FrameCamera(FrameTarget::Selection); }
        else if (command == "grid") { showGroundGrid = !showGroundGrid; }
        else if (command == "help") { MIKU_CORE_INFO("Commands: save, undo, redo, frame, grid, help"); }
        else { MIKU_CORE_WARN("Unknown editor command: {}", command); }
    }
}
