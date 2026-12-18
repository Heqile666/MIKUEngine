#pragma once
#include "Framework/UI/EditorIcons.h"
#include "Engine/World/EntityRegistry.h"
#include <string>
#include <string_view>

namespace MIKU::ScenePanelWidgets
{
    struct EntityType
    {
        const char* name;
        EditorIcons::Icon icon;
        ImGuiCol color;
    };

    // Outliner rows, viewport markers and inspector sections share the same component presentation.
    template<class T> constexpr EntityType ComponentType();
    template<> constexpr EntityType ComponentType<AudioSourceComponent>()
    { return {"Audio Source", EditorIcons::Icon::Audio, ImGuiCol_PlotLines}; }
    template<> constexpr EntityType ComponentType<ParticleEmitterComponent>()
    { return {"Particle Emitter", EditorIcons::Icon::ParticleEmitter, ImGuiCol_PlotHistogram}; }
    template<> constexpr EntityType ComponentType<WorldEnvironmentComponent>()
    { return {"World Environment", EditorIcons::Icon::World, ImGuiCol_PlotLines}; }
    template<> constexpr EntityType ComponentType<PostProcessVolumeComponent>()
    { return {"Post Process Volume", EditorIcons::Icon::PostProcessVolume, ImGuiCol_PlotLines}; }
    template<> constexpr EntityType ComponentType<FolderComponent>()
    { return {"Folder", EditorIcons::Icon::Folder, ImGuiCol_PlotHistogram}; }
    template<> constexpr EntityType ComponentType<PointLightComponent>()
    { return {"Point Light", EditorIcons::Icon::PointLight, ImGuiCol_PlotHistogram}; }
    template<> constexpr EntityType ComponentType<SpotLightComponent>()
    { return {"Spot Light", EditorIcons::Icon::SpotLight, ImGuiCol_PlotHistogram}; }
    template<> constexpr EntityType ComponentType<CameraComponent>()
    { return {"Camera", EditorIcons::Icon::Camera, ImGuiCol_PlotLines}; }
    template<> constexpr EntityType ComponentType<DirectionalLightComponent>()
    { return {"Directional Light", EditorIcons::Icon::DirectionalLight, ImGuiCol_PlotHistogram}; }
    template<> constexpr EntityType ComponentType<SkeletalMeshComponent>()
    { return {"Skeletal Mesh", EditorIcons::Icon::SkeletalMesh, ImGuiCol_CheckMark}; }
    template<> constexpr EntityType ComponentType<StaticMeshComponent>()
    { return {"Static Mesh", EditorIcons::Icon::Mesh, ImGuiCol_CheckMark}; }
    template<> constexpr EntityType ComponentType<TransformComponent>()
    { return {"Transform", EditorIcons::Icon::Transform, ImGuiCol_Text}; }

    EntityType GetEntityType(const EntityRegistry& registry, SceneEntity entity);
    bool MatchesEntityFilter(const EntityRegistry& registry, SceneEntity entity, std::string_view filter);
    void DrawIcon(EditorIcons::Icon icon, ImVec2 center, ImGuiCol color);
    void DrawSearchField(const char* id, const char* hint, std::string& filter);
}
