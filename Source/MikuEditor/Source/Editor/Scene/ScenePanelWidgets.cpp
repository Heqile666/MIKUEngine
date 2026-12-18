#include "ScenePanelWidgets.h"
#include <misc/cpp/imgui_stdlib.h>
#include <algorithm>
#include <cctype>

namespace MIKU::ScenePanelWidgets
{
    using EditorIcons::Icon;

    namespace
    {
        struct ComponentEntry
        {
            EntityType type;
            bool (*present)(const EntityRegistry&, SceneEntity);
        };

        template<typename T> bool Has(const EntityRegistry& registry, SceneEntity entity)
        {
            return registry.TryGet<T>(entity) != nullptr;
        }

        template<class T> constexpr ComponentEntry Entry{ComponentType<T>(), Has<T>};

        // Use one icon per row, but keep every attached component searchable.
        constexpr ComponentEntry components[] = {
            Entry<ParticleEmitterComponent>,
            Entry<WorldEnvironmentComponent>,
            Entry<PostProcessVolumeComponent>,
            Entry<FolderComponent>,
            Entry<PointLightComponent>,
            Entry<SpotLightComponent>,
            Entry<CameraComponent>,
            Entry<DirectionalLightComponent>,
            Entry<SkeletalMeshComponent>,
            Entry<StaticMeshComponent>,
            Entry<AudioSourceComponent>,
        };
    }

    EntityType GetEntityType(const EntityRegistry& registry, SceneEntity entity)
    {
        for (const auto& entry : components)
        {
            if (entry.present(registry, entity)) { return entry.type; }
        }
        return {"Entity", Icon::Entity, ImGuiCol_Text};
    }

    bool MatchesEntityFilter(const EntityRegistry& registry, SceneEntity entity, std::string_view filter)
    {
        if (filter.empty()) { return true; }
        const auto matches = [filter](std::string_view text) {
            return std::search(text.begin(), text.end(), filter.begin(), filter.end(),
                [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) != text.end();
        };
        if (matches(registry.TryGet<NameComponent>(entity)->name)) { return true; }
        for (const auto& entry : components)
        {
            if (matches(entry.type.name) && entry.present(registry, entity)) { return true; }
        }
        return false;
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
