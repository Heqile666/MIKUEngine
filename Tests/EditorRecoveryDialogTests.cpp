#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/Serialization/MapFile.h"
#include "Editor/MikuEditorModule.h"
#include <imgui_internal.h>
#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>

namespace
{
    using namespace MIKU;
    namespace fs = std::filesystem;
    constexpr const char* recoveryTitle = "Recover autosaved scene###SceneRecovery";
    constexpr const char* restoredEntity = "Recovered studio light";

    void Require(bool success, const char* operation)
    {
        if (success) { return; }
        std::fprintf(stderr, "Recovery dialog test failed: %s\n", operation);
        std::exit(EXIT_FAILURE);
    }

    void Advance(MikuEditor& editor, int frames)
    {
        for (int i = 0; i < frames; ++i) { Require(editor.Tick(false), "render editor frame"); }
    }

    void Press(MikuEditor& editor, ImGuiWindow& window, const char* button)
    {
        const ImGuiID id = window.GetID(button);
        ImGui::FocusWindow(&window);
        ImGui::SetNavID(id, ImGuiNavLayer_Main, window.NavRootFocusScopeId, ImRect());
        Advance(editor, 2);
        Require(ImGui::GetCurrentContext()->NavIdIsAlive && ImGui::GetCurrentContext()->NavId == id, button);
        ImGui::ActivateItemByID(id);
        Advance(editor, 3);
    }

    ImGuiWindow& RequestNewScene(MikuEditor& editor)
    {
        ImGuiIO& io = ImGui::GetIO();
        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        io.AddKeyEvent(ImGuiKey_N, true);
        Advance(editor, 1);
        io.AddKeyEvent(ImGuiKey_N, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        Advance(editor, 3);
        ImGuiWindow* dialog = ImGui::FindWindowByName("Unsaved scene");
        Require(dialog && dialog->Active && ImGui::GetTopMostPopupModal() == dialog, "confirm unsaved scene");
        return *dialog;
    }

    bool ContainsRestoredEntity(const fs::path& file)
    {
        EntityRegistry entities;
        Require(LoadMap(file, entities), "read saved scene");
        for (const SceneEntity entity : entities.GetEntities())
        {
            const NameComponent* name = entities.TryGet<NameComponent>(entity);
            if (name && name->name == restoredEntity) { return true; }
        }
        return false;
    }

    void RunRecoveryAction(const ProjectDescriptor& project, const fs::path& backup, const char* button, const fs::path& capture = {})
    {
        std::vector<std::string> options{"EditorScenePanelsTests", "--project", project.descriptorPath.u8string()};
        if (!capture.empty()) { options.insert(options.end(), {"--capture-ui", capture.u8string()}); }
        std::vector<char*> arguments;
        for (std::string& option : options) { arguments.push_back(option.data()); }
        MikuEditor editor;
        Require(editor.Init(static_cast<int>(arguments.size()), arguments.data()), "open isolated editor");
        Advance(editor, 12);
        ImGuiWindow* dialog = ImGui::FindWindowByName(recoveryTitle);
        Require(dialog && dialog->Active && dialog == ImGui::GetTopMostPopupModal(), "open modal");
        const bool restore = std::string_view(button) == "Restore scene###RestoreBackup";
        if (!capture.empty() && !restore)
        {
            Require(editor.Tick(true), "capture modal from swap chain");
            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            std::fprintf(stderr, "Recovery capture rect %.0f %.0f %.0f %.0f\n",
                         dialog->Pos.x - viewport->Pos.x, dialog->Pos.y - viewport->Pos.y, dialog->Size.x, dialog->Size.y);
            if (dialog->Size.y < viewport->WorkSize.y * .8f)
            {
                Require(!dialog->ScrollbarY, "ordinary-size dialog fits without vertical scrolling");
            }
        }
        if (std::string_view(button) == "Discard copy###DiscardBackup")
        {
            HANDLE locked = CreateFileW(backup.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            Require(locked != INVALID_HANDLE_VALUE, "lock test backup");
            Press(editor, *dialog, button);
            CloseHandle(locked);
            Require(dialog->Active && fs::is_regular_file(backup), "retain failed discard for retry");
        }
        Press(editor, *dialog, button);
        Require(!dialog->Active && !ImGui::GetTopMostPopupModal(), "dismiss modal");
        Require(!ContainsRestoredEntity(project.editorStartupMap), "protect original until explicit save");
        if (restore)
        {
            Require(fs::is_regular_file(backup), "keep backup until explicit save");
            ImGuiWindow& unsaved = RequestNewScene(editor);
            Require(ImGui::GetCurrentContext()->NavId == unsaved.GetID("Save"), "save has initial keyboard focus");
            if (!capture.empty()) { Require(editor.Tick(true), "capture unsaved scene dialog"); }
            Press(editor, unsaved, "Cancel");
            Require(!unsaved.Active && fs::is_regular_file(backup), "cancel keeps the pending edits");
            RequestNewScene(editor);
            HANDLE locked = CreateFileW(project.editorStartupMap.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
            Require(locked != INVALID_HANDLE_VALUE, "lock test scene");
            Press(editor, unsaved, "Save");
            CloseHandle(locked);
            Require(unsaved.Active && !ContainsRestoredEntity(project.editorStartupMap), "failed save keeps the dialog and edits");
            Press(editor, unsaved, "Save");
            Require(!unsaved.Active, "successful retry dismisses the dialog");
            Require(ContainsRestoredEntity(project.editorStartupMap) && !fs::exists(backup), "save restored scene and release backup");
        }
        else
        {
            const bool postponed = std::string_view(button) == "Later###Later";
            Require(fs::is_regular_file(backup) == postponed, "preserve postponed / remove discarded copy");
        }
    }
}

void CheckRecoveryDialog(const std::filesystem::path& outputDirectory, const std::filesystem::path& sourceProject)
{
    const fs::path output = fs::weakly_canonical(outputDirectory);
    const std::optional<ProjectDescriptor> source = ProjectDescriptor::Load(sourceProject);
    Require(source.has_value(), "load reference project");
    const fs::path outputInSource = output.lexically_relative(fs::canonical(source->rootDirectory));
    Require(outputInSource.empty() || *outputInSource.begin() == "..", "keep evidence outside the reference project");
    Require(!fs::exists(output) && fs::create_directories(output), "create fresh evidence directory");
    Require(_wputenv_s(L"LOCALAPPDATA", (output / "Preferences").c_str()) == 0, "isolate editor preferences");
    const fs::path contentKey = source->contentDirectory.lexically_relative(source->rootDirectory);
    const fs::path sceneKey = source->editorStartupMap.lexically_relative(source->contentDirectory);
    Require(!contentKey.empty() && *contentKey.begin() != ".." && !sceneKey.empty() && *sceneKey.begin() != "..", "portable project");
    const fs::path projectRoot = output / "Project";
    fs::create_directories((projectRoot / contentKey).parent_path());
    fs::copy(source->contentDirectory, projectRoot / contentKey, fs::copy_options::recursive);
    const fs::path descriptor = projectRoot / source->descriptorPath.filename();
    fs::copy_file(source->descriptorPath, descriptor);
    const std::optional<ProjectDescriptor> isolated = ProjectDescriptor::Load(descriptor);
    Require(isolated.has_value(), "load independent project");
    const fs::path backup = projectRoot / "Saved/Autosaves/Interrupted/Named" / sceneKey;
    fs::create_directories(backup.parent_path());
    EntityRegistry entities;
    Require(LoadMap(isolated->editorStartupMap, entities) && !ContainsRestoredEntity(isolated->editorStartupMap), "seed recovery scene");
    entities.CreateEntity(restoredEntity);
    Require(SaveMap(backup, entities), "write autosave copy");
    fs::last_write_time(isolated->editorStartupMap, fs::last_write_time(backup) - std::chrono::minutes(1));
    RunRecoveryAction(*isolated, backup, "Later###Later", output / "SceneRecovery.png");
    RunRecoveryAction(*isolated, backup, "Restore scene###RestoreBackup", output / "UnsavedScene.png");
    fs::copy_file(source->editorStartupMap, isolated->editorStartupMap, fs::copy_options::overwrite_existing);
    Require(SaveMap(backup, entities), "write separate discard fixture");
    fs::last_write_time(isolated->editorStartupMap, fs::last_write_time(backup) - std::chrono::minutes(1));
    RunRecoveryAction(*isolated, backup, "Discard copy###DiscardBackup");
    std::puts("Recovery dialog passed: Later, restart, Restore and Save, failed Discard and retry.");
    std::fflush(stdout);
}
