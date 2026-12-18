#include "Foundation/Mathematics/MathUtility.h"
#include "EditorWorkspace.h"
#include "Editor/Scene/ScenePanels.h"
#include "Framework/UI/EditorIcons.h"
#include "Framework/Diagnostics/OutputLog.h"
#include "Editor/Viewport/ViewportTools.h"
#include "WorkspacePanels.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <algorithm>
#include <cstring>

namespace MIKU
{
    void WorkspacePanels::RegisterLayoutSettings()
    {
        ImGuiSettingsHandler handler;
        handler.TypeName = "Workspace";
        handler.TypeHash = ImHashStr(handler.TypeName);
        handler.UserData = this;
        handler.ReadInitFn = [](ImGuiContext*, ImGuiSettingsHandler* settings)
        {
            // Older layouts always displayed the browser and log as docked tabs.
            WorkspacePanels& panels = *static_cast<WorkspacePanels*>(settings->UserData);
            panels = {};
            panels.contentDocked = true;
            panels.outputLogOpen = true;
        };
        handler.ReadOpenFn = [](ImGuiContext*, ImGuiSettingsHandler* settings, const char* name) -> void*
        { return std::strcmp(name, "Panels") == 0 ? settings->UserData : nullptr; };
        handler.ReadLineFn = [](ImGuiContext*, ImGuiSettingsHandler*, void* entry, const char* line)
        {
            WorkspacePanels& panels = *static_cast<WorkspacePanels*>(entry);
            if (std::strcmp(line, "ContentDocked=0") == 0) { panels.contentDocked = false; }
            if (std::strcmp(line, "OutputLogOpen=0") == 0) { panels.outputLogOpen = false; }
        };
        handler.WriteAllFn = [](ImGuiContext*, ImGuiSettingsHandler* settings, ImGuiTextBuffer* buffer)
        {
            const WorkspacePanels& panels = *static_cast<WorkspacePanels*>(settings->UserData);
            buffer->appendf("[Workspace][Panels]\nContentDocked=%d\nOutputLogOpen=%d\n\n",
                            panels.contentDocked ? 1 : 0, panels.outputLogOpen ? 1 : 0);
        };
        ImGui::AddSettingsHandler(&handler);
    }

    void WorkspacePanels::ShowContent()
    {
        drawerOpen = !contentDocked;
        drawerAsTab = drawerOpen && outputLogOpen;
        focusContent = true;
    }

    void WorkspacePanels::ShowOutputLog()
    {
        if (!outputLogOpen) { ImGui::MarkIniSettingsDirty(); }
        outputLogOpen = true;
        drawerAsTab = drawerOpen;
    }

    void WorkspacePanels::CloseContent()
    {
        if (contentDocked) { ImGui::MarkIniSettingsDirty(); }
        contentDocked = drawerOpen = drawerAsTab = focusContent = false;
    }

    void WorkspacePanels::ToggleDrawer()
    {
        const ImGuiWindow* tab = drawerAsTab ? ImGui::FindWindowByName(BrowserTitle) : nullptr;
        if (drawerOpen && !(tab && tab->DockNode && !tab->DockTabIsVisible))
        { CloseContent(); ImGui::SetWindowFocus("Viewport"); }
        else { ShowContent(); }
    }

    void WorkspacePanels::SetContentDocked(bool docked)
    {
        contentDocked = docked;
        ShowContent();
        ImGui::MarkIniSettingsDirty();
    }

    namespace
    {
        using EditorIcons::Icon;
        constexpr ImGuiWindowFlags BarFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings;

        void ToolbarDivider()
        {
            ImGui::SameLine();
            const float height = ImGui::GetFrameHeight();
            const float width = ImGui::GetStyle().ItemSpacing.x;
            const ImVec2 at = ImGui::GetCursorScreenPos();
            ImGui::GetWindowDrawList()->AddLine({at.x + width * .5f, at.y + height * .18f},
                {at.x + width * .5f, at.y + height * .82f}, ImGui::GetColorU32(ImGuiCol_Separator));
            ImGui::Dummy({width, height});
            ImGui::SameLine();
        }

        constexpr float ContentHeight = .40f, OutlinerHeight = .42f, CompactToolsHeight = .44f;

        float SidebarWidth(float width, float font)
        {
            return std::clamp(font * 16.5f / width, .28f, .36f);
        }

        // Dear ImGui stores the size of non-central panes in pixels, including in Layout.ini.
        // Recover the split fraction from the two siblings before fitting it to the new window.
        void FitDockSizes(ImGuiDockNode& node, ImVec2 size)
        {
            node.SizeRef = size;
            if (!node.IsSplitNode()) { return; }
            const ImGuiAxis axis = node.SplitAxis;
            ImGuiDockNode& first = *node.ChildNodes[0];
            ImGuiDockNode& second = *node.ChildNodes[1];
            const float total = first.SizeRef[axis] + second.SizeRef[axis];
            const float fraction = total > 0.f ? first.SizeRef[axis] / total : .5f;
            const float space = (std::max)(2.f, size[axis] - ImGui::GetStyle().DockingSeparatorSize);
            ImVec2 firstSize = size, secondSize = size;
            firstSize[axis] = std::clamp(space * fraction, 1.f, space - 1.f);
            secondSize[axis] = space - firstSize[axis];
            FitDockSizes(first, firstSize);
            FitDockSizes(second, secondSize);
        }

        bool MatchesDefaultSplit(const ImGuiDockNode& node, ImGuiAxis axis, float firstFraction)
        {
            if (node.SplitAxis != axis || !node.IsSplitNode()) { return false; }
            const float first = node.ChildNodes[0]->SizeRef[axis], second = node.ChildNodes[1]->SizeRef[axis];
            // DockBuilder and the ini writer round split references to whole pixels.
            return std::abs(first - (first + second) * firstFraction) <= 2.f;
        }

        bool IsDefaultDockTab(const char* name, const ImGuiDockNode& leaf)
        {
            if (!leaf.IsLeafNode()) { return false; }
            const ImGuiWindow* window = ImGui::FindWindowByName(name);
            if (window) { return window->DockId == leaf.ID; }
            const ImGuiWindowSettings* settings = ImGui::FindWindowSettingsByID(ImHashStr(name));
            return !settings || settings->DockId == leaf.ID;
        }

        bool IsDefaultDockTree(const ImGuiDockNode& root, float sidebar)
        {
            if (!root.IsSplitNode()) { return false; }
            const ImGuiDockNode* world = root.ChildNodes[0];
            const ImGuiDockNode* files = root.ChildNodes[1];
            const ImGuiDockNode* outliner = files;
            const ImGuiDockNode* inspector = files;
            if (root.SplitAxis == ImGuiAxis_X)
            {
                if (!MatchesDefaultSplit(root, ImGuiAxis_X, 1.f - sidebar) ||
                    !MatchesDefaultSplit(*world, ImGuiAxis_Y, 1.f - ContentHeight) ||
                    !MatchesDefaultSplit(*files, ImGuiAxis_Y, OutlinerHeight)) { return false; }
                outliner = files->ChildNodes[0];
                inspector = files->ChildNodes[1];
                files = world->ChildNodes[1];
                world = world->ChildNodes[0];
            }
            else if (!MatchesDefaultSplit(root, ImGuiAxis_Y, 1.f - CompactToolsHeight)) { return false; }
            return IsDefaultDockTab("Viewport", *world) && IsDefaultDockTab("Outliner", *outliner) &&
                   IsDefaultDockTab("Details", *inspector) && IsDefaultDockTab("Asset Viewer", *inspector) &&
                   IsDefaultDockTab("Content Browser", *files) && IsDefaultDockTab(OutputLog::Title, *files);
        }

        void DockEditorWindows(bool reset)
        {
            const ImGuiViewportP* viewport = static_cast<ImGuiViewportP*>(ImGui::GetMainViewport());
            const ImGuiID dock = ImGui::GetID("MikuLevelEditorDock");
            const ImVec2 size = viewport->GetBuildWorkRect().GetSize();
            if (size.x <= 0.0f || size.y <= 0.0f)
            {
                ImGui::DockSpaceOverViewport(dock, viewport, ImGuiDockNodeFlags_KeepAliveOnly);
                return;
            }
            const float width = size.x, height = size.y;
            const float font = ImGui::GetFontSize();
            const bool narrow = width < font * 38.0f;
            const ImGuiID widthKey = ImGui::GetID("MikuDockWidth");
            const ImGuiID heightKey = ImGui::GetID("MikuDockHeight"), narrowKey = ImGui::GetID("MikuNarrowDock");
            ImGuiStorage& storage = *ImGui::GetStateStorage();
            ImGuiDockNode* node = ImGui::DockBuilderGetNode(dock);
            const float previousWidth = storage.GetFloat(widthKey, 0.f);
            const float previousHeight = storage.GetFloat(heightKey, 0.f);
            const bool previousNarrow = storage.GetBool(narrowKey, node && node->SplitAxis == ImGuiAxis_Y);
            const ImGuiID sidebarKey = ImGui::GetID("MikuDefaultSidebarFraction");
            const float originalSidebar = storage.GetFloat(sidebarKey, SidebarWidth(node && node->Size.x > 0.f ? node->Size.x : width, font));
            storage.SetFloat(widthKey, width);
            storage.SetFloat(heightKey, height);
            storage.SetBool(narrowKey, narrow);
            if (node && (reset || (narrow != previousNarrow && IsDefaultDockTree(*node, originalSidebar))))
            {
                ImGui::DockBuilderRemoveNode(dock);
                node = nullptr;
            }
            if (node && (width != previousWidth || height != previousHeight)) { FitDockSizes(*node, size); }
            if (!node)
            {
                ImGui::DockBuilderAddNode(dock, ImGuiDockNodeFlags_DockSpace);
                ImGui::DockBuilderSetNodeSize(dock, {width, height});
                ImGuiID world, files, outliner, inspector;
                if (narrow)
                {
                    ImGui::DockBuilderSplitNode(dock, ImGuiDir_Down, CompactToolsHeight, &files, &world);
                    outliner = inspector = files;
                }
                else
                {
                    ImGuiID left, right;
                    const float sidebarRatio = SidebarWidth(width, font);
                    storage.SetFloat(sidebarKey, sidebarRatio);
                    ImGui::DockBuilderSplitNode(dock, ImGuiDir_Right, sidebarRatio, &right, &left);
                    ImGui::DockBuilderSplitNode(left, ImGuiDir_Down, ContentHeight, &files, &world);
                    ImGui::DockBuilderSplitNode(right, ImGuiDir_Up, OutlinerHeight, &outliner, &inspector);
                }
                ImGui::DockBuilderDockWindow("Outliner", outliner);
                ImGui::DockBuilderDockWindow("Content Browser", files);
                ImGui::DockBuilderDockWindow(OutputLog::Title, files);
                ImGui::DockBuilderDockWindow("Viewport", world);
                ImGui::DockBuilderDockWindow("Details", inspector);
                ImGui::DockBuilderDockWindow("Asset Viewer", inspector);
                ImGui::DockBuilderFinish(dock);
            }
            else if (!ImGui::FindWindowSettingsByID(ImHashStr(OutputLog::Title)) && !ImGui::FindWindowByName(OutputLog::Title))
            {
                // Extend saved layouts from before the log had a default dock; keep the user's split and tab choices.
                const ImGuiWindowSettings* content = ImGui::FindWindowSettingsByID(ImHashStr("Content Browser"));
                if (content && content->DockId && ImGui::DockBuilderGetNode(content->DockId))
                { ImGui::DockBuilderDockWindow(OutputLog::Title, content->DockId); }
            }
            ImGui::DockSpaceOverViewport(dock, viewport);
        }

        void DrawAddMenu(EntityRegistry& registry, ScenePanels& panels, WorkspaceActions& actions)
        {
            const auto add = [&](const char* label, const char* name)
            {
                if (!ImGui::MenuItem(label)) { return NullSceneEntity; }
                const SceneEntity entity = registry.CreateEntity(name);
                if (entity != NullSceneEntity) { panels.SelectEntity(entity); actions.edited = true; }
                return entity;
            };
            add("Empty entity", "Entity");
            if (const SceneEntity e = add("Folder", "Folder"); e != NullSceneEntity) { registry.Add<FolderComponent>(e); }
            if (const SceneEntity e = add("Camera", "Camera"); e != NullSceneEntity) { registry.Add<CameraComponent>(e); }
            if (const SceneEntity e = add("Directional light", "Directional Light"); e != NullSceneEntity) { registry.Add<DirectionalLightComponent>(e); }
            if (const SceneEntity e = add("Point light", "Point Light"); e != NullSceneEntity) { registry.Add<PointLightComponent>(e); }
            if (const SceneEntity e = add("Spot light", "Spot Light"); e != NullSceneEntity) { registry.Add<SpotLightComponent>(e); }
            if (const SceneEntity e = add("World Environment", "World Environment"); e != NullSceneEntity)
            { registry.Add<WorldEnvironmentComponent>(e); }
            if (const SceneEntity e = add("Post Process Volume", "Post Process Volume"); e != NullSceneEntity)
            { registry.Add<PostProcessVolumeComponent>(e); }
            if (ImGui::BeginMenu("Basic shapes"))
            {
                if (ImGui::MenuItem("Cube")) { actions.shape = PlaceShape::Cube; }
                if (ImGui::MenuItem("Sphere")) { actions.shape = PlaceShape::Sphere; }
                if (ImGui::MenuItem("Plane")) { actions.shape = PlaceShape::Plane; }
                ImGui::EndMenu();
            }
        }

        void DrawFrameItems(WorkspaceActions& actions, bool hasSelection, const EditorShortcuts& shortcuts)
        {
            if (ImGui::MenuItem("Frame selection", ImGui::GetKeyChordName(shortcuts.Get(EditorShortcut::FrameSelection)), false, hasSelection))
            { actions.frame = FrameTarget::Selection; }
            if (ImGui::MenuItem("Frame scene")) { actions.frame = FrameTarget::Scene; }
        }

        std::filesystem::path SelectedMeshFile(const EntityRegistry& registry, const ScenePanels& panels,
                                               const WorkspaceDocumentState& document)
        {
            const MeshComponent* mesh = registry.GetMesh(panels.GetSelectedEntity());
            if (!mesh) { return {}; }
            return std::filesystem::u8path(mesh->asset);
        }

        void DrawMainMenu(EntityRegistry& registry, ScenePanels& panels, const std::string& project,
                          WorkspaceActions& actions, bool hasSavedScene, bool& resetLayout, const WorkspaceDocumentState& document)
        {
            if (!ImGui::BeginMainMenuBar()) { return; }
            const SceneEntity selected = panels.GetSelectedEntity();
            const bool hasSelection = registry.IsValid(selected);
            if (ImGui::BeginMenu("File"))
            {
                if (ImGui::MenuItem("New scene", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::New)))) { actions.file = SceneFileAction::New; }
                if (ImGui::MenuItem("Open scene...", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Open)))) { actions.file = SceneFileAction::Open; }
                if (ImGui::MenuItem("Save scene", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Save)))) { actions.file = SceneFileAction::Save; }
                if (ImGui::MenuItem("Save scene as...", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::SaveAs)))) { actions.file = SceneFileAction::SaveAs; }
                if (document.recentScenes && ImGui::BeginMenu("Recent scenes", !document.recentScenes->empty()))
                {
                    for (const std::filesystem::path& scene : *document.recentScenes)
                    { if (ImGui::MenuItem(scene.generic_u8string().c_str())) { actions.openRecent = scene; } }
                    ImGui::EndMenu();
                }
                if (ImGui::MenuItem("Reload saved scene", nullptr, false, hasSavedScene)) { actions.file = SceneFileAction::Reload; }
                ImGui::Separator();
                if (ImGui::MenuItem("New project...")) { actions.tool = WorkspaceTool::NewProject; }
                if (ImGui::MenuItem("Open project...")) { actions.tool = WorkspaceTool::OpenProject; }
                if (ImGui::MenuItem("Recent projects")) { actions.tool = WorkspaceTool::RecentProjects; }
                if (ImGui::MenuItem("Project settings")) { actions.tool = WorkspaceTool::ProjectSettings; }
                ImGui::Separator();
                if (ImGui::MenuItem("Exit")) { actions.file = SceneFileAction::Close; }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Edit"))
            {
                if (ImGui::MenuItem("Undo", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Undo)), false, document.canUndo)) { actions.file = SceneFileAction::Undo; }
                if (ImGui::MenuItem("Redo", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Redo)), false, document.canRedo)) { actions.file = SceneFileAction::Redo; }
                ImGui::Separator();
                if (ImGui::MenuItem("Cut", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Cut)), false, hasSelection)) { actions.edited = panels.CutSelection(registry); }
                if (ImGui::MenuItem("Copy", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Copy)), false, hasSelection)) { panels.CopySelection(registry); }
                if (ImGui::MenuItem("Paste", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Paste)), false, panels.CanPaste())) { actions.edited = panels.PasteSelection(registry); }
                if (ImGui::MenuItem("Duplicate", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Duplicate)), false, hasSelection)) { actions.edited = panels.DuplicateSelection(registry); }
                if (ImGui::MenuItem("Rename selected entity", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Rename)), false, hasSelection)) { panels.RenameSelection(); }
                if (ImGui::MenuItem("Delete selected entity", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::Delete)), false, hasSelection)) { actions.edited = panels.DeleteSelection(registry); }
                ImGui::Separator();
                if (ImGui::MenuItem("Preferences")) { actions.tool = WorkspaceTool::Preferences; }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Add")) { DrawAddMenu(registry, panels, actions); ImGui::EndMenu(); }
            if (ImGui::BeginMenu("View"))
            {
                DrawFrameItems(actions, hasSelection, document.shortcuts);
                const std::filesystem::path meshFile = SelectedMeshFile(registry, panels, document);
                if (ImGui::MenuItem("Browse to selected mesh", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::BrowseMesh)),
                                    false, !meshFile.empty()))
                { actions.browseMesh = meshFile; }
                if (ImGui::MenuItem("Game View", ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::GameView)), document.gameView))
                { actions.toggleGameView = true; }
                if (ImGui::MenuItem("Hide unselected", nullptr, false, hasSelection)) { actions.edited = panels.HideUnselected(registry); }
                if (ImGui::MenuItem("Show all entities")) { actions.edited = panels.ShowAll(registry); }
                if (ImGui::MenuItem("Capture viewport...")) { actions.tool = WorkspaceTool::CaptureViewport; }
                if (ImGui::MenuItem("Capture editor...")) { actions.tool = WorkspaceTool::CaptureEditor; }
                if (ImGui::BeginMenu("Camera")) { DrawViewportCameraItems(registry, panels); ImGui::EndMenu(); }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Window"))
            {
                for (const char* name : {"Viewport", "Outliner", "Details"})
                {
                    const ImGuiWindow* window = ImGui::FindWindowByName(name);
                    if (ImGui::MenuItem(name, nullptr, false, window && window->WasActive)) { ImGui::SetWindowFocus(name); }
                }
                ImGui::Separator();
                if (ImGui::MenuItem(WorkspacePanels::DrawerTitle, ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::ContentDrawer)), document.panels.drawerOpen))
                { actions.tool = WorkspaceTool::ToggleContentDrawer; }
                if (ImGui::MenuItem(WorkspacePanels::BrowserTitle, nullptr, document.panels.contentDocked))
                { actions.tool = WorkspaceTool::DockContentBrowser; }
                if (ImGui::MenuItem("Asset Viewer")) { actions.tool = WorkspaceTool::ShowAssetViewer; }
                if (ImGui::MenuItem("Animation")) { actions.tool = WorkspaceTool::Animation; }
                if (ImGui::MenuItem(OutputLog::Title)) { actions.tool = WorkspaceTool::OutputLog; }
                if (ImGui::MenuItem("Save layout")) { actions.tool = WorkspaceTool::SaveLayout; }
                if (ImGui::MenuItem("Load layout")) { actions.tool = WorkspaceTool::LoadLayout; }
                if (ImGui::MenuItem("Reset layout")) { resetLayout = true; actions.tool = WorkspaceTool::ResetLayout; }
                ImGui::EndMenu();
            }

            const float right = ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x;
            const float font = ImGui::GetFontSize();
            const float titleWidth = Math::Min(ImGui::CalcTextSize(project.c_str()).x, right - ImGui::GetCursorPosX() - font * 2);
            if (titleWidth >= font * 3)
            {
                ImGui::SetCursorPosX(right - titleWidth);
                const ImVec2 start = ImGui::GetCursorScreenPos();
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), {start.x, start.y + ImGui::GetStyle().FramePadding.y},
                    {start.x + titleWidth, start.y + ImGui::GetFrameHeight()}, start.x + titleWidth, project.c_str(), nullptr, nullptr);
                ImGui::PopStyleColor();
                ImGui::Dummy({titleWidth, ImGui::GetFrameHeight()});
                ImGui::SetItemTooltip("%s", project.c_str());
            }
            ImGui::EndMainMenuBar();
        }

        void DrawToolbar(EntityRegistry& registry, ScenePanels& panels, WorkspaceActions& actions,
                         bool hasSavedScene, const WorkspaceDocumentState& document)
        {
            const float font = ImGui::GetFontSize();
            const float height = ImGui::GetFrameHeight() + font;
            if (ImGui::BeginViewportSideBar("##LevelToolbar", ImGui::GetMainViewport(), ImGuiDir_Up, height, BarFlags))
            {
                const float width = ImGui::GetWindowWidth();
                const bool captions = width >= font * 46.f;
                const bool full = width >= font * 64.f;
                ImGui::SetCursorPosY((height - ImGui::GetFrameHeight()) * 0.5f);
                if (EditorIcons::ToolButton("Save scene", Icon::Save, captions ? "Save" : nullptr, "Save current scene"))
                { actions.file = SceneFileAction::Save; }
                ImGui::SameLine();
                ImGui::BeginDisabled(!hasSavedScene);
                if (EditorIcons::ToolButton("Browse current scene", Icon::Browse, nullptr, "Locate current scene in Content Browser"))
                { actions.tool = WorkspaceTool::BrowseCurrentScene; }
                ImGui::EndDisabled();
                if (captions)
                {
                    ToolbarDivider();
                    ImGui::BeginDisabled(!document.canUndo);
                    if (EditorIcons::ToolButton("Undo", Icon::Undo, nullptr, "Undo last scene edit")) { actions.file = SceneFileAction::Undo; }
                    ImGui::EndDisabled();
                    ImGui::SameLine();
                    ImGui::BeginDisabled(!document.canRedo);
                    if (EditorIcons::ToolButton("Redo", Icon::Redo, nullptr, "Redo scene edit")) { actions.file = SceneFileAction::Redo; }
                    ImGui::EndDisabled();
                }
                ToolbarDivider();
                if (EditorIcons::ToolButton("Add entity", Icon::Add, full ? "Add entity" : captions ? "Add" : nullptr, "Create entity", true))
                { ImGui::OpenPopup("AddEntity"); }
                if (ImGui::BeginPopup("AddEntity")) { DrawAddMenu(registry, panels, actions); ImGui::EndPopup(); }

                ToolbarDivider();
                ImGui::BeginDisabled(!registry.IsValid(panels.GetSelectedEntity()));
                const auto focusKey = document.shortcuts.Get(EditorShortcut::FrameSelection);
                const std::string focusHint = focusKey ? std::string("Frame selection (") + ImGui::GetKeyChordName(focusKey) + ")" : "Frame selection";
                if (EditorIcons::ToolButton("Frame selection", Icon::Focus, full ? "Frame selection" : captions ? "Focus" : nullptr, focusHint.c_str()))
                { actions.frame = FrameTarget::Selection; }
                ImGui::EndDisabled();
                ImGui::SameLine();
                if (EditorIcons::ToolButton("Frame scene", Icon::Frame, full ? "Frame scene" : captions ? "Frame" : nullptr, "Frame the entire scene"))
                { actions.frame = FrameTarget::Scene; }

                ToolbarDivider();
                if (EditorIcons::ToolButton("Open RenderDocBread", Icon::Layers, full ? "Attach to Editor" : "Attach",
                                            "Connect to this editor in --renderdoc capture mode", false, document.renderDocIcon))
                { actions.tool = WorkspaceTool::OpenRenderDocBread; }
                ImGui::SameLine();
                if (EditorIcons::ToolButton("Launch RenderDocBread standalone", Icon::RestoreWindow, full ? "Launch RenderDoc Standalone" : "Launch",
                                            "Start RenderDocBread in its own window without attaching to the editor", false, document.renderDocIcon))
                { actions.tool = WorkspaceTool::LaunchRenderDocBreadStandalone; }
            }
            ImGui::End();
        }

        void DrawStatus(EntityRegistry& registry, SceneEntity selected, const std::string& status,
                        const WorkspaceDocumentState& document, WorkspaceActions& actions)
        {
            const float font = ImGui::GetFontSize();
            const float height = ImGui::GetFrameHeight() + ImGui::GetStyle().ItemSpacing.y;
            if (ImGui::BeginViewportSideBar("##LevelStatus", ImGui::GetMainViewport(), ImGuiDir_Down, height, BarFlags))
            {
                ImGui::SetCursorPosY((height - ImGui::GetFrameHeight()) * 0.5f);
                const bool captions = ImGui::GetContentRegionAvail().x >= font * 29;
                const char* contentTitle = document.panels.contentDocked ? WorkspacePanels::BrowserTitle : WorkspacePanels::DrawerTitle;
                const Icon contentIcon = document.panels.drawerOpen || document.panels.contentDocked ? Icon::PanelBottomOpen : Icon::PanelBottom;
                const std::string contentHint = std::string(contentTitle) + " (" + ImGui::GetKeyChordName(document.shortcuts.Get(EditorShortcut::ContentDrawer)) + ")";
                ImGui::PushStyleColor(ImGuiCol_Button, document.panels.drawerOpen ? ImGui::GetStyleColorVec4(ImGuiCol_Header) :
                                      ImGui::GetStyleColorVec4(ImGuiCol_WindowBg));
                if (EditorIcons::ToolButton("##ToggleContentDrawer", contentIcon, captions ? contentTitle : nullptr, contentHint.c_str(), true))
                { actions.tool = WorkspaceTool::ToggleContentDrawer; }
                ImGui::PopStyleColor();
                ImGui::SameLine();
                ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_WindowBg));
                if (EditorIcons::ToolButton("##OpenOutputLog", Icon::Terminal, captions ? OutputLog::Title : nullptr, "Open Output Log"))
                { actions.tool = WorkspaceTool::OutputLog; }
                ImGui::PopStyleColor();
                ToolbarDivider();
                ImGui::AlignTextToFramePadding();
                const ImVec2 origin = ImGui::GetCursorScreenPos();
                const float width = ImGui::GetContentRegionAvail().x;
                const float fps = ImGui::GetIO().Framerate;
                char performance[128];
                ImFormatString(performance, sizeof(performance), "DC %llu   Viewport %llu   /   %.1f ms   /   %.0f FPS",
                               document.frameDrawCalls, document.viewportDrawCalls, fps > 0.0f ? 1000.0f / fps : 0.0f, fps);
                if (ImGui::CalcTextSize(performance).x > width)
                {
                    ImFormatString(performance, sizeof(performance), "DC %llu", document.frameDrawCalls);
                }
                const float performanceX = origin.x + Math::Max(0.0f, width - ImGui::CalcTextSize(performance).x);
                const std::size_t count = registry.GetEntities().size();
                char entityCount[48];
                ImFormatString(entityCount, sizeof(entityCount), "%zu %s", count, count == 1 ? "entity" : "entities");
                if (performanceX - origin.x >= ImGui::CalcTextSize(entityCount).x + font)
                {
                    ImGui::PushClipRect(origin, {performanceX - font, origin.y + height}, true);
                    ImGui::TextUnformatted(entityCount);
                    if (const NameComponent* name = registry.TryGet<NameComponent>(selected); name && ImGui::GetWindowWidth() > font * 38.0f)
                    { ImGui::SameLine(0, font); ImGui::TextDisabled("%s", name->name.c_str()); }
                    if (!status.empty())
                    { ImGui::SameLine(0, font); ImGui::TextUnformatted(status.c_str()); ImGui::SetItemTooltip("%s", status.c_str()); }
                    ImGui::PopClipRect();
                }
                ImGui::SetCursorScreenPos({performanceX, origin.y});
                ImGui::AlignTextToFramePadding();
                ImGui::TextDisabled("%s", performance);
                ImGui::SetItemTooltip("Draw calls in the last submitted frame.\nViewport includes its scene, background and grid.\nTotal also includes editor UI and any asset preview draws.");
            }
            ImGui::End();
        }
    }

    WorkspaceActions DrawEditorWorkspace(EntityRegistry& registry, ScenePanels& panels, const std::string& project,
                                         bool hasSavedScene, const std::string& status, const WorkspaceDocumentState& document)
    {
        WorkspaceActions actions;
        bool resetLayout = false;
        // The workspace handles a chord even on the first frame after closing a menu.
        if (!ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel) &&
            !ImGui::GetIO().WantTextInput && !ImGui::GetInputTextState(ImGui::GetActiveID()))
        {
            if (document.shortcuts.Pressed(EditorShortcut::New)) { actions.file = SceneFileAction::New; }
            if (document.shortcuts.Pressed(EditorShortcut::Open)) { actions.file = SceneFileAction::Open; }
            ImGuiWindow* focused = ImGui::GetCurrentContext()->NavWindow;
            ImGuiWindow* panel = focused ? focused->RootWindow : nullptr;
            const bool editingShader = document.shaderSourceVisible && panel && panel == ImGui::FindWindowByName("Asset Viewer");
            if (!editingShader && document.shortcuts.Pressed(EditorShortcut::Save)) { actions.file = SceneFileAction::Save; }
            if (document.shortcuts.Pressed(EditorShortcut::SaveAs)) { actions.file = SceneFileAction::SaveAs; }
            if (document.canUndo && document.shortcuts.Pressed(EditorShortcut::Undo)) { actions.file = SceneFileAction::Undo; }
            const ImGuiKeyChord alternateRedo = ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z;
            const bool useAlternateRedo = document.shortcuts.Get(EditorShortcut::Redo) == (ImGuiMod_Ctrl | ImGuiKey_Y) &&
                                          !document.shortcuts.Uses(alternateRedo);
            if (document.canRedo && (document.shortcuts.Pressed(EditorShortcut::Redo) || (useAlternateRedo && ImGui::IsKeyChordPressed(alternateRedo))))
            { actions.file = SceneFileAction::Redo; }
            const auto isViewport = [](const ImGuiWindow* window) {
                return window && (window == ImGui::FindWindowByName("Viewport") ||
                                  window == ImGui::FindWindowByName("###ImmersiveViewport"));
            };
            const bool viewport = isViewport(panel);
            const bool outliner = panel && panel == ImGui::FindWindowByName("Outliner");
            const bool scenePanel = viewport || outliner || (panel && panel == ImGui::FindWindowByName("Details"));
            if (document.shortcuts.Pressed(EditorShortcut::FrameSelection) && !ImGui::GetIO().AppFocusLost &&
                !ImGui::IsAnyItemActive() && !ImGui::IsAnyMouseDown() && !ImGui::GetDragDropPayload())
            {
                // A tree row keeps keyboard focus in the Outliner. Only a viewport can frame an empty selection.
                const bool inViewport = viewport || isViewport(ImGui::GetCurrentContext()->HoveredWindow);
                if ((scenePanel || inViewport) && registry.IsValid(panels.GetSelectedEntity()))
                { actions.frame = FrameTarget::Selection; }
                else if (inViewport && panels.GetSelection().empty()) { actions.frame = FrameTarget::Scene; }
            }
            if (scenePanel && document.shortcuts.Pressed(EditorShortcut::BrowseMesh))
            { actions.browseMesh = SelectedMeshFile(registry, panels, document); }
            if (viewport && !ImGui::IsAnyMouseDown() && document.shortcuts.Pressed(EditorShortcut::GameView))
            { actions.toggleGameView = true; }
            if (document.shortcuts.Pressed(EditorShortcut::ContentDrawer)) { actions.tool = WorkspaceTool::ToggleContentDrawer; }
            const bool browser = panel && (panel == ImGui::FindWindowByName(WorkspacePanels::BrowserTitle) ||
                                           panel == ImGui::FindWindowByName(WorkspacePanels::DrawerTitle));
            const bool viewer = panel && panel == ImGui::FindWindowByName("Asset Viewer");
            if (browser || viewer)
            {
                for (EditorShortcut action : {EditorShortcut::Rename, EditorShortcut::Delete, EditorShortcut::Duplicate, EditorShortcut::RefreshContent})
                {
                    if (document.shortcuts.Pressed(action)) { actions.contentShortcut = ContentShortcutRequest{action, viewer}; break; }
                }
            }
            else if (!panel || panel != ImGui::FindWindowByName(OutputLog::Title))
            {
                if (document.shortcuts.Pressed(EditorShortcut::Duplicate)) { actions.edited = panels.DuplicateSelection(registry); }
                if (document.shortcuts.Pressed(EditorShortcut::Copy)) { panels.CopySelection(registry); }
                if (document.shortcuts.Pressed(EditorShortcut::Cut)) { actions.edited = panels.CutSelection(registry); }
                if (document.shortcuts.Pressed(EditorShortcut::Paste)) { actions.edited = panels.PasteSelection(registry); }
                if (document.shortcuts.Pressed(EditorShortcut::Delete)) { actions.edited = panels.DeleteSelection(registry); }
                if (document.shortcuts.Pressed(EditorShortcut::Rename) && registry.IsValid(panels.GetSelectedEntity())) { panels.RenameSelection(); }
            }
        }
        std::string title = document.sceneName.empty() ? project : document.sceneName + "  |  " + project;
        if (document.dirty) { title.insert(0, "* "); }
        DrawMainMenu(registry, panels, title, actions, hasSavedScene, resetLayout, document);
        ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_WindowBg));
        DrawToolbar(registry, panels, actions, hasSavedScene, document);
        ImGui::PopStyleColor();
        DrawStatus(registry, panels.GetSelectedEntity(), status, document, actions);
        if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable) { DockEditorWindows(resetLayout); }
        return actions;
    }
}

