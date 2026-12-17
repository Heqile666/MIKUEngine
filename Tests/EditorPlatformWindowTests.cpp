#include "Editor/MikuEditorModule.h"
#include "Engine/Project/ProjectDescriptor.h"
#include <imgui_internal.h>
#include <Windows.h>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <string>
#include <utility>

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

static ImRect SelectionBounds(const ImGuiWindow& viewport)
{
    // Read the projected selection outline from ViewportTools::Bounds, including offscreen edges.
    ImRect rect(FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX);
    for (const ImDrawVert& vertex : viewport.DrawList->VtxBuffer)
    {
        if (vertex.col == IM_COL32(255, 194, 89, 230)) { rect.Add(vertex.pos); }
    }
    return rect;
}

static bool SelectOutlinerActor(MIKU::MikuEditor& editor, int actor, ImRect* beforeFocus = nullptr)
{
    ImGuiWindow* viewport = ImGui::FindWindowByName("Viewport");
    ImGuiWindow* outliner = ImGui::FindWindowByName("Outliner");
    if (!viewport || !outliner || outliner->DC.ChildWindows.empty()) { return Failed("locate scene tree"); }
    ImGuiWindow* tree = outliner->DC.ChildWindows.front();
    const ImGuiID scope = ImHashData(&actor, sizeof(actor), tree->GetID("Scene root"));
    const ImGuiID row = ImHashStr("##Entity", 0, scope);
    ImGui::FocusWindow(tree);
    ImGui::SetFocusID(row, tree);
    if (!editor.Tick(false) || !ImGui::GetCurrentContext()->NavIdIsAlive ||
        ImGui::GetCurrentContext()->NavId != row) { return Failed("locate the character row"); }
    ImVec2 point = ImGui::WindowRectRelToAbs(tree, tree->NavRectRel[ImGuiNavLayer_Main]).GetCenter();
    if (!tree->InnerClipRect.Contains(point)) { return Failed("character row outside the tree"); }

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
    const bool selected = clicked && editor.Tick(false) && context->NavWindow == tree && context->HoveredWindow == tree;
    bool released = true;
    if (selected && beforeFocus)
    {
        *beforeFocus = SelectionBounds(*viewport);
        io.AddKeyEvent(ImGuiKey_F, true);
        const bool pressed = editor.Tick(false);
        io.AddKeyEvent(ImGuiKey_F, false);
        released = pressed && editor.Tick(false);
    }
    io.ConfigInputTrickleEventQueue = trickle;
    ImGui::RemoveContextHook(context, hookId);
    return (selected && released) || Failed("select character in Outliner");
}

static bool CheckOutlinerFocus(MIKU::MikuEditor& editor, bool portrait)
{
    // BreathYou starts with a cropped portrait. In MotionStudy the second character starts on the right.
    ImRect before;
    if (!SelectOutlinerActor(editor, portrait ? 0 : 1, &before)) { return false; }
    ImGuiWindow* viewport = ImGui::FindWindowByName("Viewport");
    const ImRect image = viewport->InnerRect;
    const auto offCenter = [&](const ImRect& bounds) {
        return std::abs(bounds.GetCenter().x - image.GetCenter().x) > image.GetWidth() * .05f;
    };
    if (before.IsInverted() || (portrait ? image.Contains(before) : !offCenter(before)))
    { return Failed("select character with pointer and focus in Outliner"); }
    const ImRect after = SelectionBounds(*viewport);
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

bool CaptureEditorDetails(std::string projectFile, std::string output, bool previewBatch)
{
    // Frame-limited sessions skip the user's layout, recent files and autosave.
    std::string options[] = {"EditorScenePanelsTests", "--project", std::move(projectFile), "--map", "Scenes/BreathYou.map",
                             "--frames", "60", "--width", "1280", "--height", "1280", "--capture-ui", output};
    char* arguments[std::size(options)];
    for (size_t i = 0; i < std::size(options); ++i) { arguments[i] = options[i].data(); }
    MIKU::MikuEditor editor;
    if (!editor.Init(static_cast<int>(std::size(arguments)), arguments)) { return Failed("initialize Details capture"); }
    const auto advance = [&editor](int frames)
    {
        while (frames-- > 0) { if (!editor.Tick(false)) { return false; } }
        return true;
    };
    constexpr int actor = 0;
    if (!advance(4) || !SelectOutlinerActor(editor, actor)) { return false; }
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

    const ImGuiID mesh = ImHashData(&actor, sizeof(actor), details->ID);
    const ImGuiID meshCategory = ImHashStr("Mesh", 0, ImHashStr("Details categories", 0, mesh));
    constexpr int bodySection = 0;
    const ImGuiID model = ImHashStr("Characters/BreathYou/BreathYou-Skeletal.gltf", 0, mesh);
    const ImGuiID row = ImHashStr("Batch properties", 0, ImHashData(&bodySection, sizeof(bodySection), model));
    const ImGuiID body = ImHashStr("##MeshBatch", 0, row);
    const auto activate = [&](ImGuiID control)
    {
        ImGui::SetFocusID(control, details);
        if (!advance(1) || !ImGui::GetCurrentContext()->NavIdIsAlive || ImGui::GetCurrentContext()->NavId != control)
        { return false; }
        ImGui::ActivateItemByID(control);
        return advance(2);
    };
    if (!activate(meshCategory)) { return Failed("select Mesh category"); }
    if (!activate(body) || !details->StateStorage.GetInt(body)) { return Failed("expand Body batch #0"); }
    if (previewBatch)
    {
        if (!activate(ImHashStr("##ViewBatch", 0, row)) || !advance(3)) { return Failed("open Body batch #0"); }
        ImGuiWindow* viewer = ImGui::FindWindowByName("Asset Viewer");
        if (!viewer || !viewer->DockTabIsVisible || viewer->Viewport != ImGui::GetMainViewport())
        { return Failed("show batch in Asset Viewer"); }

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
        if (!captured) { return Failed("render Body batch #0 in Asset Viewer"); }
    }
    else
    {
        ImGui::GetCurrentContext()->NavCursorVisible = false;
        if (!advance(6) || !editor.Tick(true)) { return Failed("render Details"); }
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
