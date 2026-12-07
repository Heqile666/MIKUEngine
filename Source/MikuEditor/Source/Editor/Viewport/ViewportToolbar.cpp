#include "ViewportTools.h"
#include "Framework/UI/EditorIcons.h"
#include "Editor/Scene/ScenePanels.h"
#include <algorithm>
#include <cstdio>

namespace MIKU
{
    namespace
    {
        using EditorIcons::Icon;

        struct TransformCommand
        {
            TransformTool tool;
            Icon icon;
            const char* label;
            const char* key;
            const char* hint;
        };
        constexpr TransformCommand TransformCommands[] = {
            {TransformTool::Move, Icon::Move, "Move", "W", "Move (W)"},
            {TransformTool::Rotate, Icon::Rotate, "Rotate", "E", "Rotate (E)"},
            {TransformTool::Scale, Icon::Scale, "Scale", "R", "Scale (R)"}
        };
        constexpr const char* ProjectionNames[] = {"Perspective", "Front", "Top", "Right"};
        constexpr const char* ShadingNames[] = {"Lit", "Unlit", "Wireframe"};

        bool ToggleButton(const char* id, Icon icon, bool active, const char* hint)
        {
            if (active) { ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header)); }
            const bool pressed = EditorIcons::ToolButton(id, icon, nullptr, hint);
            if (active) { ImGui::PopStyleColor(); }
            return pressed;
        }
    }

    void DrawViewportCameraItems(const EntityRegistry& registry, ScenePanels& panels)
    {
        const SceneEntity active = panels.GetViewportCamera();
        if (ImGui::Selectable("Editor camera", active == NullSceneEntity)) { panels.SetViewportCamera(NullSceneEntity); }
        for (const SceneEntity entity : registry.GetEntities())
        {
            if (!registry.TryGet<CameraComponent>(entity)) { continue; }
            ImGui::PushID(static_cast<int>(entity));
            if (ImGui::Selectable(registry.TryGet<NameComponent>(entity)->name.c_str(), entity == active))
            { panels.SetViewportCamera(entity); }
            ImGui::PopID();
        }
    }

    void ViewportTools::DrawSnapItems()
    {
        ImGui::MenuItem("Snap to increments", nullptr, &snap);
        const float width = ImGui::GetFontSize() * 6.f;
        ImGui::SetNextItemWidth(width);
        ImGui::DragFloat("Distance", &moveStep, .01f, .001f, 1000.f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetNextItemWidth(width);
        ImGui::DragFloat("Degrees", &rotateStep, 1.f, 1.f, 180.f, "%.0f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetNextItemWidth(width);
        ImGui::DragFloat("Scale step", &scaleStep, .01f, .01f, 10.f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    }

    void ViewportTools::DrawTransformItems()
    {
        for (const TransformCommand& command : TransformCommands)
        {
            if (ImGui::MenuItem(command.label, command.key, tool == command.tool)) { tool = command.tool; }
        }
        ImGui::Separator();
        ImGui::MenuItem("Local axes", nullptr, &local);
        if (ImGui::BeginMenu("Snapping")) { DrawSnapItems(); ImGui::EndMenu(); }
    }

    void ViewportTools::DrawCameraItems(EditorCamera& camera, ScenePanels& panels, const EntityRegistry& registry, glm::vec3 focus)
    {
        ImGui::SeparatorText("Projection");
        for (int i = 0; i < IM_ARRAYSIZE(ProjectionNames); ++i)
        {
            const ViewportProjection projectionMode = static_cast<ViewportProjection>(i);
            const bool selected = camera.projection == projectionMode && panels.GetViewportCamera() == NullSceneEntity;
            if (ImGui::MenuItem(ProjectionNames[i], nullptr, selected))
            {
                SceneCameraPose pose;
                if (registry.TryGetCameraPose(panels.GetViewportCamera(), pose)) { camera.Adopt(pose, focus); }
                panels.SetViewportCamera(NullSceneEntity);
                camera.SetProjection(projectionMode);
            }
        }
        ImGui::SeparatorText("Camera");
        DrawViewportCameraItems(registry, panels);
        ImGui::Separator();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.f);
        ImGui::DragFloat("Fly speed", &camera.speed, .1f, EditorCamera::MinFlySpeed, EditorCamera::MaxFlySpeed, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Hold the right mouse button and scroll in a perspective viewport to adjust fly speed.");
        if (ImGui::BeginMenu("Bookmarks"))
        {
            for (size_t index = 0; index < bookmarks.size(); ++index)
            {
                ImGui::PushID(static_cast<int>(index));
                const std::string label = "Bookmark " + std::to_string(index + 1);
                if (ImGui::MenuItem(label.c_str(), nullptr, false, bookmarks[index].has_value()))
                {
                    panels.SetViewportCamera(NullSceneEntity);
                    camera = *bookmarks[index];
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Store"))
                {
                    bookmarks[index] = camera;
                    SceneCameraPose pose;
                    if (registry.TryGetCameraPose(panels.GetViewportCamera(), pose)) { bookmarks[index]->Adopt(pose, focus); }
                }
                ImGui::PopID();
            }
            ImGui::EndMenu();
        }
    }

    void ViewportTools::DrawShadingItems()
    {
        for (int i = 0; i < IM_ARRAYSIZE(ShadingNames); ++i)
        {
            const SceneViewMode mode = static_cast<SceneViewMode>(i);
            if (ImGui::MenuItem(ShadingNames[i], nullptr, viewMode == mode)) { viewMode = mode; }
        }
    }

    void ViewportTools::DrawShowItems(bool& grid, ImGuiKeyChord gameViewShortcut)
    {
        ImGui::MenuItem("Game View", ImGui::GetKeyChordName(gameViewShortcut), &gameView);
        ImGui::MenuItem("Ground grid", nullptr, &grid, !gameView);
    }

    void ViewportTools::DrawToolbar(EditorCamera& camera, ScenePanels& panels, const EntityRegistry& registry, glm::vec3 focus,
                                    bool& grid, ImGuiKeyChord gameViewShortcut)
    {
        const float font = ImGui::GetFontSize();
        const ImGuiStyle& style = ImGui::GetStyle();
        const float inset = style.FramePadding.y;
        const float barHeight = ImGui::GetFrameHeight() + 2.f * inset;
        const ImVec2 work = ImGui::GetContentRegionAvail();
        if (work.x < ImGui::GetFrameHeight() || work.y < barHeight + style.ItemSpacing.y + 1.f) { return; }

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {style.FramePadding.x, inset});
        ImGui::PushStyleColor(ImGuiCol_ChildBg, style.Colors[ImGuiCol_MenuBarBg]);
        const bool visible = ImGui::BeginChild("Viewport toolbar", {0, barHeight},
            ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_NavFlattened,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleColor();
        ImGui::PopStyleVar();
        if (!visible) { ImGui::EndChild(); return; }

        const char* shading = ShadingNames[static_cast<int>(viewMode)];
        const NameComponent* sceneCamera = registry.TryGet<NameComponent>(panels.GetViewportCamera());
        const char* cameraLabel = sceneCamera ? sceneCamera->name.c_str() : ProjectionNames[static_cast<int>(camera.projection)];
        char increment[24];
        const float step = tool == TransformTool::Move ? moveStep : tool == TransformTool::Rotate ? rotateStep : scaleStep;
        std::snprintf(increment, sizeof(increment), tool == TransformTool::Rotate ? "%g°" : "%g", step);

        const float gap = style.ItemInnerSpacing.x;
        const float groupGap = font * .7f;
        const float iconWidth = font + style.FramePadding.x * 2.f;
        const float comboPadding = ImGui::GetFrameHeight() + style.FramePadding.x * 2.f;
        const float snapWidth = ImGui::CalcTextSize(increment).x + comboPadding;
        const float cameraWidth = std::min(ImGui::CalcTextSize(cameraLabel).x + comboPadding, font * 11.f);
        const float shadingWidth = ImGui::CalcTextSize(shading).x + comboPadding;
        const float rightWidth = cameraWidth + shadingWidth + iconWidth + gap * 2.f;
        const float leftWidth = iconWidth * 5.f + snapWidth + gap * 3.f + groupGap * 2.f;
        const float width = ImGui::GetContentRegionAvail().x;
        const float right = ImGui::GetCursorPosX() + width;

        ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_MenuBarBg]);
        if (width < rightWidth + (gameView ? 0.f : iconWidth + groupGap))
        {
            if (EditorIcons::ToolButton("Viewport options", Icon::Settings, width > font * 7.f ? "Viewport" : nullptr, "Viewport options"))
            { ImGui::OpenPopup("Viewport options menu"); }
            if (ImGui::BeginPopup("Viewport options menu"))
            {
                if (!gameView && ImGui::BeginMenu("Transform")) { DrawTransformItems(); ImGui::EndMenu(); }
                if (ImGui::BeginMenu("Camera")) { DrawCameraItems(camera, panels, registry, focus); ImGui::EndMenu(); }
                if (ImGui::BeginMenu("View mode")) { DrawShadingItems(); ImGui::EndMenu(); }
                DrawShowItems(grid, gameViewShortcut);
                ImGui::EndPopup();
            }
        }
        else
        {
            if (!gameView && width >= leftWidth + groupGap + rightWidth)
            {
                for (const TransformCommand& command : TransformCommands)
                {
                    if (ToggleButton(command.label, command.icon, command.tool == tool, command.hint)) { tool = command.tool; }
                    ImGui::SameLine(0, command.tool == TransformTool::Scale ? groupGap : gap);
                }
                if (ToggleButton("Transform space", local ? Icon::Local : Icon::World, local,
                                 local ? "Local axes — switch to world" : "World axes — switch to local")) { local = !local; }
                ImGui::SameLine(0, groupGap);
                if (ToggleButton("Toggle snapping", Icon::Snap, snap, snap ? "Disable snapping" : "Enable snapping")) { snap = !snap; }
                ImGui::SameLine(0, gap);
                ImGui::SetNextItemWidth(snapWidth);
                if (ImGui::BeginCombo("##SnapStep", increment)) { DrawSnapItems(); ImGui::EndCombo(); }
                ImGui::SetItemTooltip("Set snapping increments");
            }
            else if (!gameView)
            {
                if (EditorIcons::ToolButton("Transform tools", Icon::Transform, nullptr, "Transform and snapping tools"))
                { ImGui::OpenPopup("Transform tools menu"); }
                if (ImGui::BeginPopup("Transform tools menu")) { DrawTransformItems(); ImGui::EndPopup(); }
            }
            if (gameView) { ImGui::SetCursorPosX(right - rightWidth); }
            else { ImGui::SameLine(right - rightWidth); }
            ImGui::SetNextItemWidth(cameraWidth);
            if (ImGui::BeginCombo("##ViewportCamera", cameraLabel, ImGuiComboFlags_HeightLarge))
            { DrawCameraItems(camera, panels, registry, focus); ImGui::EndCombo(); }
            ImGui::SetItemTooltip("Projection and camera: %s", cameraLabel);
            ImGui::SameLine(0, gap);
            ImGui::SetNextItemWidth(shadingWidth);
            if (ImGui::BeginCombo("##ViewMode", shading)) { DrawShadingItems(); ImGui::EndCombo(); }
            ImGui::SetItemTooltip("Viewport shading");
            ImGui::SameLine(0, gap);
            if (ToggleButton("Show", Icon::Eye, gameView, "Viewport visibility")) { ImGui::OpenPopup("Show options"); }
            if (ImGui::BeginPopup("Show options")) { DrawShowItems(grid, gameViewShortcut); ImGui::EndPopup(); }
        }
        ImGui::PopStyleColor();
        ImGui::EndChild();
    }
}
