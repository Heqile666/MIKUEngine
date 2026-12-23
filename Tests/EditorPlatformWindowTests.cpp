#include "Editor/MikuEditorModule.h"
#include "Engine/Animation/GarmentPlayer.h"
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

static bool ClickAndFrame(MIKU::MikuEditor& editor, ImGuiWindow* window, ImVec2 point, ImRect* beforeFocus,
                          bool opensMap = false)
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
    // A double click opens the map on mouse-down. Loading can change window focus
    // before release, so check the hit against the frame that opened the asset.
    const bool hitOnPress = context->HoveredWindow == window;
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    const bool selected = clicked && editor.Tick(false) && (opensMap ? hitOnPress : context->HoveredWindow == window) &&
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

static bool OpenWorkspaceWindow(MIKU::MikuEditor& editor, const char* name)
{
    ImGuiWindow* menuBar = ImGui::FindWindowByName("##MainMenuBar");
    if (!menuBar) { return Failed("main menu bar"); }
    ImGui::FocusWindow(menuBar);
    ImGui::ActivateItemByID(ImHashStr("Window", 0, menuBar->GetID("##MenuBar")));
    if (!editor.Tick(false) || !editor.Tick(false)) { return Failed("open Window menu"); }
    const auto& popups = ImGui::GetCurrentContext()->OpenPopupStack;
    if (popups.empty() || !popups.back().Window) { return Failed("Window menu popup"); }
    ImGui::ActivateItemByID(popups.back().Window->GetID(name));
    for (int i = 0; i < 3; ++i) { if (!editor.Tick(false)) { return Failed("open panel from Window menu"); } }
    ImGuiWindow* panel = ImGui::FindWindowByName(name);
    return (panel && panel->Active) || Failed(name);
}

static bool CheckPlayingPreview(MIKU::MikuEditor& editor, MIKU::SceneEntity character)
{
    const auto* world = editor.GetWorld();
    if (!world->GetBoundAnimation(character) || !world->IsAnimationPlaying(character))
    { return Failed("bind and play the new character's animation"); }
    const float start = world->GetAnimationTime(character);
    for (int i = 0; i < 5; ++i) { if (!editor.Tick(false)) { return Failed("render after switching maps"); } }
    const auto* animation = ImGui::FindWindowByName("Animation");
    const auto* viewport = ImGui::FindWindowByName("Viewport");
    return (world->GetAnimationTime(character) != start && !SelectionBounds(editor).IsInverted() &&
            animation && animation->Active && DisplaysPreview(*animation->DrawList) &&
            viewport && viewport->Active && DisplaysPreview(*viewport->DrawList)) ||
           Failed("advance playback and draw the selected character in both the scene and Animation");
}

static bool SwitchMapTile(MIKU::MikuEditor& editor, const std::filesystem::path& file,
                          const char* originalMesh, int* feisiProgress)
{
    ImGuiWindow* assets = nullptr;
    for (auto* window : ImGui::GetCurrentContext()->Windows)
    {
        if (window->Active && std::string_view(window->Name).find("##Assets") != std::string_view::npos)
        { assets = window; break; }
    }
    if (!assets) { return Failed("locate Content Browser asset pane"); }
    const auto path = std::filesystem::canonical(file).u8string();
    const auto scope = ImHashStr(path.c_str(), 0, assets->GetID("##Thumbnails"));
    const auto id = ImHashStr("##Asset", 0, scope);
    ImGui::FocusWindow(assets);
    ImGui::SetFocusID(id, assets);
    if (!editor.Tick(false) || !ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != id)
    { return Failed("locate map by its actual asset tile ID"); }
    auto tile = ImGui::WindowRectRelToAbs(assets, assets->NavRectRel[ImGuiNavLayer_Main]);
    if (!assets->InnerClipRect.Contains(tile.GetCenter()))
    {
        ImGui::ScrollToRect(assets, tile, ImGuiScrollFlags_AlwaysCenterY);
        if (!editor.Tick(false)) { return Failed("scroll to map tile"); }
        tile = ImGui::WindowRectRelToAbs(assets, assets->NavRectRel[ImGuiNavLayer_Main]);
    }
    if (!ClickAndFrame(editor, assets, tile.GetCenter(), nullptr) ||
        FindCharacter(editor, originalMesh) == MIKU::NullSceneEntity)
    { return Failed("single click changed the map"); }
    if (!feisiProgress)
    { return (ClickAndFrame(editor, assets, tile.GetCenter(), nullptr, true) && editor.Tick(false)) || Failed("double-click the return map"); }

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
    const bool clicked = ClickAndFrame(editor, assets, tile.GetCenter(), nullptr, true);
    KillTimer(nullptr, timer);
    if (!clicked || !editor.Tick(false)) { return Failed("double-click the Feisi.map tile"); }
    if (progress.percent <= 0 || progress.regressed ||
        FindWindowExW(progress.owner, nullptr, L"MikuEditor.LoadingOverlay", nullptr))
    { return Failed("display measurable map progress while pumping events and close the overlay on completion"); }
    *feisiProgress = progress.percent;
    return true;
}

static bool CheckMapSwitch(MIKU::MikuEditor& editor, const std::string& projectFile, bool withPreview)
{
    constexpr const char* cinderella = "Characters/Cinderella/Cinderella-Skeletal.gltf";
    constexpr const char* showcase = "Characters/Cinderella/Animations/Showcase.anim";
    constexpr const char* feisi = "Characters/Feisi/Feisi-Skeletal.gltf";
    const auto project = MIKU::ProjectDescriptor::ReadMetadata(std::filesystem::u8path(projectFile));
    if (!project) { return Failed("read the map switch project"); }
    const char* initialMesh = withPreview ? cinderella : portraitMesh;
    const auto initial = FindCharacter(editor, initialMesh, withPreview ? showcase : "Animations/Wave.anim");
    if (initial == MIKU::NullSceneEntity) { return Failed("start with the expected animated character"); }
    if (withPreview)
    {
        // --inspect opens a temporary drawer, which closes on a click in the Outliner.
        if (!OpenWorkspaceWindow(editor, "Content Browser") || !SelectOutlinerEntity(editor, initial) ||
            !OpenWorkspaceWindow(editor, "Animation")) { return false; }
        // Leave the real preview rendering while keeping the Outliner and scene tiles accessible.
        const auto area = ImGui::FindWindowByName("Viewport")->InnerClipRect;
        auto* animation = ImGui::FindWindowByName("Animation");
        ImGui::SetWindowPos(animation, area.Min, ImGuiCond_Always);
        ImGui::SetWindowSize(animation, {area.GetWidth() * .8f, area.GetHeight() * .8f}, ImGuiCond_Always);
        if (!CheckPlayingPreview(editor, initial)) { return false; }
    }
    int percent = 0;
    if (!SwitchMapTile(editor, project->contentDirectory / "Scenes/Feisi.map", initialMesh, &percent)) { return false; }
    const auto character = FindCharacter(editor, feisi, "Characters/Feisi/Animations/Idle.anim");
    if (character == MIKU::NullSceneEntity || FindCharacter(editor, initialMesh) != MIKU::NullSceneEntity ||
        !SelectOutlinerEntity(editor, character) || (withPreview && !CheckPlayingPreview(editor, character)) ||
        !editor.Tick(true) || SelectionBounds(editor).IsInverted())
    { return Failed("show the new world in Outliner and render its selected character"); }
    bool logged = false;
    for (const auto& record : MIKU::Log::GetHistory()->last_raw())
    {
        const std::string_view message(record.payload.data(), record.payload.size());
        if (message.find("Scene load finished") != message.npos && message.find("Feisi.map") != message.npos)
        { logged = true; break; }
    }
    if (!logged) { return Failed("publish map load completion to Output Log"); }
    std::printf("%s -> Feisi via Content Browser, observed %d%% during import, verified Outliner and Output Log.\n",
                withPreview ? "Cinderella" : "MotionStudy", percent);
    if (!withPreview) { return true; }
    if (!SwitchMapTile(editor, project->contentDirectory / "Scenes/Cinderella.map", feisi, nullptr)) { return false; }
    const auto restored = FindCharacter(editor, cinderella, showcase);
    if (FindCharacter(editor, feisi) != MIKU::NullSceneEntity || !SelectOutlinerEntity(editor, restored) ||
        !CheckPlayingPreview(editor, restored)) { return Failed("return to the animated Cinderella scene"); }
    std::puts("Feisi -> Cinderella, verified live playback and selection across both map changes.");
    return true;
}

static bool DragPanelItem(MIKU::MikuEditor& editor, ImGuiID field, ImVec2 point, ImVec2 end, bool cancel = false)
{
    auto* context = ImGui::GetCurrentContext();
    ImGuiContextHook hook{};
    hook.Type = ImGuiContextHookType_NewFramePre;
    hook.UserData = &point;
    hook.Callback = [](ImGuiContext* ctx, ImGuiContextHook* h) {
        const auto pos = *static_cast<const ImVec2*>(h->UserData);
        ctx->IO.AddMouseViewportEvent(ImGui::GetMainViewport()->ID);
        ctx->IO.AddMousePosEvent(pos.x, pos.y);
    };
    const auto hookId = ImGui::AddContextHook(context, &hook);
    auto& io = ImGui::GetIO();
    const bool trickle = io.ConfigInputTrickleEventQueue;
    io.ConfigInputTrickleEventQueue = false;
    bool ok = editor.Tick(false);
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
    ok &= editor.Tick(false) && context->ActiveId == field;
    if (!ok) { std::fprintf(stderr, "Drag target %08X received %08X\n", field, context->ActiveId); }
    point = end;
    ok &= editor.Tick(false);
    if (cancel) { ok &= PressKey(editor, ImGuiKey_Escape); }
    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
    ok &= editor.Tick(false) && editor.Tick(false);
    io.ConfigInputTrickleEventQueue = trickle;
    ImGui::RemoveContextHook(context, hookId);
    return ok;
}

// Choose a visible vertex from the actual canvas overlay. The centre of the
// window can be empty between panels and pixel coordinates depend on DPI.
static bool FindPaintCanvas(const ImDrawList& list, ImVec2* vertex = nullptr, ImRect* canvas = nullptr)
{
    for (const auto& cmd : list.CmdBuffer)
    {
        const auto* image = cmd.TexRef._TexData;
        if (cmd.ElemCount != 6 || !image || image == ImGui::GetIO().Fonts->TexData ||
            !image->Pixels || image->BytesPerPixel != 4 || image->Width < 128 || image->Height < 128) { continue; }
        ImRect bounds{FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX};
        for (unsigned i = 0; i < cmd.ElemCount; ++i)
        { bounds.Add(list.VtxBuffer[cmd.VtxOffset + list.IdxBuffer[cmd.IdxOffset + i]].pos); }
        if (canvas) { *canvas = bounds; }
        if (!vertex) { return true; }
        float nearest = FLT_MAX;
        for (int y = 0; y < image->Height; ++y)
        for (int x = 0; x < image->Width; ++x)
        {
            const auto* rgba = image->Pixels + (y * image->Width + x) * 4;
            if (rgba[0] != 255 || rgba[1] != 255 || rgba[2] != 255 || rgba[3] != 255) { continue; }
            const float u = (x + .5f) / image->Width, v = (y + .5f) / image->Height;
            const float d = std::abs(u - .5f) + std::abs(v - .5f);
            if (d >= nearest) { continue; }
            nearest = d;
            *vertex = {bounds.Min.x + bounds.GetWidth() * u, bounds.Min.y + bounds.GetHeight() * v};
        }
        if (nearest < FLT_MAX) { return true; }
    }
    return false;
}

template<class Activate, class Select>
static bool CheckClothPaint(MIKU::MikuEditor& editor, ImGuiWindow* viewer, const MIKU::SkeletalMeshComponent& rig,
                            std::uint32_t surface, std::uint32_t outline, std::uint32_t dress,
                            ImGuiID paintShortcut, const Activate& activate, const Select& select)
{
    const auto press = [&](const char* label) { return activate(viewer->GetID(label), viewer); };
    const auto channel = [&](const char* label) { return select(viewer->GetID("##PaintChannel"), label, viewer); };
    const auto tool = [&](const char* label) { return select(viewer->GetID("##PaintTool"), label, viewer); };
    const auto canvas = viewer->GetID("##ClothPaintCanvas");
    const auto initial = rig;
    ImGui::FocusWindow(viewer);
    if (!press("Cloth paint") || !press("Vertices") || !(rig == initial))
    { return Failed("enter cloth paint without creating a section override"); }
    ImVec2 point;
    if (!FindPaintCanvas(*viewer->DrawList, &point)) { return Failed("find an editable cloth vertex"); }
    const auto paint = [&]() -> const MIKU::ClothPaint& {
        const auto& paints = rig.PhysicsSettings(surface).clothPaint;
        static const MIKU::ClothPaint empty;
        const auto it = paints.find(surface);
        return it == paints.end() ? empty : it->second;
    };
    if (!ClickAndFrame(editor, viewer, point, nullptr) || !editor.Tick(false) || !MIKU::ValidClothPaint(paint()) ||
        std::find(paint().mask.begin(), paint().mask.end(), .5f) == paint().mask.end() ||
        std::find(paint().mask.begin(), paint().mask.end(), MIKU::ClothPaint::Unpainted) == paint().mask.end() ||
        rig.PhysicsSurface(outline) != surface || &rig.PhysicsSettings(outline) != &rig.PhysicsSettings(surface) ||
        rig.PhysicsSettings(surface).clothPaint.size() != 1)
    { return Failed("brush a partial mask onto the surface and linked outline"); }
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Shift, true);
    const bool erased = ClickAndFrame(editor, viewer, point, nullptr);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Shift, false);
    if (!erased || !editor.Tick(false) || std::find(paint().mask.begin(), paint().mask.end(), 0.f) == paint().mask.end())
    { return Failed("erase a painted vertex to zero with Shift"); }
    if (!press("Vertices") || !tool("Restore") || !ClickAndFrame(editor, viewer, point, nullptr) ||
        rig.PhysicsSettings(surface).clothPaint.count(surface))
    { return Failed("restore the brush footprint and remove the empty paint record"); }

    const ImVec2 start(point.x - 10.f, point.y - 10.f), end(point.x + 10.f, point.y + 10.f);
    const auto beforeBox = rig;
    if (!tool("Box") || !DragPanelItem(editor, canvas, start, end, true) || !(beforeBox == rig))
    { return Failed("cancel a box with Escape without changing the rig"); }
    if (!DragPanelItem(editor, canvas, start, end) || !MIKU::ValidClothPaint(paint()) ||
        std::find(paint().mask.begin(), paint().mask.end(), .5f) == paint().mask.end())
    { return Failed("commit a rectangular weight edit"); }
    const auto box = paint().mask;
    if (!tool("Smooth") || !ClickAndFrame(editor, viewer, point, nullptr) ||
        !MIKU::ValidClothPaint(paint()) || paint().mask == box)
    { return Failed("smooth a box edge with neighbouring weights"); }
    if (!press("Clear") || !paint().Empty() || !tool("Connected") ||
        !ClickAndFrame(editor, viewer, point, nullptr) || !MIKU::ValidClothPaint(paint()) ||
        std::count(paint().mask.begin(), paint().mask.end(), .5f) <= std::count(box.begin(), box.end(), .5f))
    { return Failed("paint a connected cloth panel beyond the brush footprint"); }

    const char* labels[] = {"Mask", "Max distance", "Pin", "Thickness"};
    const float targets[] = {.5f, .12f, 1.f, .003f};
    for (std::size_t i = 0; i < std::size(labels); ++i)
    {
        if ((i && !channel(labels[i])) || !press("Fill") || !MIKU::ValidClothPaint(paint()))
        { return Failed("fill each available paint channel"); }
        const auto& values = paint().*MIKU::ClothPaintChannels[i].values;
        if (std::find(values.begin(), values.end(), targets[i]) == values.end() ||
            std::any_of(values.begin(), values.end(), [&](float v) { return v >= 0 && v != targets[i]; }))
        { return Failed("apply the selected channel in simulation units"); }
    }
    const auto filled = paint();
    if (!channel("Pin") || !press("Clear") || !paint().pin.empty() ||
        paint().mask != filled.mask || paint().maxDistance != filled.maxDistance || paint().thickness != filled.thickness ||
        !press("Auto") || !MIKU::ValidClothPaint(paint()) ||
        std::none_of(paint().pin.begin(), paint().pin.end(), [](float v) { return v > 0.f && v < 1.f; }))
    { return Failed("regenerate graded anchors while preserving all other channels"); }
    const auto result = rig;
    ImRect bounds;
    if (!press("Material view") || !DisplaysPreview(*viewer->DrawList) || !activate(paintShortcut) ||
        !FindPaintCanvas(*viewer->DrawList, nullptr, &bounds) || !(result == rig) || !(rig.secondaryMotion == initial.secondaryMotion) ||
        !(rig.PhysicsSettings(dress) == initial.PhysicsSettings(dress)) || !(rig.PhysicsSettings(outline) == rig.PhysicsSettings(surface)))
    { return Failed("preserve section paint across material and weight views without changing the dress"); }
    if (!channel("Mask") || !press("Clear") || !tool("Gradient")) { return Failed("prepare an inherited mask"); }
    const auto slider = viewer->GetID("##PaintValue");
    ImGui::SetFocusID(slider, viewer);
    if (!editor.Tick(false) || !ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != slider)
    { return Failed("locate the gradient target"); }
    const auto control = ImGui::WindowRectRelToAbs(viewer, viewer->NavRectRel[ImGuiNavLayer_Main]);
    // Start in the empty margin to cover all visible panels with one gradient.
    const float left = bounds.Min.x + bounds.GetWidth() * .05f;
    if (!ClickAndFrame(editor, viewer, {control.Max.x - 3.f, control.GetCenter().y}, nullptr) ||
        !DragPanelItem(editor, canvas, {left, bounds.Min.y + bounds.GetHeight() * .13f},
                       {left, bounds.Max.y - bounds.GetHeight() * .12f}) ||
        !MIKU::ValidClothPaint(paint()) ||
        std::none_of(paint().mask.begin(), paint().mask.end(), [](float v) { return v >= 0.f && v < .1f; }) ||
        std::none_of(paint().mask.begin(), paint().mask.end(), [](float v) { return v > .4f && v < .6f; }) ||
        std::none_of(paint().mask.begin(), paint().mask.end(), [](float v) { return v > .9f; }))
    { return Failed("paint a full-range mask gradient"); }
    std::printf("Verified linked cloth paint on %zu corners, all six tools, Shift, Escape, four channels, "
                "clear, auto and material view.\n", paint().VertexCount());
    return true;
}

template<class Activate, class Select>
static bool CheckPhysicsPaint(MIKU::MikuEditor& editor, ImGuiWindow* viewer, const MIKU::SkeletalMeshComponent& rig,
                              std::uint32_t surface, std::uint32_t outline, MIKU::PhysicsKind kind, bool waist,
                              ImGuiID shortcut, const Activate& activate, const Select& select)
{
    const auto initial = rig;
    const auto press = [&](const char* label) { return activate(viewer->GetID(label), viewer); };
    const auto channel = [&](const char* label) { return select(viewer->GetID("##PaintChannel"), label, viewer); };
    const auto settings = [&]() -> const auto& { return rig.PhysicsSettings(surface); };
    const auto paint = [&]() -> const MIKU::PhysicsPaint& {
        static const MIKU::PhysicsPaint empty;
        const auto& data = settings().physicsPaint;
        const auto item = data.find(surface);
        return item != data.end() ? item->second : empty;
    };
    const bool soft = kind == MIKU::PhysicsKind::SoftBody, hair = kind == MIKU::PhysicsKind::Hair;
    ImGui::FocusWindow(viewer);
    if (!press(waist ? "Cloth paint" : "Physics paint") ||
        (waist && !select(viewer->GetID("##PaintKind"), "Chain", viewer)) ||
        !press("Vertices") || !(initial == rig)) { return Failed("inspect brush without changing the simulation"); }
    ImVec2 point;
    if (!FindPaintCanvas(*viewer->DrawList, &point)) { return Failed("find an editable physics vertex"); }
    const auto firstChannel = hair ? &MIKU::PhysicsPaint::motionWeight : &MIKU::PhysicsPaint::mask;
    if (!ClickAndFrame(editor, viewer, point, nullptr) || !editor.Tick(false) ||
        !MIKU::ValidPhysicsPaint(paint()) || paint().kind != kind || !settings().enabled ||
        std::none_of((paint().*firstChannel).begin(), (paint().*firstChannel).end(),
                     [hair](float v) { return v > 0.f && (!hair || v < 1.f); }) ||
        rig.PhysicsSurface(outline) != surface || &rig.PhysicsSettings(outline) != &settings() ||
        !(rig.secondaryMotion == initial.secondaryMotion) || !(settings().clothPaint == initial.PhysicsSettings(surface).clothPaint))
    { return Failed("paint an independent physics layer and its outline"); }
    if (soft ? settings().solver == MIKU::MotionSolver::Legacy :
        hair ? !settings().hair.enabled || settings().hair.mode == MIKU::MotionMode::Animation : !settings().chainDynamics)
    { return Failed("activate the chosen solver on the first stroke"); }
    const auto beforeReset = rig;
    if (!select(viewer->GetID("Reset layer"), "Cancel", viewer) || !(rig == beforeReset) ||
        !select(viewer->GetID("Reset layer"), "Clear layer", viewer) || settings().physicsPaint.count(surface) ||
        !(settings().clothPaint == initial.PhysicsSettings(surface).clothPaint))
    { return Failed("cancel and confirm resetting only the current paint layer"); }
    if (hair && !channel("Mask")) { return Failed("switch from motion weight to mask"); }
    if (!FindPaintCanvas(*viewer->DrawList, &point) || !ClickAndFrame(editor, viewer, point, nullptr) ||
        !editor.Tick(false) || !MIKU::ValidPhysicsPaint(paint()) || paint().mask.empty())
    { return Failed("repaint after resetting the active layer"); }
    const auto mask = paint().mask;
    if (!press("Vertices") || !channel("Attachment") || !press("Fill") ||
        !MIKU::ValidPhysicsPaint(paint()) || paint().pin.empty() || paint().mask != mask ||
        !press("Clear") || !paint().pin.empty() || paint().mask != mask)
    { return Failed("clear only the attachment channel"); }
    const char* labels[] = {"Mask", "Attachment", "Stiffness", "Volume preservation", "Damping", "Density",
                            "Max distance", "Collision radius", "Inertia", "Swing limit", "Motion weight"};
    static_assert(std::size(labels) == std::size(MIKU::PhysicsPaintChannels));
    for (size_t i = 2; i < std::size(labels); ++i)
    {
        const auto& spec = MIKU::PhysicsPaintChannels[i];
        if (!spec.Applies(kind)) { continue; }
        if (!channel(labels[i]) || !press("Fill") || !MIKU::ValidPhysicsPaint(paint()) ||
            (paint().*spec.values).empty() || paint().mask != mask)
        { return Failed("edit a solver-specific channel without affecting the mask"); }
    }
    if (hair)
    {
        ImRect area;
        if (!select(viewer->GetID("##PaintTool"), "Gradient", viewer) ||
            !FindPaintCanvas(*viewer->DrawList, nullptr, &area))
        { return Failed("prepare local hair weight gradient"); }
        const auto slider=viewer->GetID("##PaintValue");
        ImGui::SetFocusID(slider,viewer);
        if (!editor.Tick(false) || ImGui::GetCurrentContext()->NavId!=slider)
        { return Failed("locate motion weight target"); }
        const auto value=ImGui::WindowRectRelToAbs(viewer,viewer->NavRectRel[ImGuiNavLayer_Main]);
        const float top=area.Min.y+.06f*area.GetHeight();
        if (!ClickAndFrame(editor,viewer,{value.Max.x-3.f,value.GetCenter().y},nullptr) ||
            !DragPanelItem(editor,viewer->GetID("##ClothPaintCanvas"),
                           {area.Min.x+.24f*area.GetWidth(),top},{area.Max.x-.24f*area.GetWidth(),top}))
        { return Failed("drag independent hair weights"); }
        const auto& w=paint().motionWeight;
        if (paint().mask!=mask || std::none_of(w.begin(),w.end(),[](float f){ return f>=0.f && f<.2f; }) ||
            std::none_of(w.begin(),w.end(),[](float f){ return f>.8f; }))
        { return Failed("paint several motion weights in one section without changing mask"); }
    }
    const auto saved = rig;
    if (!press("Material view") || !DisplaysPreview(*viewer->DrawList) || !activate(shortcut) ||
        !FindPaintCanvas(*viewer->DrawList) || !(rig == saved))
    { return Failed("round trip physics paint through Material view and Paint weights"); }
    std::printf("Verified %s layer on section %u + %u with %zu corners, %zu mask samples.\n",
                MIKU::PhysicsKindNames[unsigned(kind)], surface, outline, paint().VertexCount(),
                static_cast<size_t>(std::count_if(mask.begin(), mask.end(), [](float v) { return v >= 0.f; })));
    return true;
}

bool CaptureEditorPanel(std::string projectFile, std::string output, std::wstring_view mode)
{
    // Frame-limited sessions skip the user's layout, recent files and autosave.
    const bool textures = mode == L"--capture-textures";
    const bool groups = mode == L"--capture-mesh-groups";
    const bool skeletalDetails = mode == L"--capture-skeletal-details";
    const bool clothPaint = mode == L"--capture-cloth-paint";
    const bool softPaint = mode == L"--capture-physics-paint", hairPaint = mode == L"--capture-hair-paint";
    const bool chainPaint = mode == L"--capture-chain-paint", waistPaint = mode == L"--capture-waist-paint";
    const bool physicsPaint = softPaint || hairPaint || chainPaint || waistPaint;
    const bool animationSections = mode == L"--capture-animation-sections" || clothPaint || physicsPaint;
    const bool customSection = mode == L"--capture-custom-section";
    const bool camera = mode == L"--capture-camera";
    const bool mapSwitch = mode == L"--map-switch";
    const bool previewSwitch = mode == L"--map-switch-preview";
    const bool staticMesh = mode == L"--capture-static-selection";
    const bool stage = mode == L"--capture-stage-selection";
    std::vector<std::string> options = {"EditorScenePanelsTests", "--project", std::move(projectFile), "--map",
        mapSwitch ? "Scenes/MotionStudy.map" : (softPaint || hairPaint || waistPaint) ? "Scenes/JumpStudy.map" :
        (groups || textures || camera || stage || previewSwitch || animationSections) ? "Scenes/Cinderella.map" :
        (staticMesh || skeletalDetails || customSection) ? "Scenes/Feisi.map" : "Scenes/BreathYou.map",
        "--frames", mode == L"--capture-animation-sections" ? "600" : animationSections ? "360" : "60",
        "--width", animationSections ? "1680" : "1280",
        "--height", "1280", "--capture-ui", output};
    if (mapSwitch || previewSwitch) { options.insert(options.end(), {"--inspect", "Scenes"}); }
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
    if (mapSwitch || previewSwitch) { return CheckMapSwitch(editor, options[2], previewSwitch); }
    if (stage) { return CaptureStageSelection(editor, std::filesystem::u8path(output)); }
    if (camera) { return CaptureCameraPreview(editor, std::filesystem::u8path(output)); }
    if (mode == L"--capture-selection" || staticMesh)
    { return CaptureMeshSelection(editor, std::filesystem::u8path(output), staticMesh); }
    const std::string asset = (skeletalDetails || customSection) ? "Characters/Feisi/Feisi-Skeletal.gltf" :
                              chainPaint ? "Characters/Cinderella/CinderellaSwords-Skeletal.gltf" :
                              groups ? "Characters/Cinderella/CinderellaEffects-Skeletal.gltf" :
                              (textures || animationSections) ? "Characters/Cinderella/Cinderella-Skeletal.gltf" : portraitMesh;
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
    if (textures || customSection)
    {
        const auto* info = editor.GetWorld()->GetAssetManager().FindMeshAsset(asset);
        if (!info) { return Failed("find captured mesh asset"); }
        const auto slot = info->FindSlot(customSection ? "BangsOutline" : "Hair");
        if (!slot) { return Failed("find captured material slot"); }
        const auto found = std::find(info->sectionSlots.begin(), info->sectionSlots.end(), *slot);
        if (found == info->sectionSlots.end()) { return Failed("find captured mesh section"); }
        section = static_cast<int>(found - info->sectionSlots.begin());
        if (customSection)
        {
            const auto* proxy = editor.GetWorld()->GetScene().FindPrimitive(entt::to_integral(entity));
            if (!proxy) { return Failed("find Feisi in the render scene"); }
            const auto batch = std::find_if(proxy->meshBatches.begin(), proxy->meshBatches.end(),
                [section](const auto& value) { return value.sectionIndex == static_cast<MIKU::uint32>(section); });
            if (batch == proxy->meshBatches.end() || !batch->surface || !batch->surface->parameters.shader ||
                !batch->surface->parameters.shader->primary)
            { return Failed("find a custom shader assigned to BangsOutline"); }
        }
    }
    const ImGuiID model = ImHashStr(asset.c_str(), 0, mesh);
    const ImGuiID scope = ImHashData(&section, sizeof(section), model);
    const ImGuiID row = ImHashStr("Section properties", 0, scope);
    const ImGuiID heading = ImHashStr("##MeshSection", 0, row);
    const auto activate = [&](ImGuiID control, ImGuiWindow* panel = nullptr)
    {
        if (!panel) { panel = details; }
        ImGui::SetFocusID(control, panel);
        if (!advance(1) || !ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != control)
        {
            std::fprintf(stderr, "Missing %s control %08X (focus %08X)\n", panel->Name, control, ImGui::GetCurrentContext()->NavId);
            return false;
        }
        if (animationSections)
        {
            // A combo must remain visible after focus moves into its popup. Otherwise the
            // table clips the parent control on the following frame and the popup closes.
            const auto rect = ImGui::WindowRectRelToAbs(panel, panel->NavRectRel[ImGuiNavLayer_Main]);
            if (!panel->InnerClipRect.Contains(rect.GetCenter()))
            {
                ImGui::ScrollToRect(panel, rect, ImGuiScrollFlags_KeepVisibleCenterY);
                if (!advance(2)) { return false; }
            }
        }
        ImGui::ActivateItemByID(control);
        return advance(2);
    };
    const auto sections = ImHashStr("Mesh Sections", 0, ImHashStr("Section headings", 0, mesh));
    if (animationSections)
    {
        const auto* world = editor.GetWorld();
        const auto* info = world->GetAssetManager().FindMeshAsset(asset);
        const auto* rig = world->GetEntityRegistry().TryGet<MIKU::SkeletalMeshComponent>(entity);
        if (!rig || !info) { return Failed("find the Cinderella mesh for animation sections"); }
        const auto index = [&](const char* name) {
            const auto slot = info->FindSlot(name);
            if (!slot) { return MIKU::MeshComponent::AllSections; }
            const auto it = std::find(info->sectionSlots.begin(), info->sectionSlots.end(), *slot);
            return static_cast<std::uint32_t>(it - info->sectionSlots.begin());
        };
        const auto train = index("DressTrain"), outline = index("DressTrainOutline"), dress = index("Dress");
        const auto hair = index("Hair"), skin = index("Skin"), unbound = index("Iris");
        if (!chainPaint && (std::max)({train, outline, dress, hair, skin, unbound}) >= info->sectionSlots.size())
        { return Failed("resolve the cloth, hair and body test sections"); }
        const auto inherited = rig->secondaryMotion;
        const auto heading = ImHashStr("Animation Mesh Sections", 0, ImHashStr("Animation Section headings", 0, mesh));
        if (!activate(meshCategory) || !activate(heading) || !details->StateStorage.GetInt(heading))
        { return Failed("open Animation Mesh Sections"); }
        const auto group = ImHashStr("Animation Mesh Sections", 0, mesh);
        const auto rowScope = [&](std::uint32_t id) {
            return ImHashData(&id, sizeof(id), ImHashStr("Animation section modes", 0, group));
        };
        const auto target = chainPaint ? index("Chains") : waistPaint ? dress : hairPaint ? hair : softPaint ? skin : train;
        const auto line = index(chainPaint ? "ChainsOutline" : waistPaint ? "DressOutline" :
                                hairPaint ? "HairOutline" : softPaint ? "SkinOutline" : "DressTrainOutline");
        if ((std::max)(target, line) >= info->sectionSlots.size()) { return Failed("resolve paint section and outline"); }
        const auto scope = rowScope(target);
        const auto trainSettings = [&]() -> const MIKU::SecondaryMotionSettings& { return rig->PhysicsSettings(train); };
        auto* context = ImGui::GetCurrentContext();
        const auto select = [&](ImGuiID id, const char* label, ImGuiWindow* panel = nullptr)
        {
            if (!activate(id, panel)) { return false; }
            auto* popup = context->OpenPopupStack.empty() ? nullptr : context->OpenPopupStack.back().Window;
            if (!popup)
            {
                std::fprintf(stderr, "No popup for %s at %08X\n", label, id);
                return false;
            }
            const auto choice = popup->GetID(label);
            ImGui::SetFocusID(choice, popup);
            if (!advance(1) || !context->NavIdIsAlive || context->NavId != choice)
            {
                std::fprintf(stderr, "Missing popup option %s (%08X) in %s\n", label, choice, popup->Name);
                return false;
            }
            ImGui::ActivateItemByID(choice);
            return advance(2);
        };
        const auto sectionHeading = ImHashStr("##MeshSection", 0, scope);
        const auto captureViewer = [&]() {
            if (!activate(ImHashStr("##ViewSection", 0, scope)) || !advance(3))
            { return Failed("open the animation section thumbnail"); }
            auto* viewer = ImGui::FindWindowByName("Asset Viewer");
            if (!viewer || !viewer->DockTabIsVisible || !DisplaysPreview(*viewer->DrawList))
            { return Failed("show section in Asset Viewer"); }
            // Capture the live isolated mesh next to the controls in this temporary test layout.
            const auto left = ImGui::DockBuilderSplitNode(details->DockId, ImGuiDir_Left, .52f, nullptr, nullptr);
            ImGui::DockBuilderDockWindow(viewer->Name, left);
            ImGui::DockBuilderFinish(root);
            if (!advance(3)) { return Failed("dock the section preview"); }
            if (clothPaint && !CheckClothPaint(editor, viewer, *rig, train, outline, dress,
                                               ImHashStr("Paint weights", 0, scope), activate, select)) { return false; }
            if (physicsPaint)
            {
                const auto kind = hairPaint ? MIKU::PhysicsKind::Hair : softPaint ? MIKU::PhysicsKind::SoftBody : MIKU::PhysicsKind::Chain;
                const auto* parent = chainPaint ? world->GetEntityRegistry().TryGet<MIKU::SkeletalMeshComponent>(world->GetPoseSource(entity)) : nullptr;
                const auto original = parent ? *parent : *rig;
                if (!CheckPhysicsPaint(editor, viewer, *rig, target, line, kind, waistPaint,
                                       ImHashStr("Paint weights", 0, scope), activate, select)) { return false; }
                if (chainPaint && (!parent || !(*parent == original))) { return Failed("keep follower edits off the parent"); }
            }
            ImGui::FocusWindow(details);
            ImGui::SetScrollY(details, 0.f);
            if (!advance(2)) { return Failed("return to the animation section"); }
            ImGui::SetFocusID(sectionHeading, details);
            if (!advance(3) || !context->NavIdIsAlive || context->NavId != sectionHeading)
            { return Failed("restore the expanded section"); }
            const auto focusRect = [&] { return ImGui::WindowRectRelToAbs(details, details->NavRectRel[ImGuiNavLayer_Main]); };
            ImGui::SetScrollFromPosY(details, focusRect().Min.y - details->Pos.y, .12f);
            context->NavCursorVisible = false;
            return advance(6) && details->InnerClipRect.Contains(focusRect().GetCenter()) &&
                   viewer->DockTabIsVisible && ((clothPaint || physicsPaint) ? FindPaintCanvas(*viewer->DrawList) : DisplaysPreview(*viewer->DrawList)) &&
                   editor.Tick(true) && std::filesystem::is_regular_file(std::filesystem::u8path(output));
        };
        if (clothPaint || physicsPaint)
        {
            if (!activate(sectionHeading) || !details->StateStorage.GetInt(sectionHeading))
            { return Failed("expand the animation section for weight painting"); }
            return captureViewer();
        }
        const auto choose = [&](bool animationOnly) {
            return select(ImHashStr("##SectionMotionSource", 0, scope), animationOnly ? "Animation" : "Physics") &&
                   bool(rig->animationOnlySections.count(train)) == animationOnly &&
                   bool(rig->animationOnlySections.count(outline)) == animationOnly;
        };
        // Section controls use the actual skinning and preset. Exercise the bound groups in the
        // native editor because the worldless panel fixture intentionally has no physics profile.
        const auto irisRow = rowScope(unbound);
        if (!activate(ImHashStr("##MeshSection", 0, irisRow)))
        { return Failed("expand the unbound iris section"); }
        if (!select(ImHashStr("##Solver", 0, irisRow), "XPBD"))
        { return Failed("select XPBD on the unbound iris section"); }
        if (rig->PhysicsSettings(unbound).solver != MIKU::MotionSolver::XPBD || !(rig->PhysicsSettings(hair) == inherited))
        { return Failed("keep the unbound section solver change local"); }
        if (!activate(ImHashStr("Reset to inherited", 0, irisRow)) ||
            !activate(ImHashStr("##MeshSection", 0, irisRow)))
        { return Failed("restore the inherited iris settings"); }
        const auto hairRow = rowScope(hair);
        const auto hairGroup = ImHashStr("Hair", 0, hairRow);
        if (!activate(ImHashStr("##MeshSection", 0, hairRow)) || !activate(hairGroup) ||
            !activate(ImHashStr("##PartEnabled", 0, ImHashStr("Motion tuning", 0, hairGroup))) ||
            rig->PhysicsSettings(hair).hair.enabled == inherited.hair.enabled ||
            !(rig->PhysicsSettings(train) == inherited) || !(rig->PhysicsSettings(skin) == inherited))
        { return Failed("edit only the bound hair section"); }
        if (!activate(ImHashStr("##MotionDebug", 0, hairRow)) || !rig->PhysicsSettings(hair).debug ||
            !world->GetSecondaryMotionDebug(entity, hair) || rig->PhysicsSettings(train).debug)
        { return Failed("inspect the local hair simulation without enabling diagnostics elsewhere"); }
        if (!activate(ImHashStr("Reset tuning", 0, hairRow)) || !rig->PhysicsSettings(hair).hair.enabled ||
            rig->PhysicsSettings(hair).solver != inherited.solver || rig->PhysicsSettings(hair).asset != inherited.asset ||
            !activate(ImHashStr("Reset to inherited", 0, hairRow)) || !(rig->PhysicsSettings(hair) == inherited) ||
            !activate(ImHashStr("##MeshSection", 0, hairRow)))
        { return Failed("restore the hair tuning and inherited section settings"); }
        const auto skinRow = rowScope(skin);
        if (!activate(ImHashStr("##MeshSection", 0, skinRow)) ||
            !select(ImHashStr("##BodyResponse", 0, skinRow), "Soft"))
        { return Failed("set body response on the skinned body section"); }
        const auto soft = rig->PhysicsSettings(skin);
        if (soft.chest.damping != .16f || soft.thigh.frequency != 5.2f ||
            soft.thigh.enabled != inherited.thigh.enabled || soft.chest.mode != inherited.chest.mode ||
            !(soft.train == inherited.train) || !(soft.skirt == inherited.skirt) ||
            !(rig->PhysicsSettings(dress) == inherited) ||
            !select(ImHashStr("##BodyResponse", 0, skinRow), "Natural") ||
            !(rig->PhysicsSettings(skin) == inherited) ||
            !activate(ImHashStr("Reset to inherited", 0, skinRow)) ||
            !activate(ImHashStr("##MeshSection", 0, skinRow)))
        { return Failed("keep body response and enabled flags local to the selected section"); }
        if (!choose(true) || !choose(false)) { return Failed("switch the train surface and outline together"); }
        if (!activate(sectionHeading) || !details->StateStorage.GetInt(sectionHeading))
        { return Failed("expand mesh preview and physics settings for DressTrain"); }
        const auto garment = ImHashStr("##Garment", 0, scope);
        const auto drive = ImHashStr("##GarmentDrive", 0, scope);
        const auto fabric = ImHashStr("##Fabric", 0, scope);
        if (!select(garment, "Proxy") || !select(ImHashStr("##ClothResponse", 0, scope), "Light"))
        { return Failed("apply a proxy cloth response to the train"); }
        const auto light = trainSettings();
        if (light.garment != MIKU::GarmentMode::Proxy || light.train.frequency != 2.1f ||
            light.train.damping != .36f || light.train.enabled != inherited.train.enabled ||
            !(light.chest == inherited.chest) || !MIKU::ValidMotionTuning(light.train) ||
            !MIKU::ValidMotionTuning(light.skirt) || !(rig->PhysicsSettings(dress) == inherited) ||
            !select(ImHashStr("##ClothResponse", 0, scope), "Natural") ||
            !select(garment, "Realtime") || !(trainSettings() == inherited))
        { return Failed("restore the train without editing the dress or body settings"); }
        if (!select(drive, "Replace") || !select(fabric, "Chiffon") || !select(garment, "Baked"))
        { return Failed("change the train drive, fabric and pipeline"); }
        const auto baked = trainSettings();
        if (baked.garmentDrive != MIKU::GarmentDrive::Replace || baked.fabric != MIKU::GarmentFabric::Chiffon ||
            baked.garment != MIKU::GarmentMode::Baked || baked.solver != inherited.solver ||
            !(baked.train == inherited.train) || !(baked.skirt == inherited.skirt) ||
            rig->PhysicsSurface(outline) != train || !(rig->PhysicsSettings(outline) == baked) ||
            !(rig->PhysicsSettings(dress) == inherited) || !(rig->secondaryMotion == inherited))
        { return Failed("route local garment controls to just the train and its outline"); }
        const auto trainStatus = world->GetGarmentStatus(entity, train);
        const auto dressStatus = world->GetGarmentStatus(entity, dress);
        if (trainStatus.cache.empty() || !trainStatus.replacedClothTracks ||
            world->GetGarmentStatus(entity, outline).cache != trainStatus.cache ||
            !dressStatus.cache.empty() || !dressStatus.vertices)
        { return Failed("read the train bake and live dress diagnostics independently"); }

        const auto link = ImHashStr("##LinkOutline", 0, scope);
        const auto outlineRow = rowScope(outline);
        const auto outlineHeading = ImHashStr("##MeshSection", 0, outlineRow);
        if (!activate(link) || rig->PhysicsSurface(outline) != outline || !rig->sectionPhysics.count(outline) ||
            !(rig->PhysicsSettings(outline) == baked) || !(trainSettings() == baked))
        { return Failed("split the train and outline without losing their current settings"); }
        if (!select(ImHashStr("##SectionMotionSource", 0, outlineRow), "Animation") ||
            !rig->animationOnlySections.count(outline) || rig->animationOnlySections.count(train) ||
            !select(ImHashStr("##SectionMotionSource", 0, outlineRow), "Physics") ||
            rig->animationOnlySections.count(outline))
        { return Failed("switch only the independent outline to animation and back"); }
        if (!activate(outlineHeading) || !select(ImHashStr("##Fabric", 0, outlineRow), "Denim") ||
            rig->PhysicsSettings(outline).fabric != MIKU::GarmentFabric::Denim || !(trainSettings() == baked) ||
            world->GetGarmentStatus(entity, outline).cache == trainStatus.cache ||
            world->GetGarmentStatus(entity, train).cache != trainStatus.cache)
        { return Failed("assign independent outline fabric and bake settings"); }
        if (!activate(outlineHeading) || !select(link, "Cancel") || rig->PhysicsSurface(outline) != outline ||
            rig->PhysicsSettings(outline).fabric != MIKU::GarmentFabric::Denim || !(trainSettings() == baked))
        { return Failed("cancel linking two different cloth settings without overwriting either"); }
        if (!select(link, "Use this section") || rig->PhysicsSurface(outline) != train || rig->sectionPhysics.count(outline) ||
            !(rig->PhysicsSettings(outline) == baked) || !(rig->PhysicsSettings(dress) == inherited))
        { return Failed("relink the outline using the selected train settings only after confirmation"); }
        if (!activate(ImHashStr("Reset to inherited", 0, scope)) || !rig->sectionPhysics.empty() ||
            !(trainSettings() == inherited))
        { return Failed("reset just the train to inherited simulation"); }
        const auto drag = [&](ImGuiID field, float dx)
        {
            ImGui::SetFocusID(field, details);
            if (!advance(2) || !context->NavIdIsAlive || context->NavId != field)
            { std::fprintf(stderr, "Cannot focus drag target %08X\n", field); return false; }
            ImGui::ScrollToRect(details, ImGui::WindowRectRelToAbs(details, details->NavRectRel[ImGuiNavLayer_Main]),
                                ImGuiScrollFlags_AlwaysCenterY);
            if (!advance(2)) { return false; }
            // Consecutive fields can scroll to exactly the same screen coordinates. Avoid
            // treating the second drag as a double click that opens the numeric text input.
            while (context->Time - context->IO.MouseClickedTime[0] <= context->IO.MouseDoubleClickTime)
            { if (!advance(1)) { return false; } }
            auto point = ImGui::WindowRectRelToAbs(details, details->NavRectRel[ImGuiNavLayer_Main]).GetCenter();
            return DragPanelItem(editor, field, point, {point.x + dx, point.y});
        };
        if (!drag(ImHashStr("##SectionPhysicsWeight", 0, scope), -50.f) ||
            !rig->sectionMotionWeights.count(train) || !rig->sectionMotionWeights.count(outline) ||
            rig->sectionMotionWeights.at(train) != rig->sectionMotionWeights.at(outline))
        { return Failed("link the train and outline physics weights"); }
        if (!drag(ImHashStr("##Mobility", 0, scope), -20.f) || trainSettings().clothSections.size() != 1 ||
            !trainSettings().clothSections.count(train) || trainSettings().clothSections.at(train).mobility >= 1.f ||
            !(rig->PhysicsSettings(dress) == inherited) || rig->PhysicsSurface(outline) != train)
        { return Failed("edit only the train mobility on release"); }
        if (!activate(ImHashStr("Reset panel", 0, scope)) || !trainSettings().clothSections.empty())
        { return Failed("restore the train defaults"); }
        const auto properties = ImHashStr("##FabricProperties", 0, scope);
        if (!activate(properties) || !details->StateStorage.GetInt(properties))
        { return Failed("open local fabric properties"); }
        if (!drag(ImHashStr("##Value", 0, ImHashStr("damping", 0, scope)), 20.f))
        { return Failed("drag the train damping control"); }
        if (!trainSettings().clothOverrides.count("damping") || trainSettings().clothOverrides.at("damping") <= 2.4f)
        { return Failed("commit increased damping on release"); }
        if (!(rig->PhysicsSettings(outline) == trainSettings()) || !(rig->PhysicsSettings(dress) == inherited) ||
            !(rig->secondaryMotion == inherited))
        { return Failed("change damping on the train without affecting the dress"); }
        const auto custom = trainSettings();
        if (!choose(true) || !choose(false) || !(trainSettings() == custom) ||
            !(rig->PhysicsSettings(outline) == custom) || !(rig->PhysicsSettings(dress) == inherited))
        { return Failed("preserve the local cloth settings across motion-source changes"); }
        // Drive actual inspector controls. Keep damping customized to catch
        // collision resets that accidentally discard unrelated fabric data.
        const auto control = [&](const char* id) { return ImHashStr(id, 0, scope); };
        const auto collisions = control("##CollisionSettings");
        const auto bodyChoice = "#" + std::to_string(skin) + "  " + info->slots.at(info->sectionSlots.at(skin)).name;
        if (!activate(collisions) || !details->StateStorage.GetInt(collisions) ||
            !select(control("##CollisionTarget"), bodyChoice.c_str()) || trainSettings().collision.target != skin)
        { return Failed("choose the full skinned collision surface from the section list"); }
        if (!activate(control("##ContinuousCollision")) || !activate(control("##SelfCollision")) ||
            trainSettings().collision.continuous == custom.collision.continuous ||
            trainSettings().collision.selfCollision == custom.collision.selfCollision)
        { return Failed("toggle the train collision modes"); }
        if (!drag(control("##CollisionIterations"), 12.f) || !drag(control("##PenetrationRecovery"), -20.f) ||
            !activate(control("Auto##Recovery")) || !drag(control("##RecoveryDistance"), 20.f) ||
            !trainSettings().collision.Valid() || trainSettings().collision.iterations <= custom.collision.iterations ||
            trainSettings().collision.recovery >= custom.collision.recovery || trainSettings().collision.distance <= 0.f)
        { return Failed("adjust collision passes, recovery and manual recovery distance"); }
        if (!drag(ImHashStr("##Value", 0, control("thickness")), 12.f) ||
            !drag(ImHashStr("##Value", 0, control("friction")), 12.f) ||
            !trainSettings().clothOverrides.count("thickness") || !trainSettings().clothOverrides.count("friction") ||
            !activate(control("##CollisionDebug")) || !trainSettings().collisionDebug)
        { return Failed("apply collision material overrides and enable contact inspection"); }
        const auto* contacts = world->GetSkeletonPose(entity).clothContacts;
        if (!contacts || std::any_of(contacts->begin(), contacts->end(), [&](const auto& p) { return p.section != train; }) ||
            !(rig->PhysicsSettings(outline) == trainSettings()) || !(rig->PhysicsSettings(dress) == inherited) ||
            !(rig->PhysicsSettings(skin) == inherited) || !(rig->secondaryMotion == inherited))
        { return Failed("keep the collision override and contact inspection local to the train and linked outline"); }
        if (!activate(control("Reset collision")) || !(trainSettings() == custom) ||
            !(rig->PhysicsSettings(outline) == custom) || !(rig->PhysicsSettings(dress) == inherited) ||
            world->GetSkeletonPose(entity).clothContacts)
        { return Failed("reset collision only, preserve custom damping and clear debug samples"); }
        std::printf("Verified collision settings, linked outline, debug and reset on section %u.\n", train);
        if (!activate(ImHashStr("Reset fabric properties", 0, scope)) ||
            !trainSettings().clothOverrides.empty() || !activate(properties))
        { return Failed("reset the local material"); }
        return captureViewer();
    }
    if (skeletalDetails)
    {
        if (!activate(meshCategory)) { return Failed("show skeletal mesh properties"); }
        if (details->StateStorage.GetInt(sections)) { return Failed("initial section list hides pose controls"); }
        ImGui::GetCurrentContext()->NavCursorVisible = false;
        return advance(6) && editor.Tick(true) && std::filesystem::is_regular_file(std::filesystem::u8path(output));
    }
    if (groups)
    {
        const auto capsules = ImHashStr("##OcclusionCapsules", 0, ImHashStr("Occlusion headings", 0, mesh));
        if (details->StateStorage.GetInt(sections) ||
            !activate(capsules) || !details->StateStorage.GetInt(capsules) ||
            details->StateStorage.GetInt(sections) ||
            !activate(capsules) || !activate(sections) || !details->StateStorage.GetInt(sections))
        { return Failed("toggle independent Mesh Sections and Occlusion capsules groups"); }
        ImGui::GetCurrentContext()->NavCursorVisible = false;
        return advance(6) && editor.Tick(true) && std::filesystem::is_regular_file(std::filesystem::u8path(output));
    }
    if (!activate(meshCategory)) { return Failed("select Mesh category"); }
    if (!activate(sections) || !details->StateStorage.GetInt(sections)) { return Failed("open mesh sections"); }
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
    if (mode == L"--capture-section" || customSection)
    {
        if (!activate(ImHashStr("##ViewSection", 0, row)) || !advance(3)) { return Failed("open the selected section"); }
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
        if (!captured) { return Failed("render the selected section in Asset Viewer"); }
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
    if (!OpenWorkspaceWindow(editor, "Animation")) { return false; }
    ImGuiWindow* animation = ImGui::FindWindowByName("Animation");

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
