#include "Foundation/Mathematics/MathUtility.h"
#include "MikuEditor.h"
#include "Editor/MikuEditorModule.h"
#include "Editor/AssetBrowser.h"
#include "Editor/AnimationEditor.h"
#include "Editor/AssetDragDrop.h"
#include "Editor/EditorWorkspace.h"
#include "Editor/EditorIcons.h"
#include "Editor/ScenePanels.h"
#include "Editor/SceneFileDialog.h"
#include "Editor/ProjectBrowser.h"
#include "ImGuiRenderer.h"
#include "AnimationPreview.h"
#include "ViewportTexture.h"
#include "EditorTheme.h"
#include "WindowSystem.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/Core/AssetSystem.h"
#include "Engine/Core/RenderSystem.h"
#include "Engine/Scene/World.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Editor/EditorSceneDocument.h"
#include "Rendering/Renderer/SceneView.h"
#include "Foundation/Log/Log.h"
#include <Windows.h>
#include <imgui.h>
#include <stb_image_write.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cstdio>
#include <cmath>
#include <future>
#include <limits>
#include <optional>
#include <thread>

namespace MIKU
{
    static std::filesystem::path ExecutableDirectory()
    {
        wchar_t path[32768]{};
        const DWORD length = GetModuleFileNameW(nullptr, path, DWORD(std::size(path)));
        if (!length || length == std::size(path)) { Log::Error("Cannot locate editor executable"); return {}; }
        return std::filesystem::path(path).parent_path();
    }

    static std::filesystem::path FindEngineRoot(std::filesystem::path dir)
    {
        std::error_code ec;
        for (; ; dir = dir.parent_path())
        {
            if (std::filesystem::is_regular_file(dir / "premake5.lua", ec) && std::filesystem::is_directory(dir / "Source/MikuEngine", ec))
            { return dir; }
            if (dir == dir.parent_path()) { return {}; }
        }
    }

    MikuEditor::MikuEditor() = default;
    MikuEditor::~MikuEditor() { Exit(); }

    bool MikuEditor::InitializeWindow(const WindowCreateInfo& info, uint32 framesInFlight, bool withUi)
    {
        glfwInitialized = GLFWInit();
        if (!glfwInitialized) { return Log::Error("GLFW initialization failed"); }
        WindowCreateInfo initial = info;
        initial.visible = false;
        window = std::make_unique<Window>(&initial);
#if defined(MIKU_DEBUG)
        constexpr RenderValidationMode defaultMode = RenderValidationMode::Cpu;
#else
        constexpr RenderValidationMode defaultMode = RenderValidationMode::Disabled;
#endif
        const RenderValidationMode validation = gpuValidation ? RenderValidationMode::CpuAndGpu : defaultMode;
        if (!window->GetGLFWwindow() || !InitializeEngine(shaderDirectory, validation, framesInFlight)) { return false; }
        engine = MikuEngine::GetInstance();
        RenderSystem* renderSystem = engine->GetSubsystem<RenderSystem>();
        RenderBackendSwapChainDesc desc{};
        desc.width = swapChainWidth = window->GetWidth();
        desc.height = swapChainHeight = window->GetHeight();
        desc.windowHandle = window->GetNativeHandle();
        desc.vsync = true;
        desc.format = RenderBackendTextureFormat::R8G8B8A8Unorm;
        swapChain = renderSystem->GetRenderBackend()->CreateSwapChain(&desc);
        if (!swapChain) { return Log::Error("Cannot create swap chain"); }
        if (withUi)
        {
            uiRenderer = std::make_unique<ImGuiRenderer>(window->GetGLFWwindow(), *renderSystem->GetRenderBackend(), framesInFlight, desc.format);
            if (!uiRenderer->IsReady()) { return false; }
        }
        return true;
    }

    bool MikuEditor::ChooseStartupProject(ProjectBrowser& browser, std::optional<ProjectDescriptor>& selected)
    {
        RenderBackend* backend = engine->GetSubsystem<RenderSystem>()->GetRenderBackend();
        while (!window->ShouldClose())
        {
            window->ProcessEvents();
            if (window->GetState() == WindowState::Minimized)
            { std::this_thread::sleep_for(std::chrono::milliseconds(20)); continue; }
            if (!engine->Tick(0.f)) { return false; }
            if (swapChainWidth != window->GetWidth() || swapChainHeight != window->GetHeight())
            {
                swapChainWidth = window->GetWidth();
                swapChainHeight = window->GetHeight();
                backend->ResizeSwapChain(swapChain, &swapChainWidth, &swapChainHeight);
            }
            uiRenderer->BeginFrame();
            const ImGuiViewport& viewport = *ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(viewport.Pos);
            ImGui::SetNextWindowSize(viewport.Size);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
            ImGui::SetNextWindowViewport(viewport.ID);
            ImGui::Begin("Project Browser###StartupProjectBrowser", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking);
            ImGui::PopStyleVar();
            const bool done = browser.Draw(reinterpret_cast<void*>(window->GetNativeHandle()),selected);
            ImGui::End();
            const RenderBackendTextureHandle target = backend->GetActiveSwapChainBuffer(swapChain);
            if (!target || !uiRenderer->Render(target) || !backend->PresentSwapChain(swapChain) || !engine->EndFrame()) { return false; }
            window->Show();
            if (done) { break; }
        }
        return true;
    }

    bool MikuEditor::LoadStartupScene(const std::string& projectName)
    {
        const auto loadScene = [this]() {
            if (EditorSceneDocument::IsWorldFile(scenePath)) { return document->OpenWorld(scenePath); }
            return document->OpenModel(scenePath);
        };
        if (!uiRenderer || frameLimit) { return loadScene(); }

        window->ProcessEvents();
        if (window->GetState() != WindowState::Minimized)
        {
            if (!engine->Tick(0.f)) { return false; }
            RenderBackend& backend = *engine->GetSubsystem<RenderSystem>()->GetRenderBackend();
            if (swapChainWidth != window->GetWidth() || swapChainHeight != window->GetHeight())
            {
                swapChainWidth = window->GetWidth();
                swapChainHeight = window->GetHeight();
                backend.ResizeSwapChain(swapChain, &swapChainWidth, &swapChainHeight);
            }
            uiRenderer->BeginFrame();
            const ImGuiViewport& viewport = *ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(viewport.Pos);
            ImGui::SetNextWindowSize(viewport.Size);
            ImGui::SetNextWindowViewport(viewport.ID);
            ImGui::Begin("##ProjectLoading", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings |
                         ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoInputs);
            ImGui::SetCursorPos({ImGui::GetFontSize() * 2.f, viewport.Size.y * .43f});
            ImGui::BeginGroup();
            ImGui::TextDisabled("Opening project");
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            ImGui::TextUnformatted(projectName.c_str());
            ImGui::PopFont();
            ImGui::TextDisabled("%s", scenePath.filename().u8string().c_str());
            ImGui::EndGroup();
            ImGui::End();
            const RenderBackendTextureHandle target = backend.GetActiveSwapChainBuffer(swapChain);
            if (!target || !uiRenderer->Render(target) || !backend.PresentSwapChain(swapChain) || !engine->EndFrame()) { return false; }
            window->Show();
        }
        // Importing owns the world and renderer until it completes. GLFW callbacks stay on the UI thread.
        std::future<bool> loading = std::async(std::launch::async, loadScene);
        while (loading.wait_for(std::chrono::milliseconds(16)) != std::future_status::ready) { window->ProcessEvents(); }
        return loading.get();
    }

    bool MikuEditor::Init(int argc, char** argv)
    {
        if (engine || glfwInitialized) { return Log::Error("Editor is already initialized"); }
        uint32 framesInFlight = DefaultFramesInFlight;
        std::filesystem::path projectFile;
        std::filesystem::path inspectAsset;
        for (int i = 1; i < argc; ++i)
        {
            const std::string option = argv[i];
            if (projectFile.empty() && !option.empty() && option.front() != '-')
            { projectFile = std::filesystem::u8path(option); continue; }
            if (option == "--gpu-validation") { gpuValidation = true; continue; }
            if (i + 1 >= argc) { return Log::Error("Missing value for " + option); }
            const std::string value = argv[++i];
            const bool configuringFramesInFlight = option == "--frames-in-flight";
            if (option == "--frames" || configuringFramesInFlight)
            {
                uint32& count = configuringFramesInFlight ? framesInFlight : frameLimit;
                const std::from_chars_result parsed = std::from_chars(value.data(), value.data() + value.size(), count);
                if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size() ||
                    (configuringFramesInFlight && count == 0))
                { return Log::Error("Invalid frame count for " + option); }
            }
            else if (option == "--capture") { capturePath = std::filesystem::u8path(value); }
            else if (option == "--capture-ui") { uiCapturePath = std::filesystem::u8path(value); }
            else if (option == "--scene") { scenePath = std::filesystem::u8path(value); }
            else if (option == "--shaders") { shaderDirectory = std::filesystem::u8path(value); }
            else if (option == "--project") { projectFile = std::filesystem::u8path(value); }
            else if (option == "--inspect") { inspectAsset = std::filesystem::u8path(value); }
            else { return Log::Error("Unknown option: " + option); }
        }
        std::error_code ec;
        for (std::filesystem::path* path : {&capturePath, &uiCapturePath})
        {
            if (path->empty()) { continue; }
            *path = std::filesystem::absolute(*path, ec).lexically_normal();
            if (ec) { return Log::Error("Cannot resolve capture path: " + ec.message()); }
            if (std::filesystem::exists(*path, ec)) { return Log::Error("Capture path already exists: " + path->u8string()); }
            if (ec) { return Log::Error("Cannot inspect capture path: " + ec.message()); }
        }
        if (!capturePath.empty() && capturePath == uiCapturePath) { return Log::Error("Scene and UI captures require different paths"); }
        const std::filesystem::path executableDirectory = ExecutableDirectory();
        if (executableDirectory.empty()) { return false; }
        const std::filesystem::path engineRoot = FindEngineRoot(executableDirectory);
        if (shaderDirectory.empty())
        {
            shaderDirectory = executableDirectory / "Shaders";
            if (!std::filesystem::is_directory(shaderDirectory, ec) && !engineRoot.empty()) { shaderDirectory = engineRoot / "Build/Shaders"; }
        }
        std::optional<ProjectDescriptor> project;
        std::string error;
        if (!projectFile.empty())
        {
            project = ProjectDescriptor::Load(projectFile, &error);
            if (!project) { return false; }
        }
        else if (scenePath.empty())
        {
            const std::filesystem::path cwd = std::filesystem::current_path(ec);
            if (ec) { return Log::Error("Cannot resolve working directory: " + ec.message()); }
            if (frameLimit == 0 && capturePath.empty() && uiCapturePath.empty() && inspectAsset.empty())
            {
                session.LoadPreferences();
                std::vector<std::filesystem::path> candidates = session.recentProjects;
                for (const std::filesystem::path& root : {cwd, executableDirectory, engineRoot})
                {
                    if (!root.empty()) { ProjectDescriptor::ListProjects(root, candidates); }
                }
                WindowCreateInfo info{};
                info.title = "MikuEditor - Project Browser";
                if (!InitializeWindow(info,framesInFlight,true)) { return false; }
                ProjectBrowser browser(*uiRenderer, candidates, cwd, executableDirectory / "EditorContent/Shaders", ProjectBrowserPage::Recent);
                if (!ChooseStartupProject(browser,project)) { return false; }
                if (!project) { exitRequested = true; return true; }
            }
            else
            {
                for (const std::filesystem::path& root : {cwd, executableDirectory, engineRoot})
                {
                    if (root.empty()) { continue; }
                    project = ProjectDescriptor::Discover(root, &error);
                    if (!error.empty()) { return false; }
                    if (project) { break; }
                }
            }
            if (!project) { return Log::Error("No project found. Specify --project <file.project> or --scene <manifest>."); }
        }
        if (project)
        {
            if (scenePath.empty()) { scenePath = project->startupScene; }
            else if (scenePath.is_relative()) { scenePath = project->contentDirectory / scenePath; }
        }
        scenePath = std::filesystem::absolute(scenePath, ec).lexically_normal();
        if (ec) { return Log::Error("Cannot resolve scene path: " + ec.message()); }
        if (!project) { project = ProjectDescriptor::FindOwner(scenePath, &error); }
        if (!error.empty()) { return false; }
        const std::filesystem::path assetRoot = project ? project->contentDirectory : scenePath.parent_path();
        const std::string sceneName = project ? project->name : scenePath.stem().u8string();
        const std::string windowTitle = sceneName + " - MikuEditor";
        if (!window)
        {
            WindowCreateInfo info{};
            info.title = windowTitle.c_str();
            if (!InitializeWindow(info, framesInFlight, !frameLimit || !uiCapturePath.empty() || !inspectAsset.empty())) { return false; }
        }
        else
        {
            window->SetTitle(windowTitle.c_str());
        }
        const std::filesystem::path animationCache = project
            ? project->rootDirectory / "Saved" / "DerivedDataCache" / "Animation" : std::filesystem::path{};
        world = std::make_unique<World>(sceneName, animationCache);
        const std::filesystem::path startupMesh = project && !EditorSceneDocument::IsWorldFile(project->startupScene)
                               ? project->startupScene : std::filesystem::path{};
        std::filesystem::path importer = executableDirectory / "Tools/MmdMotionImporter.exe";
        if (!std::filesystem::is_regular_file(importer, ec) && !engineRoot.empty()) { importer = engineRoot / "Build/Tools/MmdMotionImporter.exe"; }
        document = std::make_unique<EditorSceneDocument>(*world, *engine->GetSubsystem<AssetSystem>()->GetAssetDatabase(),
                                                         assetRoot, startupMesh, importer,
                                                         project ? project->rootDirectory : assetRoot.parent_path());
        if (!LoadStartupScene(sceneName)) { return false; }
        if (window->ShouldClose()) { exitRequested = true; return true; }
        showGroundGrid = world->GetEntityRegistry().GetActiveCamera() == NullSceneEntity;
        UpdateFrameBounds(FrameTarget::Scene);
        if (uiRenderer)
        {
            workspacePanels.RegisterLayoutSettings();
            if (!frameLimit)
            {
                session.Open(project ? project->rootDirectory : assetRoot.parent_path(), assetRoot,
                             project ? project->descriptorPath : std::filesystem::path{});
                if (document->HasSavedFile()) { session.RememberScene(document->GetPath(), assetRoot); }
                if (session.restoreLayout)
                {
                    ImGui::GetIO().IniFilename = session.layoutPath.c_str();
                    if (std::filesystem::is_regular_file(std::filesystem::u8path(session.layoutPath),ec))
                    { ImGui::LoadIniSettingsFromDisk(session.layoutPath.c_str()); }
                }
            }
            scenePanels = std::make_unique<ScenePanels>();
            scenePanels->SetViewportCamera(world->GetEntityRegistry().GetActiveCamera());
            if (!sceneHistory.Reset(world->GetEntityRegistry(), scenePanels->GetSelection(), true)) { return false; }
            assetBrowser = std::make_unique<AssetBrowser>(assetRoot, *uiRenderer, *engine->GetSubsystem<RenderSystem>(), *document,
                                                         session, reinterpret_cast<void*>(window->GetNativeHandle()));
            animationEditor = std::make_unique<AnimationEditor>(*world, *document, *assetBrowser,
                reinterpret_cast<void*>(window->GetNativeHandle()));
            animationPreview = std::make_unique<AnimationPreview>(*world, *engine->GetSubsystem<RenderSystem>(), *uiRenderer);
            if (!inspectAsset.empty()) { if (!assetBrowser->Select(inspectAsset)) { return false; } }
            else if (!assetBrowser->BrowseDirectory(scenePath.parent_path())) { return Log::Error("Cannot browse the scene directory"); }
        }
        return true;
    }

    int MikuEditor::Run()
    {
        uint32 frames = 0;
        while (!exitRequested && (!frameLimit || frames < frameLimit))
        {
            const bool capture = (!capturePath.empty() || !uiCapturePath.empty()) && (frameLimit ? frames + 1 == frameLimit : frames == 0);
            const FrameResult result = TickFrame(capture);
            if (result == FrameResult::Failed) { return 1; }
            if (result == FrameResult::Rendered) { ++frames; }
        }
        MIKU_CORE_INFO("Rendered {} frames", frames);
        return 0;
    }

    bool MikuEditor::Tick(bool capture) { return TickFrame(capture) == FrameResult::Rendered; }

    MikuEditor::FrameResult MikuEditor::TickFrame(bool capture)
    {
        window->ProcessEvents();
        if (window->ShouldClose())
        {
            if (!uiRenderer || (!sceneHistory.IsDirty() && !animationEditor->IsDirty())) { exitRequested = true; return FrameResult::Idle; }
            window->CancelClose();
            RequestSceneChange(SceneFileAction::Close);
        }
        const bool mainMinimized = window->GetState() == WindowState::Minimized;
        if (mainMinimized && (!uiRenderer || !uiRenderer->HasVisibleSecondaryWindow()))
        {
            previousFrameTime = {};
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            return FrameResult::Idle;
        }
        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        const float elapsed = previousFrameTime == std::chrono::steady_clock::time_point{} ? 0.f :
            std::chrono::duration<float>(now - previousFrameTime).count();
        previousFrameTime = now;
        const float deltaSeconds = frameLimit ? 1.f / 60.f : elapsed;
        if (!engine->Tick(deltaSeconds)) { return FrameResult::Failed; }
        world->AdvanceAnimations(deltaSeconds);
        RenderSystem* system = engine->GetSubsystem<RenderSystem>();
        RenderBackend* backend = system->GetRenderBackend();
        if (!mainMinimized && (swapChainWidth != window->GetWidth() || swapChainHeight != window->GetHeight()))
        {
            swapChainWidth = window->GetWidth();
            swapChainHeight = window->GetHeight();
            backend->ResizeSwapChain(swapChain, &swapChainWidth, &swapChainHeight);
        }
        const RenderBackendTextureHandle backBuffer = backend->GetActiveSwapChainBuffer(swapChain);
        if (!backBuffer) { Log::Error("No active swap chain buffer"); return FrameResult::Failed; }
        if (uiRenderer)
        {
            uiRenderer->BeginFrame();
            sceneHistory.RememberSelection(scenePanels->GetSelection());
            WorkspaceDocumentState documentState;
            documentState.recentScenes = &session.recentScenes;
            documentState.shortcuts = session.shortcuts;
            documentState.panels = workspacePanels;
            documentState.dirty = sceneHistory.IsDirty();
            documentState.canUndo = sceneHistory.CanUndo();
            documentState.canRedo = sceneHistory.CanRedo();
            documentState.gameView = viewportTools.gameView;
            documentState.primaryMesh = document->GetPrimaryMesh();
            documentState.frameDrawCalls = system->GetLastFrameDrawCalls();
            documentState.viewportDrawCalls = lastViewportDrawCalls;
            documentState.sceneName = document->GetPath().empty() ? "Untitled" : document->GetPath().filename().u8string();
            const WorkspaceActions actions = DrawEditorWorkspace(world->GetEntityRegistry(), *scenePanels, world->GetName(),
                document->HasSavedFile(), sceneFileStatus, documentState);
            if (actions.edited) { NotifySceneEdited(); }
            if (!actions.browseMesh.empty()) { assetBrowser->Reveal(actions.browseMesh); }
            if (actions.toggleGameView) { viewportTools.gameView = !viewportTools.gameView; }
            if (scenePanels->Draw(*world,
                [this](const TextureThumbnailSource& source) { return assetBrowser->GetTextureThumbnail(source); },
                [this](const std::filesystem::path& file) { assetBrowser->Reveal(file); },
                {[this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetTextureAssets(); },
                 [this]() { return assetBrowser->GetSelectedTexture(); },
                 [this](const std::filesystem::path& file) { assetBrowser->Select(file); },
                 [this](const TextureThumbnailSource& source, const std::filesystem::path& model) { assetBrowser->OpenEmbeddedTexture(source, model); }},
                {assetBrowser->GetSelectedAsset(AssetFileKind::Mesh), assetBrowser->GetSelectedAsset(AssetFileKind::Shader),
                 document->GetPrimaryMesh().lexically_relative(document->GetContentRoot()),
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::Mesh); },
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::Shader); },
                 [this](const std::filesystem::path& file) { assetBrowser->Select(file); }}))
            { NotifySceneEdited(); }
            if (!actions.openRecent.empty()) { RequestSceneChange(SceneFileAction::Open, document->GetContentRoot() / actions.openRecent); }
            if (actions.file != SceneFileAction::None) { ApplySceneFileAction(actions.file); }
            if (actions.tool != WorkspaceTool::None) { ApplyWorkspaceTool(actions.tool); }
            const SceneEntity animationTarget = scenePanels->TakeAnimationEditorTarget();
            if (animationTarget != NullSceneEntity)
            {
                scenePanels->SelectEntity(animationTarget);
                animationEditor->Open(animationTarget);
                const std::string droppedClip = scenePanels->TakeAnimationDrop();
                if (!droppedClip.empty() && animationEditor->Assign(animationTarget, std::filesystem::u8path(droppedClip))) { NotifySceneEdited(); }
            }
            if (animationEditor->Draw(scenePanels->GetSelectedEntity(),
                [this](SceneEntity entity, ImVec2 size, AnimationPreviewMode mode, const std::string& selectedBone) {
                    animationPreview->Draw(entity, size, mode, selectedBone);
                })) { NotifySceneEdited(); }
            if (!animationPreview->Render()) { return FrameResult::Failed; }
            if (actions.shape != PlaceShape::None) { PlaceBasicShape(actions.shape); }
            if (actions.frame != FrameTarget::None) { FrameCamera(actions.frame); }
            const uint64 beforeViewport = backend->GetSubmittedDrawCalls();
            if (!DrawViewport()) { return FrameResult::Failed; }
            lastViewportDrawCalls = backend->GetSubmittedDrawCalls() - beforeViewport;
            if (actions.contentShortcut) { assetBrowser->HandleShortcut(*actions.contentShortcut); }
            assetBrowser->Draw(workspacePanels);
            ApplyAssetBrowserAction();
            if (!ImGui::IsAnyItemActive() && !viewportEditing &&
                !sceneHistory.Commit(world->GetEntityRegistry(), scenePanels->GetSelection())) { return FrameResult::Failed; }
            DrawDocumentDialogs();
            DrawEditorTools();
            if (!frameLimit && !viewportEditing && !ImGui::IsAnyItemActive())
            { session.Autosave(*document, sceneHistory.IsDirty(), sceneHistory.GetRevision()); }
            if (!uiRenderer->Render(mainMinimized ? RenderBackendTextureHandle{} : backBuffer)) { return FrameResult::Failed; }
            if (!mainMinimized) { CaptureEditorFrame(backBuffer); }
            if (capture && !capturePath.empty())
            {
                // The composite has already sampled EditorDisplay on the same queue.
                // A requested scene-only capture can now reuse it without the editor environment.
                if ((!displayTexture && !EnsureDisplaySize(swapChainWidth, swapChainHeight)) || !RenderView(false, 0.0f)) { return FrameResult::Failed; }
                const RenderBackendTextureDesc& desc = displayTexture->GetDesc();
                if (!WriteCapture(displayTexture->GetHandle(), RenderBackendResourceState::ShaderResource, desc.width, desc.height, capturePath)) { return FrameResult::Failed; }
            }
            if (!mainMinimized && capture && !uiCapturePath.empty() &&
                !WriteCapture(backBuffer, RenderBackendResourceState::Present, swapChainWidth, swapChainHeight, uiCapturePath))
            { return FrameResult::Failed; }
        }
        else
        {
            if (!EnsureDisplaySize(swapChainWidth, swapChainHeight) || !RenderView(false, 0.0f) ||
                !system->CopyDisplayToSwapChain(*displayTexture, swapChain)) { return FrameResult::Failed; }
            if (capture && !capturePath.empty() &&
                !WriteCapture(backBuffer, RenderBackendResourceState::Present, swapChainWidth, swapChainHeight, capturePath))
            { return FrameResult::Failed; }
        }
        if (!mainMinimized && !backend->PresentSwapChain(swapChain)) { Log::Error("DX12 present failed"); return FrameResult::Failed; }
        if (!mainMinimized) { window->Show(); }
        return engine->EndFrame() ? FrameResult::Rendered : FrameResult::Failed;
    }

    bool MikuEditor::EnsureDisplaySize(uint32 width, uint32 height)
    {
        RenderGraphResourcePool* pool = engine->GetSubsystem<RenderSystem>()->GetRenderGraphResourcePool();
        return EnsureViewportTexture(*pool, displayTexture, width, height, "EditorDisplay") ||
               Log::Error("Cannot allocate the viewport texture");
    }

    static void DrawViewportAxes(ImVec2 corner, const glm::mat3& rotation)
    {
        const float font = ImGui::GetFontSize(), arm = font * 1.28f, radius = font * 0.47f;
        const ImVec2 center{corner.x - arm - radius - font * 0.65f, corner.y + arm + radius + font * 0.65f};
        ImDrawList& canvas = *ImGui::GetWindowDrawList();
        canvas.AddCircleFilled(center, arm + radius + 3, IM_COL32(29, 35, 42, 150));
        struct Axis { ImVec2 end; float depth; int index; bool positive; };
        std::array<Axis, 6> axes;
        constexpr ImU32 colors[]{IM_COL32(225, 126, 132, 255), IM_COL32(140, 193, 135, 255), IM_COL32(125, 166, 223, 255)};
        constexpr const char* labels[]{"X", "Y", "Z"};
        for (int i = 0; i < 6; ++i)
        {
            const glm::vec3 direction = (i < 3 ? 1.0f : -1.0f) * rotation[i % 3];
            axes[i] = {{center.x + arm * direction.x, center.y - arm * direction.y}, direction.z, i % 3, i < 3};
        }
        std::sort(axes.begin(), axes.end(), [](const Axis& a, const Axis& b) { return a.depth < b.depth; });
        for (const Axis& axis : axes)
        {
            const ImU32 col = colors[axis.index];
            if (axis.positive)
            {
                canvas.AddLine(center, axis.end, col, font * 0.11f);
                canvas.AddCircleFilled(axis.end, radius, col);
                const float size = font * 0.67f;
                const ImVec2 labelSize = ImGui::GetFont()->CalcTextSizeA(size, FLT_MAX, 0, labels[axis.index]);
                canvas.AddText(ImGui::GetFont(), size, {axis.end.x - labelSize.x * 0.5f, axis.end.y - labelSize.y * 0.5f},
                               IM_COL32(26, 33, 40, 255), labels[axis.index]);
            }
            else { canvas.AddCircle(axis.end, radius * 0.43f, (col & 0x00FFFFFFu) | (130u << IM_COL32_A_SHIFT)); }
        }
    }

    bool MikuEditor::DrawViewport()
    {
        bool success = true;
        ViewportTools::BeginFrame();
        viewportEditing = false;
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
        const bool visible = ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();
        if (visible)
        {
            const glm::vec3 focus = (boundsMin + boundsMax) * 0.5f;
            viewportTools.DrawToolbar(editorCamera, *scenePanels, world->GetEntityRegistry(), focus, showGroundGrid,
                                      session.shortcuts.Get(EditorShortcut::GameView));
            const ImVec2 available = ImGui::GetContentRegionAvail();
            const ImVec2 scale = GetWindowFramebufferScale();
            if (available.x >= 1.0f && available.y >= 1.0f)
            {
                const uint32 width = Math::Max(1u, static_cast<uint32>(std::lround(available.x * scale.x)));
                const uint32 height = Math::Max(1u, static_cast<uint32>(std::lround(available.y * scale.y)));
                // Scale the existing image during a splitter drag; allocate the final render size when the pointer is released.
                if ((!displayTexture || !ImGui::IsMouseDown(ImGuiMouseButton_Left)) && !EnsureDisplaySize(width, height))
                {
                    ImGui::End();
                    return false;
                }
                const RenderBackendTextureDesc& desc = displayTexture->GetDesc();
                const float fit = Math::Min(available.x * scale.x / desc.width, available.y * scale.y / desc.height);
                const ImVec2 size{desc.width * fit / scale.x, desc.height * fit / scale.y};
                const ImVec2 start = ImGui::GetCursorScreenPos();
                ImGui::SetCursorScreenPos({start.x + (available.x - size.x) * 0.5f, start.y + (available.y - size.y) * 0.5f});
                const ImTextureRef sceneImage = uiRenderer->GetSceneTexture(displayTexture->GetHandle());
                if (sceneImage.GetTexID() == ImTextureID_Invalid)
                {
                    ImGui::End();
                    return Log::Error("Cannot sample the viewport texture");
                }
                ImGui::Image(sceneImage, size);
                const ImVec2 imageMin = ImGui::GetItemRectMin(), imageMax = ImGui::GetItemRectMax();
                const bool hovered = ImGui::IsItemHovered();
                viewportImageMin = imageMin;
                viewportImageSize = size;
                const std::string droppedModel = AcceptMeshDrop();
                const std::string droppedShader = AcceptShaderDrop();
                const float font = ImGui::GetFontSize();
                if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) || ImGui::IsMouseClicked(ImGuiMouseButton_Middle)) { draggingViewport = hovered; }
                const bool dragging = ImGui::IsMouseDown(ImGuiMouseButton_Right) || ImGui::IsMouseDown(ImGuiMouseButton_Middle);
                if (hovered && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F,false))
                { FrameCamera(scenePanels->GetSelection().empty() ? FrameTarget::Scene : FrameTarget::Selection); }
                glm::mat3 rotation{1};
                success = RenderView(hovered && (!dragging || draggingViewport),size.y,true,&rotation);
                if (success)
                {
                    if (viewportTools.Interact(*world,*scenePanels,hovered && !dragging && !ImGui::GetDragDropPayload())) { NotifySceneEdited(); }
                    viewportEditing = viewportTools.IsEditing();
                    if (!droppedShader.empty() && viewportTools.ApplyShaderDrop(*document, *world, ImGui::GetMousePos(), droppedShader, sceneFileStatus))
                    {
                        NotifySceneEdited();
                    }
                    if (!droppedModel.empty() && IsValidMeshAssetKey(droppedModel))
                    {
                        const glm::vec3 at = viewportTools.Placement(*world, ImGui::GetMousePos(),focus);
                        const SceneEntity added = document->AddModel(std::filesystem::u8path(droppedModel),at);
                        if (added!=NullSceneEntity) { scenePanels->SelectEntity(added); NotifySceneEdited(); }
                        sceneFileStatus = added==NullSceneEntity ? document->GetLastError() : "Placed "+droppedModel;
                    }
                    if (!viewportTools.gameView && size.x > font * 8 && size.y > font * 5) { DrawViewportAxes({imageMax.x,imageMin.y},rotation); }
                }
            }
        }
        ImGui::End();
        return success;
    }

    bool MikuEditor::RenderView(bool acceptCameraInput, float viewportHeight, bool studio, glm::mat3* rotation)
    {
        const uint32 width = displayTexture->GetDesc().width;
        const uint32 height = displayTexture->GetDesc().height;
        SceneViewDescription desc{};
        desc.scene = &world->UpdateScene();
        if (cameraFramePending)
        {
            const ViewportProjection mode = editorCamera.projection;
            if (!editorCamera.FrameBounds(boundsMin,boundsMax,width,height)) { return false; }
            editorCamera.SetProjection(mode);
            cameraFramePending = false;
        }
        SceneCameraPose camera{};
        const EntityRegistry& registry = world->GetEntityRegistry();
        const SceneEntity selectedCamera = scenePanels ? scenePanels->GetViewportCamera() : registry.GetActiveCamera();
        bool useSceneCamera = registry.TryGetCameraPose(selectedCamera,camera);
        const glm::vec3 focus = (boundsMin+boundsMax)*0.5f;
        if (uiRenderer && editorCamera.NavigateViewport(acceptCameraInput, viewportHeight, useSceneCamera ? &camera : nullptr, focus) &&
            useSceneCamera && scenePanels)
        {
            scenePanels->SetViewportCamera(NullSceneEntity);
            useSceneCamera = false;
        }
        if (useSceneCamera)
        {
            desc.cameraPosition = camera.position;
            desc.cameraForwardVector = camera.forward;
            desc.cameraUpVector = camera.up;
            desc.verticalFOV = glm::radians(camera.verticalFovDegrees);
            desc.nearClippingPlane = camera.nearClip;
            desc.farClippingPlane = camera.farClip;
        }
        else
        {
            desc.cameraPosition = editorCamera.position;
            desc.cameraForwardVector = editorCamera.forward;
            desc.cameraUpVector = editorCamera.up;
            desc.verticalFOV = editorCamera.verticalFOV;
            desc.nearClippingPlane = editorCamera.nearClippingPlane;
            desc.farClippingPlane = editorCamera.farClippingPlane;
            desc.orthographicHeight = editorCamera.OrthographicHeight();
        }
        desc.viewMode = studio ? viewportTools.viewMode : SceneViewMode::Lit;
        desc.aspectRatio = float(width) / height;
        desc.displayWidth = width;
        desc.displayHeight = height;
        desc.displayTexture = displayTexture;
        if (studio)
        {
            desc.environment = showGroundGrid && !viewportTools.gameView ? SceneViewEnvironment::StudioWithGrid : SceneViewEnvironment::Studio;
        }
        SceneView view(desc);
        if (!engine->GetSubsystem<RenderSystem>()->RenderSceneView(view)) { return false; }
        if (rotation)
        {
            *rotation = view.GetWorldToViewRotation();
            viewportTools.SetView(view.GetViewMatrix(), view.GetForwardDepthProjectionMatrix(), viewportImageMin, viewportImageSize);
        }
        return true;
    }

    void MikuEditor::FrameCamera(FrameTarget target)
    {
        if (target == FrameTarget::Selection && !world->GetEntityRegistry().IsValid(scenePanels->GetSelectedEntity())) { return; }
        UpdateFrameBounds(target);
        if (scenePanels) { scenePanels->SetViewportCamera(NullSceneEntity); }
    }

    void MikuEditor::UpdateFrameBounds(FrameTarget target)
    {
        const EntityRegistry& registry = world->GetEntityRegistry();
        cameraFramePending = true;
        const std::vector<SceneEntity>* selection = scenePanels ? &scenePanels->GetSelection() : nullptr;
        glm::vec3 minimum((std::numeric_limits<float>::max)()), maximum(-minimum);
        bool found = false;
        for (const SceneEntity entity : registry.GetEntities())
        {
            if (target == FrameTarget::Selection)
            {
                SceneEntity parent = entity;
                while (selection && parent != NullSceneEntity && std::find(selection->begin(), selection->end(), parent) == selection->end())
                {
                    parent = registry.GetParent(parent);
                }
                if (!selection || parent == NullSceneEntity) { continue; }
            }
            if (target == FrameTarget::Scene && !registry.TryGet<VisibilityComponent>(entity)->visible) { continue; }
            glm::vec3 low, high;
            const glm::mat4 matrix = registry.GetWorldTransform(entity);
            if (!world->GetEntityMeshBounds(entity, low, high))
            {
                if (target == FrameTarget::Selection)
                { minimum=glm::min(minimum,glm::vec3(matrix[3])); maximum=glm::max(maximum,glm::vec3(matrix[3])); found=true; }
                continue;
            }
            for (int corner = 0; corner < 8; ++corner)
            {
                const glm::vec4 local(corner & 1 ? high.x : low.x, corner & 2 ? high.y : low.y, corner & 4 ? high.z : low.z, 1);
                const glm::vec3 position(matrix * local);
                minimum = (glm::min)(minimum, position);
                maximum = (glm::max)(maximum, position);
            }
            found = true;
        }
        if (found && glm::length(maximum - minimum) < 0.001f) { minimum -= 0.05f; maximum += 0.05f; }
        boundsMin = found ? minimum : glm::vec3(-0.5f);
        boundsMax = found ? maximum : glm::vec3(0.5f);
    }

    bool MikuEditor::OpenWorld(const std::filesystem::path& file)
    {
        if (!document->OpenWorld(file)) { return false; }
        return ResetSceneSession(true);
    }

    void MikuEditor::ApplyAssetBrowserAction()
    {
        MaterialSlotTextureEdit slotTexture = scenePanels->TakeMaterialSlotTextureEdit();
        if (!slotTexture.targets.empty())
        {
            if (slotTexture.chooseFile)
            {
                const std::filesystem::path file = ChooseTextureFile(reinterpret_cast<void*>(window->GetNativeHandle()), document->GetContentRoot());
                if (file.empty()) { return; }
                slotTexture.texture = file.generic_u8string();
            }
            bool changed = false;
            if (!document->SetMaterialSlotTexture(slotTexture.targets, slotTexture.slot, slotTexture.channel, slotTexture.texture, changed))
            { sceneFileStatus = document->GetLastError(); return; }
            if (changed) { NotifySceneEdited(); }
        }
        ShaderParameterEdit parameter = scenePanels->TakeShaderParameterEdit();
        if (!parameter.targets.empty())
        {
            if (parameter.chooseTexture)
            {
                const std::filesystem::path texture = ChooseTextureFile(reinterpret_cast<void*>(window->GetNativeHandle()), document->GetContentRoot());
                if (texture.empty()) { return; }
                parameter.value->texture = texture.generic_u8string();
            }
            bool changed = false;
            if (!document->SetShaderParameter(parameter.targets, parameter.slot, parameter.shader, parameter.name, parameter.value, changed))
            { sceneFileStatus = document->GetLastError(); return; }
            if (changed) { NotifySceneEdited(); }
        }
        const MeshAssignment assignment = scenePanels->TakeMeshAssignment();
        if (!assignment.targets.empty())
        {
            if (!document->AssignModel(std::filesystem::u8path(assignment.asset), assignment.targets))
            { sceneFileStatus = document->GetLastError(); return; }
            NotifySceneEdited();
            sceneFileStatus = assignment.asset.empty() ? "Assigned startup model" : "Assigned " + assignment.asset;
        }
        ShaderAssignment shader = scenePanels->TakeShaderAssignment();
        std::filesystem::path shaderFile = assetBrowser->ConsumeShaderToAssign();
        if (!shaderFile.empty())
        {
            shader = {};
            shader.targets = scenePanels->GetSelectedMeshes(world->GetEntityRegistry());
            if (shader.targets.empty()) { sceneFileStatus = "Select a mesh to apply this shader."; return; }
        }
        else if (shader.chooseFile)
        {
            shaderFile = ChooseShaderFile(reinterpret_cast<void*>(window->GetNativeHandle()), document->GetContentRoot());
            if (shaderFile.empty()) { return; }
        }
        else { shaderFile = std::filesystem::u8path(shader.asset); }
        if (!shader.targets.empty())
        {
            if (!shader.MatchesTargets(world->GetEntityRegistry()))
            { sceneFileStatus = "The mesh binding changed before the shader could be applied."; return; }
            bool changed = false;
            const bool assigned = shader.materialSlot.empty() ? document->AssignShader(shaderFile, shader.targets, &changed) :
                document->AssignMaterialSlotShader(shaderFile, shader.targets, shader.materialSlot, &changed);
            if (!assigned) { sceneFileStatus = document->GetLastError(); return; }
            if (changed) { NotifySceneEdited(); }
            sceneFileStatus = shaderFile.empty() ? "Restored inherited shader" : "Assigned " + GetShaderDisplayName(shaderFile);
            if (!shader.materialSlot.empty()) { sceneFileStatus += " on " + shader.materialSlot; }
        }
        const std::filesystem::path model = assetBrowser->ConsumeMeshToAdd();
        const std::filesystem::path worldFile = assetBrowser->ConsumeSceneToOpen();
        if (!model.empty())
        {
            const SceneEntity added = document->AddModel(model);
            if (added == NullSceneEntity) { sceneFileStatus = document->GetLastError(); return; }
            scenePanels->SelectEntity(added);
            NotifySceneEdited();
            sceneFileStatus = "Added " + model.filename().u8string();
        }
        else if (!worldFile.empty())
        {
            RequestSceneChange(SceneFileAction::Open, worldFile);
        }
    }

    bool MikuEditor::WriteCapture(RenderBackendTextureHandle texture, RenderBackendResourceState state,
                                  uint32 width, uint32 height, const std::filesystem::path& path) const
    {
        std::error_code ec;
        if (std::filesystem::exists(path, ec)) { return Log::Error("Capture path already exists: " + path.u8string()); }
        if (ec) { return Log::Error("Cannot inspect capture file: " + ec.message()); }
        if (path.has_parent_path()) { std::filesystem::create_directories(path.parent_path(), ec); }
        if (ec) { return Log::Error("Cannot create capture directory: " + ec.message()); }
        void* pixels = nullptr;
        engine->GetSubsystem<RenderSystem>()->GetRenderBackend()->GetTextureReadbackData(texture, &pixels, state);
        if (!pixels) { return Log::Error("Cannot read pixels for " + path.u8string()); }
        FILE* output = nullptr;
        if (_wfopen_s(&output, path.c_str(), L"wbx") != 0) { return Log::Error("Cannot create capture: " + path.u8string()); }
        stbi_write_func* const write = [](void* target, void* data, int size) {
            std::fwrite(data, 1, static_cast<size_t>(size), static_cast<FILE*>(target));
        };
        const bool encoded = stbi_write_png_to_func(write, output, int(width), int(height), 4, pixels, int(width * 4)) != 0;
        const bool written = !std::ferror(output);
        if (std::fclose(output) != 0 || !encoded || !written)
        {
            std::filesystem::remove(path, ec);
            return Log::Error("Cannot write capture: " + path.u8string());
        }
        MIKU_CORE_INFO("Frame captured: {}", path.u8string());
        return true;
    }

    void MikuEditor::Exit()
    {
        if (engine)
        {
            RenderSystem* system = engine->GetSubsystem<RenderSystem>();
            RenderBackend* backend = system->GetRenderBackend();
            backend->FlushRenderDevices();
            projectBrowser.reset();
            animationEditor.reset();
            animationPreview.reset();
            assetBrowser.reset();
            scenePanels.reset();
            uiRenderer.reset();
            document.reset();
            world.reset();
            if (displayTexture) { system->GetRenderGraphResourcePool()->ReleaseTexture(displayTexture); displayTexture = nullptr; }
            if (swapChain) { backend->DestroySwapChain(swapChain); swapChain = {}; }
            ShutdownEngine();
            engine = nullptr;
        }
        window.reset();
        if (glfwInitialized) { GLFWExit(); glfwInitialized = false; }
    }
}

int MikuEditorMain(int argc, char** argv)
{
    MIKU::Log::Init();
    MIKU::MikuEditor editor;
    if (!editor.Init(argc, argv)) { return 1; }
    return editor.Run();
}
