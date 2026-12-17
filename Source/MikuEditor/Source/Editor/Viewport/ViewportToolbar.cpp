#include "ViewportTools.h"
#include "Framework/UI/EditorIcons.h"
#include "Editor/Scene/ScenePanels.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cstdio>

namespace MIKU
{
    namespace
    {
        using EditorIcons::Icon;
        constexpr ImGuiKeyChord ToggleRealtime = ImGuiMod_Ctrl | ImGuiKey_R;
        constexpr ImGuiKeyChord ToggleImmersive = ImGuiKey_F11;
        constexpr ImGuiKeyChord ToggleLocal = ImGuiMod_Ctrl | ImGuiKey_GraveAccent;

        struct TransformCommand
        {
            TransformTool tool;
            Icon icon;
            const char* label;
            ImGuiKey key;
            const char* hint;
        };
        constexpr TransformCommand TransformCommands[] = {
            {TransformTool::Select, Icon::Focus, "Select", ImGuiKey_Q, "Select (Q)"},
            {TransformTool::Move, Icon::Move, "Move", ImGuiKey_W, "Move (W). Hold V to snap to a vertex. Drag the pivot with MMB."},
            {TransformTool::Rotate, Icon::Rotate, "Rotate", ImGuiKey_E, "Rotate (E)"},
            {TransformTool::Scale, Icon::Scale, "Scale", ImGuiKey_R, "Scale (R)"}
        };
        struct ViewCommand
        {
            const char* label;
            ImGuiKeyChord key;
        };
        constexpr ViewCommand Projections[] = {
            {"Perspective", ImGuiMod_Alt | ImGuiKey_G},
            {"Front", ImGuiMod_Alt | ImGuiKey_H},
            {"Top", ImGuiMod_Alt | ImGuiKey_J},
            {"Right", ImGuiMod_Alt | ImGuiMod_Shift | ImGuiKey_K},
            {"Back", ImGuiMod_Alt | ImGuiMod_Shift | ImGuiKey_H},
            {"Bottom", ImGuiMod_Alt | ImGuiMod_Shift | ImGuiKey_J},
            {"Left", ImGuiMod_Alt | ImGuiKey_K}
        };
        constexpr ViewCommand Shading[] = {
            {"Lit", ImGuiMod_Alt | ImGuiKey_4},
            {"Unlit", ImGuiMod_Alt | ImGuiKey_3},
            {"Wireframe", ImGuiMod_Alt | ImGuiKey_2}
        };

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
            if (!registry.TryGet<CameraComponent>(entity) || !registry.IsLevelVisible(registry.GetLevelId(entity))) { continue; }
            ImGui::PushID(static_cast<int>(entity));
            if (ImGui::Selectable(registry.TryGet<NameComponent>(entity)->name.c_str(), entity == active))
            { panels.SetViewportCamera(entity); }
            ImGui::PopID();
        }
    }

    void ViewportTools::SetProjection(ViewportProjection mode, EditorCamera& camera, ScenePanels& panels,
                                      const EntityRegistry& registry, glm::vec3 focus)
    {
        SceneCameraPose pose;
        if (registry.TryGetCameraPose(panels.GetViewportCamera(), pose)) { camera.Adopt(pose, focus); }
        panels.SetViewportCamera(NullSceneEntity);
        camera.SetProjection(mode);
    }

    void ViewportTools::StoreBookmark(size_t index, const EditorCamera& camera, const ScenePanels& panels,
                                      const EntityRegistry& registry, glm::vec3 focus)
    {
        bookmarks[index] = camera;
        SceneCameraPose pose;
        if (registry.TryGetCameraPose(panels.GetViewportCamera(), pose)) { bookmarks[index]->Adopt(pose, focus); }
    }

    void ViewportTools::RecallBookmark(size_t index, EditorCamera& camera, ScenePanels& panels) const
    {
        if (!bookmarks[index]) { return; }
        panels.SetViewportCamera(NullSceneEntity);
        const float speed = camera.speed;
        const float sensitivity = camera.sensitivity;
        camera = *bookmarks[index];
        camera.speed = speed;
        camera.sensitivity = sensitivity;
    }

    void ViewportTools::HandleShortcuts(EditorCamera& camera, ScenePanels& panels,
                                        const EntityRegistry& registry, glm::vec3 focus)
    {
        if (ImGui::GetIO().WantTextInput || ImGui::IsAnyMouseDown() || dragging || movingPivot ||
            selectionMode != SelectionMode::None) { return; }
        if (ImGui::IsKeyChordPressed(ToggleRealtime)) { realtime = !realtime; }
        if (ImGui::IsKeyChordPressed(ToggleImmersive)) { immersive = !immersive; }
        for (int i = 0; i < IM_ARRAYSIZE(Projections); ++i)
        {
            if (ImGui::IsKeyChordPressed(Projections[i].key))
            {
                SetProjection(static_cast<ViewportProjection>(i), camera, panels, registry, focus);
            }
        }
        for (int i = 0; i < IM_ARRAYSIZE(Shading); ++i)
        {
            if (ImGui::IsKeyChordPressed(Shading[i].key)) { viewMode = static_cast<SceneViewMode>(i); }
        }
        for (size_t index = 0; index < bookmarks.size(); ++index)
        {
            const ImGuiKey key = static_cast<ImGuiKey>(ImGuiKey_0 + index);
            if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | key)) { StoreBookmark(index, camera, panels, registry, focus); }
            if (ImGui::IsKeyChordPressed(key)) { RecallBookmark(index, camera, panels); }
        }
        if (gameView) { return; }
        for (const TransformCommand& command : TransformCommands)
        {
            if (ImGui::IsKeyChordPressed(command.key)) { tool = command.tool; }
        }
        if (ImGui::IsKeyChordPressed(ImGuiKey_Space))
        {
            tool = tool == TransformTool::Move ? TransformTool::Rotate :
                   tool == TransformTool::Rotate ? TransformTool::Scale : TransformTool::Move;
        }
        if (ImGui::IsKeyChordPressed(ToggleLocal)) { local = !local; }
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
            if (ImGui::MenuItem(command.label, ImGui::GetKeyName(command.key), tool == command.tool)) { tool = command.tool; }
        }
        ImGui::Separator();
        ImGui::MenuItem("Local axes", ImGui::GetKeyChordName(ToggleLocal), &local);
        if (ImGui::BeginMenu("Snapping")) { DrawSnapItems(); ImGui::EndMenu(); }
    }

    void ViewportTools::DrawCameraItems(EditorCamera& camera, ScenePanels& panels, const EntityRegistry& registry, glm::vec3 focus)
    {
        ImGui::SeparatorText("Projection");
        for (int i = 0; i < IM_ARRAYSIZE(Projections); ++i)
        {
            const ViewportProjection projectionMode = static_cast<ViewportProjection>(i);
            const bool selected = camera.projection == projectionMode && panels.GetViewportCamera() == NullSceneEntity;
            if (ImGui::MenuItem(Projections[i].label, ImGui::GetKeyChordName(Projections[i].key), selected))
            {
                SetProjection(projectionMode, camera, panels, registry, focus);
            }
        }
        ImGui::SeparatorText("Camera");
        DrawViewportCameraItems(registry, panels);
        ImGui::Separator();
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.f);
        ImGui::DragFloat("Fly speed", &camera.speed, .1f, EditorCamera::MinFlySpeed, EditorCamera::MaxFlySpeed, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Hold the right mouse button and scroll in a perspective viewport to adjust fly speed.");
        ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.f);
        ImGui::DragFloat("Mouse sensitivity", &camera.sensitivity, .01f, .01f, 2.f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
        if (ImGui::BeginMenu("Bookmarks"))
        {
            ImGui::TextDisabled("Ctrl + 0-9 to store, 0-9 to recall");
            for (size_t index = 0; index < bookmarks.size(); ++index)
            {
                ImGui::PushID(static_cast<int>(index));
                const std::string label = "Bookmark " + std::to_string(index);
                if (ImGui::MenuItem(label.c_str(), nullptr, false, bookmarks[index].has_value()))
                {
                    RecallBookmark(index, camera, panels);
                }
                ImGui::SameLine();
                if (ImGui::SmallButton("Store"))
                {
                    StoreBookmark(index, camera, panels, registry, focus);
                }
                ImGui::PopID();
            }
            ImGui::EndMenu();
        }
    }

    void ViewportTools::DrawShadingItems()
    {
        for (int i = 0; i < IM_ARRAYSIZE(Shading); ++i)
        {
            const SceneViewMode mode = static_cast<SceneViewMode>(i);
            if (ImGui::MenuItem(Shading[i].label, ImGui::GetKeyChordName(Shading[i].key), viewMode == mode)) { viewMode = mode; }
        }
    }

    void ViewportTools::DrawShowItems(bool& grid, ImGuiKeyChord gameViewShortcut)
    {
        ImGui::MenuItem("Game View", ImGui::GetKeyChordName(gameViewShortcut), &gameView);
        ImGui::MenuItem("Realtime", ImGui::GetKeyChordName(ToggleRealtime), &realtime);
        ImGui::MenuItem("Immersive Mode", ImGui::GetKeyChordName(ToggleImmersive), &immersive);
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

        const char* shading = Shading[static_cast<int>(viewMode)].label;
        const NameComponent* sceneCamera = registry.TryGet<NameComponent>(panels.GetViewportCamera());
        const char* cameraLabel = sceneCamera ? sceneCamera->name.c_str() : Projections[static_cast<int>(camera.projection)].label;
        char increment[24];
        const float step = tool == TransformTool::Rotate ? rotateStep : tool == TransformTool::Scale ? scaleStep : moveStep;
        std::snprintf(increment, sizeof(increment), tool == TransformTool::Rotate ? "%g°" : "%g", step);

        const float gap = style.ItemInnerSpacing.x;
        const float groupGap = font * .7f;
        const float iconWidth = font + style.FramePadding.x * 2.f;
        const float comboPadding = ImGui::GetFrameHeight() + style.FramePadding.x * 2.f;
        const float snapWidth = ImGui::CalcTextSize(increment).x + comboPadding;
        const float cameraWidth = std::min(ImGui::CalcTextSize(cameraLabel).x + comboPadding, font * 11.f);
        const float shadingWidth = ImGui::CalcTextSize(shading).x + comboPadding;
        const float rightWidth = cameraWidth + shadingWidth + iconWidth + gap * 2.f;
        const float leftWidth = iconWidth * 6.f + snapWidth + gap * 4.f + groupGap * 2.f;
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
