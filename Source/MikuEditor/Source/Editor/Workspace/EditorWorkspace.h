#pragma once
#include "Editor/Document/EditorDocumentCommands.h"
#include "EditorShortcuts.h"
#include "WorkspacePanels.h"
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    class EntityRegistry;
    class ScenePanels;

    enum class FrameTarget { None, Scene, Selection };
    enum class PlaceShape { None, Cube, Sphere, Plane };
    enum class WorkspaceTool { None, NewProject, OpenProject, RecentProjects, ProjectSettings, Preferences, OutputLog, SaveLayout, LoadLayout, CaptureViewport, CaptureEditor, ShowAssetViewer, BrowseCurrentScene, ToggleContentDrawer, DockContentBrowser, ResetLayout, Animation, OpenRenderDocBread, LaunchRenderDocBreadStandalone };
    struct WorkspaceDocumentState
    {
        bool dirty = false;
        bool canUndo = false;
        bool canRedo = false;
        bool gameView = false;
        std::uint64_t frameDrawCalls = 0;
        std::uint64_t viewportDrawCalls = 0;
        std::string sceneName;
        WorkspacePanels panels;
        EditorShortcuts shortcuts;
        const std::vector<std::filesystem::path>* recentScenes = nullptr;
        ImTextureRef renderDocIcon;
        bool shaderSourceVisible = false;
    };
    struct WorkspaceActions
    {
        bool edited = false;
        std::filesystem::path openRecent;
        std::filesystem::path browseMesh;
        bool toggleGameView = false;
        PlaceShape shape = PlaceShape::None;
        WorkspaceTool tool = WorkspaceTool::None;
        SceneFileAction file = SceneFileAction::None;
        FrameTarget frame = FrameTarget::None;
        std::optional<ContentShortcutRequest> contentShortcut;
    };
    WorkspaceActions DrawEditorWorkspace(EntityRegistry& registry, ScenePanels& panels, const std::string& project,
                                          bool hasSavedScene, const std::string& status, const WorkspaceDocumentState& document = {});
}
