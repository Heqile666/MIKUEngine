#pragma once
#include "Framework/UI/EditorIcons.h"
#include "Engine/World/EntityRegistry.h"
#include <string>

namespace MIKU::ScenePanelWidgets
{
    struct EntityType
    {
        const char* name;
        EditorIcons::Icon icon;
        ImGuiCol color;
    };

    EntityType GetEntityType(const EntityRegistry& registry, SceneEntity entity);
    void DrawIcon(EditorIcons::Icon icon, ImVec2 center, ImGuiCol color);
    void DrawSearchField(const char* id, const char* hint, std::string& filter);
}
