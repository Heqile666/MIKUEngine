#pragma once
#include "Rendering/RenderBackend/RenderBackendHandles.h"
#include "EditorCamera.h"
#include "Editor/ViewportTools.h"
#include "Editor/EditorSession.h"
#include "Editor/OutputLog.h"
#include "Editor/WorkspacePanels.h"
#include "Editor/EditorSceneHistory.h"
#include <filesystem>
#include <chrono>
#include <memory>
#include <string>

namespace MIKU
{
    class Window;
    struct WindowCreateInfo;
    class ProjectBrowser;
    struct ProjectDescriptor;
    class MikuEngine;
    class World;
    class EditorSceneDocument;
    class RenderBackend;
    class RenderGraphPersistentTexture;
    class ImGuiRenderer;
    class ScenePanels;
    class AssetBrowser;
    class AnimationEditor;
    class AnimationPreview;
    enum class SceneFileAction;
    enum class WorkspaceTool;
    enum class PlaceShape;
    enum class FrameTarget;
    enum class RenderBackendResourceState;

    class MikuEditor
    {
    public:
        MikuEditor();
        ~MikuEditor();
        bool Init(int argc, char** argv);
        int Run();
        bool Tick(bool capture);
        void Exit();
    private:
        enum class FrameResult { Idle, Rendered, Failed };
        std::chrono::steady_clock::time_point previousFrameTime{};
        FrameResult TickFrame(bool capture);
        bool InitializeWindow(const WindowCreateInfo& info, uint32 framesInFlight, bool withUi);
        bool ChooseStartupProject(ProjectBrowser& browser, std::optional<ProjectDescriptor>& selected);
        bool LoadStartupScene(const std::string& projectName);
        void ApplySceneFileAction(SceneFileAction action);
        void RequestSceneChange(SceneFileAction action, const std::filesystem::path& path = {});
        bool ExecuteSceneChange(SceneFileAction action, const std::filesystem::path& path);
        bool SaveDocument(bool choosePath);
        bool ResetSceneSession(bool clean);
        void DrawDocumentDialogs();
        void NotifySceneEdited() { sceneHistory.NotifyEdit(); }
        void ApplyWorkspaceTool(WorkspaceTool tool);
        void DrawEditorTools();
        void ExecuteConsoleCommand(const std::string& command);
        void DrawShortcutPreferences();
        EditorShortcut rebinding = EditorShortcut::Count;
        void PlaceBasicShape(PlaceShape shape);
        void LaunchProject(const std::filesystem::path& file);
        void CaptureEditorFrame(RenderBackendTextureHandle backBuffer);
        void ClearSceneRecovery();
        void DrawSceneRecovery();
        EditorSession session;
        std::filesystem::path recoveredBackup;
        std::string recoveryError;
        std::unique_ptr<ProjectBrowser> projectBrowser;
        bool showPreferences = false, showProjectSettings = false;
        WorkspaceTool pendingCapture{};
        char projectName[256]{}, startupAsset[1024]{};
        OutputLog outputLog;
        WorkspacePanels workspacePanels;
        EditorSceneHistory sceneHistory;
        SceneFileAction pendingChange{};
        std::filesystem::path pendingScenePath;
        bool discardAnimationOnChange = false;
        std::string pendingSaveError;
        bool exitRequested = false;
        void FrameCamera(FrameTarget target);
        void UpdateFrameBounds(FrameTarget target);
        bool OpenWorld(const std::filesystem::path& file);
        void ApplyAssetBrowserAction();
        bool EnsureDisplaySize(uint32 width, uint32 height);
        bool DrawViewport();
        bool RenderView(bool acceptCameraInput, float viewportHeight, bool studio = false, glm::mat3* rotation = nullptr);
        bool WriteCapture(RenderBackendTextureHandle texture, RenderBackendResourceState state,
                          uint32 width, uint32 height, const std::filesystem::path& path) const;
        bool glfwInitialized = false;
        MikuEngine* engine = nullptr;
        std::unique_ptr<Window> window;
        std::unique_ptr<World> world;
        std::unique_ptr<EditorSceneDocument> document;
        std::unique_ptr<ImGuiRenderer> uiRenderer;
        std::unique_ptr<ScenePanels> scenePanels;
        std::unique_ptr<AssetBrowser> assetBrowser;
        std::unique_ptr<AnimationEditor> animationEditor;
        std::unique_ptr<AnimationPreview> animationPreview;
        ViewportTools viewportTools;
        bool cameraFramePending = true;
        ImVec2 viewportImageMin{}, viewportImageSize{};
        bool viewportEditing = false;
        uint64 lastViewportDrawCalls = 0;
        bool draggingViewport = false;
        bool showGroundGrid = true;
        RenderBackendSwapChainHandle swapChain{};
        RenderGraphPersistentTexture* displayTexture = nullptr;
        uint32 swapChainWidth = 0;
        uint32 swapChainHeight = 0;
        EditorCamera editorCamera;
        glm::vec3 boundsMin{}, boundsMax{};
        std::filesystem::path scenePath;
        std::string sceneFileStatus;
        std::filesystem::path shaderDirectory;
        std::filesystem::path capturePath;
        std::filesystem::path uiCapturePath;
        uint32 frameLimit = 0;
        bool gpuValidation = false;
    };
}
