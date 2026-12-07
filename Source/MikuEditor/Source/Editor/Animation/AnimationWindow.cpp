#include "AnimationEditor.h"
#include "Framework/UI/EditorIcons.h"
#include <imgui_internal.h>
#include <algorithm>

namespace MIKU
{
    static ImRect AnimationWorkArea(ImGuiViewport* viewport)
    {
        ImVec2 origin = viewport->WorkPos;
        ImVec2 size = viewport->WorkSize;
        if (viewport != ImGui::GetMainViewport())
        {
            const ImGuiPlatformMonitor* monitor = ImGui::GetViewportPlatformMonitor(viewport);
            if (monitor && monitor->WorkSize.x > 0.f && monitor->WorkSize.y > 0.f)
            {
                origin = monitor->WorkPos;
                size = monitor->WorkSize;
            }
        }
        return {origin, {origin.x + size.x, origin.y + size.y}};
    }

    ImGuiWindowFlags AnimationEditor::ApplyWindowSize()
    {
        if (!maximized) { return 0; }
        ImGuiViewport* viewport = ImGui::FindViewportByID(maximized->viewport);
        if (!viewport) { viewport = ImGui::GetMainViewport(); }
        const ImRect area = AnimationWorkArea(viewport);
        if (maximized->fromDock && viewport != ImGui::GetMainViewport())
        {
            // An external dock host may contain other tabs. Give the expanded view its own window.
            ImGuiWindowClass windowClass;
            windowClass.ViewportFlagsOverrideSet = ImGuiViewportFlags_NoAutoMerge;
            ImGui::SetNextWindowClass(&windowClass);
        }
        else { ImGui::SetNextWindowViewport(viewport->ID); }
        if (maximized->restore)
        {
            ImGui::SetNextWindowPos({area.Min.x + maximized->offset.x, area.Min.y + maximized->offset.y});
            ImGui::SetNextWindowSize(maximized->size);
            maximized.reset();
            return 0;
        }
        ImGui::SetNextWindowPos(area.Min);
        ImGui::SetNextWindowSize(area.GetSize());
        return ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse |
               ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings;
    }

    void AnimationEditor::DrawWindowBar(SceneEntity& selection, bool compact, bool workspace)
    {
        if (!ImGui::BeginMenuBar()) { return; }
        ImGui::PushOverrideID(ImGui::GetCurrentWindow()->ID);
        if (!workspace && expandedWorkspace)
        {
            if (ImGui::Button("Return to panel")) { expandedWorkspace = false; maximized.reset(); focus = true; }
        }
        else
        {
            const ImGuiStyle& style = ImGui::GetStyle();
            const float font = ImGui::GetFontSize();
            const char* action = maximized ? "Restore" : "Maximize";
            const bool showCaption = ImGui::GetWindowWidth() >= font * 24.f;
            const float buttonWidth = font + 2.f * style.FramePadding.x +
                (showCaption ? style.ItemInnerSpacing.x + ImGui::CalcTextSize(action).x : 0.f);
            const float buttonX = ImGui::GetWindowWidth() - style.WindowPadding.x - buttonWidth;
            const float available = buttonX - ImGui::GetCursorPosX() - style.ItemSpacing.x;
            if (compact && !maximized && available > ImGui::CalcTextSize("Expand workspace").x + 2.f * style.FramePadding.x)
            {
                if (ImGui::Button("Expand workspace")) { expandedWorkspace = true; focus = true; }
            }
            else if (!compact && available > font * 7.f)
            {
                ImGui::SetNextItemWidth(std::min(available - ImGui::CalcTextSize("Character").x - style.ItemInnerSpacing.x,
                                                  ImGui::GetWindowWidth() * .65f));
                selection = DrawCharacterPicker(selection);
            }
            ImGui::SetCursorPosX(buttonX);
            const EditorIcons::Icon icon = maximized ? EditorIcons::Icon::RestoreWindow : EditorIcons::Icon::MaximizeWindow;
            if (EditorIcons::ToolButton("###AnimationWindowSize", icon, showCaption ? action : nullptr,
                                        maximized ? "Restore animation window" : "Maximize animation window"))
            {
                if (!maximized)
                {
                    ImGuiViewport* viewport = ImGui::GetWindowViewport();
                    const ImRect area = AnimationWorkArea(viewport);
                    const ImVec2 position = ImGui::GetWindowPos();
                    const bool fromDock = ImGui::IsWindowDocked();
                    maximized = WindowPlacement{viewport->ID, {position.x - area.Min.x, position.y - area.Min.y},
                                                ImGui::GetWindowSize(), fromDock};
                    if (fromDock) { expandedWorkspace = true; focus = true; }
                }
                else if (maximized->fromDock) { expandedWorkspace = false; maximized.reset(); focus = true; }
                else { maximized->restore = true; }
            }
        }
        ImGui::PopID();
        ImGui::EndMenuBar();
    }
}
