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

    static bool DrawSizeButton(EditorIcons::Icon icon, const char* hint, bool& useToolbar)
    {
        constexpr const char* label = "###AnimationWindowSize";
        ImGuiWindow* window = ImGui::GetCurrentWindow();
        const float size = ImGui::GetFontSize();
        if (window->DockIsActive)
        {
            // The dock host owns the tab strip and receives all input on it.
            if (!window->DockNode || !ImGui::DockNodeBeginAmendTabBar(window->DockNode))
            {
                useToolbar = true;
                return false;
            }
            ImGui::PushOverrideID(window->ID);
            ImGui::SetNextItemWidth(ImGui::GetFrameHeight());
            const bool pressed = ImGui::TabItemButton(label, ImGuiTabItemFlags_Trailing | ImGuiTabItemFlags_NoTooltip);
            if (ImGui::IsItemVisible() && ImGui::GetItemRectSize().x > 0.f)
            {
                const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
                EditorIcons::Draw(*ImGui::GetWindowDrawList(), icon, rect.GetCenter(), size * .85f, ImGui::GetColorU32(ImGuiCol_Text));
                ImGui::SetItemTooltip("%s", hint);
            }
            ImGui::PopID();
            ImGui::DockNodeEndAmendTabBar();
            return pressed;
        }

        // Use the same inset, spacing and navigation layer as ImGui's title-bar close button.
        const ImGuiStyle& style = ImGui::GetStyle();
        const ImRect title = window->TitleBarRect();
        const float right = title.Max.x - window->WindowBorderSize - style.FramePadding.x - size - style.ItemInnerSpacing.x;
        const float top = title.Min.y + style.FramePadding.y;
        const ImRect rect(right - size, top, right, top + size);
        const ImGuiID id = window->GetID(label);
        const auto layer = window->DC.NavLayerCurrent;
        window->DC.NavLayerCurrent = ImGuiNavLayer_Menu;
        ImGui::PushClipRect(title.Min, title.Max, false);
        bool pressed = false;
        if (ImGui::ItemAdd(rect, id, nullptr, ImGuiItemFlags_NoNavDefaultFocus))
        {
            bool hovered, held;
            pressed = ImGui::ButtonBehavior(rect, id, &hovered, &held);
            ImVec2 center = rect.GetCenter();
            center.x -= .5f;
            center.y -= .5f;
            if (hovered)
            {
                window->DrawList->AddCircleFilled(center, size * .5f + 1.f,
                    ImGui::GetColorU32(held ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered));
            }
            ImGui::RenderNavCursor(rect, id, ImGuiNavRenderCursorFlags_Compact);
            EditorIcons::Draw(*window->DrawList, icon, center, size * .85f, ImGui::GetColorU32(ImGuiCol_Text));
            ImGui::SetItemTooltip("%s", hint);
        }
        ImGui::PopClipRect();
        window->DC.NavLayerCurrent = layer;
        return pressed;
    }

    void AnimationEditor::DrawWindowBar(SceneEntity& selection, bool compact, bool workspace)
    {
        const bool showReturn = !workspace && expandedWorkspace;
        const auto icon = maximized ? EditorIcons::Icon::RestoreWindow : EditorIcons::Icon::MaximizeWindow;
        const char* hint = maximized ? "Restore animation window" : "Maximize animation window";
        bool useToolbar = false;
        bool toggle = !showReturn && DrawSizeButton(icon, hint, useToolbar);
        if (!ImGui::BeginMenuBar()) { return; }
        ImGui::PushOverrideID(ImGui::GetCurrentWindow()->ID);
        if (showReturn)
        {
            if (ImGui::Button("Return to panel")) { expandedWorkspace = false; maximized.reset(); focus = true; }
        }
        else
        {
            const ImGuiStyle& style = ImGui::GetStyle();
            const float font = ImGui::GetFontSize();
            const float buttonWidth = useToolbar ? font + 2.f * style.FramePadding.x : 0.f;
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
            if (useToolbar)
            {
                ImGui::SetCursorPosX(buttonX);
                toggle = EditorIcons::ToolButton("###AnimationWindowSize", icon, nullptr, hint);
            }
            if (toggle)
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
