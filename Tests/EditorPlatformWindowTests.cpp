#include "Editor/MikuEditorModule.h"
#include "Engine/AssetManagement/ImageDecoder.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/World/World.h"
#include "Foundation/Log/Log.h"
#include <imgui_internal.h>
#include <Windows.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

static bool Failed(const char* step)
{
    std::fprintf(stderr, "Native editor viewport test failed: %s\n", step);
    return false;
}

static bool DisplaysPreview(const ImDrawList& list)
{
    for (const ImDrawCmd& command : list.CmdBuffer)
    {
        if (command.ElemCount && !command.TexRef._TexData && command.TexRef.GetTexID() != ImTextureID_Invalid) { return true; }
    }
    return false;
}

static ImRect SelectionBounds(const MIKU::MikuEditor& editor)
{
    // Framing needs projected geometry even where it extends beyond the clipped viewport image.
    ImRect rect;
    if (!editor.GetSelectionScreenBounds(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y))
    { return {FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX}; }
    return rect;
}

static bool PressKey(MIKU::MikuEditor& editor, ImGuiKey key)
{
    ImGuiIO& io = ImGui::GetIO();
    io.AddKeyEvent(key, true);
    const bool pressed = editor.Tick(false);
    io.AddKeyEvent(key, false);
    return pressed && editor.Tick(false);
}

static bool ClickAndFrame(MIKU::MikuEditor& editor, ImGuiWindow* window, ImVec2 point, ImRect* beforeFocus)
{
    // Inject only into this ImGui context after platform polling, leaving the OS cursor untouched.
    ImGuiContextHook hook{};
    hook.Type = ImGuiContextHookType_NewFramePre;
    hook.UserData = &point;
    hook.Callback = [](ImGuiContext* ctx, ImGuiContextHook* h) {
        const ImVec2 pos = *static_cast<ImVec2*>(h->UserData);
        ctx->IO.AddMouseViewportEvent(ImGui::GetMainViewport()->ID);
        ctx->IO.AddMousePosEvent(pos.x, pos.y);
    };
    ImGuiContext* context = ImGui::GetCurrentContext();
    const ImGuiID hookId = ImGui::AddContextHook(context, &hook);
    ImGuiIO& io = ImGui::GetIO();
    const bool trickle = io.ConfigInputTrickleEventQueue;
    io.ConfigInputTrickleEventQueue = false;
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    const bool clicked = editor.Tick(false);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    const bool selected = clicked && editor.Tick(false) && context->HoveredWindow == window &&
                          (!beforeFocus || context->NavWindow == window);
    bool released = true;
    if (selected && beforeFocus)
    {
        *beforeFocus = SelectionBounds(editor);
        released = PressKey(editor, ImGuiKey_F);
    }
    io.ConfigInputTrickleEventQueue = trickle;
    ImGui::RemoveContextHook(context, hookId);
    return selected && released;
}

static constexpr const char* portraitMesh = "Characters/BreathYou/BreathYou-Skeletal.gltf";

static MIKU::SceneEntity FindCharacter(const MIKU::MikuEditor& editor, const std::string& asset,
                                       const std::string& clip = {})
{
    const auto* world = editor.GetWorld();
    if (!world) { return MIKU::NullSceneEntity; }
    const auto& registry = world->GetEntityRegistry();
    for (const auto entity : world->GetPersistentLevel().GetEntities())
    {
        const auto* mesh = registry.GetMesh(entity);
        if (!mesh || mesh->asset != asset) { continue; }
        if (clip.empty()) { return entity; }
        const auto* rig = registry.TryGet<MIKU::SkeletalMeshComponent>(entity);
        if (rig && rig->animationClip == clip) { return entity; }
    }
    return MIKU::NullSceneEntity;
}

static bool SelectOutlinerEntity(MIKU::MikuEditor& editor, MIKU::SceneEntity entity, ImRect* beforeFocus = nullptr)
{
    if (entity == MIKU::NullSceneEntity) { return Failed("find entity in the active world"); }
    ImGuiWindow* viewport = ImGui::FindWindowByName("Viewport");
    ImGuiWindow* outliner = ImGui::FindWindowByName("Outliner");
    if (!viewport || !outliner || outliner->DC.ChildWindows.empty()) { return Failed("locate scene tree"); }
    ImGuiWindow* tree = outliner->DC.ChildWindows.front();
    // Each expanded ancestor contributes an ID scope. Use live handles, including their generations.
    const auto& registry = editor.GetWorld()->GetEntityRegistry();
    std::vector<int> path;
    for (auto node = entity; node != MIKU::NullSceneEntity; node = registry.GetParent(node))
    { path.push_back(static_cast<int>(node)); }
    ImGuiID scope = tree->GetID("Scene root");
    for (auto id = path.rbegin(); id != path.rend(); ++id)
    {
        scope = ImHashData(&*id, sizeof(int), scope);
        if (id + 1 != path.rend()) { tree->StateStorage.SetInt(ImHashStr("##Entity", 0, scope), 1); }
    }
    const ImGuiID row = ImHashStr("##Entity", 0, scope);
    ImGui::FocusWindow(tree);
    ImGui::SetFocusID(row, tree);
    if (!editor.Tick(false) || !ImGui::GetCurrentContext()->NavIdIsAlive ||
        ImGui::GetCurrentContext()->NavId != row) { return Failed("locate entity row"); }
    ImRect rect = ImGui::WindowRectRelToAbs(tree, tree->NavRectRel[ImGuiNavLayer_Main]);
    if (!tree->InnerClipRect.Contains(rect.GetCenter()))
    {
        ImGui::ScrollToRect(tree, rect, ImGuiScrollFlags_AlwaysCenterY);
        if (!editor.Tick(false) || ImGui::GetCurrentContext()->NavId != row) { return Failed("scroll to entity row"); }
        rect = ImGui::WindowRectRelToAbs(tree, tree->NavRectRel[ImGuiNavLayer_Main]);
    }
    if (!tree->InnerClipRect.Contains(rect.GetCenter())) { return Failed("entity row outside the tree"); }
    return ClickAndFrame(editor, tree, rect.GetCenter(), beforeFocus) || Failed("select entity in Outliner");
}

static bool CheckOutlinerFocus(MIKU::MikuEditor& editor, bool portrait)
{
    // BreathYou starts with a cropped portrait. In MotionStudy the second character starts on the right.
    ImRect before;
    const auto entity = FindCharacter(editor, portraitMesh, portrait ? "" : "Animations/Wave.anim");
    if (!SelectOutlinerEntity(editor, entity, &before)) { return false; }
    ImGuiWindow* viewport = ImGui::FindWindowByName("Viewport");
    const ImRect image = viewport->InnerRect;
    const auto offCenter = [&](const ImRect& bounds) {
        return std::abs(bounds.GetCenter().x - image.GetCenter().x) > image.GetWidth() * .05f;
    };
    if (before.IsInverted() || (portrait ? image.Contains(before) : !offCenter(before)))
    { return Failed("select character with pointer and focus in Outliner"); }
    const ImRect after = SelectionBounds(editor);
    if (after.IsInverted() || !image.Contains(after) ||
        (portrait ? after.GetHeight() >= before.GetHeight() : offCenter(after)))
    {
        for (const auto& area : {viewport->InnerRect, before, after})
        { std::fprintf(stderr, "Bounds (%.1f, %.1f) to (%.1f, %.1f)\n", area.Min.x, area.Min.y, area.Max.x, area.Max.y); }
        return Failed("F in Outliner did not frame the entire selected character");
    }
    std::puts("F in the Outliner framed the selected character while the pointer stayed on its row.");
    return true;
}

static bool CaptureMeshSelection(MIKU::MikuEditor& editor, const std::filesystem::path& output, bool staticMesh)
{
    ImGuiWindow* viewport = ImGui::FindWindowByName("Viewport");
    if (!viewport) { return Failed("locate viewport"); }
    ImGui::FocusWindow(viewport);
    // Select mode keeps the transform gizmo out of the image. Immersive mode gives the mesh the whole window.
    if (!PressKey(editor, ImGuiKey_Q) || !PressKey(editor, ImGuiKey_F11) || !editor.Tick(false))
    { return Failed("enter immersive selection mode"); }
    viewport = ImGui::FindWindowByName("###ImmersiveViewport");
    if (!viewport || !viewport->Active || !SelectionBounds(editor).IsInverted())
    { return Failed("start with an empty viewport selection"); }

    // Click the character in the initial portrait. Selection updates on release, after that frame's render.
    const ImRect image = viewport->InnerRect;
    const ImVec2 point{image.Min.x + (staticMesh ? .68f : .50f) * image.GetWidth(),
                       image.Min.y + (staticMesh ? .34f : .42f) * image.GetHeight()};
    if (!ClickAndFrame(editor, viewport, point, nullptr) || SelectionBounds(editor).IsInverted())
    { return Failed("pick the character in the viewport"); }
    if (!editor.Tick(true)) { return Failed("capture mesh selection"); }

    // Inspect the actual composited image. The outline should span the mesh, well away from toolbar icons.
    const MIKU::DecodedImage capture(output);
    if (!capture.Data()) { return Failed("read selection capture"); }
    const int width = capture.GetWidth(), height = capture.GetHeight();
    int rows = 0;
    for (int y = height / 8; y < height; ++y)
    {
        int hits = 0;
        for (int x = width / 8; x < width * 7 / 8; ++x)
        {
            const auto* pixel = capture.Data() + (size_t(y) * width + x) * 4;
            if (pixel[0] >= 235 && std::abs(pixel[1] - 164) <= 18 && std::abs(pixel[2] - 48) <= 24) { ++hits; }
        }
        if (hits >= 2) { ++rows; }
    }
    if (rows < height / 4) { return Failed("missing orange mesh outline in viewport pixels"); }
    if (!staticMesh)
    {
        // Only the studio portrait has an empty background. Feisi's stage is selectable geometry.
        const ImVec2 empty{image.Min.x + .08f * image.GetWidth(), image.Min.y + .14f * image.GetHeight()};
        if (!ClickAndFrame(editor, viewport, empty, nullptr) || !SelectionBounds(editor).IsInverted())
        { return Failed("clear mesh selection by clicking the background"); }
    }
    return true;
}

static bool CaptureStageSelection(MIKU::MikuEditor& editor, const std::filesystem::path& output)
{
    const auto stage = FindCharacter(editor, "Environments/CinderellaStage/CinderellaStage.gltf");
    if (!SelectOutlinerEntity(editor, stage) || !editor.Tick(true)) { return Failed("select Shore and water"); }
    const MIKU::DecodedImage capture(output);
    auto* viewport = ImGui::FindWindowByName("Viewport");
    if (!capture.Data() || !viewport) { return Failed("read stage selection capture"); }
    // The stage spans the horizon. Its attached sky surrounds the camera, so including
    // both in the silhouette would eliminate the orange line across the viewport.
    ImRect bounds = viewport->InnerRect;
    const auto origin = ImGui::GetMainViewport()->Pos;
    bounds.Translate(ImVec2(-origin.x, -origin.y));
    bounds.ClipWith(ImRect(0, 0, float(capture.GetWidth()), float(capture.GetHeight())));
    int columns = 0;
    for (int x = int(bounds.Min.x); x < int(bounds.Max.x); ++x)
    {
        for (int y = int(bounds.Min.y + bounds.GetHeight() / 5); y < int(bounds.Max.y); ++y)
        {
            const auto* pixel = capture.Data() + (size_t(y) * capture.GetWidth() + x) * 4;
            if (pixel[0] >= 252 && std::abs(pixel[1] - 164) <= 3 && std::abs(pixel[2] - 48) <= 3)
            { ++columns; break; }
        }
    }
    std::printf("Shore and water outline covers %d of %d viewport columns.\n", columns, int(bounds.GetWidth()));
    return (bounds.GetWidth() > 0 && columns > bounds.GetWidth() / 4) || Failed("missing stage silhouette");
}

static bool CaptureCameraPreview(MIKU::MikuEditor& editor, const std::filesystem::path& output)
{
    auto* viewport = ImGui::FindWindowByName("Viewport");
    if (!viewport) { return Failed("locate camera preview viewport"); }
    const auto& registry = editor.GetWorld()->GetEntityRegistry();
    const auto camera = [&](const char* name) {
        for (const auto entity : registry.GetEntities())
        {
            const auto* label = registry.TryGet<MIKU::NameComponent>(entity);
            if (label && label->name == name && registry.TryGet<MIKU::CameraComponent>(entity)) { return entity; }
        }
        return MIKU::NullSceneEntity;
    };
    // Scene images use external SRVs. Toolbar icons and text are drawn from the font atlas or as geometry.
    struct Image { ImTextureID id; ImRect bounds; };
    const auto images = [&]() {
        std::vector<Image> result;
        const auto& list = *viewport->DrawList;
        for (const auto& cmd : list.CmdBuffer)
        {
            if (!cmd.ElemCount || cmd.TexRef._TexData || cmd.TexRef.GetTexID() == ImTextureID_Invalid) { continue; }
            ImRect bounds{FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX};
            for (unsigned i = 0; i < cmd.ElemCount; ++i)
            { bounds.Add(list.VtxBuffer[cmd.VtxOffset + list.IdxBuffer[cmd.IdxOffset + i]].pos); }
            result.push_back({cmd.TexRef.GetTexID(), bounds});
        }
        return result;
    };
    const auto initial = images();
    if (initial.size() != 1 || !SelectOutlinerEntity(editor, camera("Portrait")) || images().size() != 2 ||
        !SelectOutlinerEntity(editor, camera("Full body")) || !editor.Tick(false))
    { return Failed("show and switch the selected camera"); }
    const auto views = images();
    if (views.size() != 2 || views.front().id != initial.front().id || views.front().id == views.back().id)
    { return Failed("camera preview must leave the main target intact"); }
    const auto main = views.front().bounds, preview = views.back().bounds;
    const float fraction = preview.GetWidth() / main.GetWidth();
    if (!main.Contains(preview) || preview.Min.x < main.GetCenter().x || preview.Min.y < main.GetCenter().y ||
        fraction < .24f || fraction > .36f || std::abs(fraction - preview.GetHeight() / main.GetHeight()) > .01f)
    { return Failed("camera preview framing and bottom-right placement"); }
    if (!ClickAndFrame(editor, viewport, preview.GetCenter(), nullptr) || images().size() != 2)
    { return Failed("camera preview let a click reach the scene"); }
    ImGui::FocusWindow(viewport);
    if (!PressKey(editor, ImGuiKey_G) || images().size() != 1 ||
        !PressKey(editor, ImGuiKey_G) || images().size() != 2 || !editor.Tick(true))
    { return Failed("hide the camera preview in Game View and restore it"); }
    const MIKU::DecodedImage capture(output);
    if (!capture.Data()) { return Failed("read the camera preview capture"); }
    const auto* window = ImGui::GetMainViewport();
    const auto sample = [&](ImRect rect, float u, float v) {
        const int x = int((rect.Min.x + u * rect.GetWidth() - window->Pos.x) * capture.GetWidth() / window->Size.x);
        const int y = int((rect.Min.y + v * rect.GetHeight() - window->Pos.y) * capture.GetHeight() / window->Size.y);
        if (x < 0 || x >= capture.GetWidth() || y < 0 || y >= capture.GetHeight()) { return 0; }
        return int(capture.Data()[(size_t(y) * capture.GetWidth() + x) * 4]);
    };
    int low = 255, high = 0, different = 0;
    for (int y = 1; y < 20; ++y)
    {
        for (int x = 1; x < 20; ++x)
        {
            const int value = sample(preview, x / 20.f, y / 20.f);
            low = (std::min)(low, value);
            high = (std::max)(high, value);
            different += std::abs(value - sample(main, x / 20.f, y / 20.f)) > 20;
        }
    }
    if (high - low < 60 || different < 15) { return Failed("preview is blank or repeats the main image"); }
    return (SelectOutlinerEntity(editor, registry.GetActiveCamera()) && images().size() == 1) ||
           Failed("hide redundant preview when already looking through this camera");
}

static bool CheckMapSwitch(MIKU::MikuEditor& editor, const std::string& projectFile)
{
    namespace fs = std::filesystem;
    const auto project = MIKU::ProjectDescriptor::ReadMetadata(fs::u8path(projectFile));
    if (!project || FindCharacter(editor, portraitMesh, "Animations/Wave.anim") == MIKU::NullSceneEntity)
    { return Failed("start from MotionStudy.map"); }
    ImGuiWindow* assets = nullptr;
    for (auto* window : ImGui::GetCurrentContext()->Windows)
    {
        if (window->Active && std::string_view(window->Name).find("##Assets") != std::string_view::npos)
        { assets = window; break; }
    }
    if (!assets) { return Failed("locate Content Browser asset pane"); }
    const auto path = fs::canonical(project->contentDirectory / "Scenes/Feisi.map").u8string();
    const auto scope = ImHashStr(path.c_str(), 0, assets->GetID("##Thumbnails"));
    const auto id = ImHashStr("##Asset", 0, scope);
    ImGui::FocusWindow(assets);
    ImGui::SetFocusID(id, assets);
    if (!editor.Tick(false) || !ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != id)
    { return Failed("locate Feisi.map by its actual asset tile ID"); }
    auto tile = ImGui::WindowRectRelToAbs(assets, assets->NavRectRel[ImGuiNavLayer_Main]);
    if (!assets->InnerClipRect.Contains(tile.GetCenter()))
    {
        ImGui::ScrollToRect(assets, tile, ImGuiScrollFlags_AlwaysCenterY);
        if (!editor.Tick(false)) { return Failed("scroll to Feisi.map"); }
        tile = ImGui::WindowRectRelToAbs(assets, assets->NavRectRel[ImGuiNavLayer_Main]);
    }
    if (!ClickAndFrame(editor, assets, tile.GetCenter(), nullptr) ||
        FindCharacter(editor, portraitMesh, "Animations/Wave.anim") == MIKU::NullSceneEntity)
    { return Failed("single click changed the map"); }

    // A native timer fires on the UI thread only if the loading loop continues to dispatch messages.
    struct Observation { HWND owner; int percent; bool regressed; };
    static thread_local Observation progress{};
    progress = {static_cast<HWND>(ImGui::GetMainViewport()->PlatformHandleRaw), -1, false};
    const auto timer = SetTimer(nullptr, 0, 10, [](HWND, UINT, UINT_PTR, DWORD) {
        HWND overlay = FindWindowExW(progress.owner, nullptr, L"MikuEditor.LoadingOverlay", nullptr);
        if (!overlay || !IsWindowVisible(overlay)) { return; }
        wchar_t title[256]{};
        GetWindowTextW(overlay, title, static_cast<int>(std::size(title)));
        if (!std::wcsstr(title, L"Feisi.map")) { return; }
        wchar_t* end = nullptr;
        const int value = static_cast<int>(std::wcstol(title, &end, 10));
        if (!end || *end != L'%') { return; }
        if (value < progress.percent || value > 100) { progress.regressed = true; }
        progress.percent = value;
    });
    if (!timer) { return Failed("monitor the map progress window"); }
    const bool clicked = ClickAndFrame(editor, assets, tile.GetCenter(), nullptr);
    KillTimer(nullptr, timer);
    if (!clicked || !editor.Tick(false)) { return Failed("double-click the Feisi.map tile"); }
    if (progress.percent <= 0 || progress.regressed ||
        FindWindowExW(progress.owner, nullptr, L"MikuEditor.LoadingOverlay", nullptr))
    { return Failed("display measurable map progress while pumping events and close the overlay on completion"); }
    const auto character = FindCharacter(editor, "Characters/Feisi/Feisi-Skeletal.gltf");
    if (character == MIKU::NullSceneEntity || FindCharacter(editor, portraitMesh) != MIKU::NullSceneEntity ||
        !SelectOutlinerEntity(editor, character) || !editor.Tick(true) || SelectionBounds(editor).IsInverted())
    { return Failed("show the new world in Outliner and render its selected character"); }
    for (const auto& record : MIKU::Log::GetHistory()->last_raw())
    {
        const std::string_view message(record.payload.data(), record.payload.size());
        if (message.find("Scene load finished") != message.npos && message.find("Feisi.map") != message.npos)
        {
            std::printf("MotionStudy -> Feisi via Content Browser, observed %d%% during import, verified Outliner and Output Log.\n",
                        progress.percent);
            return true;
        }
    }
    return Failed("publish map load completion to Output Log");
}

bool CaptureEditorPanel(std::string projectFile, std::string output, std::wstring_view mode)
{
    // Frame-limited sessions skip the user's layout, recent files and autosave.
    const bool textures = mode == L"--capture-textures";
    const bool groups = mode == L"--capture-mesh-groups";
    const bool camera = mode == L"--capture-camera";
    const bool mapSwitch = mode == L"--map-switch";
    const bool staticMesh = mode == L"--capture-static-selection";
    const bool stage = mode == L"--capture-stage-selection";
    std::vector<std::string> options = {"EditorScenePanelsTests", "--project", std::move(projectFile), "--map",
        mapSwitch ? "Scenes/MotionStudy.map" : (groups || textures || camera || stage) ? "Scenes/Cinderella.map" :
        staticMesh ? "Scenes/Feisi.map" : "Scenes/BreathYou.map",
        "--frames", "60", "--width", "1280", "--height", "1280", "--capture-ui", output};
    if (mapSwitch) { options.insert(options.end(), {"--inspect", "Scenes"}); }
    std::vector<char*> arguments;
    for (auto& option : options) { arguments.push_back(option.data()); }
    MIKU::MikuEditor editor;
    if (!editor.Init(static_cast<int>(arguments.size()), arguments.data())) { return Failed("initialize panel capture"); }
    const auto advance = [&editor](int frames)
    {
        while (frames-- > 0) { if (!editor.Tick(false)) { return false; } }
        return true;
    };
    if (!advance(4)) { return Failed("prepare editor panels"); }
    if (mapSwitch) { return CheckMapSwitch(editor, options[2]); }
    if (stage) { return CaptureStageSelection(editor, std::filesystem::u8path(output)); }
    if (camera) { return CaptureCameraPreview(editor, std::filesystem::u8path(output)); }
    if (mode == L"--capture-selection" || staticMesh)
    { return CaptureMeshSelection(editor, std::filesystem::u8path(output), staticMesh); }
    const std::string asset = groups ? "Characters/Cinderella/CinderellaEffects-Skeletal.gltf" :
                              textures ? "Characters/Cinderella/Cinderella-Skeletal.gltf" : portraitMesh;
    const auto entity = FindCharacter(editor, asset);
    if (!SelectOutlinerEntity(editor, entity)) { return false; }
    ImGuiWindow* details = ImGui::FindWindowByName("Details");
    if (!details || !details->DockNode) { return Failed("locate Details dock"); }

    // Give the material hierarchy the full height of the captured main window.
    const ImGuiID root = ImGui::DockNodeGetRootNode(details->DockNode)->ID;
    ImGui::DockBuilderRemoveNodeChildNodes(root);
    ImGui::DockBuilderDockWindow(details->Name, root);
    ImGui::DockBuilderFinish(root);
    if (!advance(2)) { return Failed("resize Details dock"); }
    ImGui::FocusWindow(details);
    if (!advance(2) || !details->DockTabIsVisible || details->Viewport != ImGui::GetMainViewport())
    { return Failed("show Details on main viewport"); }

    const ImGuiID mesh = details->GetID(static_cast<int>(entity));
    const ImGuiID meshCategory = ImHashStr("Mesh", 0, ImHashStr("Details categories", 0, mesh));
    int section = 0;
    if (textures)
    {
        const auto* info = editor.GetWorld()->GetAssetManager().FindMeshAsset(asset);
        if (!info) { return Failed("find Cinderella mesh asset"); }
        const auto slot = info->FindSlot("Hair");
        if (!slot) { return Failed("find Hair material slot"); }
        const auto found = std::find(info->sectionSlots.begin(), info->sectionSlots.end(), *slot);
        if (found == info->sectionSlots.end()) { return Failed("find section using the Hair material"); }
        section = static_cast<int>(found - info->sectionSlots.begin());
    }
    const ImGuiID model = ImHashStr(asset.c_str(), 0, mesh);
    const ImGuiID scope = ImHashData(&section, sizeof(section), model);
    const ImGuiID row = ImHashStr("Section properties", 0, scope);
    const ImGuiID heading = ImHashStr("##MeshSection", 0, row);
    const auto activate = [&](ImGuiID control)
    {
        ImGui::SetFocusID(control, details);
        if (!advance(1) || !ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != control)
        { return false; }
        ImGui::ActivateItemByID(control);
        return advance(2);
    };
    if (groups)
    {
        const auto sections = ImHashStr("Mesh Sections", 0, ImHashStr("Section headings", 0, mesh));
        const auto capsules = ImHashStr("##OcclusionCapsules", 0, ImHashStr("Occlusion headings", 0, mesh));
        if (!activate(sections) || details->StateStorage.GetInt(sections) ||
            !activate(capsules) || !details->StateStorage.GetInt(capsules) ||
            !activate(capsules) || !activate(sections) || !details->StateStorage.GetInt(sections))
        { return Failed("toggle independent Mesh Sections and Occlusion capsules groups"); }
        ImGui::GetCurrentContext()->NavCursorVisible = false;
        return advance(6) && editor.Tick(true) && std::filesystem::is_regular_file(std::filesystem::u8path(output));
    }
    if (!activate(meshCategory)) { return Failed("select Mesh category"); }
    if (!activate(heading) || !details->StateStorage.GetInt(heading)) { return Failed("expand mesh section"); }
    if (textures)
    {
        // Hair declares texture inputs both locally and in a shared parameter include.
        if (!activate(ImHashStr("##ShaderParametersGroup", 0, scope))) { return Failed("collapse shader parameters"); }
        const ImGuiID table = ImHashStr("Textures", 0, scope);
        const ImGuiID map = ImHashStr("##Value", 0, ImHashStr("BaseColorMap", 0, table));
        ImGui::SetFocusID(map, details);
        if (!advance(2) || !ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != map)
        { return Failed("locate Hair BaseColorMap in Textures"); }
        ImGui::SetScrollFromPosY(details, details->NavRectRel[ImGuiNavLayer_Main].Min.y, .35f);
    }
    if (mode == L"--capture-section")
    {
        if (!activate(ImHashStr("##ViewSection", 0, row)) || !advance(3)) { return Failed("open Body section #0"); }
        ImGuiWindow* viewer = ImGui::FindWindowByName("Asset Viewer");
        if (!viewer || !viewer->DockTabIsVisible || viewer->Viewport != ImGui::GetMainViewport())
        { return Failed("show section in Asset Viewer"); }

        // Rotate model is a mouse-only InvisibleButton. Probe its hit area inside ImGui, then hide the tooltip.
        ImGuiContext* context = ImGui::GetCurrentContext();
        ImVec2 point = viewer->InnerRect.GetCenter();
        ImGuiContextHook hook{};
        hook.Type = ImGuiContextHookType_NewFramePre;
        hook.UserData = &point;
        hook.Callback = [](ImGuiContext* ctx, ImGuiContextHook* h) {
            const ImVec2 pos = *static_cast<ImVec2*>(h->UserData);
            ctx->IO.AddMouseViewportEvent(ImGui::GetMainViewport()->ID);
            ctx->IO.AddMousePosEvent(pos.x, pos.y);
        };
        const ImGuiID hookId = ImGui::AddContextHook(context, &hook);
        const bool rendered = advance(2) && context->HoveredId == viewer->GetID("Rotate model") &&
                              DisplaysPreview(*viewer->DrawList);
        point = {-FLT_MAX, -FLT_MAX};
        const bool captured = rendered && advance(2) && editor.Tick(true);
        ImGui::RemoveContextHook(context, hookId);
        if (!captured) { return Failed("render Body section #0 in Asset Viewer"); }
    }
    else
    {
        ImGui::GetCurrentContext()->NavCursorVisible = false;
        if (!advance(textures ? 32 : 6) || !editor.Tick(true)) { return Failed("render Details"); }
    }
    if (!std::filesystem::is_regular_file(std::filesystem::u8path(output)))
    { return Failed("write Details capture"); }
    return true;
}

bool CheckNativeEditorWindows(std::string projectFile)
{
    const auto project = MIKU::ProjectDescriptor::Load(std::filesystem::u8path(projectFile));
    std::string options[] = {"EditorScenePanelsTests", "--project", std::move(projectFile), "--frames", "60", "--inspect", "."};
    char* arguments[std::size(options)];
    for (size_t i = 0; i < std::size(options); ++i) { arguments[i] = options[i].data(); }
    MIKU::MikuEditor editor;
    if (!editor.Init(static_cast<int>(std::size(arguments)), arguments)) { return Failed("initialization"); }
    const auto advance = [&editor](int framesToDraw)
    {
        while (framesToDraw-- > 0) { if (!editor.Tick(false)) { return false; } }
        return true;
    };
    if (!advance(4)) { return Failed("initial frames"); }
    if (project)
    {
        const auto map = project->editorStartupMap.filename();
        if ((map == "BreathYou.map" || map == "MotionStudy.map") && !CheckOutlinerFocus(editor, map == "BreathYou.map"))
        { return false; }
    }

    ImGuiViewport* main = ImGui::GetMainViewport();
    HWND owner = static_cast<HWND>(main->PlatformHandleRaw);
    MONITORINFO display{sizeof(MONITORINFO)};
    if (!GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST), &display)) { return Failed("monitor work area"); }
    const RECT& work = display.rcWork;
    const int width = work.right - work.left, height = work.bottom - work.top;
    if (!SetWindowPos(owner, nullptr, work.left, work.top, width / 2, height * 3 / 4, SWP_NOZORDER | SWP_NOACTIVATE) ||
        !advance(6)) { return Failed("main window resize"); }

    ImGuiWindow* viewport = ImGui::FindWindowByName("Viewport");
    if (!viewport || !viewport->DockNode) { return Failed("initial viewport tab"); }
    const ImGuiID originalDock = viewport->DockId;
    ImGui::FocusWindow(viewport);
    const auto press = [&](ImGuiKey key) {
        ImGui::GetIO().AddKeyEvent(key, true);
        if (!advance(1)) { return false; }
        ImGui::GetIO().AddKeyEvent(key, false);
        return advance(3);
    };
    for (ImGuiKey exitKey : {ImGuiKey_F11, ImGuiKey_Escape})
    {
        if (!press(ImGuiKey_F11)) { return Failed("enter immersive view"); }
        ImGuiWindow* full = ImGui::FindWindowByName("###ImmersiveViewport");
        if (!full || !full->Active || full->Viewport != main || full->Size.x != main->Size.x ||
            full->Size.y != main->Size.y || !DisplaysPreview(*full->DrawList))
        { return Failed("immersive viewport fills the main window"); }
        if (!press(exitKey) || full->Active || !viewport->Active || !viewport->DockTabIsVisible ||
            viewport->DockId != originalDock || !DisplaysPreview(*viewport->DrawList))
        { return Failed("restore viewport dock after immersive view"); }
    }
    std::puts("F11 filled the main window. F11 and Escape restored the original viewport dock.");

    ImGuiWindow* details = ImGui::FindWindowByName("Details");
    ImGuiWindow* outliner = ImGui::FindWindowByName("Outliner");
    if (!details || !outliner || !details->DockNode || details->Viewport != main) { return Failed("initial Details dock"); }
    ImGui::SetWindowDock(details, 0, ImGuiCond_Always);
    ImGui::SetWindowPos(details, {static_cast<float>(work.left + width * 3 / 5),
                                  static_cast<float>(work.top + height / 5)}, ImGuiCond_Always);
    ImGui::SetWindowSize(details, {width / 3.f, height / 2.f}, ImGuiCond_Always);
    if (!advance(6) || details->Viewport == main || !details->Viewport->DrawData ||
        !details->Viewport->DrawData->TotalVtxCount) { return Failed("detached draw data"); }
    HWND detached = static_cast<HWND>(details->Viewport->PlatformHandleRaw);
    if (detached == owner || !IsWindowVisible(detached)) { return Failed("visible platform window"); }

    ShowWindow(owner, SW_MINIMIZE);
    const int firstFrame = ImGui::GetFrameCount();
    if (!advance(4) || ImGui::GetFrameCount() != firstFrame + 4 || !IsIconic(owner) ||
        !IsWindowVisible(detached) || IsIconic(detached)) { return Failed("standalone rendering"); }
    ShowWindow(owner, SW_RESTORE);
    if (!advance(4) || !outliner->DockNode) { return Failed("restore main window"); }
    ImGui::DockBuilderDockWindow(details->Name, outliner->DockId);
    if (!advance(6) || details->Viewport != main || details->DockNode != outliner->DockNode ||
        IsWindow(detached)) { return Failed("redocking and native window destruction"); }
    std::puts("Detached Details into a native window, rendered with the main window minimized and redocked.");

    // Enter through the same Window menu and compact dock tab used by the editor.
    ImGuiWindow* menuBar = ImGui::FindWindowByName("##MainMenuBar");
    if (!menuBar) { return Failed("main menu bar"); }
    ImGui::FocusWindow(menuBar);
    ImGui::ActivateItemByID(ImHashStr("Window", 0, menuBar->GetID("##MenuBar")));
    if (!advance(2)) { return Failed("open Window menu"); }
    const ImVector<ImGuiPopupData>& popups = ImGui::GetCurrentContext()->OpenPopupStack;
    if (popups.empty() || !popups.back().Window) { return Failed("Window menu popup"); }
    ImGui::ActivateItemByID(popups.back().Window->GetID("Animation"));
    if (!advance(3)) { return Failed("open Animation from Window menu"); }
    ImGuiWindow* animation = ImGui::FindWindowByName("Animation");
    if (!animation || !animation->Active) { return Failed("active Animation tab"); }

    const float font = ImGui::GetFontSize();
    const float compactFraction = (std::min)(.18f, font * 12.f / main->Size.y);
    const ImGuiID dock = ImGui::DockBuilderSplitNode(outliner->DockId, ImGuiDir_Down, compactFraction, nullptr, nullptr);
    ImGui::DockBuilderDockWindow(animation->Name, dock);
    ImGui::DockBuilderFinish(dock);
    if (!advance(3) || animation->DockId != dock || !animation->DockTabIsVisible || animation->Size.y >= font * 16.f)
    { return Failed("dock compact Animation tab"); }
    ImGui::FocusWindow(animation);
    ImGui::ActivateItemByID(animation->GetID("Expand workspace"));
    if (!advance(4)) { return Failed("expand Animation workspace"); }
    ImGuiWindow* workspace = ImGui::FindWindowByName("Animation workspace###AnimationWorkspaceWindow");
    if (!workspace || !workspace->Active || animation->DockId != dock)
    {
        std::fprintf(stderr, "Animation dock %08X (expected %08X), tab %.0fx%.0f, workspace active %d\n",
                     animation->DockId, dock, animation->Size.x, animation->Size.y, workspace && workspace->Active);
        return Failed("expanded workspace retains original dock");
    }
    const bool hadCharacterPreview = DisplaysPreview(*workspace->DrawList);

    ImGui::SetWindowSize(workspace, {width / 3.f, height / 2.f}, ImGuiCond_Always);
    ImGui::SetWindowPos(workspace, {static_cast<float>(work.left + width * 3 / 5),
                                    static_cast<float>(work.top + height / 6)}, ImGuiCond_Always);
    if (!advance(6) || workspace->Viewport == main || !workspace->Viewport->DrawData ||
        !workspace->Viewport->DrawData->TotalVtxCount || (hadCharacterPreview && !DisplaysPreview(*workspace->DrawList)))
    { return Failed("render Animation outside main viewport"); }
    HWND workspaceHandle = static_cast<HWND>(workspace->Viewport->PlatformHandleRaw);
    RECT workspaceRect{}, ownerRect{};
    if (workspaceHandle == owner || !IsWindowVisible(workspaceHandle) || !GetWindowRect(workspaceHandle, &workspaceRect) ||
        !GetWindowRect(owner, &ownerRect) || workspaceRect.left < ownerRect.right) { return Failed("separate visible Animation HWND"); }

    MONITORINFO workspaceMonitor{sizeof(MONITORINFO)};
    if (!GetMonitorInfoW(MonitorFromWindow(workspaceHandle, MONITOR_DEFAULTTONEAREST), &workspaceMonitor))
    { return Failed("detached Animation monitor"); }
    const auto toggleWorkspaceSize = [&]() {
        ImGui::FocusWindow(workspace);
        ImGui::ActivateItemByID(workspace->GetID("###AnimationWindowSize"));
        return advance(4);
    };
    RECT maximizedRect{}, restoredRect{}, currentOwnerRect{};
    if (!toggleWorkspaceSize() || !GetWindowRect(workspaceHandle, &maximizedRect) ||
        !GetWindowRect(owner, &currentOwnerRect) || !EqualRect(&currentOwnerRect, &ownerRect) ||
        maximizedRect.left > workspaceMonitor.rcWork.left + 1 || maximizedRect.top > workspaceMonitor.rcWork.top + 1 ||
        maximizedRect.right < workspaceMonitor.rcWork.right - 1 || maximizedRect.bottom < workspaceMonitor.rcWork.bottom - 1)
    { return Failed("maximize detached Animation on its monitor without resizing the editor"); }
    if (!toggleWorkspaceSize() || !GetWindowRect(workspaceHandle, &restoredRect) || !EqualRect(&restoredRect, &workspaceRect) ||
        animation->DockId != dock || !workspace->Active)
    { return Failed("restore detached Animation bounds and keep its original dock tab"); }

    ShowWindow(owner, SW_MINIMIZE);
    const int beforeMinimize = ImGui::GetFrameCount();
    if (!advance(3) || !IsIconic(owner) || IsIconic(workspaceHandle) || !IsWindowVisible(workspaceHandle) ||
        ImGui::GetFrameCount() != beforeMinimize + 3 || !workspace->Viewport->DrawData ||
        !workspace->Viewport->DrawData->TotalVtxCount) { return Failed("render detached Animation with main window minimized"); }
    ShowWindow(owner, SW_RESTORE);
    if (!advance(3)) { return Failed("restore main window with detached Animation"); }
    if (!PostMessageW(workspaceHandle, WM_CLOSE, 0, 0)) { return Failed("close the native Animation workspace"); }
    if (!advance(5) || workspace->Active || IsWindow(workspaceHandle) || animation->Viewport != main ||
        animation->DockId != dock || !animation->DockTabIsVisible) { return Failed("return to original Animation dock tab"); }
    std::puts("Expanded Animation from its dock, rendered outside the main window and returned to the original tab.");
    std::fflush(stdout);
    return true;
}
