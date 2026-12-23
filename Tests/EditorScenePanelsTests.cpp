#include "AudioTestClip.h"
#include "Editor/Scene/ScenePanels.h"
#include "Editor/Scene/ScenePanelWidgets.h"
#include "Editor/ContentBrowser/AssetBrowser.h"
#include "Editor/Document/EditorDocumentCommands.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Workspace/EditorSession.h"
#include "Editor/Workspace/EditorWorkspace.h"
#include "Editor/Viewport/ViewportTools.h"
#include "Framework/Diagnostics/OutputLog.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/AssetFileKind.h"
#include "Framework/UI/EditorImages.h"
#include "Engine/AssetManagement/AssetLoadProgress.h"
#include "Engine/AssetManagement/RuntimeAssetDatabase.h"
#include "Engine/Serialization/MapFile.h"
#include "Engine/World/World.h"
#include "Rendering/Renderer/Renderer.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <fstream>
#include <iostream>
#include <random>
#include <cstdlib>
#include <cstdio>

using namespace MIKU;

namespace
{
    void Check(bool condition, const std::string& message)
    {
        if (!condition) { std::cerr << message << '\n'; std::exit(EXIT_FAILURE); }
    }

    class PanelInput
    {
    public:
        static constexpr ImTextureID maskImage = 0x4321;
        static constexpr ImTextureID importedImage = 0x4322;
        static constexpr ImTextureID modelImage = 0x4323;
        static constexpr ImTextureID renderDocIcon = 0x4324;
        explicit PanelInput(World* world = nullptr) : registry(world ? world->GetEntityRegistry() : standalone), owner(world)
        {
            documentState.panels.contentDocked = true;
            documentState.panels.outputLogOpen = true;
            documentState.renderDocIcon = ImTextureRef(renderDocIcon);
            ImGui::CreateContext();
            ImGuiIO& io = ImGui::GetIO();
            io.IniFilename = nullptr;
            io.DisplaySize = {1280, 720};
            io.Fonts->AddFontDefault();
            EditorIcons::LoadSceneFont(*io.Fonts, 13.f);
            io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard;
            unsigned char* pixels = nullptr;
            int width = 0, height = 0;
            io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
        }
        ~PanelInput() { ImGui::DestroyContext(); }

        void Frame(ImGuiWindow* focus = nullptr, ImGuiID id = 0, ImGuiNavLayer layer = ImGuiNavLayer_Main,
                   std::string* panelText = nullptr)
        {
            ImGui::NewFrame();
            if (focus)
            {
                ImGui::FocusWindow(focus);
                const ImGuiNavLayer previousLayer = focus->DC.NavLayerCurrent;
                focus->DC.NavLayerCurrent = layer;
                ImGui::SetFocusID(id, focus);
                focus->DC.NavLayerCurrent = previousLayer;
            }
            actions = DrawEditorWorkspace(registry, panels, "Test project", hasSavedScene, {}, documentState);
            MeshAssetInfo character, studio, rigged;
            character.sectionNames = {"Body surface", "Hair strands"};
            character.slots = {{"Body"}, {"Hair"}, {"Unused"}};
            character.sectionSlots = {0, 1};
            character.sectionAttributes.resize(2);
            if (supplyOffsets) { character.sectionAttributes[1]["ShellOffset"] = 3; }
            studio.sectionNames = {"Desk [1]", "Lamp [2]", "Lamp trim [3]", "Outline shell [4]"};
            studio.slots = {{"Wood"}, {"Metal"}, {"Unused"}, {"Outline"}};
            studio.slots[1].material.asset = "Materials/M_Brushed.mat";
            studio.slots[1].material.shader = "Shaders/Steel.hlsl";
            studio.slots[3].outlineOnly = true;
            studio.sectionSlots = {0, 1, 1, 3};
            rigged = character;
            rigged.boneNames = {"Root", "Spine"};
            rigged.sectionNames.push_back("Body trim");
            rigged.sectionSlots.push_back(0); // Different sections can share a material slot.
            rigged.slots.push_back({"Accessory"});
            rigged.slots.push_back({"Edge pass"});
            rigged.slots.back().outlineOnly = true;
            rigged.sectionNames.push_back("Loose accessory");
            rigged.sectionNames.push_back("Unclassified outline");
            rigged.sectionSlots.push_back(3);
            rigged.sectionSlots.push_back(4);
            rigged.sectionAttributes.resize(rigged.sectionNames.size());
            ShaderParameter mask;
            mask.name = "Mask";
            mask.defaultValue.type = ShaderParameterType::Texture2D;
            mask.defaultValue.resourceKey = ShaderDefaultWhiteTexture;
            ShaderParameterValue importedMask = mask.defaultValue;
            importedMask.resourceKey = "Textures/Imported.png";
            studio.slots[1].material.parameters["Mask"] = importedMask;
            ShaderParameter baseColor = mask;
            baseColor.name = "BaseColorMap";
            static const auto embeddedImage = std::make_shared<const std::vector<std::uint8_t>>();
            auto& image = studio.slots[1].material.parameters[baseColor.name];
            image = baseColor.defaultValue;
            image.resourceKey = "embedded:fixture";
            image.embeddedImage = embeddedImage;
            ShaderParameter progress;
            progress.name = "Progress";
            progress.group = "Coverage";
            progress.range = std::array<float, 2>{0.f, 1.f};
            ShaderLayout surface, named, builtin;
            builtin.Append(baseColor);
            surface.Append(baseColor);
            ShaderParameter buffer;
            buffer.name = "Weights";
            buffer.defaultValue.type = ShaderParameterType::ByteAddressBuffer;
            buffer.defaultValue.resourceKey = DefaultShaderResource(buffer.defaultValue.type);
            surface.Append(buffer);
            surface.Append(progress);
            // A texture after @group("Coverage") must stay visible when Coverage is collapsed.
            surface.Append(mask);
            ShaderParameter probe;
            probe.name = "ReflectionCube";
            probe.group = "Reflection maps";
            probe.defaultValue.type = ShaderParameterType::TextureCube;
            probe.defaultValue.resourceKey = DefaultShaderResource(probe.defaultValue.type);
            surface.Append(probe);
            probe.name = "Volume";
            probe.group.clear();
            probe.defaultValue.type = ShaderParameterType::Texture3D;
            probe.defaultValue.resourceKey = DefaultShaderResource(probe.defaultValue.type);
            surface.Append(probe);
            progress.name = "HitStrength";
            named.inputs.Append(MeshInputKind::PrimitiveData, progress, {});
            progress.name = "Phase";
            named.inputs.Append(MeshInputKind::InstanceData, progress, {});
            ShaderParameter offset;
            offset.name = "ReferencePosition";
            offset.defaultValue.type = ShaderParameterType::Float3;
            named.inputs.Append(MeshInputKind::VertexAttribute, offset, "ShellOffset", true);
            if (panelText) { ImGui::LogToBuffer(0); }
            edited = panels.Draw(registry, {{"Characters/Character.glb", character}, {"Props/Studio.glb", studio}, {"Characters/Rig.glb", rigged}},
                [&](const std::string& key) { return key.empty() ? &builtin :
                    key == "Shaders/EditSurface.hlsl" || key == "Shaders/Steel.hlsl" ? &surface :
                    key == "Shaders/NamedData.hlsl" ? &named : nullptr; },
                [](const TextureThumbnailSource& source) -> TextureThumbnail {
                    if (source.file == "Textures/Mask.png") { return {TextureThumbnail::State::Image, ImTextureRef(maskImage), 2.f}; }
                    if (source.file == "Textures/Imported.png") { return {TextureThumbnail::State::Image, ImTextureRef(importedImage), .5f}; }
                    if (source.file == "Props/Studio.glb") { return {TextureThumbnail::State::Image, ImTextureRef(modelImage), 1.f}; }
                    return {TextureThumbnail::State::Unavailable};
                }, [this](const std::filesystem::path& asset) { revealed = asset; },
                {[this]() -> const std::vector<std::filesystem::path>& { return projectTextures; },
                 [this]() { return selectedTexture; },
                 [this](const std::filesystem::path& asset) { opened = asset; },
                 [this](const TextureThumbnailSource& image, const std::filesystem::path& asset) {
                     if (image.embedded) { openedEmbedded = asset; }
                 }}, assetSelection, nullptr, levels, findPrimitive, owner);
            if (panelText)
            {
                *panelText = ImGui::GetCurrentContext()->LogBuffer.c_str();
                ImGui::LogFinish();
            }
            if (ImGui::Begin("Viewport"))
            { viewportTools.DrawToolbar(editorCamera, panels, registry, {}, grid, documentState.shortcuts.Get(EditorShortcut::GameView)); }
            ImGui::End();
            ImGui::Begin("Content Browser");
            if (showSearch) { ImGui::InputText("##ShortcutSearch", searchText.data(), searchText.size()); }
            if (assetSelection.listVoiceLibraries)
            {
                ImGui::Button("Actor.voices");
                DrawAssetDragSource(AudioAssetPayloadType, "Actor.voices", "Actor.voices");
                ImGui::SameLine();
                ImGui::Button("Line.wav");
                DrawAssetDragSource(AudioAssetPayloadType, "Line.wav", "Line.wav");
            }
            ImGui::Button("Unregistered model");
            DrawAssetDragSource(MeshAssetPayloadType, "Characters/New.glb", "Unregistered model");
            ImGui::Button("Toon.hlsl");
            DrawAssetDragSource(ShaderAssetPayloadType, "Shaders/Surfaces/Toon.hlsl", "Toon.hlsl");
            ImGui::SameLine();
            ImGui::Button("Glass.mat");
            DrawAssetDragSource(MaterialAssetPayloadType, "Materials/Glass.mat", "Glass.mat");
            ImGui::Button("Mask.png");
            DrawAssetDragSource(TextureAssetPayloadType, "Textures/Mask.png", "Mask.png");
            ImGui::Button("Rig.buffer");
            DrawAssetDragSource(BufferAssetPayloadType, "Data/Rig.buffer", "Rig.buffer");
            ImGui::End();
            if (actions.tool == WorkspaceTool::OutputLog) { outputLog.Open(); }
            outputLog.Draw(documentState.panels.outputLogOpen);
            ImGui::Render();
        }

        ImVec2 ControlCenter(ImGuiWindow* window, const char* label, SceneEntity entity = NullSceneEntity, ImGuiID group = 0,
                   const char* table = nullptr, ImGuiNavLayer layer = ImGuiNavLayer_Main)
        {
            Check(window != nullptr, "Panel window is missing");
            ImGuiID scope = group ? group : window->ID;
            if (entity != NullSceneEntity)
            {
                const int value = static_cast<int>(entity);
                scope = ImHashData(&value, sizeof(value), scope);
            }
            if (table) { scope = ImHashStr(table, 0, scope); }
            const ImGuiID id = ImHashStr(label, 0, scope);
            // Tables recalculate widths and scroll limits on the frames after a component or selection changes.
            Frame();
            Frame();
            Frame(window, id, layer);
            if (!ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != id)
            { Check(false, std::string("Cannot locate control: ") + label); }
            ImRect rect = ImGui::WindowRectRelToAbs(window, window->NavRectRel[layer]);
            if (layer == ImGuiNavLayer_Main && !window->InnerClipRect.Contains(rect.GetCenter()))
            {
                ImGui::ScrollToRect(window, rect, ImGuiScrollFlags_KeepVisibleEdgeY);
                Frame(window, id, layer);
                rect = ImGui::WindowRectRelToAbs(window, window->NavRectRel[layer]);
            }
            return rect.GetCenter();
        }

        void Click(ImGuiWindow* window, const char* label, SceneEntity entity = NullSceneEntity, ImGuiID group = 0,
                   const char* table = nullptr, ImGuiNavLayer layer = ImGuiNavLayer_Main)
        {
            const ImVec2 center = ControlCenter(window, label, entity, group, table, layer);
            ImGuiIO& io = ImGui::GetIO();
            io.AddMousePosEvent(center.x, center.y);
            Frame();
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
            Frame();
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
            Frame();
        }

        void DragAsset(const char* asset, ImGuiWindow* inspector, const char* label, SceneEntity entity, const char* table = nullptr,
                       ImGuiID group = 0)
        {
            const ImVec2 target = ControlCenter(inspector, label, entity, group, table);
            const ImVec2 source = ControlCenter(ImGui::FindWindowByName("Content Browser"), asset);
            ImGuiIO& io = ImGui::GetIO();
            io.AddMousePosEvent(source.x, source.y);
            Frame();
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
            Frame();
            io.AddMousePosEvent(source.x + io.MouseDragThreshold + 1.0f, source.y);
            Frame();
            io.AddMousePosEvent(target.x, target.y);
            Frame();
            Frame();
            io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
            Frame();
        }

        void DoubleClick(ImVec2 position)
        {
            ImGuiIO& io = ImGui::GetIO();
            const float step = io.DeltaTime;
            io.DeltaTime = io.MouseDoubleClickTime + step;
            io.AddMousePosEvent(position.x, position.y);
            Frame();
            io.DeltaTime = step;
            for (int click = 0; click < 2; ++click)
            {
                io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
                Frame();
                io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
                Frame();
            }
        }

        std::string ReadHoveredProperties(ImVec2 position)
        {
            ImGuiIO& io = ImGui::GetIO();
            io.AddMousePosEvent(position.x, position.y);
            Frame();
            const ImGuiStyle& style = ImGui::GetStyle();
            const float deltaTime = io.DeltaTime;
            io.DeltaTime += style.HoverStationaryDelay + style.HoverDelayNormal;
            Frame();
            Frame();
            std::string text;
            Frame(nullptr, 0, ImGuiNavLayer_Main, &text);
            io.DeltaTime = deltaTime;
            return text;
        }

        void ClickMenu(const char* menu, const char* item)
        {
            ImGuiWindow* bar = ImGui::FindWindowByName("##MainMenuBar");
            Check(bar != nullptr, "Main menu bar is missing");
            Click(bar, menu, NullSceneEntity, bar->GetID("##MenuBar"), nullptr, ImGuiNavLayer_Menu);
            Click(OpenPopup(), item);
        }

        void ReplaceText(const char* text)
        {
            ImGuiIO& io = ImGui::GetIO();
            io.AddKeyEvent(ImGuiMod_Ctrl, true);
            io.AddKeyEvent(ImGuiKey_A, true);
            Frame();
            io.AddKeyEvent(ImGuiKey_A, false);
            io.AddKeyEvent(ImGuiMod_Ctrl, false);
            if (*text) { io.AddInputCharactersUTF8(text); }
            else { io.AddKeyEvent(ImGuiKey_Backspace, true); }
            Frame();
            if (!*text) { io.AddKeyEvent(ImGuiKey_Backspace, false); }
            io.AddKeyEvent(ImGuiKey_Enter, true);
            Frame();
            io.AddKeyEvent(ImGuiKey_Enter, false);
            Frame();
        }

        ImGuiWindow* OpenPopup() const
        {
            const ImVector<ImGuiPopupData>& popups = ImGui::GetCurrentContext()->OpenPopupStack;
            Check(!popups.empty() && popups.back().Window, "Expected an open component or camera menu");
            return popups.back().Window;
        }

        bool DrewImage(ImTextureID texture) const
        {
            for (const ImDrawList* list : ImGui::GetDrawData()->CmdLists)
            {
                for (const ImDrawCmd& command : list->CmdBuffer)
                {
                    if (command.ElemCount && command.TexRef.GetTexID() == texture) { return true; }
                }
            }
            return false;
        }

        EntityRegistry standalone;
        EntityRegistry& registry;
        World* owner;
        LevelEditor levels;
        bool edited = false;
        ScenePanels panels;
        InspectorAssetSelection assetSelection;
        PrimitiveLookup findPrimitive;
        ViewportTools viewportTools;
        EditorCamera editorCamera;
        bool grid = true;
        bool supplyOffsets = true;
        std::filesystem::path revealed;
        std::filesystem::path opened, openedEmbedded, selectedTexture;
        const std::vector<std::filesystem::path> projectTextures{"Textures/Mask.png", "Textures/Ramps/Shared.png", "Textures/Spheres/Shared.png"};
        WorkspaceActions actions;
        bool hasSavedScene = false;
        WorkspaceDocumentState documentState;
        bool showSearch = false;
        std::array<char, 32> searchText{};
        OutputLog outputLog;
    };

    struct BrowserImages final : EditorImages
    {
        ImTextureRef GetSceneImage(const RenderTarget&) const override { return {}; }
        ImTextureRef CreateImage(const unsigned char*, int, int) override { return {}; }
        ImTextureRef CreateTextureThumbnail(const TextureSource&) override { return {}; }
        ImTextureRef CreateMeshThumbnail(const MeshThumbnailGeometry&, std::uint32_t) override { return {}; }
        void ReleaseImage(ImTextureRef) override {}
    };
}

void CheckViewportTools();
void CheckAnimationPanel(const std::filesystem::path& scene, const std::filesystem::path& shaders);
void CheckEditorHistory();
bool CheckNativeEditorWindows(std::string projectFile);
bool CaptureEditorPanel(std::string projectFile, std::string output, std::wstring_view mode);
void CheckRecoveryDialog(const std::filesystem::path& output, const std::filesystem::path& sourceProject);

static void CheckMotionResponseHistory(SceneEntity first, SceneEntity second)
{
    MotionResponseHistory history;
    SecondaryMotionDebug info;
    info.blend = 1.f;
    info.steps = 35;
    // Deliberately shuffle the points and omit the left thigh. An authored track can
    // suppress a spring without changing the anatomical side of the remaining ones.
    info.points = {
        {{0.f, .2f, 0.f}, {0.f, .194f, 0.f}, .01f, false, true, 1},
        {{0.f, 1.f, 0.f}, {0.f, 1.004f, 0.f}, .01f, false, false, 1},
        {{0.f, 1.f, 0.f}, {0.f, .997f, 0.f}, .01f, false, false, -1},
        {{0.f, .2f, 0.f}, {0.f, .8f, 0.f}, .01f, false, true, 0}
    };
    history.Update(first, &info);
    history.Update(first, &info);
    Check(history.channels == 11 && history.samples.size() == 1, "Duplicated paused sample or mislabelled a missing side");
    const auto heights = history.samples.back().verticalMm;
    Check(std::abs(heights[0] + 3.f) < .001f && std::abs(heights[1] - 4.f) < .001f &&
          std::abs(heights[3] + 6.f) < .001f, "Spring graph lost signed world height or mixed body groups");
    for (int i = 0; i < 150; ++i) { info.steps += 2; history.Update(first, &info); }
    Check(history.samples.size() == 121 && history.samples.back().step - history.samples.front().step == 240,
          "Spring graph time range depends on render rate");
    info.steps += 2;
    history.Update(second, &info);
    Check(history.samples.size() == 1, "Switching character kept an old response trace");
    info.steps = 2;
    history.Update(second, &info);
    Check(history.samples.size() == 1 && history.samples.back().step == 2, "Reset kept a stale response trace");
    history.Update(second, nullptr);
    Check(history.samples.empty() && !history.channels, "Debug overlay off kept old samples");
}

static void CheckContentPanelLayout()
{
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    WorkspacePanels panels;
    panels.RegisterLayoutSettings();
    Check(!panels.contentDocked && !panels.drawerOpen, "Fresh workspaces should leave the viewport available");
    ImGui::LoadIniSettingsFromMemory("[Window][Content Browser]\nPos=0,280\nSize=600,200\n\n");
    Check(panels.contentDocked && panels.outputLogOpen, "Older layouts should retain their docked panels");
    panels.SetContentDocked(false);
    panels.outputLogOpen = false;
    Check(panels.drawerOpen && panels.focusContent, "Returning a browser to its drawer should keep it accessible");
    const std::string drawerLayout = ImGui::SaveIniSettingsToMemory();
    ImGui::LoadIniSettingsFromMemory(drawerLayout.c_str());
    Check(!panels.drawerOpen && !panels.contentDocked && !panels.outputLogOpen, "Temporary drawers should reopen closed");
    panels.ShowContent();
    panels.ShowOutputLog();
    Check(panels.drawerAsTab && panels.drawerOpen && panels.outputLogOpen && !panels.contentDocked,
          "Opening the log over a temporary drawer must put content in a tab");
    panels.CloseContent();
    panels.ShowContent();
    Check(panels.drawerAsTab && panels.focusContent, "Opening content over the log must focus the content tab");
    panels.CloseContent();
    Check(panels.outputLogOpen && !panels.drawerOpen && !panels.drawerAsTab, "Closing content also closed the log or left an orphan tab");
    panels.outputLogOpen = false;
    panels.SetContentDocked(true);
    const std::string pinnedLayout = ImGui::SaveIniSettingsToMemory();
    ImGui::LoadIniSettingsFromMemory(pinnedLayout.c_str());
    Check(panels.contentDocked && !panels.drawerOpen && !panels.outputLogOpen, "Docked content should survive reopening a project");
    ImGui::DestroyContext();
}

static void CheckAssetBrowserActivation()
{
    namespace fs = std::filesystem;
    BrowserImages images;
    const fs::path content = fs::canonical(fs::temp_directory_path()) / ("MikuMapTests-" + std::to_string(std::random_device{}()));
    const fs::path key = L"Maps/测试 场景.map";
    const fs::path map = content / key;
    const fs::path shader = "Shaders/Generated/Bangs.hlsl";
    Check(fs::create_directory(content) && fs::create_directory(map.parent_path()) &&
          fs::create_directories((content / shader).parent_path()), "Create the asset browser fixture");
    const std::string original = "// @domain Surface\nfloat4 PSMain(VertexOutput input) : SV_Target0 { return 1; }\n";
    std::ofstream(content / shader, std::ios::binary) << original;
    EntityRegistry entities;
    entities.CreateEntity("Destination");
    std::string error;
    Check(SaveMap(map, entities, &error), error);

    PanelInput ui;
    Renderer renderer;
    RuntimeAssetDatabase database;
    World world("Map browser");
    EditorSceneDocument document(world, database, content);
    EditorSession session;
    AssetBrowser browser(content, images, renderer, document, session, nullptr);
    Check(browser.BrowseDirectory(key.parent_path()), "Browse to the map folder");
    const auto draw = [&]() {
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({0.f, 0.f});
        ImGui::SetNextWindowSize({1000.f, 600.f});
        browser.Draw(ui.documentState.panels);
        ImGui::Render();
    };
    draw();
    draw();
    ImGuiWindow* assets = nullptr;
    for (ImGuiWindow* window : ImGui::GetCurrentContext()->Windows)
    {
        if (window->Active && std::string_view(window->Name).find("##Assets") != std::string_view::npos) { assets = window; }
    }
    Check(assets != nullptr, "Find the visible Content Browser asset pane");
    ImGuiIO& io = ImGui::GetIO();
    io.AddMousePosEvent(assets->InnerRect.Min.x + 30.f, assets->InnerRect.Min.y + 30.f);
    draw();
    const auto click = [&]() {
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        draw();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        draw();
    };
    click();
    Check(browser.GetSelectedAsset(AssetFileKind::Map) == key && browser.ConsumeSceneToOpen().empty(),
          "A single click should only select the map");
    click();
    const fs::path request = browser.ConsumeSceneToOpen();
    Check(request == map && browser.ConsumeSceneToOpen().empty() && !ImGui::FindWindowByName("Asset Viewer"),
          "Double-click should request the selected map exactly once without opening the viewer");
    Check(document.GetPath().empty(), "The browser bypassed the unsaved-scene decision");
    AssetLoadProgress progress;
    Check(progress.Snapshot().Fraction() == 0.0, "A new map load already reports completed work");
    Check(document.OpenWorld(request, &progress), document.GetLastError());
    const auto loaded = progress.Snapshot();
    Check(loaded.Fraction() == 1.0 && loaded.stage == AssetLoadStage::Complete && loaded.totalEntities == 1 &&
          loaded.completedEntities == 1 && !loaded.totalModels, "Map load did not publish actual preparation counts");
    Check(document.GetPath() == map && world.GetEntityRegistry().GetEntities().size() == 1,
          "The queued scene path did not load the map into the active world");
    for (ImGuiKey enter : {ImGuiKey_Enter, ImGuiKey_KeypadEnter})
    {
        io.AddKeyEvent(enter, true);
        draw();
        Check(browser.ConsumeSceneToOpen() == map, "Enter on the selected map did not request a scene change");
        io.AddKeyEvent(enter, false);
        draw();
        Check(browser.ConsumeSceneToOpen().empty(), "Releasing Enter requested another scene change");
    }
    Check(browser.Select(key), "Open a map explicitly in the Asset Viewer");
    draw();
    Check(ImGui::FindWindowByName("Asset Viewer") && browser.ConsumeSceneToOpen().empty(),
          "An explicit map preview should leave the current scene alone");
    const fs::path broken = content / "Broken.map";
    std::ofstream(broken) << "{";
    AssetLoadProgress failed;
    Check(browser.OpenAsset("Broken.map") && !document.OpenWorld(browser.ConsumeSceneToOpen(), &failed) &&
          failed.Snapshot().Fraction() < 1.0 &&
          !document.GetLastError().empty() && document.GetPath() == map && world.GetEntityRegistry().GetEntities().size() == 1,
          "A malformed map replaced the open document or did not report an error");
    AssetLoadProgress cancelled;
    cancelled.Cancel();
    Check(!document.OpenWorld(request, &cancelled) && cancelled.Snapshot().Fraction() == 0.0 &&
          document.GetPath() == map && world.GetEntityRegistry().GetEntities().size() == 1,
          "Cancelling a map load changed the open document");
    AssetLoadProgress steps;
    steps.BeginPreparation(1, 1);
    Check(steps.Snapshot().Fraction() == .25, "The parse step was not counted");
    steps.ModelPrepared();
    Check(steps.Snapshot().Fraction() == .5, "The model step was not counted");
    steps.EntityPrepared();
    Check(steps.Snapshot().Fraction() == .75, "The bar reached completion before committing the world");
    ImGuiWindow* viewer = ImGui::FindWindowByName("Asset Viewer");
    io.DisplaySize = {1600.f, 720.f};
    ImGui::SetWindowPos(viewer, {1010.f, 0.f});
    browser.Reveal(shader);
    draw();
    Check(browser.GetSelectedAsset(AssetFileKind::Shader) == shader &&
          browser.GetAssets(AssetFileKind::Shader) == std::vector<fs::path>{shader},
          "A surface shader in a Generated folder could not be located or selected");
    // The only tile in the new folder occupies the same position as the earlier map.
    const float step = io.DeltaTime;
    io.DeltaTime = io.MouseDoubleClickTime + step;
    io.AddMousePosEvent(assets->InnerRect.Min.x + 30.f, assets->InnerRect.Min.y + 30.f);
    draw();
    io.DeltaTime = step;
    click();
    const auto diskText = [&]() {
        std::ifstream input(content / shader, std::ios::binary);
        std::string text;
        std::getline(input, text, '\0');
        return text;
    };
    const auto focusSource = [&](const std::string& expected, ImGuiWindow* expanded = nullptr) {
        draw();
        ImGuiWindow* editor = nullptr;
        for (ImGuiWindow* child : (expanded ? expanded : viewer)->DC.ChildWindows)
        {
            if (child->Active && std::string_view(child->Name).find("##ShaderSource") != std::string_view::npos) { editor = child; }
        }
        Check(editor != nullptr, "The Asset Viewer did not open the HLSL source editor");
        const auto center = editor->InnerRect.GetCenter();
        io.AddMousePosEvent(center.x, center.y);
        draw();
        click();
        const auto* input = ImGui::GetInputTextState(editor->ChildId);
        Check(ImGui::GetActiveID() == editor->ChildId && input && input->TextA.Data && expected == input->TextA.Data,
              "The editable shader did not contain the expected source or draft");
    };
    const auto chord = [&](ImGuiKey letter) {
        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        io.AddKeyEvent(letter, true);
        draw();
        io.AddKeyEvent(letter, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        draw();
    };
    const auto replace = [&](const char* text) {
        chord(ImGuiKey_A);
        io.AddInputCharactersUTF8(text);
        draw();
    };
    focusSource(original);
    const char* invalid = "float Brightness = 1;";
    replace(invalid);
    Check(browser.ModifiedShader() == content / shader && browser.ModifiedShader(content / shader).empty(),
          "The pending shader was not visible to the exit dialog");
    Check(browser.Select(key), "Switch from an edited shader to a map preview");
    draw();
    Check(diskText() == original && browser.OpenAsset(shader), "Switching assets overwrote the shader or prevented reopening it");
    focusSource(invalid);
    chord(ImGuiKey_S);
    Check(diskText() == invalid && browser.ModifiedShader().empty() && document.GetLastError().find("PSMain") != std::string::npos,
          "Ctrl+S did not save the source and report the missing shader entry");
    Check(browser.Select(key), "Switch away from the failed shader");
    draw();
    Check(browser.OpenAsset(shader), "Reopen an invalid HLSL file for repair");
    focusSource(invalid);
    const char* repaired = "float4 PSMain(VertexOutput input) : SV_Target0 { return 0; }";
    replace(repaired);
    ImGui::ClearActiveID();
    ImGui::ActivateItemByID(viewer->GetID("Save & Compile"));
    draw();
    // This input fixture has no GPU. A repaired source reaches resource creation after parsing.
    Check(diskText() == repaired && document.GetLastError().find("render resources") != std::string::npos,
          "Save & Compile did not resubmit the corrected HLSL through the document");
    Check(browser.Select(key), "Leave the source editor to update the file externally");
    std::ofstream(content / shader, std::ios::binary) << "\xef\xbb\xbf// shader\r\n" << repaired;
    Check(browser.OpenAsset(shader), "Open a UTF-8 BOM and CRLF source");
    draw();
    ImGui::ActivateItemByID(viewer->GetID("Expand"));
    draw();
    draw();
    ImGuiWindow* expanded = ImGui::GetTopMostPopupModal();
    Check(expanded && expanded->Size.x > viewer->Size.x, "Expand did not open a wider HLSL editor");
    focusSource(std::string("// shader\n") + repaired, expanded);
    replace("// edited\nfloat Brightness = 2;");
    chord(ImGuiKey_S);
    Check(diskText() == "\xef\xbb\xbf// edited\r\nfloat Brightness = 2;" && browser.ModifiedShader().empty(),
          "The expanded editor did not save or preserve the original UTF-8 BOM and CRLF");
    ImGui::ClosePopupsOverWindow(viewer, true);
    draw();
    Check(fs::remove(broken) && fs::remove(map) && fs::remove(map.parent_path()) && fs::remove(content / shader) &&
          fs::remove((content / shader).parent_path()) && fs::remove(content / "Shaders") && fs::remove(content),
          "Clean up the asset browser fixture");
}

static void CheckViewportSelectionReveal()
{
    PanelInput ui;
    for (int i = 0; i < 40; ++i) { ui.registry.CreateEntity("Foreground"); }
    const auto parent = ui.registry.CreateEntity("Shore");
    const auto group = ui.registry.CreateEntity("Sky");
    const auto child = ui.registry.CreateEntity("Clouds");
    ui.registry.Add<StaticMeshComponent>(child).asset = "Props/Studio.glb";
    Check(ui.registry.SetParent(group, parent) && ui.registry.SetParent(child, group), "Cannot build viewport selection fixture");
    ui.Frame();
    ui.Frame();
    auto* outliner = ImGui::FindWindowByName("Outliner");
    auto* tree = outliner->DC.ChildWindows.front();
    auto* details = ImGui::FindWindowByName("Details");
    const auto root = tree->GetID("Scene root");
    const auto scope = [](ImGuiID base, SceneEntity entity) {
        const int value = static_cast<int>(entity);
        return ImHashData(&value, sizeof(value), base);
    };
    const auto parentRow = ImHashStr("##Entity", 0, scope(root, parent));
    const auto groupRow = ImHashStr("##Entity", 0, scope(scope(root, parent), group));
    for (const auto row : {root, parentRow, groupRow}) { tree->StateStorage.SetInt(row, 0); }
    ImGui::DockBuilderDockWindow(OutputLog::Title, details->DockId);
    ui.Frame();
    ImGui::SetWindowFocus(OutputLog::Title);
    ui.Frame();
    ui.Frame();
    Check(!details->DockTabIsVisible && tree->ScrollMax.y == 0.f, "Expected a hidden inspector and a folded level");
    ui.panels.SelectFromViewport(child);
    ui.Frame();
    ui.Frame();
    ui.Frame();
    Check(ui.panels.GetSelectedEntity() == child && details->DockTabIsVisible &&
          tree->StateStorage.GetInt(root) && tree->StateStorage.GetInt(parentRow) && tree->StateStorage.GetInt(groupRow) &&
          tree->Scroll.y > 0.f && tree->Scroll.y + 1.f >= tree->ScrollMax.y,
          "Picking an off-screen mesh failed to reveal its level, parents, row and Details");

    tree->StateStorage.SetInt(parentRow, 0);
    ImGui::SetScrollY(tree, 0.f);
    ImGui::SetWindowFocus(OutputLog::Title);
    ui.Frame();
    ui.Frame();
    ui.panels.SelectFromViewport(child);
    ui.Frame();
    ui.Frame();
    Check(!tree->StateStorage.GetInt(parentRow) && tree->Scroll.y == 0.f && !details->DockTabIsVisible,
          "An unchanged selection overrode a manual collapse, scroll or tab change");

    ui.Click(outliner, "##EntityFilter");
    ui.ReplaceText("Clouds");
    ui.panels.SelectFromViewport(parent);
    ui.Frame();
    ui.Frame();
    Check(ui.panels.GetSelectedEntity() == parent && tree->ScrollMax.y == 0.f && !tree->StateStorage.GetInt(parentRow),
          "Viewport selection cleared the search or changed the unfiltered tree");
}

static void CheckOutlinerIconColumns()
{
    PanelInput ui;
    const auto parent = ui.registry.CreateEntity("Parent");
    const auto child = ui.registry.CreateEntity("Child");
    const auto sibling = ui.registry.CreateEntity("Sibling");
    for (const auto entity : {parent, child, sibling})
    { ui.registry.Add<StaticMeshComponent>(entity).asset = "Props/Studio.glb"; }
    Check(ui.registry.SetParent(child, parent), "Cannot attach Outliner fixture");
    ui.Frame();
    ui.Frame();
    auto* tree = ImGui::FindWindowByName("Outliner")->DC.ChildWindows.front();
    const ImGuiID root = tree->GetID("Scene root");
    const int parentId = static_cast<int>(parent);
    const ImGuiID parentScope = ImHashData(&parentId, sizeof(parentId), root);
    ui.ControlCenter(tree, "##Entity", parent, root);
    const auto row = ImGui::WindowRectRelToAbs(tree, tree->NavRectRel[ImGuiNavLayer_Main]);
    const float iconX = row.Min.x + ImGui::GetTreeNodeToLabelSpacing() + ImGui::GetFontSize() * .5f;
    const auto clickIcon = [&](SceneEntity entity, ImGuiID scope, float x) {
        const auto center = ui.ControlCenter(tree, "##Entity", entity, scope);
        ui.revealed.clear();
        ImGuiIO& io = ImGui::GetIO();
        io.AddMousePosEvent(x, center.y);
        ui.Frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
        ui.Frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
        ui.Frame();
        Check(ui.revealed == "Props/Studio.glb" && ui.panels.GetSelectedEntity() == entity,
              "The Outliner model icon must select and reveal the mesh at the expected tree depth");
    };
    clickIcon(parent, root, iconX);
    clickIcon(child, parentScope, iconX + ImGui::GetStyle().IndentSpacing);
    clickIcon(sibling, root, iconX);
    ui.Click(tree, "##RowVisibility", parent, root);
    Check(!ui.registry.IsVisible(child) && ui.registry.TryGet<VisibilityComponent>(child)->visible &&
          ui.registry.IsVisible(sibling), "Hiding a parent modified its child's local visibility or hid a sibling");
    ui.Click(tree, "##RowVisibility", parent, root);
    Check(ui.registry.IsVisible(child), "Showing a parent did not restore its children");
}

static void CheckSceneIcons()
{
    using EditorIcons::Icon;
    for (const float size : {14.f, 21.f, 28.f})
    {
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.DisplaySize = {320.f, 200.f};
        io.Fonts->AddFontDefault();
        EditorIcons::LoadSceneFont(*io.Fonts, size);
        unsigned char* pixels = nullptr;
        int width = 0, height = 0;
        io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);
        ImGui::NewFrame();
        auto& draw = *ImGui::GetForegroundDrawList();
        std::vector<ImVec2> origins;
        for (auto icon : {Icon::Entity, Icon::Transform, Icon::Mesh, Icon::SkeletalMesh, Icon::Camera,
                          Icon::PointLight, Icon::SpotLight, Icon::DirectionalLight, Icon::PostProcessVolume})
        {
            const int start = draw.VtxBuffer.Size;
            EditorIcons::Draw(draw, icon, {80.f, 80.f}, size, IM_COL32_WHITE);
            Check(draw.VtxBuffer.Size == start + 4, "Missing scene icon");
            const auto& first = draw.VtxBuffer[start];
            const auto& last = draw.VtxBuffer[start + 2];
            Check(std::abs((first.pos.x + last.pos.x) * .5f - 80.f) <= 2.f &&
                  std::abs((first.pos.y + last.pos.y) * .5f - 80.f) <= 2.f, "Off-center scene icon");
            for (const auto& uv : origins)
            { Check(uv.x != first.uv.x || uv.y != first.uv.y, "Scene icons share a glyph"); }
            origins.push_back(first.uv);
        }
        ImGui::EndFrame();
        ImGui::DestroyContext();
    }
}

static void CheckHierarchyEdits()
{
    EntityRegistry registry;
    ScenePanels panels;
    // Import order need not be the same as hierarchy order.
    const auto spark = registry.CreateEntity("Spark");
    const auto group = registry.CreateEntity("Effects");
    const auto root = registry.CreateEntity("Rig");
    const auto hidden = registry.CreateEntity("Reserve");
    const auto other = registry.CreateEntity("Unrelated");
    Check(registry.SetParent(spark, group) && registry.SetParent(group, root) && registry.SetParent(hidden, root),
          "Cannot create a hierarchy");
    registry.Add<StaticMeshComponent>(spark).asset = "Props/Studio.glb";
    registry.Add<ParticleEmitterComponent>(spark).seed = 123;
    registry.TryGet<VisibilityComponent>(hidden)->visible = false;
    Check(ScenePanelWidgets::GetEntityType(registry, group).icon == EditorIcons::Icon::Entity &&
          ScenePanelWidgets::GetEntityType(registry, spark).icon == EditorIcons::Icon::ParticleEmitter &&
          ScenePanelWidgets::MatchesEntityFilter(registry, spark, "SPARK") &&
          ScenePanelWidgets::MatchesEntityFilter(registry, spark, "emitter") &&
          ScenePanelWidgets::MatchesEntityFilter(registry, spark, "static mesh") &&
          !ScenePanelWidgets::MatchesEntityFilter(registry, group, "emitter"),
          "The Outliner should prioritize the emitter icon but allow searches for every component");
    panels.SelectEntity(group);
    Check(panels.HideUnselected(registry) && registry.IsVisible(spark) && registry.IsVisible(root) &&
          !registry.IsVisible(hidden) && !registry.IsVisible(other),
          "Isolating a branch hid the parent path or failed to preserve visible descendants");
    panels.SetSelection({root, spark});
    Check(panels.GetSelectedHierarchy(registry) == std::vector<SceneEntity>{spark, group, root, hidden} &&
          panels.GetSelection().size() == 2, "Overlapping selections duplicated a child or changed the explicit selection");
    Check(panels.DuplicateSelection(registry) && registry.GetEntities().size() == 9 &&
          panels.GetSelection().size() == 1, "Duplicate did not copy the whole hierarchy exactly once");
    const auto copy = panels.GetSelectedEntity();
    const auto children = panels.GetSelectedHierarchy(registry);
    Check(children.size() == 4 && registry.GetParent(children[0]) == children[1] &&
          registry.GetParent(children[1]) == copy && registry.GetParent(children[3]) == copy &&
          registry.TryGet<NameComponent>(copy)->name == "Rig Copy" &&
          registry.TryGet<NameComponent>(children[0])->name == "Spark" &&
          registry.TryGet<ParticleEmitterComponent>(children[0]) &&
          registry.TryGet<ParticleEmitterComponent>(children[0])->seed == 123 &&
          !registry.IsVisible(children[3]), "Duplicate lost a component, local visibility, name or attachment");
    Check(panels.CutSelection(registry) && registry.GetEntities().size() == 5 && !registry.IsValid(copy) &&
          !registry.IsValid(children[0]) && registry.GetParent(spark) == group, "Cut left orphaned descendants");
    Check(panels.PasteSelection(registry) && panels.GetSelection().size() == 1 &&
          panels.GetSelectedHierarchy(registry).size() == 4 && registry.GetEntities().size() == 9,
          "Pasting a hierarchy did not remap internal links or select its root");
    Check(panels.DeleteSelection(registry) && registry.GetEntities().size() == 5 && registry.IsValid(root),
          "Deleting a pasted hierarchy affected the original");
}

static void CheckMeshSectionSelection()
{
    for (const bool skeletal : {false, true})
    {
        PanelInput ui;
        const auto other = ui.registry.CreateEntity("Other selected entity");
        const auto entity = ui.registry.CreateEntity("Section owner");
        const std::string asset = skeletal ? "Characters/Rig.glb" : "Props/Studio.glb";
        const int section = skeletal ? 1 : 2;
        if (skeletal) { ui.registry.Add<SkeletalMeshComponent>(entity).asset = asset; }
        else { ui.registry.Add<StaticMeshComponent>(entity).asset = asset; }

        // The source section's batch is the first draw after earlier draws have disappeared.
        PrimitiveSceneProxy proxy;
        auto& batch = proxy.meshBatches.emplace_back();
        batch.sectionIndex = static_cast<uint32>(section);
        batch.firstVertex = 27;
        batch.vertexCount = 9;
        ui.findPrimitive = [&](SceneEntity owner) { return owner == entity ? &proxy : nullptr; };
        size_t opened = 0;
        ui.assetSelection.openBatch = [&](const std::filesystem::path& path, const PrimitiveSceneProxy& source,
                                          size_t index, const std::string& name) {
            Check(path == asset && &source == &proxy && index == 0 &&
                  name == (skeletal ? "Hair strands" : "Lamp trim"), "The row opened the wrong isolated mesh section");
            ++opened;
        };
        ui.panels.SetSelection({other, entity});
        ui.Frame();
        ui.Frame();
        auto* inspector = ImGui::FindWindowByName("Details");
        Check(inspector != nullptr, "Details was not created for the mesh section test");
        const int entityId = static_cast<int>(entity);
        const ImGuiID owner = ImHashData(&entityId, sizeof(entityId), inspector->ID);
        const auto sectionScope = [&](int index) {
            return ImHashData(&index, sizeof(index), ImHashStr(asset.c_str(), 0, owner));
        };
        ui.Click(inspector, "Mesh", NullSceneEntity, ImHashStr("Details categories", 0, owner));
        if (skeletal) { ui.Click(inspector, "Mesh Sections", entity, 0, "Section headings"); }
        const ImGuiID row = sectionScope(section);
        const auto selected = [&]() { return ui.panels.GetOutlineSection(ui.registry); };
        const PrimitiveSectionSelection expected{entt::to_integral(entity), static_cast<uint32>(section)};
        ui.Click(inspector, "##MeshSection", NullSceneEntity, row, "Section properties");
        Check(selected() == expected && ui.panels.GetSelection() == std::vector<SceneEntity>{other, entity} &&
              opened == 0 && !ui.edited, "Single click must highlight the source section without editing or replacing selection");
        ui.Click(inspector, "View", NullSceneEntity, row, "Section properties");
        Check(opened == 1, "Single click did not expose the existing View button");
        ui.Click(inspector, "##MeshSection", NullSceneEntity, row, "Section properties");
        ui.DoubleClick(ui.ControlCenter(inspector, "##MeshSection", NullSceneEntity, row, "Section properties"));
        Check(opened == 2 && selected() == expected && !ui.edited, "Double click must open exactly one isolated View");
        ui.ControlCenter(inspector, "View", NullSceneEntity, row, "Section properties");

        ui.DoubleClick(ui.ControlCenter(inspector, "##MeshSection", NullSceneEntity, sectionScope(0), "Section properties"));
        Check(opened == 2 && selected() == PrimitiveSectionSelection{entt::to_integral(entity), 0},
              "A pending section opened another batch or retained another section's highlight");

        auto* mesh = ui.registry.GetMesh(entity);
        mesh->asset = "Props/Replaced.glb";
        Check(!selected(), "Replacing the model kept a stale section outline");
        ui.Frame();
        mesh->asset = asset;
        Check(!selected(), "Restoring a previous model resurrected its stale section");

        ui.Click(inspector, "##MeshSection", NullSceneEntity, row, "Section properties");
        Check(selected() == expected, "The original mesh did not accept a new section selection");
        ui.panels.SelectFromViewport(entity);
        Check(!selected(), "An explicit viewport selection did not restore entity-level outlining");
        ui.Click(inspector, "##MeshSection", NullSceneEntity, row, "Section properties");
        Check(selected() == expected, "The original mesh did not accept a new selection after a viewport click");
        ui.panels.SelectEntity(other);
        Check(!selected(), "Switching inspector owners kept the previous section");
        ui.panels.SelectEntity(entity);
        ui.Click(inspector, "##MeshSection", NullSceneEntity, row, "Section properties");
        ui.panels.ResetForScene(ui.registry);
        ui.panels.SelectEntity(entity);
        Check(!selected(), "Resetting the scene kept the old section when the entity ID was reused");
    }
}

static void CheckOutlineSelection()
{
    World world("Selection mask");
    auto& registry = world.GetEntityRegistry();
    ScenePanels panels;
    const auto sky = registry.CreateEntity("Sky dome");
    const auto stage = registry.CreateEntity("Shore and water");
    const auto group = registry.CreateEntity("Stage group");
    const auto hidden = registry.CreateEntity("Hidden panels");
    for (auto mesh : {sky, stage, hidden}) { registry.Add<StaticMeshComponent>(mesh); }
    Check(registry.SetParent(sky, stage) && registry.SetParent(stage, group) && registry.SetParent(hidden, group),
          "Cannot attach the outline fixture");
    registry.TryGet<VisibilityComponent>(hidden)->visible = false;
    panels.SelectEntity(stage);
    Check(panels.GetOutlineMeshes(world) == std::vector<SceneEntity>{stage} &&
          panels.GetSelectedHierarchy(registry) == std::vector<SceneEntity>{sky, stage},
          "The sky dome must not fill the stage outline mask or lose its hierarchy attachment");
    panels.SetSelection({stage, sky});
    Check(panels.GetOutlineMeshes(world) == std::vector<SceneEntity>{sky, stage},
          "Explicitly selected mesh attachments must remain selectable");
    panels.SetSelection({group, stage});
    Check(panels.GetOutlineMeshes(world) == std::vector<SceneEntity>{sky, stage},
          "Group outlines must include visible descendants exactly once");

    const auto body = registry.CreateEntity("Body");
    const auto eyes = registry.CreateEntity("Eye layers");
    registry.Add<SkeletalMeshComponent>(body).asset = "Character.glb";
    auto& overlay = registry.Add<SkeletalMeshComponent>(eyes);
    overlay.asset = "Character.glb";
    overlay.followParentPose = true;
    Check(registry.SetParent(eyes, body), "Cannot attach a pose follower");
    panels.SelectEntity(body);
    Check(panels.GetOutlineMeshes(world) == std::vector<SceneEntity>{body, eyes},
          "Pose followers must contribute to their leader's silhouette");
    panels.SelectEntity(eyes);
    Check(panels.GetOutlineMeshes(world) == std::vector<SceneEntity>{eyes},
          "Selecting an overlay must not outline its leader");
}

static void CheckAudioSourcePanel()
{
    namespace fs = std::filesystem;
    const auto root = fs::canonical(fs::temp_directory_path()) / ("MikuAudio-" + std::to_string(std::random_device{}()));
    Check(fs::create_directory(root), "Create audio UI fixture");
    // A broken clip exercises the real Play action and its diagnostic before a device is opened.
    std::ofstream(root / "Line.wav", std::ios::binary) << "RIFF";
    std::ofstream(root / "Actor.voices") << R"({"clips":[
        {"id":"cn-greet","name":"Greeting","locale":"Chinese","file":"Hello.wav"},
        {"id":"cn-bye","name":"Farewell","locale":"Chinese","file":"Bye.wav"},
        {"id":"jp-greet","name":"Greeting","locale":"Japanese","file":"Konnichiwa.wav"},
        {"id":"jp-bye","name":"Farewell","locale":"Japanese","file":"Line.wav"}]})";
    World world("Audio UI");
    PanelInput ui(&world);
    Renderer renderer;
    RuntimeAssetDatabase database;
    EditorSceneDocument document(world, database, root);
    EditorSession session;
    BrowserImages images;
    AssetBrowser browser(root, images, renderer, document, session, nullptr);
    ui.assetSelection.listVoiceLibraries = [&]() -> const auto& { return browser.GetAssets(AssetFileKind::AudioLibrary); };
    Check(ui.assetSelection.listVoiceLibraries() == std::vector<fs::path>{"Actor.voices"} &&
          browser.GetAssets(AssetFileKind::Wave) == std::vector<fs::path>{"Line.wav"}, "Browser misclassified audio files");
    const auto actor = ui.registry.CreateEntity("Character");
    ui.panels.SelectEntity(actor);
    ui.Frame();
    ui.Frame();
    auto* details = ImGui::FindWindowByName("Details");
    ui.Click(details, "Add component", actor);
    ui.Click(ui.OpenPopup(), "Audio Source");
    auto* audio = ui.registry.TryGet<AudioSourceComponent>(actor);
    Check(ui.edited && audio && audio->library.empty(), "Failed to add a blank Audio Source");
    const int id = static_cast<int>(actor);
    const auto scope = ImHashData(&id, sizeof(id), details->ID);
    ui.Click(details, "Audio", NullSceneEntity, ImHashStr("Details categories", 0, scope));
    const auto click = [&](const char* name) { ui.Click(details, name, actor, 0, "Audio properties"); };
    const auto panelText = [&]() {
        std::string text;
        ui.Frame(nullptr, 0, ImGuiNavLayer_Main, &text);
        return text;
    };
    click("##AudioAsset");
    ui.Click(ui.OpenPopup(), "Actor.voices");
    Check(ui.edited && audio->library == "Actor.voices" && audio->clip.empty(), "Library assignment failed");
    click("##Voice");
    auto* voices = ui.OpenPopup();
    ui.Click(voices, "##VoiceFilter");
    ui.ReplaceText("cn-bye");
    const auto filtered = panelText();
    Check(filtered.find("Farewell") != std::string::npos, "Clip search did not match the stable ID");
    const auto hidden = ImHashStr("Greeting", 0, voices->GetID("cn-greet"));
    ui.Frame(voices, hidden);
    Check(!ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != hidden,
          "Clip search still offered a nonmatching line");
    ui.Click(voices, "Farewell", NullSceneEntity, voices->GetID("cn-bye"));
    Check(ui.edited && audio->clip == "cn-bye", "Filtered voice selection failed");
    click("##Locale");
    ui.Click(ui.OpenPopup(), "Japanese");
    Check(ui.edited && audio->clip == "jp-bye", "Switching language lost the selected line");
    click("RevealClip");
    Check(ui.revealed == "Line.wav", "The reveal action did not target the selected WAV");
    click("Play");
    Check(!ui.edited && !world.GetAudioPlayback(actor).playing &&
          panelText().find("Malformed WAV file: Line.wav") != std::string::npos,
          "Preview did not report the selected clip's decode error");
    const auto properties = ImHashStr("Audio properties", 0, scope);
    ui.Click(details, "##Value", NullSceneEntity, ImHashStr("Loop", 0, properties));
    Check(ui.edited && audio->loop && !audio->autoplay, "Loop changed the wrong field");
    ui.DragAsset("Line.wav", details, "##AudioAsset", actor, "Audio properties");
    Check(audio->library == "Line.wav" && audio->clip.empty() &&
          panelText().find("Malformed WAV") == std::string::npos, "Direct WAV drop retained the old clip or error");
    Check(WriteAudioTestClip(root / "Line.wav"), "Cannot repair audio UI fixture");
    audio->volume = 0.f;
    ui.Click(details, "##PropertyFilter", actor);
    ui.ReplaceText("Playback");
    click("Play");
    if (world.GetAudioPlayback(actor).playing)
    {
        click("Pause");
        Check(world.GetAudioPlayback(actor).paused, "The preview did not pause");
        click("Resume");
        Check(world.GetAudioPlayback(actor).playing, "The preview did not resume");
        click("Stop");
        Check(!world.GetAudioPlayback(actor).playing && !world.GetAudioPlayback(actor).paused, "The preview did not stop");
    }
    else
    {
        Check(panelText().find("Opening the default audio device") != std::string::npos,
              "Valid WAV failed for a reason other than an unavailable device");
    }
    ui.Click(details, "##PropertyFilter", actor);
    ui.ReplaceText("");
    ui.DragAsset("Actor.voices", details, "##AudioAsset", actor, "Audio properties");
    Check(audio->library == "Actor.voices" && audio->clip.empty(), "Voice library drop failed");
    ui.Click(details, "##ComponentActions", actor, 0, "Audio Source");
    ui.Click(ui.OpenPopup(), "Remove component");
    Check(ui.edited && !ui.registry.TryGet<AudioSourceComponent>(actor), "Removing the audio source failed");
    Check(fs::remove(root / "Line.wav") && fs::remove(root / "Actor.voices") && fs::remove(root), "Clean up audio UI fixture");
}

static void CheckOutlinerLevels()
{
    namespace fs = std::filesystem;
    const auto content = fs::canonical(fs::temp_directory_path()) / ("MikuLevels-" + std::to_string(std::random_device{}()));
    Check(fs::create_directory(content), "Create level UI fixture");
    const std::vector<fs::path> maps{"Main.map", "Studio.map", "Broken.map"};
    EntityRegistry studio;
    studio.CreateEntity("Studio entity");
    Check(SaveMap(content / maps[0], EntityRegistry{}) && SaveMap(content / maps[1], studio), "Save level UI fixtures");
    std::ofstream(content / maps[2]) << "{";
    RuntimeAssetDatabase database;
    World world("Level UI");
    EditorSceneDocument document(world, database, content);
    Check(document.OpenWorld(content / maps[0]), document.GetLastError());
    PanelInput ui(&world);
    ui.levels = {&document, [&]() -> const std::vector<fs::path>& { return maps; }};
    ui.Frame();
    ui.Frame();
    auto* outliner = ImGui::FindWindowByName("Outliner");
    auto* tree = outliner->DC.ChildWindows.front();
    auto& registry = ui.registry;
    ImGuiIO& io = ImGui::GetIO();
    const auto levelMenu = [&](const char* level, const char* item) {
        const auto position = ui.ControlCenter(tree, level);
        io.AddMousePosEvent(position.x, position.y);
        ui.Frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Right, true);
        ui.Frame();
        io.AddMouseButtonEvent(ImGuiMouseButton_Right, false);
        ui.Frame();
        ui.Click(ui.OpenPopup(), item);
    };
    ui.Click(outliner, "##Levels");
    ui.Click(ui.OpenPopup(), "Broken.map");
    Check(!ui.edited && !document.GetLastError().empty() && registry.GetStreamingLevels().empty(),
          "A malformed sublevel changed the map or hid its load error");
    ui.Click(outliner, "Dismiss");
    ui.Click(outliner, "##Levels");
    ui.Click(ui.OpenPopup(), "Studio.map");
    Check(ui.edited && registry.GetStreamingLevels().size() == 1 && registry.GetEntities().size() == 1,
          "Adding a sublevel did not publish a scene edit");
    const auto id = registry.GetStreamingLevels().front().id;
    const auto entity = registry.GetEntities().front();
    ui.Click(tree, "##Entity", entity, tree->GetID("Studio.map"));
    Check(ui.panels.GetSelectedEntity() == entity, "Sublevel entity did not appear under the right root");
    io.AddKeyEvent(ImGuiKey_F, true);
    ui.Frame();
    Check(ui.actions.frame == FrameTarget::Selection, "F in the Outliner ignored a sublevel entity");
    io.AddKeyEvent(ImGuiKey_F, false);
    ui.Frame();
    levelMenu("Studio.map", "Make Current");
    Check(!ui.edited && registry.GetCurrentLevelId() == id, "Changing the current level should not dirty the document");
    levelMenu("Studio.map", "Hide Level");
    Check(ui.edited && !registry.IsVisible(entity) && registry.IsValid(entity) && registry.GetCurrentLevelId() == PersistentLevelId &&
          ui.panels.GetSelection().empty(), "Hiding a level left stale selection or current level state");
    levelMenu("Studio.map", "Show Level");
    Check(ui.edited && registry.IsVisible(entity), "Visible level did not restore its entities");
    levelMenu("Studio.map", "Always Loaded");
    Check(ui.edited && registry.FindStreamingLevel(id)->alwaysLoaded, "Always Loaded did not reach the document");
    levelMenu("Studio.map", "Dynamic");
    Check(ui.edited && !registry.FindStreamingLevel(id)->alwaysLoaded, "Dynamic did not reach the document");
    levelMenu("Studio.map", "Unload Level");
    Check(ui.edited && !registry.IsValid(entity) && !registry.FindStreamingLevel(id)->loaded, "Unload failed to release the entity");
    levelMenu("Studio.map", "Load Level");
    Check(ui.edited && registry.GetEntities().size() == 1, "Load did not restore a previously unloaded level");
    ui.DoubleClick(ui.ControlCenter(tree, "Studio.map"));
    Check(registry.GetCurrentLevelId() == id, "Double-click did not set the current level");
    const auto added = registry.CreateEntity("New entity");
    const auto child = registry.CreateEntity("Child");
    Check(registry.GetLevelId(added) == id && registry.SetParent(child, added), "Cannot build a tree in the current level");
    ui.panels.SelectEntity(added);
    levelMenu("Scene root", "Move Selected Entities to Level");
    Check(ui.edited && registry.GetLevelId(added) == PersistentLevelId &&
          registry.GetLevelId(child) == PersistentLevelId && registry.GetParent(child) == added,
          "Move Selected Entities did not move the whole branch");
    ui.panels.UpdateLevelStreamingPreview(world, glm::vec3(2.f));
    levelMenu("Studio.map", "Streaming Volumes");
    ui.Click(ui.OpenPopup(), "Add Volume");
    Check(ui.edited && registry.FindStreamingLevel(id)->volumes.size() == 1 &&
          registry.FindStreamingLevel(id)->volumes.front().center == glm::vec3(2.f),
          "Adding a streaming volume did not use the viewport position");
    for (int i = 0; i < 2 && !ImGui::GetCurrentContext()->OpenPopupStack.empty(); ++i)
    {
        io.AddKeyEvent(ImGuiKey_Escape, true);
        ui.Frame();
        io.AddKeyEvent(ImGuiKey_Escape, false);
        ui.Frame();
    }
    ui.Click(outliner, "##Levels");
    ui.Click(ui.OpenPopup(), "Preview Streaming");
    ui.panels.UpdateLevelStreamingPreview(world, glm::vec3(20.f));
    Check(!ui.edited && !registry.IsLevelVisible(id) && registry.FindStreamingLevel(id)->visible,
          "Streaming preview changed the authored visibility or failed to use the view position");
    ui.Click(outliner, "##Levels");
    ui.Click(ui.OpenPopup(), "Preview Streaming");
    ui.panels.UpdateLevelStreamingPreview(world, glm::vec3(20.f));
    Check(!ui.edited && registry.IsLevelVisible(id), "Leaving preview did not restore level visibility");
    levelMenu("Studio.map", "Remove Level");
    Check(ui.edited && registry.GetStreamingLevels().empty() && registry.IsValid(added) && fs::is_regular_file(content / maps[1]),
          "Removing a level changed entities in other levels or deleted the source map");
    for (const auto& key : maps) { Check(fs::remove(content / key), "Remove level UI fixture"); }
    Check(fs::remove(content), "Remove level UI directory");
}

int wmain(int argc, wchar_t** argv)
{
    const std::wstring_view mode = argc > 1 ? argv[1] : L"";
    if (argc == 2 && mode == L"--mesh-section-selection")
    {
        CheckMeshSectionSelection();
        return EXIT_SUCCESS;
    }
    if (argc == 4 && (mode == L"--capture-details" || mode == L"--capture-skeletal-details" || mode == L"--capture-mesh-groups" ||
                      mode == L"--capture-section" || mode == L"--capture-custom-section" ||
                      mode == L"--capture-animation-sections" || mode == L"--capture-cloth-paint" || mode == L"--capture-textures" ||
                      mode == L"--capture-physics-paint" || mode == L"--capture-hair-paint" ||
                      mode == L"--capture-chain-paint" || mode == L"--capture-waist-paint" ||
                      mode == L"--capture-selection" || mode == L"--capture-static-selection" || mode == L"--capture-stage-selection" ||
                      mode == L"--capture-camera" || mode == L"--map-switch" || mode == L"--map-switch-preview"))
    {
        Check(CaptureEditorPanel(std::filesystem::path(argv[2]).u8string(), std::filesystem::path(argv[3]).u8string(), mode),
              "Editor panel capture failed");
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::wstring_view(argv[1]) == L"--animation-panel")
    {
        CheckAnimationPanel(argv[2], argv[3]);
        return EXIT_SUCCESS;
    }
    if (argc == 3 && std::wstring_view(argv[1]) == L"--native-viewports")
    {
        Check(CheckNativeEditorWindows(std::filesystem::path(argv[2]).u8string()), "Native editor viewport round trip failed");
        return EXIT_SUCCESS;
    }
    if (argc == 4 && std::wstring_view(argv[1]) == L"--recovery-dialog")
    {
        CheckRecoveryDialog(argv[2], argv[3]);
        return EXIT_SUCCESS;
    }
    Check(argc == 1, "Usage: EditorScenePanelsTests [--capture-details <project.project> <output.png> | --capture-skeletal-details <project.project> <output.png> | --capture-mesh-groups <project.project> <output.png> | --capture-section <project.project> <output.png> | --capture-custom-section <project.project> <output.png> | --capture-animation-sections <project.project> <output.png> | --capture-cloth-paint <project.project> <output.png> | --capture-physics-paint <project.project> <output.png> | --capture-hair-paint <project.project> <output.png> | --capture-chain-paint <project.project> <output.png> | --capture-waist-paint <project.project> <output.png> | --capture-textures <project.project> <output.png> | --capture-selection <project.project> <output.png> | --capture-static-selection <project.project> <output.png> | --capture-stage-selection <project.project> <output.png> | --capture-camera <project.project> <output.png> | --map-switch <project.project> <output.png> | --map-switch-preview <project.project> <output.png> | --native-viewports <project.project> | --recovery-dialog <new-evidence-dir> <reference.project> | --animation-panel <animated.map> <shader-dir>]");
    CheckContentPanelLayout();
    CheckAssetBrowserActivation();
    CheckAudioSourcePanel();
    CheckOutlinerLevels();
    CheckOutlinerIconColumns();
    CheckViewportSelectionReveal();
    CheckSceneIcons();
    CheckHierarchyEdits();
    CheckOutlineSelection();
    CheckMeshSectionSelection();
    CheckViewportTools();
    CheckEditorHistory();
    PanelInput ui;
    const SceneEntity original = ui.registry.CreateEntity("Original entity");
    ui.Frame();
    ui.Frame();
    ImGuiWindow* hierarchy = ImGui::FindWindowByName("Outliner");
    ImGuiWindow* inspector = ImGui::FindWindowByName("Details");
    ImGuiWindow* toolbar = ImGui::FindWindowByName("##LevelToolbar");
    Check(hierarchy && inspector && !hierarchy->DC.ChildWindows.empty(), "Scene panels did not open");
    ImGuiWindow* entityList = hierarchy->DC.ChildWindows.front();
    const ImGuiID sceneRoot = entityList->GetID("Scene root");
    ImGuiWindow* viewport = ImGui::FindWindowByName("Viewport");
    ImGuiWindow* content = ImGui::FindWindowByName("Content Browser");
    Check(viewport->Pos.x == content->Pos.x && viewport->Size.x == content->Size.x &&
          viewport->Pos.y < content->Pos.y && viewport->Size.y > content->Size.y &&
          hierarchy->Pos.x > viewport->Pos.x && hierarchy->Pos.x == inspector->Pos.x &&
          hierarchy->Pos.y < inspector->Pos.y && hierarchy->Size.y < inspector->Size.y,
          "Default editor dock layout is incorrect");
    ImGuiWindow* log = ImGui::FindWindowByName(OutputLog::Title);
    Check(log && log->DockId == content->DockId && content->DockTabIsVisible,
          "The Output Log should share the Content Browser dock without taking its focus");
    ui.ClickMenu("Window", "Animation");
    Check(ui.actions.tool == WorkspaceTool::Animation, "Window > Animation did not request the animation editor");
    ui.ClickMenu("Window", OutputLog::Title);
    ui.Frame();
    Check(log->DockTabIsVisible, "Window menu did not bring the docked Output Log forward");
    ImGui::SetWindowFocus("Content Browser");
    ui.Frame();

    ui.Click(entityList, "##Entity", original, sceneRoot);
    Check(ui.panels.GetSelectedEntity() == original, "Clicking an entity did not select it");
    const auto checkFocus = [&](FrameTarget expected, const char* message, ImGuiKey key = ImGuiKey_F) {
        ImGuiIO& input = ImGui::GetIO();
        input.AddKeyEvent(key, true);
        ui.Frame();
        Check(ui.actions.frame == expected && !ui.actions.edited, message);
        input.AddKeyEvent(key, false);
        ui.Frame();
        Check(ui.actions.frame == FrameTarget::None, "Releasing the focus key framed a second time");
    };
    Check(ImGui::GetCurrentContext()->NavWindow == entityList, "A visible Details panel took focus from the Outliner");
    checkFocus(FrameTarget::Selection, "F after clicking an Outliner entity did not focus the selection");
    Check(ui.panels.GetSelectedEntity() == original, "F changed the selected entity");
    Check(ui.documentState.shortcuts.Assign(EditorShortcut::FrameSelection, ImGuiKey_F8), "Cannot rebind frame selection");
    checkFocus(FrameTarget::None, "An old focus binding was still active");
    checkFocus(FrameTarget::Selection, "The Outliner ignored the focus binding", ImGuiKey_F8);
    Check(ui.documentState.shortcuts.Assign(EditorShortcut::FrameSelection, ImGuiKey_F), "Cannot restore focus binding");
    ui.Frame(viewport, viewport->ID);
    checkFocus(FrameTarget::Selection, "F did not frame the selection in the focused viewport");
    ImGui::GetIO().AddMousePosEvent(viewport->InnerRect.GetCenter().x, viewport->InnerRect.GetCenter().y);
    ui.Frame();
    ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Right, true);
    ui.Frame();
    checkFocus(FrameTarget::None, "Flying down with RMB + F unexpectedly framed the selection");
    ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Right, false);
    ui.Frame();
    ImGui::GetIO().AddMousePosEvent(content->InnerRect.GetCenter().x, content->InnerRect.GetCenter().y);
    ui.Frame(content, content->ID);
    checkFocus(FrameTarget::None, "F in the Content Browser moved the scene camera");
    ui.Click(hierarchy, "##EntityFilter");
    checkFocus(FrameTarget::None, "Typing in the Outliner search field moved the scene camera");
    ui.Click(entityList, "Scene root");
    Check(ui.panels.GetSelectedEntity() == NullSceneEntity, "Level row did not select world settings");
    checkFocus(FrameTarget::None, "F on the Persistent Level row moved the camera");
    ui.Frame(viewport, viewport->ID);
    checkFocus(FrameTarget::Scene, "F in the viewport with no selection did not frame the scene");
    const auto worldProperties = ui.ReadHoveredProperties({-1.f, -1.f});
    Check(worldProperties.find("Default camera") != std::string::npos && worldProperties.find("Lighting anchor") == std::string::npos &&
          worldProperties.find("Scene lighting") == std::string::npos && worldProperties.find("HDR scene color") == std::string::npos,
          "The level inspector exposed lighting or environment shader controls");
    ui.Click(entityList, "##Entity", original, sceneRoot);
    ui.Click(inspector, "##Visible", original, 0, "Entity properties");
    Check(!ui.registry.TryGet<VisibilityComponent>(original)->visible, "Visibility did not change in the scene");

    ui.Click(toolbar, "Frame selection");
    Check(ui.actions.frame == FrameTarget::Selection, "Frame selection did not reach the viewport");
    const auto checkRenderDocButtons = [&] {
        Check(ui.DrewImage(PanelInput::renderDocIcon), "Toolbar did not draw the RenderDoc logo");
        ui.Click(toolbar, "Open RenderDocBread");
        Check(ui.actions.tool == WorkspaceTool::OpenRenderDocBread, "Attach button did not request the debugger");
        ui.Click(toolbar, "Launch RenderDocBread standalone");
        Check(ui.actions.tool == WorkspaceTool::LaunchRenderDocBreadStandalone, "Launch button did not request a standalone RenderDocBread window");
    };
    checkRenderDocButtons();
    ui.Click(toolbar, "Browse current scene");
    Check(ui.actions.tool == WorkspaceTool::None, "An unsaved scene offered an asset location");
    ui.hasSavedScene = true;
    ui.Click(toolbar, "Browse current scene");
    Check(ui.actions.tool == WorkspaceTool::BrowseCurrentScene, "Browse did not request the saved scene asset");
    ui.hasSavedScene = false;
    ui.documentState.canUndo = true;
    ui.Click(toolbar, "Undo");
    Check(ui.actions.file == SceneFileAction::Undo, "Toolbar Undo did not use scene history");
    ui.documentState.canUndo = false;
    ui.documentState.canRedo = true;
    ui.Click(toolbar, "Redo");
    Check(ui.actions.file == SceneFileAction::Redo, "Toolbar Redo did not use scene history");
    ui.documentState.canRedo = false;
    ui.Click(toolbar, "Add entity");
    ui.Click(ui.OpenPopup(), "Empty entity");
    const SceneEntity created = ui.panels.GetSelectedEntity();
    Check(created != original && ui.registry.IsValid(created) && ui.registry.GetEntities().size() == 2, "Create failed");
    ui.Click(inspector, "##Name", created);
    checkFocus(FrameTarget::None, "Typing in the entity name field moved the scene camera");
    ui.ReplaceText("Shot camera");
    Check(ui.registry.TryGet<NameComponent>(created)->name == "Shot camera", "Inspector rename failed");

    ui.Click(entityList, "##Entity", original, sceneRoot);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
    ui.Click(entityList, "##Entity", created, sceneRoot);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, false);
    ui.Frame();
    Check(ui.panels.GetSelection() == std::vector<SceneEntity>{original, created}, "Ctrl-click did not extend the selection");
    checkFocus(FrameTarget::Selection, "F ignored multiple entities selected in the Outliner");
    TransformComponent& firstTransform = *ui.registry.TryGet<TransformComponent>(original);
    TransformComponent& secondTransform = *ui.registry.TryGet<TransformComponent>(created);
    firstTransform.position = {1.f, 2.f, 3.f};
    secondTransform.position = {4.f, 5.f, 6.f};
    secondTransform.scale = {2.f, 3.f, 4.f};
    const int transformOwner = static_cast<int>(created);
    const ImGuiID transformTable = ImHashStr("Transform axes", 0, ImHashData(&transformOwner, sizeof(transformOwner), inspector->ID));
    const ImGuiID locationScope = ImHashStr("Location", 0, transformTable);
    const int locationAxis = 0;
    const ImGuiID locationX = ImHashData(&locationAxis, sizeof(locationAxis), locationScope);
    ui.DoubleClick(ui.ControlCenter(inspector, "##value", NullSceneEntity, locationX));
    ui.ReplaceText("12.5");
    Check(firstTransform.position == glm::vec3(12.5f, 2.f, 3.f) && secondTransform.position == glm::vec3(12.5f, 5.f, 6.f),
          "Editing a mixed Location axis overwrote the other coordinates");
    ui.Click(inspector, "##Reset", NullSceneEntity, locationScope);
    const TransformComponent transformDefaults;
    Check(firstTransform.position == transformDefaults.position && secondTransform.position == transformDefaults.position &&
          secondTransform.scale == glm::vec3(2.f, 3.f, 4.f), "Location reset changed another field or missed part of the selection");
    ui.Click(inspector, "##Reset", NullSceneEntity, ImHashStr("Scale", 0, transformTable));
    Check(secondTransform.scale == transformDefaults.scale, "Scale reset ignored the component default");
    ui.Click(inspector, "##Visible", created, 0, "Entity properties");
    Check(ui.registry.TryGet<VisibilityComponent>(original)->visible == ui.registry.TryGet<VisibilityComponent>(created)->visible,
          "Mixed visibility edit did not update the whole selection");
    ui.ClickMenu("Edit", "Copy");
    ui.ClickMenu("Edit", "Paste");
    Check(ui.registry.GetEntities().size() == 4 && ui.panels.GetSelection().size() == 2 &&
          ui.panels.GetSelectedEntity() != created && ui.registry.IsValid(original), "Copy and paste lost the multi-selection");
    const std::vector<SceneEntity> pasted = ui.panels.GetSelection();
    ui.Click(entityList, "##Entity", created, sceneRoot);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Shift, true);
    ui.Click(entityList, "##Entity", pasted.back(), sceneRoot);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Shift, false);
    ui.Frame();
    Check(ui.panels.GetSelection() == std::vector<SceneEntity>{created, pasted.front(), pasted.back()}, "Shift-click lost a visible row");
    ui.panels.SetSelection(pasted);
    ui.ClickMenu("Edit", "Delete selected entity");
    ui.Click(entityList, "##Entity", created, sceneRoot);
    const bool previousVisibility = ui.registry.TryGet<VisibilityComponent>(created)->visible;
    ui.Click(entityList, "##RowVisibility", created, sceneRoot);
    Check(ui.registry.TryGet<VisibilityComponent>(created)->visible != previousVisibility, "Row visibility did not reach the world");

    ui.panels.SetSelection({original, created});
    ui.DragAsset("Unregistered model", inspector, "Add component", created);
    const MeshAssignment groupDrop = ui.panels.TakeMeshAssignment();
    Check(groupDrop.asset == "Characters/New.glb" && groupDrop.targets == ui.panels.GetSelection(), "Content drop lost its model or target entities");
    ui.panels.SelectEntity(created);

    ui.Click(inspector, "Add component", created);
    ui.Click(ui.OpenPopup(), "Static Mesh");
    StaticMeshComponent* mesh = ui.registry.TryGet<StaticMeshComponent>(created);
    Check(mesh && mesh->asset == "Characters/Character.glb" && mesh->sectionIndex == MeshComponent::AllSections, "New meshes should include all sections");
    mesh->sectionIndex = 1; // Simulate an older scene bound to just Hair strands.
    const int meshOwner = static_cast<int>(created);
    const ImGuiID meshScope = ImHashData(&meshOwner, sizeof(meshOwner), inspector->ID);
    const auto sectionScope = [](ImGuiID owner, const std::string& model, int section) {
        return ImHashData(&section, sizeof(section), ImHashStr(model.c_str(), 0, owner));
    };
    const auto sectionControl = [](ImGuiID scope, const char* id) {
        return ImHashStr(id, 0, ImHashStr("Section properties", 0, scope));
    };
    const ImGuiID hairScope = sectionScope(meshScope, mesh->asset, 1);
    const ImGuiID categories = ImHashStr("Details categories", 0, meshScope);
    const auto checkHidden = [&](ImGuiID id, const char* message) {
        ui.Frame(inspector, id);
        Check(!ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != id, message);
    };
    const ImGuiID hairRow = sectionControl(hairScope, "##MeshSection");
    ui.ControlCenter(inspector, "##MeshSection", NullSceneEntity, hairScope, "Section properties");
    checkHidden(sectionControl(sectionScope(meshScope, mesh->asset, 0), "##MeshSection"),
                "A section-only mesh exposed another section");
    checkHidden(ImHashStr("Shaders", 0, categories), "Surface shaders still have a separate component category");
    ui.Click(inspector, "Static Mesh", created);
    checkHidden(hairRow, "Collapsing Static Mesh left its sections visible");
    checkHidden(ImHashStr("Mesh Sections", 0, ImHashStr("Section headings", 0, meshScope)),
                "Collapsing Static Mesh left a top-level Mesh Sections section");
    const auto searchDetails = [&](const char* text) {
        ui.Click(inspector, "##PropertyFilter", created);
        ui.ReplaceText(text);
    };
    searchDetails("Hair");
    ui.ControlCenter(inspector, "##MeshSection", NullSceneEntity, hairScope, "Section properties");
    searchDetails("Mesh Sections");
    ui.ControlCenter(inspector, "##MeshSection", NullSceneEntity, hairScope, "Section properties");
    searchDetails("");
    checkHidden(hairRow, "Searching for sections changed the component's saved expansion state");
    ui.Click(inspector, "Mesh", NullSceneEntity, categories);
    ui.Click(inspector, "Static Mesh", created);
    ui.ControlCenter(inspector, "##Model", created, 0, "Mesh properties");
    ui.ControlCenter(inspector, "##MeshSection", NullSceneEntity, hairScope, "Section properties");
    ui.Click(inspector, "Mesh Sections", created, 0, "Section headings");
    checkHidden(hairRow, "Collapsing Mesh Sections left a section active");
    ui.ControlCenter(inspector, "##Model", created, 0, "Mesh properties");
    ui.Click(inspector, "Mesh Sections", created, 0, "Section headings");
    ui.Click(inspector, "Transform", NullSceneEntity, categories);
    checkHidden(hairRow, "Transform category included mesh sections");
    ui.Click(inspector, "All", NullSceneEntity, categories);
    ui.Click(inspector, "##OcclusionCapsules", created, 0, "Occlusion headings");
    ui.Click(inspector, "Add capsule", NullSceneEntity, ImHashStr("##OcclusionCapsules", 0, meshScope));
    Check(mesh->occlusionCapsules.size() == 1, "Inspector did not add an occlusion shape to the mesh");
    const int capsuleIndex = 0;
    const auto shapeScope = ImHashStr("##OcclusionCapsules", 0, meshScope);
    ui.Click(inspector, "Remove", NullSceneEntity, ImHashData(&capsuleIndex, sizeof(capsuleIndex), shapeScope));
    Check(mesh->occlusionCapsules.empty(), "Inspector did not remove the occlusion shape");
    ui.Click(inspector, "##OcclusionCapsules", created, 0, "Occlusion headings");
    mesh->SetSlotShader("Hair", "Shaders/NamedData.hlsl");
    mesh->primitiveData["HitStrength"] = {ShaderParameterType::Float, {.5f}};
    const ImGuiID primitiveScope = ImHashStr("Primitive data", 0, meshScope);
    const ImGuiID hitScope = ImHashStr("HitStrength", 0, ImHashStr("Primitive properties", 0, primitiveScope));
    ui.Click(inspector, "Reset", NullSceneEntity, hitScope);
    Check(mesh->primitiveData.empty(), "Primitive data reset did not remove its override");
    const auto ordinary = ui.ReadHoveredProperties({-1.f, -1.f});
    Check(ordinary.find("Add instance") == std::string::npos && ordinary.find("Edit 1 instance") == std::string::npos &&
          ordinary.find("ShellOffset") == std::string::npos && ordinary.find("Mesh override") == std::string::npos &&
        ordinary.find("Use slot defaults") == std::string::npos,
          "A plain mesh exposed instance editing, a satisfied vertex input or a mesh shader override");
    ui.supplyOffsets = false;
    Check(ui.ReadHoveredProperties({-1.f, -1.f}).find("ShellOffset") != std::string::npos,
          "A missing vertex input must still explain the shader fallback");
    ui.supplyOffsets = true;
    const auto firstCategory = ui.ControlCenter(inspector, "All", NullSceneEntity, categories);
    const auto lastCategory = ui.ControlCenter(inspector, "Instances", NullSceneEntity, categories);
    Check(std::abs(firstCategory.y - lastCategory.y) < 1.f, "Mesh categories wrapped at the default panel width");
    ui.Click(inspector, "Instances", NullSceneEntity, categories);
    const ImGuiID instancesScope = ImHashStr("Instances", 0, meshScope);
    Check(mesh->instances.empty(), "Opening the instance editor changed an implicit mesh");
    ui.Click(inspector, "Add component", created);
    ui.Click(ui.OpenPopup(), "Particle Emitter");
    auto* emitter = ui.registry.TryGet<ParticleEmitterComponent>(created);
    Check(emitter && emitter->faceCamera && mesh->instances.empty(), "Adding an emitter modified the source mesh");
    const auto emitterScope = ImHashStr("Emission and motion", 0, meshScope);
    ui.Click(inspector, "##FaceCamera", NullSceneEntity, emitterScope, "Emitter properties");
    Check(!emitter->faceCamera, "Could not switch from billboard to mesh particles");
    ui.Click(inspector, "##ComponentActions", created, 0, "Particle Emitter");
    ui.Click(ui.OpenPopup(), "Remove component");
    Check(!ui.registry.TryGet<ParticleEmitterComponent>(created) && mesh->instances.empty(),
          "Removing the emitter modified the source mesh");
    ui.Click(inspector, "Add instance", NullSceneEntity, instancesScope);
    Check(mesh->instances.size() == 2, "Adding an instance lost the implicit mesh");
    const int instanceIndex = 1;
    const ImGuiID instanceScope = ImHashData(&instanceIndex, sizeof(instanceIndex), instancesScope);
    mesh->instances[1].customData["Phase"] = {ShaderParameterType::Float, {.75f}};
    const ImGuiID phaseScope = ImHashStr("Phase", 0, ImHashStr("Instance properties", 0, instanceScope));
    ui.Click(inspector, "Reset", NullSceneEntity, phaseScope);
    Check(mesh->instances[1].customData.empty(), "Instance data reset affected another instance");
    ui.Click(inspector, "Duplicate", NullSceneEntity, instancesScope);
    const auto overlapping = ui.ReadHoveredProperties({-1.f, -1.f});
    Check(mesh->instances.size() == 3 && overlapping.find("3 instances share this transform") != std::string::npos &&
          overlapping.find("Mesh override") == std::string::npos, "The instance editor failed to flag overlapping copies");
    ui.Click(inspector, "All", NullSceneEntity, categories);
    const auto summary = ui.ReadHoveredProperties({-1.f, -1.f});
    Check(summary.find("Edit 3 instances") != std::string::npos && summary.find("Add instance") == std::string::npos,
          "The mesh should summarize explicit copies without expanding their transforms");
    ui.Click(inspector, "###EditInstances", created, 0, "Mesh properties");
    ui.Click(inspector, "##ActiveInstance", NullSceneEntity, instancesScope);
    ui.Click(ui.OpenPopup(), "Instance 2");
    const auto instanceLocation = ImHashStr("Location", 0, ImHashStr("Transform axes", 0, instanceScope));
    const auto instanceX = ImHashData(&locationAxis, sizeof(locationAxis), instanceLocation);
    const auto entityBefore = *ui.registry.TryGet<TransformComponent>(created);
    ui.DoubleClick(ui.ControlCenter(inspector, "##value", NullSceneEntity, instanceX));
    ui.ReplaceText("2.5");
    Check(mesh->instances[1].transform.position.x == 2.5f && mesh->instances[0].transform == TransformComponent{} &&
          mesh->instances[2].transform == TransformComponent{} && *ui.registry.TryGet<TransformComponent>(created) == entityBefore,
          "An instance axis edit changed the entity or a different copy");
    ui.Click(inspector, "Remove", NullSceneEntity, instancesScope);
    ui.Click(inspector, "Remove", NullSceneEntity, instancesScope);
    Check(mesh->instances.size() == 1, "Removing an instance failed");
    ui.Click(inspector, "Reset instance", NullSceneEntity, instancesScope);
    Check(mesh->instances.empty(), "Reset failed to restore the implicit mesh");
    mesh->SetSlotShader("Hair", {});
    ui.Click(inspector, "All", NullSceneEntity, categories);
    checkHidden(sectionControl(hairScope, "##SaveMaterialAs"), "A collapsed section exposed Save material as");
    ui.Click(inspector, "##MeshSection", NullSceneEntity, hairScope, "Section properties");
    ui.Click(inspector, "##SaveMaterialAs", NullSceneEntity, hairScope, "Section properties");
    const auto saveMaterial = ui.panels.TakeShaderAssignment();
    Check(saveMaterial.material && saveMaterial.saveMaterialAs && !saveMaterial.chooseFile && saveMaterial.asset.empty() &&
          saveMaterial.slotName == "Hair" && saveMaterial.targets == std::vector<SceneEntity>{created} &&
          saveMaterial.MatchesTargets(ui.registry) && mesh->slotOverrides.empty(),
          "Save material as must request the current slot without modifying it before a file is chosen");
    ui.Click(inspector, "##Visible", NullSceneEntity, hairScope, "Section properties");
    Check(!mesh->slotOverrides.at("Hair").visible && mesh->sectionIndex == 1,
          "Editing a material slot changed the selected mesh section");
    ui.Click(inspector, "##Model", created, 0, "Mesh properties");
    ui.Click(ui.OpenPopup(), "Props/Studio.glb");
    const MeshAssignment switchModel = ui.panels.TakeMeshAssignment();
    Check(switchModel.asset == "Props/Studio.glb" && switchModel.targets == std::vector<SceneEntity>{created},
          "Choosing a different model did not request a document assignment");
    mesh->SetModel(switchModel.asset);
    Check(mesh->sectionIndex == MeshComponent::AllSections && mesh->slotOverrides.empty(), "Model switch retained old part overrides");
    Check(!saveMaterial.MatchesTargets(ui.registry), "A Save material as request survived a model switch");
    ui.assetSelection.model = "Props/Unregistered.glb";
    ui.Click(inspector, "##UseSelectedModel", created, 0, "Mesh properties");
    const MeshAssignment selectedModel = ui.panels.TakeMeshAssignment();
    Check(selectedModel.asset == "Props/Unregistered.glb" && selectedModel.targets == switchModel.targets,
          "The model reference did not assign the browser selection to its targets");
    ui.Click(inspector, "##BrowseModel", created, 0, "Mesh properties");
    Check(ui.revealed == "Props/Studio.glb" && ui.DrewImage(PanelInput::modelImage),
          "The model reference did not show its thumbnail or locate the assigned model");
    ui.revealed.clear();
    ui.assetSelection.open = [&ui](const std::filesystem::path& asset) { ui.opened = asset; };
    ui.Click(inspector, "##ModelPreview", created, 0, "Mesh properties");
    Check(ui.revealed == mesh->asset && ui.opened.empty() && ui.panels.TakeMeshAssignment().targets.empty() &&
          ui.panels.GetSelectedEntity() == created,
          "Clicking the model thumbnail must locate the assigned model without opening or replacing it");
    ui.DoubleClick(ui.ControlCenter(inspector, "##ModelPreview", created, 0, "Mesh properties"));
    Check(ui.opened == "Props/Studio.glb", "Double-clicking the mesh preview did not open its assigned model");
    ui.opened.clear();
    ui.revealed.clear();
    const std::vector<std::filesystem::path> projectModels{"Props/Studio.glb", "Props/Unregistered.glb"};
    ui.assetSelection.listModels = [&projectModels]() -> const std::vector<std::filesystem::path>& { return projectModels; };
    ui.Click(inspector, "##Model", created, 0, "Mesh properties");
    ui.Click(ui.OpenPopup(), "Props/Unregistered.glb");
    Check(ui.panels.TakeMeshAssignment().asset == "Props/Unregistered.glb", "Model picker hid an unregistered project mesh");
    ui.registry.Add<StaticMeshComponent>(original).asset = "Characters/Character.glb";
    ui.panels.SetSelection({original, created});
    ui.Click(inspector, "##ModelPreview", created, 0, "Mesh properties");
    Check(ui.revealed.empty() && ui.opened.empty(), "A mixed model thumbnail navigated to an arbitrary model");
    const ImGuiID colorScope = ImHashStr("##Tint", 0, ImHashStr("Mesh properties", 0, meshScope));
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
    ui.Click(inspector, "##X", NullSceneEntity, colorScope);
    ui.ReplaceText("64");
    const glm::vec4 editedTint = ui.registry.TryGet<StaticMeshComponent>(created)->meshTint;
    Check(std::abs(editedTint.r - 64.f / 255.f) < .001f && editedTint == ui.registry.TryGet<StaticMeshComponent>(original)->meshTint,
          "Material tint edit did not change both meshes");
    Check(GetAssetFileKind("Source.FBX") == AssetFileKind::FbxSource && HasMeshPreview(AssetFileKind::FbxSource) &&
          GetAssetFileKind("Mesh.GlB") == AssetFileKind::Mesh && GetAssetFileKind("Texture.DDS") == AssetFileKind::Texture &&
          GetAssetFileKind("Motion.VMD") == AssetFileKind::MmdMotion && GetAssetFileKind("Data.BuFfEr") == AssetFileKind::Buffer, "Preview-only FBX and project assets were conflated");
    Check(ShaderFileKind(ShaderTarget::SceneLighting) == AssetFileKind::Text &&
          ShaderFileKind(ShaderTarget::ShadingMask) == AssetFileKind::Text &&
          ShaderFileKind(ShaderTarget::PostProcess) == AssetFileKind::PostProcessShader,
          "Internal passes were exposed as assignable project assets");
    Check(GetAssetFileKind("Materials/Glass.MAT") == AssetFileKind::Material && GetAssetFileKind("Old.SHADER") != AssetFileKind::Shader &&
          GetAssetFileKind("Old.MIKUSHADER") != AssetFileKind::Shader &&
          GetAssetFileKind("Shaders/Lighting.HLSLI") == AssetFileKind::Text && GetAssetFileKind("Shaders/LitPS.DXIL") == AssetFileKind::File &&
          GetAssetFileKind("Level.map") == AssetFileKind::Map && GetAssetFileKind("LEVEL.MAP") == AssetFileKind::Map &&
          GetAssetFileKind("Old.MIKUSCENE") != AssetFileKind::Map && GetAssetFileKind("Old.scene") != AssetFileKind::Map &&
          std::string(GetAssetAppearance(AssetFileKind::Shader).label) == "Shader", "Content Browser did not recognize shader assets");
    const ImGuiID deskScope = sectionScope(meshScope, mesh->asset, 0);
    const ImGuiID lampScope = sectionScope(meshScope, mesh->asset, 1);
    const ImGuiID trimScope = sectionScope(meshScope, mesh->asset, 2);
    checkHidden(sectionControl(sectionScope(meshScope, mesh->asset, 3), "##MeshSection"),
                "Details created an extra section for an excluded outline shell");
    for (const char* filter : {"Metal", "Steel", "Steel.hlsl", "M_Brushed", "M_Brushed.mat"})
    {
        searchDetails(filter);
        ui.ControlCenter(inspector, "##Material", NullSceneEntity, lampScope, "Section properties");
        ui.ControlCenter(inspector, "##Material", NullSceneEntity, trimScope, "Section properties");
        checkHidden(sectionControl(deskScope, "##Material"), "Slot, material or shader search kept an unrelated section visible");
    }
    searchDetails("");
    checkHidden(sectionControl(lampScope, "##Shader"), "A collapsed section showed its shader settings");
    ui.Click(inspector, "##BrowseMaterial", NullSceneEntity, lampScope, "Section properties");
    Check(ui.revealed == "Materials/M_Brushed.mat", "Locating the section material lost its project path");
    ui.DragAsset("Glass.mat", inspector, "##MeshSection", NullSceneEntity, "Section properties", lampScope);
    const auto materialDrop = ui.panels.TakeShaderAssignment();
    Check(materialDrop.material && !materialDrop.saveMaterialAs && materialDrop.asset == "Materials/Glass.mat" && materialDrop.slotName == "Metal" &&
          materialDrop.targets == std::vector<SceneEntity>{created} && materialDrop.MatchesTargets(ui.registry),
          "Dropping a material on a section lost the slot or targeted another model");
    ui.assetSelection.material = "Materials/Cloth.mat";
    ui.Click(inspector, "##UseSelectedMaterial", NullSceneEntity, trimScope, "Section properties");
    const auto selectedMaterial = ui.panels.TakeShaderAssignment();
    Check(selectedMaterial.material && selectedMaterial.asset == "Materials/Cloth.mat" &&
          selectedMaterial.slotName == "Metal" && selectedMaterial.targets == materialDrop.targets,
          "The section did not apply the selected material to its shared slot");
    const std::vector<std::filesystem::path> projectMaterials{"Props/Glass.mat", "Materials/Glass.mat"};
    ui.assetSelection.listMaterials = [&projectMaterials]() -> const std::vector<std::filesystem::path>& { return projectMaterials; };
    ui.Click(inspector, "##Material", NullSceneEntity, lampScope, "Section properties");
    auto* materialChoices = ui.OpenPopup();
    Check(!materialChoices->DC.ChildWindows.empty(), "The section picker did not offer project materials");
    auto* materialList = materialChoices->DC.ChildWindows.front();
    ui.Click(materialList, "##MaterialChoice", NullSceneEntity, materialList->GetID("Props/Glass.mat"));
    const auto pickedMaterial = ui.panels.TakeShaderAssignment();
    Check(pickedMaterial.material && pickedMaterial.asset == "Props/Glass.mat" && pickedMaterial.targets == materialDrop.targets,
          "Picking a material with a duplicate name lost its directory");
    mesh->SetSlotMaterial("Metal", materialDrop.asset);
    ui.Click(inspector, "##ResetMaterial", NullSceneEntity, trimScope, "Section properties");
    const auto resetMaterial = ui.panels.TakeShaderAssignment();
    Check(resetMaterial.material && resetMaterial.asset.empty() && resetMaterial.slotName == "Metal" &&
          resetMaterial.targets == materialDrop.targets, "Reset did not target the edited material");
    mesh->SetSlotMaterial("Metal", {});
    ui.Click(inspector, "##MeshSection", NullSceneEntity, deskScope, "Section properties");
    ui.DragAsset("Unregistered model", inspector, "##Shader", NullSceneEntity, "Section properties", deskScope);
    Check(ui.panels.TakeShaderAssignment().targets.empty(), "Shader slot accepted a mesh payload");
    const std::string idleProperties = ui.ReadHoveredProperties({-1.f, -1.f});
    Check(idleProperties.find("Built into the engine") == std::string::npos &&
          idleProperties.find("Assigned on the material") == std::string::npos &&
          idleProperties.find("Shaders/Steel.hlsl") == std::string::npos,
          "The idle inspector displayed shader origin or path outside the tooltip");
    checkHidden(sectionControl(deskScope, "##ResetShader"), "A default section exposed a reset control without an override");
    const std::string defaultProperties = ui.ReadHoveredProperties(ui.ControlCenter(inspector, "##Shader", NullSceneEntity, deskScope, "Section properties"));
    Check(defaultProperties.find("{ Built-in Lit }") != std::string::npos && defaultProperties.find("Built into the engine") != std::string::npos,
          "A slot without a shader reference did not identify the engine's Lit fallback");
    ui.opened.clear();
    ui.DoubleClick(ui.ControlCenter(inspector, "##ShaderPreview", NullSceneEntity, deskScope, "Section properties"));
    Check(ui.opened.empty(), "The engine default opened a project shader file");
    const ImGuiID builtinTexture = ImHashStr("BaseColorMap", 0, ImHashStr("Textures", 0, deskScope));
    ui.DragAsset("Mask.png", inspector, "##Preview", NullSceneEntity, nullptr, builtinTexture);
    const auto builtinEdit = ui.panels.TakeShaderParameterEdit();
    Check(builtinEdit.shader.empty() && builtinEdit.slot == "Wood" && builtinEdit.name == "BaseColorMap" &&
          builtinEdit.value && builtinEdit.value->resourceKey == "Textures/Mask.png",
          "The built-in shader did not expose its reflected texture through the normal parameter editor");
    mesh->slotOverrides["Wood"].shaderAsset = "Shaders/NamedData.hlsl";
    checkHidden(ImHashStr("##TexturesGroup", 0, deskScope), "A texture-free shader exposed a texture group");
    mesh->slotOverrides["Wood"].shaderAsset = "Shaders/Generated/Bangs.hlsl";
    ui.Click(inspector, "##ShaderPreview", NullSceneEntity, deskScope, "Section properties");
    Check(ui.revealed == "Shaders/Generated/Bangs.hlsl" && ui.opened.empty() && ui.panels.TakeShaderAssignment().targets.empty(),
          "Clicking a shader thumbnail did not locate the shader independently of opening or assigning it");
    mesh->slotOverrides["Wood"].shaderAsset = u8"Shaders/髪.v2.HLSL";
    Check(ui.ReadHoveredProperties({-1.f, -1.f}).find(u8"{ 髪.v2.HLSL }") != std::string::npos,
          "The shader field must preserve the UTF-8 filename, dots and original extension");
    mesh->slotOverrides["Wood"].shaderAsset = "Shaders/Surfaces/Lit.hlsl";
    ui.Click(inspector, "##BrowseShader", NullSceneEntity, deskScope, "Section properties");
    Check(ui.revealed == "Shaders/Surfaces/Lit.hlsl", "A project shader named Lit was confused with the engine fallback");
    mesh->slotOverrides.erase("Wood");
    ui.Click(inspector, "##MeshSection", NullSceneEntity, deskScope, "Section properties");
    ui.DragAsset("Toon.hlsl", inspector, "##MeshSection", NullSceneEntity, "Section properties", lampScope);
    const ShaderAssignment collapsedDrop = ui.panels.TakeShaderAssignment();
    Check(!collapsedDrop.material && collapsedDrop.slotName == "Metal" && collapsedDrop.targets == std::vector<SceneEntity>{created},
          "Dropping a shader on a collapsed section missed the named slot");
    ui.Click(inspector, "##MeshSection", NullSceneEntity, lampScope, "Section properties");
    const std::string importedProperties = ui.ReadHoveredProperties(ui.ControlCenter(inspector, "##Shader", NullSceneEntity, lampScope, "Section properties"));
    Check(importedProperties.find("{ Steel.hlsl }") != std::string::npos && importedProperties.find("Shaders/Steel.hlsl") != std::string::npos &&
          importedProperties.find("Assigned on the material") != std::string::npos, "The imported shader reference lost its asset name, path or origin");
    ui.DragAsset("Glass.mat", inspector, "##Shader", NullSceneEntity, "Section properties", lampScope);
    Check(ui.panels.TakeShaderAssignment().targets.empty(), "The shader field accepted a material payload");
    ui.Click(inspector, "##BrowseShader", NullSceneEntity, lampScope, "Section properties");
    Check(ui.revealed == "Shaders/Steel.hlsl", "Locating a slot lost its imported shader reference");
    ui.assetSelection.open = [&ui](const std::filesystem::path& key) { ui.opened = key; };
    ui.DoubleClick(ui.ControlCenter(inspector, "##ShaderPreview", NullSceneEntity, lampScope, "Section properties"));
    Check(ui.opened == "Shaders/Steel.hlsl", "Double-clicking the shader thumbnail did not open the effective asset");
    ui.opened.clear();
    ui.assetSelection.shader = "Shaders/Project.hlsl";
    ui.Click(inspector, "##UseSelectedShader", NullSceneEntity, lampScope, "Section properties");
    const ShaderAssignment selectedShader = ui.panels.TakeShaderAssignment();
    Check(selectedShader.asset == "Shaders/Project.hlsl" && selectedShader.slotName == "Metal" &&
          selectedShader.targets == collapsedDrop.targets && selectedShader.MatchesTargets(ui.registry),
          "Using the Content Browser shader targeted the wrong meshes");
    const std::vector<std::filesystem::path> projectShaders{"Effects/Project.hlsl", "Shaders/Project.hlsl"};
    ui.assetSelection.listShaders = [&projectShaders]() -> const std::vector<std::filesystem::path>& { return projectShaders; };
    ui.Click(inspector, "##Shader", NullSceneEntity, lampScope, "Section properties");
    ImGuiWindow* shaderChoices = ui.OpenPopup();
    Check(!shaderChoices->DC.ChildWindows.empty(), "The slot picker did not offer project shaders");
    ImGuiWindow* shaderList = shaderChoices->DC.ChildWindows.front();
    ui.Click(shaderList, "##ShaderChoice", NullSceneEntity, shaderList->GetID("Effects/Project.hlsl"));
    const ShaderAssignment pickedShader = ui.panels.TakeShaderAssignment();
    Check(pickedShader.asset == "Effects/Project.hlsl" && pickedShader.targets == collapsedDrop.targets &&
          pickedShader.slotName == "Metal", "Choosing a shader with a duplicate name lost its project directory");
    // Wood has no published batch. Both remaining sections use the same Metal slot.
    PrimitiveSceneProxy studioProxy;
    studioProxy.meshBatches.resize(2);
    studioProxy.meshBatches[0].sectionIndex = 1;
    studioProxy.meshBatches[0].firstVertex = 90;
    studioProxy.meshBatches[0].vertexCount = 36;
    studioProxy.meshBatches[1].sectionIndex = 2;
    studioProxy.meshBatches[1].firstVertex = 126;
    studioProxy.meshBatches[1].vertexCount = 21;
    studioProxy.instances.resize(2, glm::mat4(1.f));
    ui.findPrimitive = [&](SceneEntity entity) { return entity == created ? &studioProxy : nullptr; };
    ui.assetSelection.batchThumbnail = [](const PrimitiveSceneProxy&, size_t index) {
        return TextureThumbnail{TextureThumbnail::State::Image, ImTextureRef(index ? PanelInput::maskImage : PanelInput::modelImage)};
    };
    searchDetails("Section #2");
    ui.ControlCenter(inspector, "##MeshSection", NullSceneEntity, trimScope, "Section properties");
    checkHidden(sectionControl(lampScope, "##MeshSection"), "Section search used the compacted draw number");
    searchDetails("");
    std::vector<std::string> viewedBatches;
    ui.assetSelection.openBatch = [&](const std::filesystem::path& path, const PrimitiveSceneProxy& proxy, size_t index,
                                      const std::string& section) {
        Check(path == "Props/Studio.glb" && &proxy == &studioProxy && index == viewedBatches.size(),
              "Preview used the wrong model or render batch");
        viewedBatches.push_back(section);
    };
    checkHidden(sectionControl(trimScope, "##ViewSection"), "Expanding Lamp also expanded Lamp trim");
    ui.Click(inspector, "##ViewSection", NullSceneEntity, lampScope, "Section properties");
    ui.Click(inspector, "##MeshSection", NullSceneEntity, trimScope, "Section properties");
    ui.ControlCenter(inspector, "##ViewSection", NullSceneEntity, trimScope, "Section properties");
    const auto batchText = ui.ReadHoveredProperties({-1.f, -1.f});
    Check(batchText.find("Shared") != std::string::npos && batchText.find("7 triangles") != std::string::npos &&
          batchText.find("2 instances") != std::string::npos && ui.DrewImage(PanelInput::maskImage),
          "Details lost the shared slot hint or Lamp trim's batch data");
    ui.Click(inspector, "##ViewSection", NullSceneEntity, trimScope, "Section properties");
    Check(viewedBatches == std::vector<std::string>{"Lamp", "Lamp trim"} &&
          ui.panels.GetSelectedEntity() == created && ui.panels.TakeMeshAssignment().targets.empty(),
          "Opening a mesh section did not isolate the requested section or changed the scene selection");
    ui.Click(inspector, "##Visible", NullSceneEntity, trimScope, "Section properties");
    Check(!mesh->slotOverrides.at("Metal").visible, "Hiding Lamp trim did not update the shared Metal slot");
    // Simulate scene synchronization removing both hidden draws. Either source row can restore the slot.
    const auto visibleBatches = studioProxy.meshBatches;
    studioProxy.meshBatches.clear();
    searchDetails("Section #2");
    ui.ControlCenter(inspector, "##MeshSection", NullSceneEntity, trimScope, "Section properties");
    checkHidden(sectionControl(lampScope, "##MeshSection"), "Hidden section numbers changed during scene sync");
    searchDetails("");
    checkHidden(sectionControl(trimScope, "##ViewSection"), "A hidden section kept an invalid preview button");
    ui.ControlCenter(inspector, "##Visible", NullSceneEntity, trimScope, "Section properties");
    ui.Click(inspector, "##Visible", NullSceneEntity, lampScope, "Section properties");
    Check(!mesh->FindSlotOverride("Metal"), "Restoring a hidden section left an override on the shared slot");
    // Publishing the trim first changes its draw index to zero, but its controls must stay on section 2.
    studioProxy.meshBatches = {visibleBatches.back()};
    viewedBatches.clear();
    ui.Click(inspector, "##ViewSection", NullSceneEntity, trimScope, "Section properties");
    Check(viewedBatches == std::vector<std::string>{"Lamp trim"}, "A renumbered batch preview switched sections");
    checkHidden(sectionControl(lampScope, "##ViewSection"), "The pending section borrowed another batch's preview");
    studioProxy.meshBatches = visibleBatches;
    ui.ControlCenter(inspector, "##ViewSection", NullSceneEntity, trimScope, "Section properties");
    ui.Click(inspector, "##MeshSection", NullSceneEntity, trimScope, "Section properties");
    checkHidden(sectionControl(trimScope, "##ViewSection"), "Collapsing Lamp trim left its preview active");
    ui.ControlCenter(inspector, "##ViewSection", NullSceneEntity, lampScope, "Section properties");
    ui.findPrimitive = {};
    ui.assetSelection.batchThumbnail = {};
    ui.assetSelection.openBatch = {};
    const ImGuiID textures = ImHashStr("Textures", 0, lampScope);
    const ImGuiID baseProperty = ImHashStr("BaseColorMap", 0, textures);
    const ImGuiID maskScope = ImHashStr("Mask", 0, textures);
    const ImGuiID probeScope = ImHashStr("ReflectionCube", 0, textures);
    const ImGuiID volumeScope = ImHashStr("Volume", 0, textures);
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, maskScope);
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, probeScope);
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, volumeScope);
    Check(ui.ReadHoveredProperties({-1.f, -1.f}).find("Reflection maps") == std::string::npos,
          "A texture-only shader group created an empty heading");
    ui.Click(inspector, "##TexturesGroup", NullSceneEntity, lampScope);
    checkHidden(ImHashStr("##Value", 0, baseProperty), "Collapsing Textures left BaseColorMap active");
    checkHidden(ImHashStr("##Value", 0, maskScope), "Collapsing Textures left a shader texture active");
    checkHidden(ImHashStr("##Value", 0, probeScope), "Collapsing Textures left a cube texture active");
    checkHidden(ImHashStr("##Value", 0, volumeScope), "Collapsing Textures left a volume texture active");
    ui.Click(inspector, "##TexturesGroup", NullSceneEntity, lampScope);
    ui.DragAsset("Toon.hlsl", inspector, "##Shader", NullSceneEntity, "Section properties", lampScope);
    const ShaderAssignment partDrop = ui.panels.TakeShaderAssignment();
    Check(partDrop.asset == "Shaders/Surfaces/Toon.hlsl" && partDrop.slotName == "Metal" &&
          partDrop.targets == std::vector<SceneEntity>{created} && partDrop.MatchesTargets(ui.registry),
          "Slot assignment spread to a selected entity bound to another model");
    mesh->slotOverrides["Metal"].shaderAsset = partDrop.asset;
    ui.Click(inspector, "##ResetShader", NullSceneEntity, lampScope, "Section properties");
    const ShaderAssignment restoredShader = ui.panels.TakeShaderAssignment();
    Check(restoredShader.asset.empty() && !restoredShader.chooseFile && restoredShader.slotName == "Metal" &&
          restoredShader.targets == partDrop.targets, "Restoring the inherited shader cleared an unrelated mesh or slot");
    ui.Click(inspector, "##Shader", NullSceneEntity, lampScope, "Section properties");
    ui.Click(ui.OpenPopup(), "Reset to Default");
    const ShaderAssignment clearSlot = ui.panels.TakeShaderAssignment();
    Check(clearSlot.asset.empty() && clearSlot.slotName == "Metal" && clearSlot.targets == partDrop.targets,
          "Clearing a slot targeted the whole mesh");
    const ImGuiID shaderParameters = ImHashStr("Shader parameters", 0, lampScope);
    const ImGuiID slotColor = ImHashStr("##Tint", 0, shaderParameters);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
    ui.Click(inspector, "##X", NullSceneEntity, slotColor);
    ui.ReplaceText("35");
    Check(std::abs(mesh->slotOverrides.at("Metal").tint.r - 35.f / 255.f) < .001f &&
          ui.registry.TryGet<StaticMeshComponent>(original)->slotOverrides.empty(), "Slot tint reached a different model");
    const ImVec2 wideSize = ImGui::GetIO().DisplaySize;
    ImGui::GetIO().DisplaySize.x = 830.f;
    ui.Frame();
    const ImGuiID inlineRed = ImHashStr("##X", 0, slotColor);
    ui.Frame(inspector, inlineRed);
    Check(ImGui::GetCurrentContext()->NavId != inlineRed || !ImGui::GetCurrentContext()->NavIdIsAlive,
          "A narrow slot still exposes clipped inline color channels");
    ui.Click(inspector, "##ColorButton", NullSceneEntity, slotColor);
    ImGuiWindow* colorPopup = ui.OpenPopup();
    const ImGuiID popupRgb = ImHashStr("##rgb", 0, colorPopup->GetID("##picker"));
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
    ui.Click(colorPopup, "##X", NullSceneEntity, popupRgb);
    ui.ReplaceText("86");
    Check(std::abs(mesh->slotOverrides.at("Metal").tint.r - 86.f / 255.f) < .001f,
          "The compact tint popup could not edit a numeric color channel");
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true);
    ui.Frame();
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, false);
    ImGui::GetIO().DisplaySize = wideSize;
    ui.Frame();
    ui.Click(inspector, "##Visible", NullSceneEntity, lampScope, "Section properties");
    Check(!mesh->slotOverrides.at("Metal").visible, "Slot visibility did not update the override");
    mesh->slotOverrides["Metal"].shaderAsset = "Shaders/EditSurface.hlsl";
    const ImGuiID bufferScope = ImHashStr("Weights", 0, shaderParameters);
    ui.Click(inspector, "##ShaderParametersGroup", NullSceneEntity, lampScope);
    checkHidden(ImHashStr("##Buffer", 0, bufferScope), "Collapsing Shader parameters left a buffer active");
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, maskScope);
    ui.ControlCenter(inspector, "##Preview", NullSceneEntity, baseProperty);
    ui.Click(inspector, "##ShaderParametersGroup", NullSceneEntity, lampScope);
    ui.DragAsset("Mask.png", inspector, "##Buffer", NullSceneEntity, nullptr, bufferScope);
    Check(ui.panels.TakeShaderParameterEdit().targets.empty(), "A texture was accepted by a raw buffer field");
    ui.DragAsset("Rig.buffer", inspector, "##Buffer", NullSceneEntity, nullptr, bufferScope);
    const auto weights = ui.panels.TakeShaderParameterEdit();
    Check(weights.value && weights.value->type == ShaderParameterType::ByteAddressBuffer &&
          weights.value->resourceKey == "Data/Rig.buffer" && weights.name == "Weights" && weights.slot == "Metal",
          "A buffer drop lost the target slot or the project path");
    const std::vector<std::filesystem::path> buffers{"Test/Alternative.buffer"};
    ui.assetSelection.listBuffers = [&buffers]() -> const std::vector<std::filesystem::path>& { return buffers; };
    ui.Click(inspector, "##Buffer", NullSceneEntity, bufferScope);
    auto* bufferPopup = ui.OpenPopup();
    Check(!bufferPopup->DC.ChildWindows.empty(), "Missing project buffer list");
    auto* bufferList = bufferPopup->DC.ChildWindows.front();
    ui.Click(bufferList, "##BufferChoice", NullSceneEntity, bufferList->GetID("Test/Alternative.buffer"));
    const auto chosenBuffer = ui.panels.TakeShaderParameterEdit();
    Check(chosenBuffer.value && chosenBuffer.value->resourceKey == "Test/Alternative.buffer", "Project buffer picker failed");

    ui.DragAsset("Mask.png", inspector, "##Value", NullSceneEntity, nullptr, maskScope);
    const ShaderParameterEdit mask = ui.panels.TakeShaderParameterEdit();
    Check(mask.targets == std::vector<SceneEntity>{created} && mask.slot == "Metal" && mask.name == "Mask" &&
          mask.shader == "Shaders/EditSurface.hlsl" && mask.value && mask.value->resourceKey == "Textures/Mask.png",
          "Texture drop did not identify the active shader, parameter and mesh slot");
    mesh->slotOverrides["Metal"].shaderParameters["Mask"] = *mask.value;
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, maskScope);
    Check(ui.DrewImage(PanelInput::maskImage) && !ui.DrewImage(PanelInput::importedImage),
          "Shader parameter did not paint the slot override image");
    ui.Click(inspector, "##Preview", NullSceneEntity, maskScope);
    Check(ui.revealed == "Textures/Mask.png" && ui.panels.TakeShaderParameterEdit().targets.empty(),
          "Clicking the texture reference did not locate its asset separately from changing its value");
    ui.Click(inspector, "##Value", NullSceneEntity, maskScope);
    ui.Click(ui.OpenPopup(), "Choose texture...");
    const ShaderParameterEdit chooseMask = ui.panels.TakeShaderParameterEdit();
    Check(chooseMask.chooseResource && chooseMask.name == "Mask" && chooseMask.slot == "Metal",
          "The separate texture picker action did not target the named parameter");
    ui.Click(inspector, "Reset", NullSceneEntity, maskScope);
    const ShaderParameterEdit resetMask = ui.panels.TakeShaderParameterEdit();
    Check(!resetMask.value && resetMask.name == "Mask" && resetMask.targets == mask.targets,
          "Reset failed to remove the texture override from the selected slot");
    mesh->slotOverrides["Metal"].shaderParameters.erase("Mask");
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, maskScope);
    Check(!ui.DrewImage(PanelInput::importedImage) && !ui.DrewImage(PanelInput::maskImage),
          "A shader override inherited another shader's same-named texture");
    mesh->SetSlotShader("Metal", {});
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, maskScope);
    Check(ui.DrewImage(PanelInput::importedImage) && !ui.DrewImage(PanelInput::maskImage),
          "Reset did not reveal the material texture");
    ui.Click(inspector, "##Preview", NullSceneEntity, maskScope);
    Check(ui.revealed == "Textures/Imported.png", "Reset left the old texture as the navigation target");
    ui.Click(inspector, "##Preview", NullSceneEntity, baseProperty);
    Check(ui.revealed == "Props/Studio.glb", "An embedded image failed to locate its owning model");
    const auto embeddedProperties = ui.ReadHoveredProperties(ui.ControlCenter(inspector, "##Preview", NullSceneEntity, baseProperty));
    Check(embeddedProperties.find("Embedded image") != std::string::npos && embeddedProperties.find("embedded:") == std::string::npos,
          "An embedded texture displayed its internal resource key");
    ui.DoubleClick(ui.ControlCenter(inspector, "##Preview", NullSceneEntity, baseProperty));
    Check(ui.openedEmbedded == "Props/Studio.glb" && ui.opened.empty(), "Double-clicking an embedded image did not open its texture pixels");
    ui.DragAsset("Toon.hlsl", inspector, "##Preview", NullSceneEntity, nullptr, baseProperty);
    Check(ui.panels.TakeShaderParameterEdit().targets.empty(), "A model texture property accepted a shader payload");
    ui.DragAsset("Mask.png", inspector, "##Preview", NullSceneEntity, nullptr, baseProperty);
    const ShaderParameterEdit textureDrop = ui.panels.TakeShaderParameterEdit();
    Check(textureDrop.targets == std::vector<SceneEntity>{created} && textureDrop.slot == "Metal" &&
          textureDrop.name == "BaseColorMap" && textureDrop.shader == "Shaders/Steel.hlsl" && textureDrop.value &&
          !textureDrop.value->embeddedImage && textureDrop.value->resourceKey == "Textures/Mask.png",
          "The thumbnail drop did not replace the embedded shader texture for this slot");
    mesh->slotOverrides["Metal"].shaderParameters[textureDrop.name] = *textureDrop.value;
    ui.DoubleClick(ui.ControlCenter(inspector, "##Preview", NullSceneEntity, baseProperty));
    Check(ui.opened == "Textures/Mask.png", "Double-clicking an override did not open the assigned texture");
    ui.Click(inspector, "##Browse", NullSceneEntity, baseProperty);
    Check(ui.revealed == "Textures/Mask.png", "Browse did not locate the effective texture override");
    ui.selectedTexture = "Textures/Spheres/Shared.png";
    ui.Click(inspector, "##UseSelected", NullSceneEntity, baseProperty);
    const auto selectedTexture = ui.panels.TakeShaderParameterEdit();
    Check(selectedTexture.value && selectedTexture.value->resourceKey == "Textures/Spheres/Shared.png",
          "Use selected lost the Content-relative folder of a same-named texture");
    const ImVec2 previewCenter = ui.ControlCenter(inspector, "##Preview", NullSceneEntity, baseProperty);
    ImGui::GetIO().AddMousePosEvent(previewCenter.x, previewCenter.y);
    ui.Frame();
    ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Right, true);
    ui.Frame();
    ImGui::GetIO().AddMouseButtonEvent(ImGuiMouseButton_Right, false);
    ui.Frame();
    ImGuiWindow* texturePicker = ui.OpenPopup();
    ui.Click(texturePicker, "##Search");
    ui.ReplaceText("Ramps/Shared");
    Check(!texturePicker->DC.ChildWindows.empty(), "Texture picker has no search results");
    ImGuiWindow* results = texturePicker->DC.ChildWindows.front();
    ui.Click(results, "##Texture", NullSceneEntity, results->GetID("Textures/Ramps/Shared.png"));
    const auto pickedTexture = ui.panels.TakeShaderParameterEdit();
    Check(pickedTexture.value && pickedTexture.value->resourceKey == "Textures/Ramps/Shared.png",
          "Choosing a replacement from the thumbnail context menu used the wrong path");
    ui.Click(inspector, "##Value", NullSceneEntity, baseProperty);
    ui.Click(ui.OpenPopup(), "White texture");
    const ShaderParameterEdit cleared = ui.panels.TakeShaderParameterEdit();
    Check(cleared.value && cleared.value->resourceKey == ShaderDefaultWhiteTexture && cleared.targets == textureDrop.targets,
          "White texture must explicitly override the inherited texture");
    ui.Click(inspector, "Reset", NullSceneEntity, baseProperty);
    const ShaderParameterEdit restore = ui.panels.TakeShaderParameterEdit();
    Check(!restore.value && restore.name == textureDrop.name && restore.targets == textureDrop.targets,
          "Reset did not request the imported texture for the same material slot");
    mesh->slotOverrides["Metal"].shaderParameters.erase(textureDrop.name);
    mesh->SetSlotShader("Metal", mask.shader);
    StaticMeshComponent& originalMesh = *ui.registry.TryGet<StaticMeshComponent>(original);
    const StaticMeshComponent previous = originalMesh;
    originalMesh.SetModel(mesh->asset);
    ui.DragAsset("Toon.hlsl", inspector, "##Material", NullSceneEntity, "Section properties", deskScope);
    const ShaderAssignment shaderDrop = ui.panels.TakeShaderAssignment();
    Check(!shaderDrop.material && shaderDrop.asset == "Shaders/Surfaces/Toon.hlsl" && shaderDrop.slotName == "Wood" &&
        shaderDrop.targets == ui.panels.GetSelection() && !shaderDrop.chooseFile,
        "Shader drop lost its path, slot or multi-selection");
    originalMesh.sectionIndex = 1; // Lamp shares Metal with Lamp trim but this component excludes the trim.
    ui.DragAsset("Toon.hlsl", inspector, "##MeshSection", NullSceneEntity, "Section properties", trimScope);
    const auto trimDrop = ui.panels.TakeShaderAssignment();
    Check(trimDrop.slotName == "Metal" && trimDrop.targets == std::vector<SceneEntity>{created},
          "Editing Lamp trim also targeted a Lamp-only component sharing its material");
    checkHidden(sectionControl(lampScope, "##SaveMaterialAs"), "Multi-selection exposed an ambiguous material save action");
    const std::string mixedProperties = ui.ReadHoveredProperties(ui.ControlCenter(inspector, "##Shader", NullSceneEntity, lampScope, "Section properties"));
    Check(mixedProperties.find("Multiple values") != std::string::npos && mixedProperties.find("Multiple sources") != std::string::npos,
          "Mixed shader assignments displayed one selected slot's value or source");
    ui.Click(inspector, "##ResetShader", NullSceneEntity, lampScope, "Section properties");
    const ShaderAssignment mixedReset = ui.panels.TakeShaderAssignment();
    Check(mixedReset.asset.empty() && !mixedReset.chooseFile && mixedReset.slotName == "Metal" &&
          mixedReset.targets == ui.panels.GetSelection(), "Reset from a mixed selection did not target the same slot on both meshes");
    originalMesh.sectionIndex = MeshComponent::AllSections;
    originalMesh.slotOverrides["Metal"].shaderAsset = mask.shader;
    originalMesh.slotOverrides["Metal"].shaderParameters["Mask"] = *mask.value;
    originalMesh.slotOverrides["Metal"].shaderParameters[textureDrop.name] = *textureDrop.value;
    ui.revealed.clear();
    ui.Click(inspector, "##Preview", NullSceneEntity, baseProperty);
    Check(ui.revealed.empty(), "A mixed material texture revealed an arbitrary mesh's file");
    ui.Click(inspector, "##UseSelected", NullSceneEntity, baseProperty);
    Check(ui.panels.TakeShaderParameterEdit().targets == ui.panels.GetSelection(),
          "Replacing a mixed material texture did not target both selected instances");
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, maskScope);
    Check(!ui.DrewImage(PanelInput::maskImage) && !ui.DrewImage(PanelInput::importedImage),
          "Different inherited textures on selected meshes incorrectly showed one mesh's thumbnail");
    ui.revealed.clear();
    ui.Click(inspector, "##Preview", NullSceneEntity, maskScope);
    Check(ui.revealed.empty(), "A mixed texture reference navigated to an arbitrary image");
    ui.DragAsset("Mask.png", inspector, "##Preview", NullSceneEntity, nullptr, maskScope);
    const ShaderParameterEdit thumbnailDrop = ui.panels.TakeShaderParameterEdit();
    Check(thumbnailDrop.targets == ui.panels.GetSelection() && thumbnailDrop.value == mask.value,
          "Dropping on the mixed thumbnail did not target the selected meshes");
    originalMesh = previous;
    const ImGuiID progressScope = ImHashStr("Progress", 0, shaderParameters);
    const ImGuiID progressValue = ImHashStr("##Value", 0, progressScope);
    ui.Click(inspector, "Coverage", NullSceneEntity, progressScope);
    ui.Frame(inspector, progressValue);
    Check(ImGui::GetCurrentContext()->NavId != progressValue || !ImGui::GetCurrentContext()->NavIdIsAlive,
          "Collapsing a shader group left its slider active");
    ui.ControlCenter(inspector, "##Value", NullSceneEntity, maskScope);
    ui.Click(inspector, "Coverage", NullSceneEntity, progressScope);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl, true);
    ui.Click(inspector, "##Value", NullSceneEntity, progressScope);
    ui.ReplaceText("0.625");
    const ShaderParameterEdit amount = ui.panels.TakeShaderParameterEdit();
    Check(amount.name == "Progress" && amount.targets == mask.targets && amount.slot == mask.slot &&
          amount.value && std::abs(amount.value->numbers[0] - .625f) < .001f,
          "The declarative slider did not emit its edited value for the named slot");
    mesh->SetModel("Characters/Character.glb");
    Check(!partDrop.MatchesTargets(ui.registry), "A delayed shader drop still targeted a replacement model");
    mesh->SetModel("Props/Studio.glb");
    ui.Click(inspector, "Lock", created);
    ui.Click(entityList, "##Entity", original, sceneRoot);
    ui.DragAsset("Unregistered model", inspector, "##Model", created, "Mesh properties");
    const MeshAssignment pinnedDrop = ui.panels.TakeMeshAssignment();
    Check(pinnedDrop.asset == "Characters/New.glb" && pinnedDrop.targets == std::vector<SceneEntity>{created}, "Locked Details assigned the selection instead");
    ui.Click(inspector, "##Shader", NullSceneEntity, lampScope, "Section properties");
    ui.Click(ui.OpenPopup(), "Choose shader...");
    const ShaderAssignment chooseShader = ui.panels.TakeShaderAssignment();
    Check(chooseShader.chooseFile && chooseShader.slotName == "Metal" && chooseShader.targets == std::vector<SceneEntity>{created}, "Shader picker ignored the locked mesh");
    ui.Click(inspector, "Unlock", created);
    ui.Click(entityList, "##Entity", created, sceneRoot);
    ui.Click(inspector, "##ComponentActions", created, 0, "Static Mesh");
    ui.Click(ui.OpenPopup(), "Remove component");
    Check(!ui.registry.TryGet<StaticMeshComponent>(created), "Mesh component was not removed");

    ui.Click(inspector, "Add component", created);
    ui.Click(ui.OpenPopup(), "Camera");
    Check(ui.registry.TryGet<CameraComponent>(created), "Adding a camera did not update the scene");
    Check(viewport && !viewport->DC.ChildWindows.empty(), "Viewport toolbar was missing");
    ImGuiWindow* viewportToolbar = viewport->DC.ChildWindows.front();
    ui.Click(viewportToolbar, "##ViewportCamera");
    ui.Click(ui.OpenPopup(), "Shot camera", created);
    Check(ui.panels.GetViewportCamera() == created && ui.registry.GetActiveCamera() == NullSceneEntity, "Camera picker did not switch the viewport");
    ui.Click(viewportToolbar, "##ViewMode");
    ui.Click(ui.OpenPopup(), "Unlit");
    Check(ui.viewportTools.viewMode == SceneViewMode::Unlit, "Viewport shading menu did not change the render mode");
    ui.Click(viewportToolbar, "##ViewportCamera");
    ui.Click(ui.OpenPopup(), "Front");
    Check(ui.panels.GetViewportCamera() == NullSceneEntity && ui.editorCamera.projection == ViewportProjection::Front,
          "A viewport projection did not release the scene camera");
    ui.Click(inspector, "Set as scene camera", created);
    Check(ui.registry.GetActiveCamera() == created, "Camera property did not set the saved scene camera");
    // The standard keyboard context-menu key opens actions on the focused component header.
    const int entityKey = static_cast<int>(created);
    const ImGuiID entityScope = ImHashData(&entityKey, sizeof(entityKey), inspector->ID);
    const ImGuiID cameraHeader = ImHashStr("Camera", 0, entityScope);
    ui.Frame(inspector, cameraHeader);
    ImGuiIO& io = ImGui::GetIO();
    io.AddKeyEvent(ImGuiKey_Menu, true);
    ui.Frame(inspector, cameraHeader);
    io.AddKeyEvent(ImGuiKey_Menu, false);
    ui.Frame();
    ui.Click(ui.OpenPopup(), "Remove component");
    Check(!ui.registry.TryGet<CameraComponent>(created) && ui.registry.GetActiveCamera() == NullSceneEntity, "Removing the active camera failed");

    ui.ClickMenu("Edit", "Delete selected entity");
    Check(!ui.registry.IsValid(created) && ui.panels.GetSelectedEntity() == NullSceneEntity, "Delete retained a stale selection");
    ui.Click(entityList, "##Entity", original, sceneRoot);
    ui.registry.DestroyEntity(original);
    ui.Frame();
    Check(ui.panels.GetSelectedEntity() == NullSceneEntity, "Externally destroyed entity remained selected");
    io.DisplaySize = {460, 520};
    ui.Frame();
    ui.Frame();
    Check(content->DockId == hierarchy->DockId && hierarchy->DockId == inspector->DockId &&
          viewport->DockId != content->DockId && content->DockNode->Pos.y > viewport->Pos.y &&
          viewport->Size.x == content->DockNode->Size.x, "Narrow layout lost the full-width viewport");
    checkRenderDocButtons();
    ui.ClickMenu("View", "Frame scene");
    Check(ui.actions.frame == FrameTarget::Scene, "Compact menu lost its scene frame action");
    ui.ClickMenu("File", "Save scene");
    Check(ui.actions.file == SceneFileAction::Save, "Compact menu lost its save action");
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    io.AddKeyEvent(ImGuiKey_S, true);
    ui.Frame();
    Check(ui.actions.file == SceneFileAction::Save, "Ctrl+S did not request a scene save");
    io.AddKeyEvent(ImGuiKey_S, false);
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    io.DisplaySize = {138, 520};
    ui.Frame();
    ui.Frame();
    ui.Click(viewport->DC.ChildWindows.front(), "Viewport options");
    ui.Click(ui.OpenPopup(), "Game View");
    Check(ui.viewportTools.gameView, "The compact viewport menu lost its display controls");
    io.DisplaySize = {1280, 720};
    ui.Frame();
    ui.Frame();
    Check(hierarchy->DockId != content->DockId, "An untouched compact layout did not expand back to the default sidebar");
    const std::string savedDefaultSplit = ImGui::SaveIniSettingsToMemory();
    ImGuiDockNode* split = ImGui::DockNodeGetRootNode(viewport->DockNode);
    const ImGuiDockNode* sidebar = split->ChildNodes[1];
    const float dividerX = sidebar->Pos.x - ImGui::GetStyle().DockingSeparatorSize * .5f;
    const float dividerY = split->Pos.y + split->Size.y * .2f;
    io.AddMousePosEvent(dividerX, dividerY);
    ui.Frame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    ui.Frame();
    io.AddMousePosEvent(dividerX - 100.f, dividerY);
    ui.Frame();
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    ui.Frame();
    const float sidebarFraction = sidebar->Size.x / split->Size.x;
    Check(sidebar->Pos.x < dividerX - 80.f, "Dragging the test sidebar divider did not resize it");
    const std::string savedSplit = ImGui::SaveIniSettingsToMemory();
    ImGuiContext* currentWorkspace = ImGui::GetCurrentContext();
    ImGui::SetCurrentContext(nullptr);
    for (bool customized : {false, true})
    {
        PanelInput reopened;
        ImGui::GetIO().DisplaySize = {460, 520};
        ImGui::LoadIniSettingsFromMemory((customized ? savedSplit : savedDefaultSplit).c_str());
        reopened.Frame();
        reopened.Frame();
        ImGuiWindow* restored = ImGui::FindWindowByName("Viewport");
        ImGuiDockNode* restoredRoot = ImGui::DockNodeGetRootNode(restored->DockNode);
        if (customized)
        {
            Check(restoredRoot->SplitAxis == ImGuiAxis_X &&
                  std::abs(restoredRoot->ChildNodes[1]->Size.x / restoredRoot->Size.x - sidebarFraction) < .01f,
                  "Opening a saved project in a compact window lost the user's split");
        }
        else { Check(restoredRoot->SplitAxis == ImGuiAxis_Y, "A saved default layout did not adapt on a narrow restart"); }
    }
    ImGui::SetCurrentContext(currentWorkspace);
    io.DisplaySize = {460, 520};
    ui.Frame();
    ui.Frame();
    Check(ImGui::DockNodeGetRootNode(viewport->DockNode)->SplitAxis == ImGuiAxis_X && hierarchy->DockId != content->DockId,
          "Crossing the compact breakpoint discarded a custom sidebar width");
    ImGui::LoadIniSettingsFromMemory(savedSplit.c_str());
    io.DisplaySize = {800, 620};
    ui.Frame();
    ui.Frame();
    split = ImGui::DockNodeGetRootNode(viewport->DockNode);
    Check(split->SplitAxis == ImGuiAxis_X && std::abs(split->ChildNodes[1]->Size.x / split->Size.x - sidebarFraction) < .01f,
          "Restoring a workspace at another window size did not retain its sidebar proportion");
    ImGui::DockBuilderDockWindow("Outliner", viewport->DockId);
    ui.Frame();
    Check(hierarchy->DockId == viewport->DockId, "Could not move the Outliner before reset");
    io.DisplaySize = {460, 520};
    ui.Frame();
    ui.Frame();
    io.DisplaySize = {1280, 720};
    ui.Frame();
    ui.Frame();
    Check(hierarchy->DockId == viewport->DockId, "Resizing the editor redocked a manually moved Outliner tab");
    ui.ClickMenu("Window", "Reset layout");
    ui.Frame();
    ui.Frame();
    Check(hierarchy->Pos.x == inspector->Pos.x && hierarchy->Pos.y < inspector->Pos.y &&
          hierarchy->DockId != viewport->DockId, "Reset layout did not restore the Outliner");
    ui.registry = EntityRegistry{};
    const SceneEntity locked = ui.registry.CreateEntity("Old lock");
    ui.registry.Add<StaticMeshComponent>(locked).asset = "Characters/Character.glb";
    const SceneEntity externalParent = ui.registry.CreateEntity("Folder");
    ui.registry.SetParent(locked, externalParent);
    ui.panels.SelectEntity(locked);
    Check(ui.panels.CopySelection(ui.registry) && ui.panels.PasteSelection(ui.registry) &&
          ui.registry.GetParent(ui.panels.GetSelectedEntity()) == externalParent,
          "Pasting an individual child detached it from the scene hierarchy");
    ui.panels.SelectEntity(locked);
    ui.Click(inspector, "Lock", locked);
    const int lockedOwner = static_cast<int>(locked);
    const ImGuiID bodyScope = sectionScope(ImHashData(&lockedOwner, sizeof(lockedOwner), inspector->ID),
                                        ui.registry.GetMesh(locked)->asset, 0);
    ui.DragAsset("Toon.hlsl", inspector, "##MeshSection", NullSceneEntity, "Section properties", bodyScope);
    ui.registry = EntityRegistry{};
    const SceneEntity overlap = ui.registry.CreateEntity("Reused entity slot");
    const SceneEntity fresh = ui.registry.CreateEntity("Fresh selection");
    CheckMotionResponseHistory(overlap, fresh);
    ui.registry.Add<StaticMeshComponent>(overlap).asset = "Characters/Character.glb";
    ui.registry.GetMesh(overlap)->SetSlotShader("Body", "Shaders/Surfaces/Unlit.hlsl");
    Check(entt::to_entity(overlap) == entt::to_entity(locked) && !ui.registry.IsValid(locked),
          "Scene reset should reuse the slot with a fresh entity generation");
    ui.panels.ResetForScene(ui.registry);
    Check(!ui.panels.CanPaste() && ui.panels.TakeShaderAssignment().targets.empty() &&
          ui.registry.TryGet<StaticMeshComponent>(overlap)->slotOverrides.at("Body").shaderAsset == "Shaders/Surfaces/Unlit.hlsl",
          "New document retained old clipboard or inherited the previous scene's shader drop");
    Check(ui.panels.GetSelection().empty() && ui.panels.GetViewportCamera() == NullSceneEntity, "A replaced scene retained the previous selection");
    ui.panels.SelectEntity(fresh);
    ui.Click(inspector, "##Visible", fresh, 0, "Entity properties");
    Check(!ui.registry.TryGet<VisibilityComponent>(fresh)->visible && ui.registry.TryGet<VisibilityComponent>(overlap)->visible,
          "Locked Details followed a recycled ID into a different scene");
    ui.Click(inspector, "Add component", fresh);
    ui.Click(ui.OpenPopup(), "Skeletal Mesh");
    SkeletalMeshComponent* rig = ui.registry.TryGet<SkeletalMeshComponent>(fresh);
    Check(rig && rig->asset == "Characters/Rig.glb" && !ui.registry.TryGet<StaticMeshComponent>(fresh),
          "Skeletal component did not bind a model with a rig");
    const int rigOwner = static_cast<int>(fresh);
    const ImGuiID rigScope = ImHashData(&rigOwner, sizeof(rigOwner), inspector->ID);
    const ImGuiID rigBody = sectionScope(rigScope, rig->asset, 0);
    rig->SetSlotShader("Hair", "Shaders/NamedData.hlsl"); // Include the optional Primitive data group.
    const auto checkRigRows = [&] {
        // Read every row in one frame so scrolling to individual controls cannot affect the comparison.
        ui.Frame();
        const auto rowOrigin = [&](const char* name) {
            const auto* table = ImGui::TableFindByID(ImHashStr(name, 0, rigScope));
            Check(table && table->LastFrameActive == ImGui::GetFrameCount(), std::string("Missing rig table: ") + name);
            return table->OuterRect.Min;
        };
        const auto meshOrigin = rowOrigin("Mesh properties");
        float previousY = meshOrigin.y;
        for (const char* name : {"Primitive headings", "Occlusion headings", "Section headings",
                                 "Pose headings", "Animation properties", "Animation Section headings"})
        {
            const auto origin = rowOrigin(name);
            Check(std::abs(origin.x - meshOrigin.x) < 1.f, std::string("Unexpected mesh property indent: ") + name);
            Check(origin.y > previousY, std::string("Incorrect mesh property order: ") + name);
            previousY = origin.y;
        }
    };
    checkHidden(sectionControl(rigBody, "##Material"), "Skeletal Mesh Sections should start collapsed");
    checkRigRows();
    ui.Click(inspector, "##PropertyFilter", fresh);
    ui.ReplaceText("Mesh Sections");
    ui.ControlCenter(inspector, "##Material", NullSceneEntity, rigBody, "Section properties");
    ui.Click(inspector, "##PropertyFilter", fresh);
    ui.ReplaceText("");
    checkHidden(sectionControl(rigBody, "##Material"), "Filtering changed the saved Mesh Sections expansion state");
    ui.Click(inspector, "Mesh Sections", fresh, 0, "Section headings");
    ui.ControlCenter(inspector, "##Material", NullSceneEntity, rigBody, "Section properties");
    ui.Click(inspector, "Skeletal Mesh", fresh);
    checkHidden(sectionControl(rigBody, "##Material"),
                "Collapsing Skeletal Mesh left its material picker active");
    checkHidden(ImHashStr("###OpenAnimation", 0, ImHashStr("Animation properties", 0, rigScope)),
                "Collapsing Skeletal Mesh left animation outside the component");
    ui.Click(inspector, "Skeletal Mesh", fresh);
    ui.Click(inspector, "##MeshShadows", fresh, 0, "Mesh properties");
    Check(!rig->castsShadow, "Mesh cast-shadow control did not exclude its geometry");
    const std::vector<std::filesystem::path> motionPresets{"Characters/Rig.secondarymotion"};
    ui.assetSelection.listMotionPresets = [&]() -> const auto& { return motionPresets; };
    checkHidden(ImHashStr("Secondary motion", 0, ImHashStr("Motion headings", 0, rigScope)),
                "A second, mesh-wide physics panel is still visible");
    ui.Click(inspector, "Mesh Sections", fresh, 0, "Section headings");
    checkHidden(sectionControl(rigBody, "##Material"), "Collapsing Mesh Sections left materials visible");
    ui.Click(inspector, "Animation Mesh Sections", fresh, 0, "Animation Section headings");
    checkRigRows();
    {
        const auto group = ImHashStr("Animation Mesh Sections", 0, rigScope);
        const auto table = ImHashStr("Animation section modes", 0, group);
        const auto scope = [&](int section) { return ImHashData(&section, sizeof(section), table); };
        const auto choose = [&](int section, const char* field, const char* value) {
            ui.Click(inspector, field, NullSceneEntity, scope(section));
            ui.Click(ui.OpenPopup(), value);
        };
        const auto inherited = rig->secondaryMotion;
        choose(0, "##SectionMotionSource", "Animation");
        Check(ui.edited && rig->animationOnlySections.size() == 1 && rig->animationOnlySections.count(0),
              "Changing a section did not edit only its animation/physics source");
        choose(2, "##SectionMotionSource", "Animation");
        choose(0, "##SectionMotionSource", "Physics");
        Check(ui.edited && rig->animationOnlySections.size() == 1 && rig->animationOnlySections.count(2) &&
              rig->sectionPhysics.empty(), "Sections that share a slot did not retain independent modes");
        choose(2, "##SectionMotionSource", "Physics");
        Check(ui.edited && rig->animationOnlySections.empty(), "The default physics mode did not clear the override");

        const auto trim = scope(2);
        ui.Click(inspector, "##MeshSection", NullSceneEntity, trim);
        ui.ControlCenter(inspector, "##MotionPreset", NullSceneEntity, trim);
        Check(rig->sectionPhysics.empty(), "Inspecting an inherited section created a local override");
        ui.Click(inspector, "Use matching preset", NullSceneEntity, trim);
        Check(rig->sectionPhysics.size() == 1 && rig->PhysicsSettings(2).enabled &&
              rig->PhysicsSettings(2).asset == "Characters/Rig.secondarymotion" && rig->PhysicsSettings(0) == inherited,
              "Quick setup changed another section or failed to create a local preset");
        ui.Click(inspector, "##MotionDebug", NullSceneEntity, trim);
        Check(rig->PhysicsSettings(2).debug && !rig->PhysicsSettings(0).debug, "Debug overlay leaked across sections");
        ui.Click(inspector, "##MotionEnabled", NullSceneEntity, trim);
        Check(!rig->PhysicsSettings(2).enabled, "Section simulation could not be disabled");
        ui.Click(inspector, "##MotionEnabled", NullSceneEntity, trim);
        auto expected = rig->PhysicsSettings(2);
        Check(expected.enabled && expected.solver == MotionSolver::Legacy, "Preset assignment switched solver");
        for (const auto solver : {MotionSolver::XPBD, MotionSolver::Legacy, MotionSolver::VBD})
        {
            choose(2, "##Solver", MotionSolverNames[static_cast<unsigned>(solver)]);
            Check(ui.edited && !rig->PhysicsSettings(2).SameSimulation(expected), "Changing solver retained the old state");
            expected.solver = solver;
            Check(rig->PhysicsSettings(2) == expected && rig->PhysicsSettings(0) == inherited &&
                  rig->secondaryMotion == inherited, "Selecting a solver changed unrelated settings");
        }
        choose(2, "##Solver", "VBD");
        Check(!ui.edited, "Selecting the active solver created an undo entry");
        ui.Click(inspector, "##SectionPhysicsWeight", NullSceneEntity, trim);
        Check(rig->sectionMotionWeights.size() == 1 && rig->sectionMotionWeights.count(2) &&
              std::abs(rig->sectionMotionWeights.at(2) - .5f) < .03f && rig->PhysicsSettings(2) == expected,
              "Adjusting a section weight changed the preset or another section");
        const auto weights = rig->sectionMotionWeights;
        choose(2, "##SectionMotionSource", "Animation");
        choose(2, "##SectionMotionSource", "Physics");
        Check(rig->sectionMotionWeights == weights && rig->PhysicsSettings(2) == expected,
              "Switching sources lost local settings or the physics weight");
        ui.Click(inspector, "##MeshSection", NullSceneEntity, trim);

        ui.Click(inspector, "##MeshSection", NullSceneEntity, scope(0));
        ui.Click(inspector, "Use matching preset", NullSceneEntity, scope(0));
        choose(0, "##Solver", "XPBD");
        Check(rig->sectionPhysics.size() == 2 && rig->PhysicsSettings(0).solver == MotionSolver::XPBD &&
              rig->PhysicsSettings(2) == expected && rig->PhysicsSettings(1) == inherited,
              "Different sections with the same material shared a simulation override");
        ui.Click(inspector, "Reset to inherited", NullSceneEntity, scope(0));
        Check(rig->sectionPhysics.size() == 1 && rig->PhysicsSettings(0) == inherited &&
              rig->PhysicsSettings(2) == expected && rig->sectionMotionWeights == weights &&
              rig->secondaryMotion == inherited, "Restoring one section affected another section or the defaults");
        ui.Click(inspector, "##MeshSection", NullSceneEntity, scope(0));

        // Neither a recognized group name nor a visible material batch should be required to author a section.
        const auto accessory = scope(3);
        ui.Click(inspector, "##MeshSection", NullSceneEntity, accessory);
        ui.Click(inspector, "Use matching preset", NullSceneEntity, accessory);
        choose(3, "##BodyResponse", "Soft");
        choose(3, "##ClothResponse", "Light");
        Check(rig->PhysicsSettings(3).chest.damping == .16f && rig->PhysicsSettings(3).thigh.frequency == 5.2f &&
              rig->PhysicsSettings(3).train.frequency == 2.1f && rig->PhysicsSettings(3).skirt.frequency == 2.45f,
              "Unclassified section did not allow body and cloth tuning");
        choose(3, "##BodyResponse", "Soft");
        Check(!ui.edited, "Reapplying an active response created an undo entry");
        choose(3, "##Garment", "Realtime");
        choose(3, "##Fabric", "Denim");
        const auto local = rig->PhysicsSettings(3);
        Check(local.garment == GarmentMode::Realtime && local.fabric == GarmentFabric::Denim &&
              local.quality == MotionQuality::Near && rig->PhysicsSettings(2) == expected,
              "Unclassified section could not configure its own garment");
        ui.Click(inspector, "##MeshSection", NullSceneEntity, accessory);
        ui.Click(inspector, "##MeshSection", NullSceneEntity, scope(4));
        ui.Click(inspector, "Use matching preset", NullSceneEntity, scope(4));
        choose(4, "##Solver", "XPBD");
        Check(rig->PhysicsSettings(4).solver == MotionSolver::XPBD && rig->PhysicsSettings(3) == local &&
              rig->PhysicsSettings(2) == expected && rig->secondaryMotion == inherited,
              "An unpaired outline section could not be configured independently");
        ui.Click(inspector, "##MeshSection", NullSceneEntity, scope(4));
        ui.Click(inspector, "Animation Mesh Sections", fresh, 0, "Animation Section headings");
        ui.Click(inspector, "Mesh Sections", fresh, 0, "Section headings");
        ui.ControlCenter(inspector, "##Material", NullSceneEntity, rigBody, "Section properties");
        ui.Click(inspector, "##PropertyFilter", fresh);
        ui.ReplaceText("Quality");
        ui.ControlCenter(inspector, "##Quality", NullSceneEntity, trim);
        ui.Click(inspector, "##PropertyFilter", fresh);
        ui.ReplaceText("XPBD");
        ui.ControlCenter(inspector, "##Solver", NullSceneEntity, trim);
        ui.Click(inspector, "##PropertyFilter", fresh);
        ui.ReplaceText("");
        checkHidden(ImHashStr("##Quality", 0, trim), "Filtering changed the saved animation section expansion state");
    }
    const SceneEntity twin = ui.registry.CreateEntity("Second rig");
    ui.registry.Add<SkeletalMeshComponent>(twin).asset = rig->asset;
    ui.panels.SetSelection({overlap, twin, fresh});
    ui.Click(inspector, "Bone pose", fresh, 0, "Pose headings");
    const ImGuiID poseScope = ImHashStr("Bone pose", 0, rigScope);
    ui.Click(inspector, "##Bone", NullSceneEntity, poseScope, "Pose properties");
    ImGuiWindow* boneMenu = ui.OpenPopup();
    ui.Click(boneMenu, "Spine", NullSceneEntity, ImHashStr("Spine", 0, boneMenu->ID));
    const ImGuiID poseFields = ImHashStr("Pose properties", 0, poseScope);
    const ImGuiID rotations = ImHashStr("##Rotation", 0, poseFields);
    const int axis = 1;
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    ui.Click(inspector, "", NullSceneEntity, ImHashData(&axis, sizeof(axis), rotations));
    ui.ReplaceText("18");
    Check(rig->boneRotations.count("Spine") && std::abs(rig->boneRotations.at("Spine").y - 18.f) < .001f &&
          ui.registry.TryGet<SkeletalMeshComponent>(twin)->boneRotations == rig->boneRotations &&
          ui.registry.TryGet<StaticMeshComponent>(overlap), "Local pose edit lost the selected bone or rig");
    ui.Click(inspector, "Reset bone", NullSceneEntity, poseScope, "Pose properties");
    Check(rig->boneRotations.empty() && ui.registry.TryGet<SkeletalMeshComponent>(twin)->boneRotations.empty(),
          "Reset bone left stale pose offsets");
    const SceneEntity light = ui.registry.CreateEntity("Aimed light");
    const DirectionalLightComponent& sun = ui.registry.Add<DirectionalLightComponent>(light);
    ui.panels.SetSelection({fresh, light});
    const int lightOwner = static_cast<int>(light);
    const ImGuiID lightScope = ImHashStr("Directional", 0, ImHashData(&lightOwner, sizeof(lightOwner), inspector->ID));
    const ImGuiID lightFields = ImHashStr("Light properties", 0, lightScope);
    ui.Click(inspector, "##LightShadows", NullSceneEntity, lightFields);
    Check(!sun.castsShadow, "Directional light shadow checkbox did not change its component");
    const ImGuiID directionFields = ImHashStr("##Direction", 0, lightFields);
    const int xAxis = 0;
    const glm::vec3 expectedLocal = sun.LocalRay();
    glm::vec3 expectedWorld = glm::normalize(expectedLocal);
    expectedWorld.x = -.45f;
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    ui.Click(inspector, "", NullSceneEntity, ImHashData(&xAxis, sizeof(xAxis), directionFields));
    ui.ReplaceText("-0.45");
    glm::quat gizmoRotation;
    Check(ui.registry.TryGetLightAimRotation(light, gizmoRotation) &&
          glm::length(gizmoRotation * glm::vec3(0, 0, 1) - glm::normalize(expectedWorld)) < .001f &&
          sun.LocalRay() == expectedLocal && ui.registry.TryGet<TransformComponent>(light)->rotationDegrees != glm::vec3(0) &&
          ui.registry.TryGet<TransformComponent>(fresh)->rotationDegrees == glm::vec3(0),
          "The light inspector did not rotate the light and its local axes independently of a selected mesh");
    ui.Click(toolbar, "Add entity");
    ui.Click(ui.OpenPopup(), "World Environment");
    const auto environmentId = ui.panels.GetSelectedEntity();
    Check(ui.registry.GetActiveEnvironment() == environmentId, "Add menu did not create an active environment");
    ui.Click(inspector, "##SceneColor", environmentId, 0, "Environment properties");
    auto* formatPopup = ui.OpenPopup();
    const int compactFormat = int(SceneColorFormat::R11G11B10Float);
    ui.Click(formatPopup, "HDR (R11G11B10F)", NullSceneEntity,
             ImHashData(&compactFormat, sizeof(compactFormat), formatPopup->ID));
    Check(ui.registry.GetRenderSettings().sceneColor == SceneColorFormat::R11G11B10Float, "Scene color edit missed the environment");
    ui.Click(toolbar, "Add entity");
    ui.Click(ui.OpenPopup(), "Post Process Volume");
    const SceneEntity volumeId = ui.panels.GetSelectedEntity();
    const auto* volume = ui.registry.TryGet<PostProcessVolumeComponent>(volumeId);
    Check(volume && !volume->unbound, "Add menu did not create a local post-process box");
    ui.Click(inspector, "##Unbound", volumeId, 0, "Volume properties");
    ui.Click(inspector, "##ToneMapping", volumeId, 0, "Volume properties");
    Check(volume->unbound && volume->settings.toneMapping, "Volume edits did not reach the component");
    ui.panels.SelectEntity(fresh);
    for (ImGuiWindow* focus : {hierarchy, viewport, inspector, content})
    {
        io.AddKeyEvent(ImGuiMod_Ctrl, true);
        io.AddKeyEvent(ImGuiKey_B, true);
        ui.Frame(focus, focus->ID);
        const std::filesystem::path expected = focus == content ? std::filesystem::path{} : std::filesystem::path(rig->asset);
        Check(ui.actions.browseMesh == expected && !ui.actions.edited,
              "Browse to selected mesh did not respect the focused panel and selected asset");
        io.AddKeyEvent(ImGuiKey_B, false);
        io.AddKeyEvent(ImGuiMod_Ctrl, false);
        ui.Frame();
    }
        const SceneEntity unassigned = ui.registry.CreateEntity("Unassigned mesh");
        ui.registry.Add<StaticMeshComponent>(unassigned);
        ui.panels.SelectEntity(unassigned);
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    io.AddKeyEvent(ImGuiKey_B, true);
    ui.Frame(viewport, viewport->ID);
        Check(ui.actions.browseMesh.empty(), "An unassigned mesh selected an unrelated asset");
    io.AddKeyEvent(ImGuiKey_B, false);
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    ui.Frame();
    ui.panels.SelectEntity(light);
    io.AddKeyEvent(ImGuiMod_Ctrl, true);
    io.AddKeyEvent(ImGuiKey_B, true);
    ui.Frame(hierarchy, sceneRoot);
    Check(ui.actions.browseMesh.empty(), "Browsing a selected light opened an unrelated mesh");
    io.AddKeyEvent(ImGuiKey_B, false);
    io.AddKeyEvent(ImGuiMod_Ctrl, false);
    ui.Frame();
    for (ImGuiWindow* focus : {hierarchy, content, viewport})
    {
        io.AddKeyEvent(ImGuiKey_G, true);
        ui.Frame(focus, focus->ID);
        Check(ui.actions.toggleGameView == (focus == viewport) && !ui.actions.edited,
              "Game View shortcut changed the scene or ran outside its viewport");
        io.AddKeyEvent(ImGuiKey_G, false);
        ui.Frame();
    }
    const SceneEntity shortcutTarget = ui.registry.CreateEntity("Shortcut target");
    ui.panels.SelectEntity(shortcutTarget);
    ui.Frame();
    const EditorShortcuts& shortcuts = ui.documentState.shortcuts;
    const std::size_t beforeShortcuts = ui.registry.GetEntities().size();
    for (EditorShortcut action : {EditorShortcut::Rename, EditorShortcut::Delete, EditorShortcut::Duplicate,
                                  EditorShortcut::RefreshContent, EditorShortcut::Cut, EditorShortcut::Paste})
    {
        const ImGuiKeyChord chord = shortcuts.Get(action);
        const ImGuiKey key = static_cast<ImGuiKey>(chord & ~ImGuiMod_Mask_);
        if (chord & ImGuiMod_Ctrl) { io.AddKeyEvent(ImGuiMod_Ctrl, true); }
        io.AddKeyEvent(key, true);
        ui.Frame(content, content->GetID("Mask.png"));
        const bool assetAction = action != EditorShortcut::Cut && action != EditorShortcut::Paste;
        Check(ui.actions.contentShortcut.has_value() == assetAction && (!assetAction ||
              (ui.actions.contentShortcut->action == action && !ui.actions.contentShortcut->fromViewer)) &&
              !ui.actions.edited && ui.registry.IsValid(shortcutTarget) && ui.registry.GetEntities().size() == beforeShortcuts,
              "Content Browser keyboard focus changed an entity or routed the wrong action");
        io.AddKeyEvent(key, false);
        if (chord & ImGuiMod_Ctrl) { io.AddKeyEvent(ImGuiMod_Ctrl, false); }
        ui.Frame();
    }
    Check(ui.documentState.shortcuts.Assign(EditorShortcut::Rename, ImGuiKey_F7), "Cannot customize Rename");
    io.AddKeyEvent(ImGuiKey_F7, true);
    ui.Frame(content, content->GetID("Mask.png"));
    Check(ui.actions.contentShortcut && ui.actions.contentShortcut->action == EditorShortcut::Rename,
          "The Content Browser ignored the customized Rename binding");
    io.AddKeyEvent(ImGuiKey_F7, false);
    ui.showSearch = true;
    ui.Frame();
    ui.Click(content, "##ShortcutSearch");
    io.AddKeyEvent(ImGuiKey_Delete, true);
    ui.Frame();
    Check(!ui.actions.contentShortcut && !ui.actions.edited && ui.registry.IsValid(shortcutTarget),
          "Typing in the content search field triggered Delete");
    io.AddKeyEvent(ImGuiKey_Delete, false);
    io.AddKeyEvent(ImGuiKey_Escape, true);
    ui.Frame();
    io.AddKeyEvent(ImGuiKey_Escape, false);
    ui.Frame();
    io.AddKeyEvent(ImGuiKey_Delete, true);
    ui.Frame(hierarchy, sceneRoot);
    Check(!ui.actions.contentShortcut && ui.actions.edited && !ui.registry.IsValid(shortcutTarget),
          "Delete did not return to the scene after keyboard focus moved to the Outliner");
    io.AddKeyEvent(ImGuiKey_Delete, false);
    ui.Frame();
    std::puts("Editor scene panel input tests passed");
    std::fflush(stdout);
    return 0;
}
