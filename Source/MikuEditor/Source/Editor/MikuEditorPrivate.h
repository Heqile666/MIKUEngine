#pragma once
#include "Framework/Diagnostics/FrameTimings.h"
#include "Editor/MikuEditor.h"
#include "Engine/Components/Components.h"
#include "Foundation/FundamentalTypes.h"
#include "Rendering/Renderer/Resources/RenderTarget.h"
#include "Editor/Viewport/EditorViewport.h"
#include "Editor/Viewport/ViewportTools.h"
#include "Editor/Workspace/EditorSession.h"
#include "Framework/Diagnostics/OutputLog.h"
#include "Editor/Workspace/WorkspacePanels.h"
#include "Editor/Document/EditorSceneHistory.h"
#include <filesystem>
#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace MIKU
{
    namespace Video { class Encoder; }
    class Window;
    struct WindowCreateInfo;
    class ProjectBrowser;
    struct ProjectDescriptor;
    class MikuEngine;
    class Renderer;
    class World;
    class EditorSceneDocument;
    class EditorPresentation;
    class ScenePanels;
    class AssetBrowser;
    class AnimationEditor;
    class AnimationPreview;
    enum class SceneFileAction;
    enum class WorkspaceTool;
    enum class PlaceShape;
    enum class FrameTarget;

    struct MikuEditor::Impl
    {
    public:
        Impl();
        ~Impl();
        bool Init(int argc, char** argv);
        int Run();
        bool Tick(bool capture);
        const World* GetWorld() const { return world.get(); }
        bool GetSelectionScreenBounds(float& left, float& top, float& right, float& bottom) const;
        void Exit();
    private:
        enum class FrameResult { Idle, Rendered, Failed };
        std::chrono::steady_clock::time_point previousFrameTime{};
        FrameResult TickFrame(bool capture);
        bool InitializeWindow(const WindowCreateInfo& info, uint32 framesInFlight, bool withUi);
        bool ChooseStartupProject(ProjectBrowser& browser, std::optional<ProjectDescriptor>& selected);
        bool LoadSceneWithProgress(const std::filesystem::path& file, bool startup);
        void ApplySceneFileAction(SceneFileAction action);
        void RequestSceneChange(SceneFileAction action, const std::filesystem::path& path = {});
        void ExecuteSceneChange(SceneFileAction action, const std::filesystem::path& path, bool clearRecovery = false);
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
        void CaptureEditorFrame();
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
        ImTextureRef renderDocIcon;
        EditorSceneHistory sceneHistory;
        SceneFileAction pendingChange{};
        struct MapRequest
        {
            std::filesystem::path file;
            bool reload, clearRecovery;
        };
        std::optional<MapRequest> queuedMap;
        std::string mapLoadError;
        std::filesystem::path pendingScenePath;
        std::filesystem::path pendingShaderPath;
        bool discardAnimationOnChange = false;
        std::string pendingSaveError;
        bool exitRequested = false;
        void FrameCamera(FrameTarget target);
        bool ApplyPendingCameraFrame(uint32 width, uint32 height);
        void UpdateFrameBounds(FrameTarget target);
        void OpenQueuedMap();
        void ApplyAssetBrowserAction();
        bool EnsureDisplaySize(uint32 width, uint32 height);
        bool DrawViewport();
        bool DrawCameraPreview(SceneEntity entity, const SceneCameraPose& pose, ImVec2 min, ImVec2 max, ImVec2 scale);
        bool RenderView(bool acceptCameraInput, float viewportHeight, bool studio = false, glm::mat3* rotation = nullptr);
        bool glfwInitialized = false;
        MikuEngine* engine = nullptr;
        Renderer* renderer = nullptr;
        std::unique_ptr<Window> window;
        std::unique_ptr<World> world;
        std::unique_ptr<EditorSceneDocument> document;
        std::unique_ptr<EditorPresentation> presentation;
        std::unique_ptr<ScenePanels> scenePanels;
        std::unique_ptr<AssetBrowser> assetBrowser;
        std::unique_ptr<AnimationEditor> animationEditor;
        std::unique_ptr<AnimationPreview> animationPreview;
        ViewportTools viewportTools;
        bool cameraFramePending = true;
        SceneEntity previousViewportCamera = NullSceneEntity;
        bool hadViewportHistory = false;
        ImVec2 viewportImageMin{}, viewportImageSize{};
        bool viewportEditing = false;
        uint64 lastViewportDrawCalls = 0;
        bool restoreViewportFocus = false;
        bool showGroundGrid = true;
        RenderTarget displayTexture;
        EditorViewport viewport;
        RenderTarget cameraPreviewTexture;
        EditorViewport cameraPreview;
        SceneEntity previousPreviewCamera = NullSceneEntity;
        glm::vec3 boundsMin{}, boundsMax{};
        std::filesystem::path scenePath;
        std::string sceneFileStatus;
        std::filesystem::path shaderDirectory;
        std::filesystem::path pipelineCacheDirectory;
        std::filesystem::path capturePath;
        std::filesystem::path uiCapturePath;
        std::filesystem::path captureSequenceDirectory;
        std::unique_ptr<Video::Encoder> videoCapture;
        struct CameraKey
        {
            glm::vec3 position, rotationDegrees;
            float verticalFovDegrees;
            bool cut = false;
        };
        bool LoadCameraTrack(const std::filesystem::path& path);
        bool ApplyCameraKey();
        std::vector<CameraKey> cameraTrack;
        uint32 cameraFrameIndex = 0;
        std::string garmentOverride;
        bool bakeGarment = false;
        uint32 capturedFrames = 0;
        uint32 frameLimit = 0;
        float fixedDeltaSeconds = 1.f / 60.f;
        uint32 requestedRenderWidth = 0;
        uint32 requestedRenderHeight = 0;
        bool gpuValidation = false;
        bool cpuValidation = false;
        FrameTimings frameTimings;
    };
}
