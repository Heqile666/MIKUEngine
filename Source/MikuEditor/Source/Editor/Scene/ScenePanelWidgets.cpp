#include "ScenePanelWidgets.h"
#include <misc/cpp/imgui_stdlib.h>

namespace MIKU::ScenePanelWidgets
{
    using EditorIcons::Icon;

    EntityType GetEntityType(const EntityRegistry& registry, SceneEntity entity)
    {
        if (registry.TryGet<WorldEnvironmentComponent>(entity)) { return {"World Environment", Icon::Light, ImGuiCol_PlotLines}; }
        if (registry.TryGet<PostProcessVolumeComponent>(entity)) { return {"Post Process Volume", Icon::Cube, ImGuiCol_PlotLines}; }
        if (registry.TryGet<FolderComponent>(entity)) { return {"Folder", Icon::Folder, ImGuiCol_PlotHistogram}; }
        if (registry.TryGet<PointLightComponent>(entity)) { return {"Point Light", Icon::Light, ImGuiCol_PlotHistogram}; }
        if (registry.TryGet<SpotLightComponent>(entity)) { return {"Spot Light", Icon::Light, ImGuiCol_PlotHistogram}; }
        if (registry.TryGet<CameraComponent>(entity)) { return {"Camera", Icon::Camera, ImGuiCol_PlotLines}; }
        if (registry.TryGet<DirectionalLightComponent>(entity)) { return {"Directional Light", Icon::Light, ImGuiCol_PlotHistogram}; }
        if (registry.TryGet<SkeletalMeshComponent>(entity)) { return {"Skeletal Mesh", Icon::SkeletalMesh, ImGuiCol_CheckMark}; }
        if (registry.TryGet<StaticMeshComponent>(entity)) { return {"Static Mesh", Icon::Mesh, ImGuiCol_CheckMark}; }
        return {"Entity", Icon::Cube, ImGuiCol_TextDisabled};
    }

    void DrawIcon(Icon icon, ImVec2 center, ImGuiCol color)
    {
        EditorIcons::Draw(*ImGui::GetWindowDrawList(), icon, center, ImGui::GetFontSize(), ImGui::GetColorU32(color));
    }

    void DrawSearchField(const char* id, const char* hint, std::string& filter)
    {
        const float font = ImGui::GetFontSize();
        const ImVec2 search = ImGui::GetCursorScreenPos();
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {font * 1.7f, ImGui::GetStyle().FramePadding.y});
        ImGui::SetNextItemWidth(-1.f);
        ImGui::InputTextWithHint(id, hint, &filter);
        ImGui::PopStyleVar();
        DrawIcon(Icon::Search, {search.x + font * .8f, search.y + ImGui::GetFrameHeight() * .5f}, ImGuiCol_TextDisabled);
    }
}
