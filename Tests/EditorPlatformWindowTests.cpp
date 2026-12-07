#include "Editor/MikuEditorModule.h"
#include <imgui_internal.h>
#include <Windows.h>
#include <algorithm>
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

bool CheckNativeEditorWindows(std::string projectFile)
{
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

    ImGuiViewport* main = ImGui::GetMainViewport();
    HWND owner = static_cast<HWND>(main->PlatformHandleRaw);
    MONITORINFO display{sizeof(MONITORINFO)};
    if (!GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTONEAREST), &display)) { return Failed("monitor work area"); }
    const RECT& work = display.rcWork;
    const int width = work.right - work.left, height = work.bottom - work.top;
    if (!SetWindowPos(owner, nullptr, work.left, work.top, width / 2, height * 3 / 4, SWP_NOZORDER | SWP_NOACTIVATE) ||
        !advance(6)) { return Failed("main window resize"); }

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
