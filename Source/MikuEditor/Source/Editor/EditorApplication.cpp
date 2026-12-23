#include "MikuEditorPrivate.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/ShaderAssetCompiler.h"
#include "RenderDocBreadPlugin.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Editor/Animation/AnimationEditor.h"
#include "Editor/Workspace/EditorWorkspace.h"
#include "Framework/UI/EditorIcons.h"
#include "Editor/Scene/ScenePanels.h"
#include "Framework/Platform/FileDialogs.h"
#include "Editor/Project/ProjectBrowser.h"
#include "Framework/UI/EditorImages.h"
#include "Framework/Presentation/EditorPresentation.h"
#include "Editor/Animation/AnimationPreview.h"
#include "Framework/UI/EditorTheme.h"
#include "Framework/Platform/WindowSystem.h"
#include "Framework/Platform/LoadingOverlay.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/Core/MikuEngine.h"
#include "Engine/AssetManagement/AssetSystem.h"
#include "Rendering/Renderer/Renderer.h"
#include "Engine/World/World.h"
#include "Engine/Animation/GarmentPlayer.h"
#include "Engine/Media/VideoCodec.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Rendering/RenderBackend/RenderBackendInterface.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Foundation/Log/Log.h"
#include <Windows.h>
#include <glm/gtc/quaternion.hpp>
#include <imgui.h>
#include <nlohmann/json.hpp>
#include <stb_image_write.h>
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <future>
#include <optional>
#include <thread>

namespace MIKU
{
    static bool DecodeVideoFrame(const std::filesystem::path& input, uint32 index, const std::filesystem::path& output)
    {
        try
        {
            const auto frame = Video::DecodeFrame(input, index);
            if (output.has_parent_path()) { std::filesystem::create_directories(output.parent_path()); }
            FILE* file = nullptr;
            if (_wfopen_s(&file, output.c_str(), L"wbx") != 0) { return Log::Error("Cannot create " + output.u8string()); }
            const auto write = [](void* stream, void* bytes, int count) {
                std::fwrite(bytes, 1, size_t(count), static_cast<FILE*>(stream));
            };
            const bool ok = stbi_write_png_to_func(write, file, int(frame.width), int(frame.height),
                                                   4, frame.rgba.data(), int(frame.width * 4)) && !std::ferror(file);
            if (std::fclose(file) || !ok)
            {
                std::error_code ec;
                std::filesystem::remove(output, ec);
                return Log::Error("Cannot write " + output.u8string());
            }
            MIKU_CORE_INFO("Decoded frame {} ({}x{}) to {}", index, frame.width, frame.height, output.u8string());
            return true;
        }
        catch (const std::exception& e) { return Log::Error(e.what()); }
    }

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

    // Visit each solver once. Inherited sections share the default and linked
    // outlines share their surface's entry.
    template<typename Visitor>
    static bool VisitMotionSettings(World& world, bool visibleOnly, Visitor&& visit)
    {
        auto& entities = world.GetEntityRegistry();
        for (auto id : entities.GetEntities())
        {
            auto* rig = entities.TryGet<SkeletalMeshComponent>(id);
            if (!rig || (visibleOnly && !entities.IsVisible(id)) || world.GetPoseSource(id) != id) { continue; }
            if (rig->secondaryMotion.enabled && !visit(id, MeshComponent::AllSections, rig->secondaryMotion)) { return false; }
            for (auto& [section, physics] : rig->sectionPhysics)
            {
                if (physics.settings.enabled && !visit(id, section, physics.settings)) { return false; }
            }
        }
        return true;
    }

    MikuEditor::Impl::Impl() = default;
    MikuEditor::Impl::~Impl() { Exit(); }

    bool MikuEditor::Impl::InitializeWindow(const WindowCreateInfo& info, uint32 framesInFlight, bool withUi)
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
        const RenderValidationMode validation = gpuValidation ? RenderValidationMode::CpuAndGpu
            : cpuValidation ? RenderValidationMode::Cpu : defaultMode;
        if (!window->GetGLFWwindow() || !InitializeEngine(shaderDirectory, validation, framesInFlight, pipelineCacheDirectory)) { return false; }
        engine = MikuEngine::GetInstance();
        renderer = engine->GetSubsystem<Renderer>();
        presentation = EditorPresentation::Open(*window, *renderer, framesInFlight, withUi, frameTimings.enabled);
        return presentation != nullptr;
    }

    bool MikuEditor::Impl::ChooseStartupProject(ProjectBrowser& browser, std::optional<ProjectDescriptor>& selected)
    {
        while (!window->ShouldClose())
        {
            window->ProcessEvents();
            if (window->GetState() == WindowState::Minimized)
            { std::this_thread::sleep_for(std::chrono::milliseconds(20)); continue; }
            if (!engine->BeginFrame() || !presentation->BeginFrame()) { return false; }
            const ImGuiViewport& viewport = *ImGui::GetMainViewport();
            ImGui::SetNextWindowPos(viewport.Pos);
            ImGui::SetNextWindowSize(viewport.Size);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
            ImGui::SetNextWindowViewport(viewport.ID);
            ImGui::Begin("Project Browser###StartupProjectBrowser", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking);
            ImGui::PopStyleVar();
            const bool done = browser.Draw(reinterpret_cast<void*>(window->GetNativeHandle()),selected);
            ImGui::End();
            if (!presentation->DrawUi() || !presentation->Present() || !engine->EndFrame()) { return false; }
            window->Show();
            if (done) { break; }
        }
        return true;
    }

    bool MikuEditor::Impl::LoadSceneWithProgress(const std::filesystem::path& file, bool startup)
    {
        AssetLoadProgress progress;
        const auto loadScene = [this, &progress, &file, startup]() {
            // EndFrame submits work asynchronously. Retire the old scene and preview
            // draws before the loader can release or reuse their GPU resources.
            // Keep this wait on the loader while the main thread pumps window events.
            if (!startup && !presentation->WaitForSceneFrames())
            {
                mapLoadError = "Could not finish GPU work for the previous scene. Map switch cancelled.";
                MIKU_CORE_ERROR("{}", mapLoadError);
                return false;
            }
            const bool success = !startup || EditorSceneDocument::IsWorldFile(file)
                ? document->OpenWorld(file, &progress) : document->OpenModel(file, &progress);
            MIKU_CORE_INFO("Scene load {} in {:.2f} s: {}", success ? "finished" : "failed",
                          progress.Snapshot().elapsedSeconds, success ? file.u8string() : document->GetLastError());
            return success;
        };
        if (!presentation->HasUi() || (startup && frameLimit)) { return loadScene(); }

        const auto name = file.filename().u8string();
        window->ProcessEvents();
        if (startup && window->GetState() != WindowState::Minimized)
        {
            if (!engine->BeginFrame() || !presentation->BeginFrame()) { return false; }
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
            ImGui::TextUnformatted(world->GetName().c_str());
            ImGui::PopFont();
            ImGui::TextDisabled("%s", name.c_str());
            ImGui::EndGroup();
            ImGui::End();
            if (!presentation->DrawUi() || !presentation->Present() || !engine->EndFrame()) { return false; }
            window->Show();
        }
        // Importing owns the world and renderer until it completes. GLFW callbacks stay on the UI thread.
        LoadingOverlay overlay(*window, world->GetName(), name);
        const auto update = [&]() {
            const AssetLoadStatus status = progress.Snapshot();
            const std::string counts = "Models " + std::to_string(status.completedModels) + "/" + std::to_string(status.totalModels) +
                "    Entities " + std::to_string(status.completedEntities) + "/" + std::to_string(status.totalEntities) +
                "    Shaders " + std::to_string(status.shaders) + "    Resources " + std::to_string(status.resources);
            overlay.Update({AssetLoadStageName(status.stage), status.asset, counts,
                            status.elapsedSeconds, status.stageSeconds, status.Fraction()});
        };
        update();
        std::future<bool> loading = std::async(std::launch::async, loadScene);
        while (loading.wait_for(std::chrono::milliseconds(33)) != std::future_status::ready)
        {
            window->ProcessEvents();
            if (window->ShouldClose()) { progress.Cancel(); }
            update();
        }
        const bool success = loading.get();
        if (success) { update(); }
        return success;
    }

    bool MikuEditor::Impl::LoadCameraTrack(const std::filesystem::path& path)
    {
        if (!frameLimit) { return Log::Error("--camera-track requires a positive --frames count"); }
        const auto fail = [&](const std::string& message) {
            return Log::Error("--camera-track " + path.u8string() + ": " + message);
        };
        try
        {
            std::ifstream input(path, std::ios::binary);
            if (!input) { return fail("Cannot open camera track"); }
            const auto data = nlohmann::json::parse(input);
            if (!data.is_object() || !data.contains("version") || data.at("version") != 1 ||
                !data.contains("frames") || !data.at("frames").is_array())
            { return fail("Expected version 1 and a frames array"); }
            const auto& frames = data.at("frames");
            if (frames.size() != frameLimit)
            { return fail("Expected " + std::to_string(frameLimit) + " frames, got " + std::to_string(frames.size())); }
            std::vector<CameraKey> track;
            track.reserve(frameLimit);
            for (const auto& row : frames)
            {
                float v[7];
                if (!row.is_array() || row.size() != std::size(v))
                { return fail("Expected [x,y,z,pitch,yaw,roll,verticalFovDegrees] at frame " + std::to_string(track.size())); }
                for (size_t i = 0; i < std::size(v); ++i)
                {
                    if (!row[i].is_number() || !std::isfinite(v[i] = row[i].get<float>()))
                    { return fail("Expected finite numbers at frame " + std::to_string(track.size())); }
                }
                if (!(v[6] > 0.f && v[6] < 180.f))
                { return fail("Vertical FOV outside (0, 180) at frame " + std::to_string(track.size())); }
                track.push_back({{v[0], v[1], v[2]}, {v[3], v[4], v[5]}, v[6]});
            }
            // Hard cuts invalidate temporal history even though the camera entity stays the same.
            if (data.contains("cuts"))
            {
                const auto& cuts = data.at("cuts");
                if (!cuts.is_array()) { return fail("Expected a cuts array"); }
                for (const auto& index : cuts)
                {
                    if (!index.is_number_unsigned() || index.get<uint64>() >= track.size())
                    { return fail("Expected zero-based cut indices inside the track"); }
                    track[index.get<uint32>()].cut = true;
                }
            }
            cameraTrack = std::move(track);
            cameraFrameIndex = 0;
            MIKU_CORE_INFO("Loaded {} camera frames from {}", cameraTrack.size(), path.u8string());
            return true;
        }
        catch (const std::exception& e) { return fail(e.what()); }
    }

    bool MikuEditor::Impl::ApplyCameraKey()
    {
        if (cameraFrameIndex >= cameraTrack.size()) { return Log::Error("Camera track exhausted"); }
        const auto& key = cameraTrack[cameraFrameIndex];
        auto& registry = world->GetEntityRegistry();
        const SceneEntity id = registry.GetActiveCamera();
        auto* transform = registry.TryGet<TransformComponent>(id);
        auto* camera = registry.TryGet<CameraComponent>(id);
        if (!transform || !camera || !registry.IsVisible(id))
        { return Log::Error("--camera-track requires a visible active scene camera"); }

        // Position inherits scale, whereas EntityRegistry::GetWorldRotation uses only rotation.
        const auto parent = registry.GetParent(id);
        if (parent == NullSceneEntity)
        {
            transform->position = key.position;
            transform->rotationDegrees = key.rotationDegrees;
        }
        else
        {
            const auto matrix = registry.GetWorldTransform(parent);
            if (!(std::abs(glm::determinant(glm::mat3(matrix))) > 1.e-12f))
            { return Log::Error("--camera-track cannot invert the active camera's parent transform"); }
            transform->position = glm::vec3(glm::inverse(matrix) * glm::vec4(key.position, 1.f));
            const glm::quat local = glm::inverse(registry.GetWorldRotation(parent)) * glm::quat(glm::radians(key.rotationDegrees));
            transform->rotationDegrees = glm::degrees(glm::eulerAngles(glm::normalize(local)));
        }
        camera->verticalFovDegrees = key.verticalFovDegrees;
        SceneCameraPose pose{};
        if (!registry.TryGetActiveCamera(pose))
        { return Log::Error("Invalid camera pose at frame " + std::to_string(cameraFrameIndex)); }
        if (scenePanels) { scenePanels->SetViewportCamera(id); }
        if (key.cut) { hadViewportHistory = false; }
        return true;
    }

    bool MikuEditor::Impl::Init(int argc, char** argv)
    {
        if (engine || glfwInitialized) { return Log::Error("Editor is already initialized"); }
        uint32 framesInFlight = DefaultFramesInFlight;
        bool renderDocCapture = false;
        std::optional<float> fixedFps;
        std::filesystem::path videoInput, videoOutput, cameraTrackPath;
        std::optional<uint32> videoFrame;
        WindowCreateInfo launchWindow{};
        std::filesystem::path projectFile;
        std::filesystem::path inspectAsset;
        std::string selectEntity;
        for (int i = 1; i < argc; ++i)
        {
            const std::string option = argv[i];
            if (option == "--gpu-validation") { gpuValidation = true; continue; }
            if (option == "--debug-layer") { cpuValidation = true; continue; }
            if (option == "--profile") { frameTimings.enabled = true; continue; }
            if (option == "--renderdoc") { renderDocCapture = true; continue; }
            if (option == "--bake-garment") { bakeGarment = true; continue; }
            const bool positional = !option.empty() && option.front() != '-';
            if (!positional && i + 1 >= argc) { return Log::Error("Missing value for " + option); }
            const std::string value = positional ? option : argv[++i];
            const bool configuringFramesInFlight = option == "--frames-in-flight";
            if (positional || option == "--map" || option == "--project")
            {
                const std::filesystem::path file = std::filesystem::u8path(value);
                const bool map = option == "--map" || (positional && EditorSceneDocument::IsWorldFile(file));
                std::filesystem::path& target = map ? scenePath : projectFile;
                if (!target.empty()) { return Log::Error(map ? "Multiple startup maps specified" : "Multiple projects specified"); }
                target = file;
            }
            else if (option == "--frames" || configuringFramesInFlight)
            {
                uint32& count = configuringFramesInFlight ? framesInFlight : frameLimit;
                const std::from_chars_result parsed = std::from_chars(value.data(), value.data() + value.size(), count);
                if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size() ||
                    (configuringFramesInFlight && count == 0))
                { return Log::Error("Invalid frame count for " + option); }
            }
            else if (option == "--fixed-fps")
            {
                float rate = 0.f;
                const auto parsed = std::from_chars(value.data(), value.data() + value.size(), rate);
                if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size() ||
                    !(rate > 0.f) || !std::isfinite(rate) || !std::isnormal(1.f / rate))
                { return Log::Error("Invalid frame rate for --fixed-fps"); }
                fixedFps = rate;
            }
            else if (option == "--width" || option == "--height")
            {
                uint32& dimension = option == "--width" ? launchWindow.width : launchWindow.height;
                const std::from_chars_result parsed = std::from_chars(value.data(), value.data() + value.size(), dimension);
                if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size() || dimension == 0 || dimension > 16384)
                { return Log::Error("Invalid window dimension for " + option); }
                if (option == "--width") { requestedRenderWidth = dimension; }
                else { requestedRenderHeight = dimension; }
            }
            else if (option == "--garment-mode")
            {
                if (std::find(std::begin(GarmentModeNames), std::end(GarmentModeNames), value) == std::end(GarmentModeNames))
                { return Log::Error("Expected Proxy, Realtime or Baked for --garment-mode"); }
                garmentOverride = value;
            }
            else if (option == "--capture") { capturePath = std::filesystem::u8path(value); }
            else if (option == "--capture-ui") { uiCapturePath = std::filesystem::u8path(value); }
            else if (option == "--camera-track")
            {
                if (value.empty() || !cameraTrackPath.empty()) { return Log::Error("--camera-track expects one file"); }
                cameraTrackPath = std::filesystem::u8path(value);
            }
            else if (option == "--capture-video" || option == "--decode-video")
            {
                if (value.empty()) { return Log::Error(option + " requires a file"); }
                auto& path = option == "--capture-video" ? videoOutput : videoInput;
                if (!path.empty()) { return Log::Error("Multiple values for " + option); }
                path = std::filesystem::u8path(value);
            }
            else if (option == "--video-frame")
            {
                uint32 index = 0;
                const auto parsed = std::from_chars(value.data(), value.data() + value.size(), index);
                if (parsed.ec != std::errc() || parsed.ptr != value.data() + value.size())
                { return Log::Error("--video-frame expects a zero-based frame index"); }
                videoFrame = index;
            }
            else if (option == "--capture-sequence")
            {
                if (value.empty()) { return Log::Error("--capture-sequence requires a directory"); }
                captureSequenceDirectory = std::filesystem::u8path(value);
            }
            else if (option == "--shaders") { shaderDirectory = std::filesystem::u8path(value); }
            else if (option == "--inspect") { inspectAsset = std::filesystem::u8path(value); }
            else if (option == "--select-entity") { selectEntity = value; }
            else { return Log::Error("Unknown option: " + option); }
        }
        if (!cameraTrackPath.empty() && !LoadCameraTrack(cameraTrackPath)) { return false; }
        if (bakeGarment)
        {
            if (!garmentOverride.empty() && garmentOverride != "Baked")
            { return Log::Error("--bake-garment requires Baked mode"); }
            garmentOverride = "Baked";
            if (!frameLimit) { frameLimit = 1; }
        }
        if (fixedFps && !frameLimit) { return Log::Error("--fixed-fps requires a positive --frames count"); }
        fixedDeltaSeconds = 1.f / fixedFps.value_or(60.f);
        std::error_code ec;
        for (std::filesystem::path* path : {&capturePath, &uiCapturePath, &videoOutput})
        {
            if (path->empty()) { continue; }
            *path = std::filesystem::absolute(*path, ec).lexically_normal();
            if (ec) { return Log::Error("Cannot resolve capture path: " + ec.message()); }
            if (std::filesystem::exists(*path, ec)) { return Log::Error("Capture path already exists: " + path->u8string()); }
            if (ec) { return Log::Error("Cannot inspect capture path: " + ec.message()); }
        }
        if (!capturePath.empty() && capturePath == uiCapturePath) { return Log::Error("Scene and UI captures require different paths"); }
        if (!videoInput.empty())
        {
            if (capturePath.empty() || _wcsicmp(capturePath.extension().c_str(), L".png") != 0 ||
                !videoOutput.empty() || !captureSequenceDirectory.empty() || !uiCapturePath.empty() || frameLimit)
            { return Log::Error("Usage: --decode-video <input.mp4> [--video-frame <index>] --capture <frame.png>"); }
            exitRequested = true;
            return DecodeVideoFrame(videoInput, videoFrame.value_or(0), capturePath);
        }
        if (videoFrame) { return Log::Error("--video-frame requires --decode-video"); }
        if (!videoOutput.empty())
        {
            if (!frameLimit || _wcsicmp(videoOutput.extension().c_str(), L".mp4") != 0)
            { return Log::Error("--capture-video requires an .mp4 file and a positive --frames count"); }
            if (videoOutput == capturePath || videoOutput == uiCapturePath)
            { return Log::Error("Video and image captures require different paths"); }
            try { videoCapture = std::make_unique<Video::Encoder>(videoOutput, fixedFps.value_or(60.f)); }
            catch (const std::exception& e) { return Log::Error(e.what()); }
        }
        if (!captureSequenceDirectory.empty())
        {
            if (!frameLimit) { return Log::Error("--capture-sequence requires a positive --frames count"); }
            captureSequenceDirectory = std::filesystem::absolute(captureSequenceDirectory, ec).lexically_normal();
            if (ec) { return Log::Error("Cannot resolve sequence directory: " + ec.message()); }
            if (captureSequenceDirectory == capturePath || captureSequenceDirectory == uiCapturePath ||
                captureSequenceDirectory == videoOutput)
            { return Log::Error("The sequence directory cannot also be a capture file"); }
            if (std::filesystem::exists(captureSequenceDirectory, ec) && !std::filesystem::is_directory(captureSequenceDirectory, ec))
            { return Log::Error("Expected a capture directory: " + captureSequenceDirectory.u8string()); }
            if (ec) { return Log::Error("Cannot inspect sequence directory: " + ec.message()); }
        }
        const std::filesystem::path executableDirectory = ExecutableDirectory();
        if (executableDirectory.empty()) { return false; }
        const std::filesystem::path engineRoot = FindEngineRoot(executableDirectory);
        pipelineCacheDirectory = (engineRoot.empty() ? executableDirectory : engineRoot) / "Saved/PipelineCache";
        const bool withUi = !frameLimit || !uiCapturePath.empty() || !inspectAsset.empty() || !selectEntity.empty();
        // Capture hooks require device creation to be observed; ordinary startup never loads the DLL.
        if (withUi || renderDocCapture) { RenderDocBreadPlugin::Initialize(executableDirectory, renderDocCapture); }
        if (shaderDirectory.empty())
        {
            shaderDirectory = executableDirectory / "Shaders";
            if (!std::filesystem::is_directory(shaderDirectory, ec) && !engineRoot.empty()) { shaderDirectory = engineRoot / "Build/Shaders"; }
        }
        std::optional<ProjectDescriptor> project;
        std::string error;
        if (!projectFile.empty())
        {
            project = scenePath.empty() ? ProjectDescriptor::Load(projectFile, &error)
                                        : ProjectDescriptor::ReadMetadata(projectFile, &error);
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
                ProjectBrowser browser(*presentation->GetImages(), candidates, cwd, executableDirectory / "EditorContent/Shaders", ProjectBrowserPage::Recent);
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
            if (!project) { return Log::Error("No project found. Specify --project <file.project> or --map <file.map>."); }
        }
        if (project)
        {
            if (scenePath.empty()) { scenePath = project->editorStartupMap; }
            else if (scenePath.is_relative()) { scenePath = project->contentDirectory / scenePath; }
        }
        scenePath = std::filesystem::absolute(scenePath, ec).lexically_normal();
        if (ec) { return Log::Error("Cannot resolve scene path: " + ec.message()); }
        if (!project) { project = ProjectDescriptor::FindOwner(scenePath, &error); }
        if (!error.empty()) { return false; }
        const std::filesystem::path assetRoot = project ? project->contentDirectory : scenePath.parent_path();
        const std::string sceneName = project ? project->name : scenePath.filename().u8string();
        const std::string windowTitle = sceneName + " - MikuEditor";
        if (!window)
        {
            WindowCreateInfo info = launchWindow;
            info.title = windowTitle.c_str();
            if (!InitializeWindow(info, framesInFlight, withUi)) { return false; }
        }
        else
        {
            window->SetTitle(windowTitle.c_str());
        }
        const std::filesystem::path animationCache = project
            ? project->rootDirectory / "Saved" / "DerivedDataCache" / "Animation" : std::filesystem::path{};
        world = std::make_unique<World>(sceneName, renderer->GetResources(), animationCache);
        std::filesystem::path importer = executableDirectory / "Tools/MmdMotionImporter.exe";
        if (!std::filesystem::is_regular_file(importer, ec) && !engineRoot.empty()) { importer = engineRoot / "Build/Tools/MmdMotionImporter.exe"; }
        document = std::make_unique<EditorSceneDocument>(*world, *engine->GetSubsystem<AssetSystem>()->GetAssetDatabase(),
                                                         assetRoot, importer,
                                                         project ? project->rootDirectory : assetRoot.parent_path());
        if (!LoadSceneWithProgress(scenePath, true) && !window->ShouldClose()) { return false; }
        if (window->ShouldClose()) { exitRequested = true; return true; }
        if (!garmentOverride.empty())
        {
            const auto selected = std::find(std::begin(GarmentModeNames), std::end(GarmentModeNames), garmentOverride);
            const auto mode = static_cast<GarmentMode>(selected - std::begin(GarmentModeNames));
            bool found = false;
            const auto configure = [&](SceneEntity id, uint32 section, SecondaryMotionSettings& settings)
            {
                const bool denseReplace = settings.garmentDrive == GarmentDrive::Replace &&
                                          (settings.garment != GarmentMode::Proxy || mode != GarmentMode::Proxy);
                if (!denseReplace && !settings.skirt.enabled && !settings.train.enabled) { return true; }
                const auto saved = settings.garment;
                settings.garment = mode;
                if (mode == GarmentMode::Proxy) { found = true; return true; }
                const auto label = section == MeshComponent::AllSections ? std::string{} : " section #" + std::to_string(section);
                auto info = world->GetGarmentStatus(id, section);
                if (!info.vertices)
                {
                    MIKU_CORE_WARN("Skipping {}{}: {}", world->GetEntityRegistry().GetMesh(id)->asset, label, info.message);
                    settings.garment = saved;
                    return true;
                }
                found = true;
                if (mode == GarmentMode::Realtime) { settings.quality = MotionQuality::Near; }
                MIKU_CORE_INFO("Garment {}{}: {} nodes, {} faces, {} body triangles", garmentOverride, label, info.vertices,
                               info.triangles, info.bodyTriangles);
                if (bakeGarment)
                {
                    std::string error;
                    if (!world->BakeGarment(id, error, section)) { return Log::Error(error); }
                    unsigned done = 0;
                    do
                    {
                        std::this_thread::sleep_for(std::chrono::milliseconds(40));
                        window->ProcessEvents();
                        if (window->ShouldClose()) { world->CancelGarmentBake(id, section); return Log::Error("Cloth bake cancelled"); }
                        info = world->GetGarmentStatus(id, section);
                        if (info.completed >= done + 15)
                        { done = info.completed; MIKU_CORE_INFO("Cloth bake {}/{}", done, info.frames); }
                    } while (info.baking);
                    if (info.completed != info.frames) { return Log::Error(info.message); }
                }
                if (mode == GarmentMode::Baked)
                {
                    if (!info.ready && frameLimit) { return Log::Error(info.message + " Use --bake-garment."); }
                    MIKU_CORE_INFO("Cloth {}: {}", info.message, info.cache.u8string());
                }
                return true;
            };
            if (!VisitMotionSettings(*world, false, configure)) { return false; }
            if (!found) { return Log::Error("The scene has no compatible active garment"); }
        }
        showGroundGrid = world->GetEntityRegistry().GetActiveCamera() == NullSceneEntity;
        UpdateFrameBounds(FrameTarget::Scene);
        if (presentation->HasUi())
        {
            const DecodedImage logo(executableDirectory / "EditorContent/Icons/RenderDoc/logo.png");
            if (logo.Data()) { renderDocIcon = presentation->GetImages()->CreateImage(logo.Data(), logo.GetWidth(), logo.GetHeight()); }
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
            if (!selectEntity.empty())
            {
                const auto& registry = world->GetEntityRegistry();
                SceneEntity found = NullSceneEntity;
                for (const auto entity : registry.GetEntities())
                {
                    const auto* label = registry.TryGet<NameComponent>(entity);
                    if (!label || label->name != selectEntity) { continue; }
                    if (found != NullSceneEntity) { return Log::Error("Ambiguous --select-entity name: " + selectEntity); }
                    found = entity;
                }
                if (found == NullSceneEntity) { return Log::Error("Unknown --select-entity name: " + selectEntity); }
                scenePanels->SelectEntity(found);
            }
            if (!sceneHistory.Reset(world->GetEntityRegistry(), scenePanels->GetSelection(), true)) { return false; }
            assetBrowser = std::make_unique<AssetBrowser>(assetRoot, *presentation->GetImages(), *renderer, *document,
                                                         session, reinterpret_cast<void*>(window->GetNativeHandle()));
            animationEditor = std::make_unique<AnimationEditor>(*world, *document, *assetBrowser,
                reinterpret_cast<void*>(window->GetNativeHandle()));
            animationPreview = std::make_unique<AnimationPreview>(*world, *renderer, *presentation->GetImages());
            if (!inspectAsset.empty())
            {
                if (!assetBrowser->Select(inspectAsset)) { return false; }
                std::error_code ec;
                if (std::filesystem::is_directory(assetRoot / inspectAsset, ec)) { workspacePanels.ShowContent(); }
            }
            else if (!assetBrowser->BrowseDirectory(scenePath.parent_path())) { return Log::Error("Cannot browse the scene directory"); }
        }
        return true;
    }

    int MikuEditor::Impl::Run()
    {
        uint32 frames = 0;
        while (!exitRequested && (!frameLimit || frames < frameLimit))
        {
            const bool capture = (!capturePath.empty() || !uiCapturePath.empty()) && (frameLimit ? frames + 1 == frameLimit : frames == 0);
            const FrameResult result = TickFrame(capture);
            if (result == FrameResult::Failed) { return 1; }
            if (result == FrameResult::Rendered) { ++frames; }
        }
        if (videoCapture)
        {
            if (capturedFrames != frameLimit) { Log::Error("Video capture interrupted"); return 1; }
            try { videoCapture->Finish(); }
            catch (const std::exception& e) { Log::Error(e.what()); return 1; }
            videoCapture.reset();
        }
        MIKU_CORE_INFO("Rendered {} frames", frames);
        frameTimings.Report();
        if (frameTimings.enabled) { MIKU_CORE_INFO("Project shader compilations: {}", GetShaderCompilationCount()); }
        return 0;
    }

    bool MikuEditor::Impl::Tick(bool capture) { return TickFrame(capture) == FrameResult::Rendered; }

    MikuEditor::Impl::FrameResult MikuEditor::Impl::TickFrame(bool capture)
    {
        window->ProcessEvents();
        if (window->ShouldClose())
        {
            if (!presentation->HasUi()) { exitRequested = true; return FrameResult::Idle; }
            window->CancelClose();
            RequestSceneChange(SceneFileAction::Close);
            if (exitRequested) { return FrameResult::Idle; }
        }
        const bool mainMinimized = window->GetState() == WindowState::Minimized;
        if (mainMinimized && !presentation->HasVisibleSecondaryWindow())
        {
            previousFrameTime = {};
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            return FrameResult::Idle;
        }
        const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();
        const float elapsed = previousFrameTime == std::chrono::steady_clock::time_point{} ? 0.f :
            std::chrono::duration<float>(now - previousFrameTime).count();
        previousFrameTime = now;
        const float deltaSeconds = frameLimit ? fixedDeltaSeconds : elapsed;
        const bool captureScene = capture && !capturePath.empty();
        const bool captureSequence = !captureSequenceDirectory.empty() && capturedFrames < frameLimit;
        const bool captureVideo = videoCapture && capturedFrames < frameLimit;
        // Set the view before streaming, motion LOD and rendering sample the active camera.
        if (!cameraTrack.empty() && !ApplyCameraKey()) { return FrameResult::Failed; }
        frameTimings.Begin();
        if (!engine->BeginFrame()) { return FrameResult::Failed; }
        frameTimings.Mark("Wait for frame / renderer tick");
        // Resolve runtime level membership before advancing animations, including the first frame.
        if (!presentation->HasUi() && !world->GetStreamingLevels().empty())
        {
            const uint32 width = requestedRenderWidth ? requestedRenderWidth : presentation->GetWidth();
            const uint32 height = requestedRenderHeight ? requestedRenderHeight : presentation->GetHeight();
            if (!ApplyPendingCameraFrame(width, height)) { return FrameResult::Failed; }
            SceneCameraPose camera{};
            const bool active = world->GetEntityRegistry().TryGetActiveCamera(camera);
            if (!document->UpdateLevelStreaming(active ? camera.position : viewport.camera.position)) { return FrameResult::Failed; }
        }
        if (!presentation->HasUi() || viewportTools.realtime)
        {
            SceneCameraPose primary{};
            const bool camera = presentation->HasUi() ?
                world->GetEntityRegistry().TryGetCameraPose(scenePanels->GetViewportCamera(), primary) :
                world->GetEntityRegistry().TryGetActiveCamera(primary);
            world->SetMotionView(camera ? primary.position : viewport.camera.position);
            world->Tick(deltaSeconds);
            if (frameLimit && garmentOverride == "Realtime")
            {
                const auto ready = [&](SceneEntity id, uint32 section, const SecondaryMotionSettings& settings)
                {
                    if (settings.garment != GarmentMode::Realtime) { return true; }
                    const auto info = world->GetGarmentStatus(id, section);
                    return !info.vertices || info.ready || Log::Error(info.message);
                };
                if (!VisitMotionSettings(*world, true, ready)) { return FrameResult::Failed; }
            }
        }
        else { world->UpdateAudio(); }
        if (!presentation->BeginFrame()) { return FrameResult::Failed; }
        frameTimings.Mark("Animation / begin presentation");
        if (presentation->HasUi())
        {
            sceneHistory.RememberSelection(scenePanels->GetSelection());
            WorkspaceDocumentState documentState;
            documentState.renderDocIcon = renderDocIcon;
            documentState.recentScenes = &session.recentScenes;
            documentState.shortcuts = session.shortcuts;
            documentState.panels = workspacePanels;
            documentState.dirty = sceneHistory.IsDirty();
            documentState.canUndo = sceneHistory.CanUndo();
            documentState.canRedo = sceneHistory.CanRedo();
            documentState.gameView = viewportTools.gameView;
            documentState.shaderSourceVisible = assetBrowser->IsShaderSourceVisible();
            documentState.frameDrawCalls = renderer->GetLastFrameDrawCalls();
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
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::Mesh); },
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::Shader); },
                 [this](const std::filesystem::path& file) { assetBrowser->Select(file); },
                 assetBrowser->GetSelectedAsset(AssetFileKind::PostProcessMaterial),
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::PostProcessMaterial); },
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::Buffer); },
                 [this](const PrimitiveSceneProxy& primitive, size_t index)
                 { return assetBrowser->GetBatchThumbnail(primitive, index, *world); },
                 [this](const std::filesystem::path& model, const PrimitiveSceneProxy& primitive, size_t index, const std::string& section)
                 { assetBrowser->OpenBatch(model, primitive, index, section, *world); },
                 assetBrowser->GetSelectedAsset(AssetFileKind::Material),
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::Material); },
                 &world->GetAssetManager(),
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::AudioLibrary); },
                 [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::SecondaryMotion); },
                 [this](SceneEntity entity) { return animationEditor->DrawAssignment(entity); },
                 [this]() { assetBrowser->OpenClothPaint(); }},
                {document.get(), [this]() -> const std::vector<std::filesystem::path>& { return assetBrowser->GetAssets(AssetFileKind::Map); },
                 animationEditor->GetUnsavedTarget()}))
            { NotifySceneEdited(); }
            if (!actions.openRecent.empty()) { RequestSceneChange(SceneFileAction::Open, document->GetContentRoot() / actions.openRecent); }
            if (actions.file != SceneFileAction::None) { ApplySceneFileAction(actions.file); }
            if (actions.tool != WorkspaceTool::None) { ApplyWorkspaceTool(actions.tool); }
            const SceneEntity animationTarget = scenePanels->TakeAnimationEditorTarget();
            if (animationTarget != NullSceneEntity)
            {
                scenePanels->SelectEntity(animationTarget);
                animationEditor->Open(animationTarget);
            }
            if (animationEditor->Draw(scenePanels->GetSelectedEntity(),
                [this](SceneEntity entity, ImVec2 size, AnimationPreviewMode mode, const std::string& selectedBone) {
                    animationPreview->Draw(entity, size, mode, selectedBone);
                })) { NotifySceneEdited(); }
            if (!animationPreview->Render()) { return FrameResult::Failed; }
            if (actions.shape != PlaceShape::None) { PlaceBasicShape(actions.shape); }
            if (actions.frame != FrameTarget::None) { FrameCamera(actions.frame); }
            frameTimings.Mark("Editor panels / animation preview");
            if (!DrawViewport()) { return FrameResult::Failed; }
            frameTimings.Mark("Viewport CPU build / submission");
            if (actions.contentShortcut) { assetBrowser->HandleShortcut(*actions.contentShortcut); }
            assetBrowser->Draw(workspacePanels);
            if (assetBrowser->ConsumeSectionEdit()) { NotifySceneEdited(); }
            ApplyAssetBrowserAction();
            frameTimings.Mark("Content browser");
            if (!ImGui::IsAnyItemActive() && !viewportEditing &&
                !sceneHistory.Commit(world->GetEntityRegistry(), scenePanels->GetSelection())) { return FrameResult::Failed; }
            DrawDocumentDialogs();
            DrawEditorTools();
            if (!frameLimit && !viewportEditing && !ImGui::IsAnyItemActive())
            { session.Autosave(*document, sceneHistory.IsDirty(), sceneHistory.GetRevision()); }
            frameTimings.Mark("History / tools / autosave");
            if (!presentation->DrawUi()) { return FrameResult::Failed; }
            frameTimings.Mark("UI CPU submission");
            if (!mainMinimized) { CaptureEditorFrame(); }
            if (captureScene || captureSequence || captureVideo)
            {
                // The composite has already sampled EditorDisplay on the same queue.
                // A requested scene-only capture can now reuse it without the editor environment.
                if ((!displayTexture.IsValid() && !EnsureDisplaySize(presentation->GetWidth(), presentation->GetHeight())) || !RenderView(false, 0.0f)) { return FrameResult::Failed; }
            }
        }
        else
        {
            const uint32 width = requestedRenderWidth ? requestedRenderWidth : presentation->GetWidth();
            const uint32 height = requestedRenderHeight ? requestedRenderHeight : presentation->GetHeight();
            if (!EnsureDisplaySize(width, height) || !RenderView(false, 0.0f)) { return FrameResult::Failed; }
            frameTimings.Mark("Viewport CPU build / submission");
            if (width == presentation->GetWidth() && height == presentation->GetHeight() &&
                !presentation->CopyScene(displayTexture)) { return FrameResult::Failed; }
        }
        // RenderView samples baked cloth on demand. Fail an explicit batch render
        // before writing a frame that fell back to the authored animation.
        if (frameLimit && garmentOverride == "Baked")
        {
            const auto ready = [&](SceneEntity id, uint32 section, const SecondaryMotionSettings& settings)
            {
                if (settings.garment != GarmentMode::Baked) { return true; }
                const auto info = world->GetGarmentStatus(id, section);
                return !info.vertices || info.ready || Log::Error(info.message);
            };
            if (!VisitMotionSettings(*world, true, ready)) { return FrameResult::Failed; }
        }
        if (captureVideo)
        {
            void* pixels = nullptr;
            renderer->GetRenderBackend()->GetTextureReadbackData(displayTexture.GetHandle(), &pixels,
                                                                 RenderBackendResourceState::ShaderResource);
            try { videoCapture->Write(pixels, displayTexture.GetWidth(), displayTexture.GetHeight()); }
            catch (const std::exception& e) { Log::Error(e.what()); return FrameResult::Failed; }
        }
        if (captureSequence)
        {
            // Number only rendered scene frames. Idle ticks never create gaps in the sequence.
            char filename[16];
            std::snprintf(filename, sizeof(filename), "%06u.png", capturedFrames + 1);
            if (!presentation->CaptureScene(displayTexture, captureSequenceDirectory / filename)) { return FrameResult::Failed; }
        }
        if (captureVideo || captureSequence) { ++capturedFrames; }
        if (captureScene && !presentation->CaptureScene(displayTexture, capturePath)) { return FrameResult::Failed; }
        if (!mainMinimized && capture && !uiCapturePath.empty() && !presentation->CaptureWindow(uiCapturePath))
        { return FrameResult::Failed; }
        frameTimings.Mark("Capture / display copy");
        if (!presentation->Present()) { return FrameResult::Failed; }
        if (!mainMinimized && presentation->HasUi()) { window->Show(); }
        frameTimings.Mark("Present");
        const bool ended = engine->EndFrame();
        // Only completed scene frames consume keys, including runs that capture just the last PNG.
        if (ended && !cameraTrack.empty()) { ++cameraFrameIndex; }
        frameTimings.Mark("End frame");
        frameTimings.End();
        if (ended && queuedMap)
        {
            OpenQueuedMap();
            previousFrameTime = std::chrono::steady_clock::now();
        }
        return ended ? FrameResult::Rendered : FrameResult::Failed;
    }

    void MikuEditor::Impl::ApplyAssetBrowserAction()
    {
        const auto lighting = scenePanels->TakeLightingModelAssignment();
        if (!lighting.targets.empty())
        {
            bool changed = false;
            if (!document->SetLightingModel(lighting.model, lighting.targets, changed))
            { sceneFileStatus = document->GetLastError(); return; }
            if (changed) { NotifySceneEdited(); }
        }
        ShaderParameterEdit parameter = scenePanels->TakeShaderParameterEdit();
        if (!parameter.targets.empty() || parameter.domain != ShaderTarget::Surface)
        {
            if (parameter.chooseResource)
            {
                const auto choose = parameter.value->type == ShaderParameterType::ByteAddressBuffer ? ChooseBufferFile : ChooseTextureFile;
                const auto file = choose(reinterpret_cast<void*>(window->GetNativeHandle()), document->GetContentRoot());
                if (file.empty()) { return; }
                parameter.value->resourceKey = parameter.domain == ShaderTarget::PostProcess ?
                    file.lexically_relative(document->GetContentRoot()).generic_u8string() : file.generic_u8string();
            }
            if (parameter.domain == ShaderTarget::PostProcess)
            {
                auto& draft = scenePanels->GetPostProcessDraft();
                if (draft.value.shader != parameter.shader) { return; }
                if (parameter.value) { draft.value.parameters.insert_or_assign(parameter.name, *parameter.value); }
                else { draft.value.parameters.erase(parameter.name); }
                draft.error.clear();
                return;
            }
            bool changed = false;
            if (!document->SetShaderParameter(parameter.targets, parameter.slot, parameter.shader, parameter.name, parameter.value, changed, parameter.domain))
            { sceneFileStatus = document->GetLastError(); return; }
            if (changed) { NotifySceneEdited(); }
        }
        const MeshAssignment assignment = scenePanels->TakeMeshAssignment();
        if (!assignment.targets.empty())
        {
            if (!document->AssignModel(std::filesystem::u8path(assignment.asset), assignment.targets))
            { sceneFileStatus = document->GetLastError(); return; }
            NotifySceneEdited();
            sceneFileStatus = "Assigned " + assignment.asset;
        }
        ShaderAssignment shader = scenePanels->TakeShaderAssignment();
        std::filesystem::path shaderFile = assetBrowser->ConsumeShaderToAssign();
        const bool applyToAllSlots = !shaderFile.empty();
        if (applyToAllSlots)
        {
            shader = {};
            shader.targets = scenePanels->GetSelectedMeshes(world->GetEntityRegistry());
            if (shader.targets.empty()) { sceneFileStatus = "Select a mesh to apply this shader."; return; }
        }
        else if (shader.saveMaterialAs)
        {
            shaderFile = ChooseNewMaterialFile(reinterpret_cast<void*>(window->GetNativeHandle()),
                                                document->GetContentRoot(), shader.slotName);
            if (shaderFile.empty()) { return; }
        }
        else if (shader.chooseFile)
        {
            shaderFile = ChooseShaderFile(reinterpret_cast<void*>(window->GetNativeHandle()), document->GetContentRoot());
            if (shaderFile.empty()) { return; }
        }
        else { shaderFile = std::filesystem::u8path(shader.asset); }
        if (shader.domain == ShaderTarget::PostProcess)
        {
            bool changed = false;
            if (shader.saveMaterialAs)
            {
                auto& draft = scenePanels->GetPostProcessDraft();
                if (!document->SavePostProcessMaterialAs(shaderFile, draft.targets, draft.index, draft.value))
                { draft.error = document->GetLastError(); return; }
                draft = {};
                assetBrowser->Refresh();
                // Keep Details visible until its material dialog closes on the next frame.
                assetBrowser->Reveal(shaderFile);
                changed = true;
            }
            else if (!document->AssignPostProcessMaterial(shaderFile, shader.targets, shader.postProcessIndex, changed))
            { sceneFileStatus = document->GetLastError(); return; }
            if (changed) { NotifySceneEdited(); }
        }
        else if (!shader.targets.empty())
        {
            if (!shader.MatchesTargets(world->GetEntityRegistry()))
            { sceneFileStatus = "The mesh binding changed before the shader could be applied."; return; }
            bool changed = false;
            if (shader.saveMaterialAs)
            {
                if (shader.targets.size() != 1) { sceneFileStatus = "Select one mesh to save a material."; return; }
                if (!document->SaveSlotMaterialAs(shaderFile, shader.targets.front(), shader.slotName))
                { sceneFileStatus = document->GetLastError(); return; }
                assetBrowser->Refresh();
                assetBrowser->Select(shaderFile);
                changed = true;
            }
            else
            {
                const bool assigned = shader.material ? document->AssignSlotMaterial(shaderFile, shader.targets, shader.slotName, &changed) :
                    applyToAllSlots ? document->AssignShaderToAllSlots(shaderFile, shader.targets, &changed) :
                    document->AssignSlotShader(shaderFile, shader.targets, shader.slotName, &changed);
                if (!assigned) { sceneFileStatus = document->GetLastError(); return; }
            }
            if (changed) { NotifySceneEdited(); }
            sceneFileStatus = shaderFile.empty() ? (shader.material ? "Restored mesh material" : "Restored material shader") :
                "Assigned " + shaderFile.filename().u8string();
            sceneFileStatus += applyToAllSlots ? " to all slots" : " on " + shader.slotName;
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

    void MikuEditor::Impl::Exit()
    {
        videoCapture.reset();
        cameraTrack.clear();
        cameraFrameIndex = 0;
        if (engine)
        {
            projectBrowser.reset();
            animationEditor.reset();
            animationPreview.reset();
            assetBrowser.reset();
            if (world) { world->EndLevelStreamingPreview(); }
            scenePanels.reset();
            if (renderDocIcon.GetTexID() != ImTextureID_Invalid)
            {
                presentation->GetImages()->ReleaseImage(renderDocIcon);
                renderDocIcon = {};
            }
            presentation.reset();
            document.reset();
            world.reset();
            cameraPreviewTexture.Reset();
            displayTexture.Reset();
            ShutdownEngine();
            renderer = nullptr;
            engine = nullptr;
        }
        window.reset();
        if (glfwInitialized) { GLFWExit(); glfwInitialized = false; }
    }
}
