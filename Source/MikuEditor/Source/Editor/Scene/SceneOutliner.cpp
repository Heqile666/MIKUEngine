#include "ScenePanels.h"
#include "ScenePanelWidgets.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Framework/UI/EditorTheme.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cfloat>
#include <filesystem>
#include <unordered_map>
#include <unordered_set>

namespace MIKU
{
    using EditorIcons::Icon;
    using ScenePanelWidgets::DrawIcon;
    using ScenePanelWidgets::DrawSearchField;
    using ScenePanelWidgets::EntityType;
    using ScenePanelWidgets::GetEntityType;

    void ScenePanels::DrawLevelPicker(const EntityRegistry& registry, const LevelEditor& levels, LevelAction& action)
    {
        const bool compact = ImGui::GetContentRegionAvail().x < ImGui::GetFontSize() * 16.f;
        if (EditorIcons::ToolButton("##Levels", Icon::Layers, compact ? nullptr : "Levels", "Add a level or preview streaming", previewStreaming))
        { ImGui::OpenPopup("Levels"); }
        if (ImGui::BeginPopup("Levels"))
        {
            ImGui::MenuItem("Preview Streaming", nullptr, &previewStreaming);
            ImGui::SetItemTooltip("Use the viewport camera to test streaming volumes on loaded dynamic levels.");
            ImGui::SeparatorText("Add Existing Level");
            const auto& maps = levels.listMaps();
            const auto& streaming = registry.GetStreamingLevels();
            const auto active = levels.document->GetPath().lexically_relative(levels.document->GetContentRoot());
            for (const auto& file : maps)
            {
                const std::string key = file.generic_u8string();
                const bool included = file == active || std::any_of(streaming.begin(), streaming.end(),
                    [&](const LevelStreaming& level) { return level.map == key; });
                if (ImGui::MenuItem(key.c_str(), nullptr, included, !included))
                { action.execute = [file](EditorSceneDocument& document) { return document.AddLevel(file); }; }
            }
            if (maps.empty()) { ImGui::TextDisabled("Create a map in the Content Browser first."); }
            ImGui::Separator();
            ImGui::TextDisabled("Right-click a level to manage it.");
            ImGui::EndPopup();
        }
        ImGui::SameLine();
    }

    void ScenePanels::DrawStreamingVolumes(const LevelStreaming& level, LevelAction& action)
    {
        auto volumes = level.volumes;
        bool changed = false;
        ImGui::TextDisabled("World-space boxes. Enter any box to show this level.");
        for (std::size_t index = 0; index < volumes.size(); ++index)
        {
            ImGui::PushID(static_cast<int>(index));
            ImGui::SeparatorText(("Volume " + std::to_string(index + 1)).c_str());
            auto& box = volumes[index];
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 17.f);
            changed |= ImGui::DragFloat3("Center", &box.center.x, .1f);
            ImGui::SetNextItemWidth(ImGui::GetFontSize() * 17.f);
            changed |= ImGui::DragFloat3("Half Extent", &box.halfExtent.x, .1f, .001f, FLT_MAX, "%.3f", ImGuiSliderFlags_AlwaysClamp);
            if (ImGui::SmallButton("Center on Camera")) { box.center = streamingViewpoint; changed = true; }
            ImGui::SameLine();
            const bool remove = ImGui::SmallButton("Remove");
            ImGui::PopID();
            if (remove) { volumes.erase(volumes.begin() + index); changed = true; break; }
        }
        ImGui::Separator();
        if (ImGui::Button("Add Volume"))
        {
            volumes.push_back({streamingViewpoint, glm::vec3(10.f)});
            changed = true;
        }
        if (changed)
        {
            action.execute = [id = level.id, boxes = std::move(volumes)](EditorSceneDocument& document) {
                return document.SetLevelVolumes(id, boxes);
            };
        }
    }

    void ScenePanels::DrawLevelMenu(const EntityRegistry& registry, const LevelStreaming* level,
                                    const LevelEditor& levels, LevelAction& action)
    {
        const LevelId id = level ? level->id : PersistentLevelId;
        const bool current = id == registry.GetCurrentLevelId();
        const bool visible = registry.IsLevelVisible(id);
        ImGui::TextDisabled("%s", level ? level->map.c_str() : "Persistent Level");
        if (ImGui::MenuItem("Make Current", nullptr, current, visible && !current))
        {
            action.execute = [id](EditorSceneDocument& document) { return document.SetCurrentLevel(id); };
            action.changesMap = false;
        }
        const bool canMove = visible && std::any_of(selection.begin(), selection.end(),
            [&](SceneEntity entity) { return registry.GetLevelId(entity) != id; });
        if (ImGui::MenuItem("Move Selected Entities to Level", nullptr, false, canMove))
        {
            action.execute = [entities = GetSelectedHierarchy(registry), id](EditorSceneDocument& document) {
                return document.MoveEntitiesToLevel(entities, id);
            };
        }
        if (!level) { return; }
        ImGui::Separator();
        const bool previewing = previewStreaming && !level->alwaysLoaded && !level->volumes.empty();
        if (ImGui::MenuItem(level->visible ? "Hide Level" : "Show Level", nullptr, false, level->loaded && !previewing))
        { action.execute = [id, show = !level->visible](EditorSceneDocument& document) { return document.SetLevelVisible(id, show); }; }
        if (previewing && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        { ImGui::SetTooltip("Turn off Preview Streaming to set visibility manually."); }
        const bool animationDirty = registry.GetLevelId(levels.unsavedAnimationTarget) == id;
        const bool canUnload = !level->alwaysLoaded && !animationDirty;
        if (ImGui::MenuItem(level->loaded ? "Unload Level" : "Load Level", nullptr, false, !level->loaded || canUnload))
        { action.execute = [id, load = !level->loaded](EditorSceneDocument& document) { return document.SetLevelLoaded(id, load); }; }
        if (level->alwaysLoaded && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
        { ImGui::SetTooltip("Switch to Dynamic to unload this level."); }
        ImGui::SeparatorText("Streaming Method");
        if (ImGui::MenuItem("Always Loaded", nullptr, level->alwaysLoaded, !level->alwaysLoaded))
        { action.execute = [id](EditorSceneDocument& document) { return document.SetLevelAlwaysLoaded(id, true); }; }
        if (ImGui::MenuItem("Dynamic", nullptr, !level->alwaysLoaded, level->alwaysLoaded))
        { action.execute = [id](EditorSceneDocument& document) { return document.SetLevelAlwaysLoaded(id, false); }; }
        if (ImGui::BeginMenu("Streaming Volumes", !level->alwaysLoaded))
        {
            DrawStreamingVolumes(*level, action);
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Remove Level", nullptr, false, !animationDirty))
        { action.execute = [id](EditorSceneDocument& document) { return document.RemoveLevel(id); }; }
        ImGui::SetItemTooltip("Remove the reference from this world. Keep the map file.");
        if (animationDirty) { ImGui::TextDisabled("Save animation edits before unloading or removing this level."); }
    }

    bool ScenePanels::DrawOutliner(EntityRegistry& registry, const AssetReveal& reveal, const LevelEditor& levels, LevelAction& action)
    {
        const float font = ImGui::GetFontSize();
        if (levels.document && levels.listMaps) { DrawLevelPicker(registry, levels, action); }
        DrawSearchField("##EntityFilter", "Search names or components", filter);
        const bool filterChanged = ImGui::IsItemEdited() && !filter.empty();
        if (!levelError.empty())
        {
            if (ImGui::SmallButton("Dismiss")) { levelError.clear(); }
            ImGui::SameLine();
            ImGui::TextWrapped("%s", levelError.c_str());
        }
        bool edited = false;
        if (ImGui::BeginChild("Scene tree", {0, 0}))
        {
            // Reveal only the path picked this frame. A search keeps its own tree and never loses its query.
            const auto target = pendingOutlinerReveal;
            const bool locate = target != NullSceneEntity && target == GetSelectedEntity() &&
                                ScenePanelWidgets::MatchesEntityFilter(registry, target, filter);
            std::unordered_set<SceneEntity> ancestors;
            if (locate)
            {
                for (auto node = registry.GetParent(target); node != NullSceneEntity; node = registry.GetParent(node))
                { ancestors.insert(node); }
            }
            const float treeLeft = ImGui::GetCursorScreenPos().x;
            const ImGuiTreeNodeFlags rootFlags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth |
                ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_DrawLinesToNodes;
            SceneEntity source = NullSceneEntity, parent = NullSceneEntity, clicked = NullSceneEntity;
            LevelId destination = PersistentLevelId;
            const auto dropOn = [&](SceneEntity target, LevelId level)
            {
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MIKU_SCENE_ENTITY"))
                    { source = *static_cast<const SceneEntity*>(payload->Data); parent = target; destination = level; }
                    ImGui::EndDragDropTarget();
                }
            };
            std::vector<SceneEntity> visibleRows;
            const auto drawLevel = [&](const LevelStreaming* level)
            {
                const LevelId id = level ? level->id : PersistentLevelId;
                const bool current = id == registry.GetCurrentLevelId();
                const bool levelVisible = registry.IsLevelVisible(id);
                const bool markCurrent = current && !registry.GetStreamingLevels().empty();
                std::string label = level ? std::filesystem::u8path(level->map).filename().u8string() : "Persistent Level";
                if (level && !levelVisible) { label += level->loaded ? " (hidden)" : " (unloaded)"; }
                if (markCurrent) { label += " (current)"; }
                ImGui::PushFont(GetEditorHeadingFont(), 0.f);
                if (!levelVisible || markCurrent)
                { ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(levelVisible ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled)); }
                ImGuiTreeNodeFlags levelFlags = rootFlags | ImGuiTreeNodeFlags_OpenOnArrow;
                if (!levelVisible) { levelFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen; }
                if (levelVisible && (filterChanged || (locate && registry.GetLevelId(target) == id)))
                { ImGui::SetNextItemOpen(true); }
                const bool expanded = ImGui::TreeNodeEx(level ? level->map.c_str() : "Scene root", levelFlags, "%s", label.c_str());
                if (!levelVisible || markCurrent) { ImGui::PopStyleColor(); }
                ImGui::PopFont();
                if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
                {
                    locked = NullSceneEntity;
                    SelectEntity(NullSceneEntity);
                    if (levels.document && levelVisible && !current && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                    {
                        action.execute = [id](EditorSceneDocument& document) { return document.SetCurrentLevel(id); };
                        action.changesMap = false;
                    }
                }
                if (levels.document)
                {
                    ImGui::SetItemTooltip("%s\nRight-click for level actions. Double-click to make current.",
                        level ? level->map.c_str() : "Show World Settings in Details");
                    if (ImGui::BeginPopupContextItem())
                    {
                        DrawLevelMenu(registry, level, levels, action);
                        ImGui::EndPopup();
                    }
                }
                if (!levelVisible) { return; }
                dropOn(NullSceneEntity, id);
                if (!expanded) { return; }
                const auto& entities = registry.GetLevel(id)->GetEntities();
                std::unordered_set<SceneEntity> matches;
                if (!filter.empty())
                {
                    // Keep the path to each match so identically named parts can be distinguished.
                    for (const auto entity : entities)
                    {
                        if (!ScenePanelWidgets::MatchesEntityFilter(registry, entity, filter)) { continue; }
                        for (auto node = entity; node != NullSceneEntity; node = registry.GetParent(node))
                        {
                            if (!matches.insert(node).second) { break; }
                        }
                    }
                }
                std::unordered_map<SceneEntity, std::vector<SceneEntity>> children;
                for (const auto entity : entities)
                {
                    if (filter.empty() || matches.count(entity)) { children[registry.GetParent(entity)].push_back(entity); }
                }
                const auto drawRow = [&](const auto& self, SceneEntity entity) -> void
                {
                    const std::string& name = registry.TryGet<NameComponent>(entity)->name;
                    visibleRows.push_back(entity);
                    ImGui::PushID(static_cast<int>(entity));
                    const bool branch = children.count(entity) != 0;
                    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth |
                        ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_DefaultOpen;
                    if (!branch) { flags |= ImGuiTreeNodeFlags_Leaf; }
                    if (std::find(selection.begin(), selection.end(), entity) != selection.end()) { flags |= ImGuiTreeNodeFlags_Selected; }
                    // The trailing eye is a separate control. Keep the row out of its mouse hit area.
                    const ImVec2 rowOrigin = ImGui::GetCursorScreenPos();
                    const float rowHeight = ImGui::GetFrameHeight();
                    const float eyeLeft = rowOrigin.x + ImGui::GetContentRegionAvail().x - rowHeight;
                    if (visibleRows.size() % 2 == 0)
                    {
                        ImGui::GetWindowDrawList()->AddRectFilled({treeLeft, rowOrigin.y},
                            {eyeLeft + rowHeight, rowOrigin.y + rowHeight}, ImGui::GetColorU32(ImGuiCol_TableRowBgAlt));
                    }
                    ImGui::PushClipRect(rowOrigin, {eyeLeft, rowOrigin.y + rowHeight}, true);
                    if (branch && (filterChanged || ancestors.count(entity))) { ImGui::SetNextItemOpen(true); }
                    const bool open = ImGui::TreeNodeEx("##Entity", flags, "");
                    if (locate && entity == target && !ImGui::IsItemVisible()) { ImGui::SetScrollHereY(); }
                    if (ImGui::IsItemClicked() || (ImGui::IsItemActivated() && !ImGui::GetIO().MouseDown[0])) { clicked = entity; }
                    const EntityType type = GetEntityType(registry, entity);
                    const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
                    const float center = (min.y + max.y) * 0.5f;
                    // Reserve the disclosure arrow's full hit area on every row, including leaves.
                    const float iconLeft = min.x + ImGui::GetTreeNodeToLabelSpacing();
                    const ImRect iconBounds(iconLeft, min.y, iconLeft + font, max.y);
                    const auto ancestor = registry.GetParent(entity);
                    const bool hiddenByParent = ancestor != NullSceneEntity && !registry.IsVisible(ancestor);
                    auto& visibility = registry.TryGet<VisibilityComponent>(entity)->visible;
                    const bool visible = visibility && !hiddenByParent;
                    DrawIcon(type.icon, iconBounds.GetCenter(), visible ? type.color : ImGuiCol_TextDisabled);
                    const MeshComponent* mesh = registry.GetMesh(entity);
                    if (reveal && mesh && !mesh->asset.empty() && ImGui::IsItemHovered() &&
                        iconBounds.Contains(ImGui::GetMousePos()) && !ImGui::GetIO().KeyMods)
                    {
                        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                        ImGui::SetItemTooltip("Locate %s in Content Browser", mesh->asset.c_str());
                        if (ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
                            iconBounds.Contains(ImGui::GetIO().MouseClickedPos[ImGuiMouseButton_Left]) &&
                            !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left))
                        { reveal(std::filesystem::u8path(mesh->asset)); }
                    }
                    const char* text = name.empty() ? "Unnamed entity" : name.c_str();
                    const float side = max.y - min.y;
                    const float labelRight = max.x - side - ImGui::GetStyle().FramePadding.x;
                    const float labelLeft = iconBounds.Max.x + ImGui::GetStyle().ItemInnerSpacing.x;
                    if (labelRight > labelLeft)
                    {
                        if (!visible) { ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled)); }
                        ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), {labelLeft, center - font * .5f},
                            {labelRight, max.y}, labelRight, text, nullptr, nullptr);
                        if (!visible) { ImGui::PopStyleColor(); }
                    }
                    if (!iconBounds.Contains(ImGui::GetMousePos())) { ImGui::SetItemTooltip("%s\n%s", text, type.name); }
                    if (ImGui::BeginDragDropSource())
                    {
                        ImGui::SetDragDropPayload("MIKU_SCENE_ENTITY", &entity, sizeof(entity));
                        ImGui::TextUnformatted(text);
                        ImGui::EndDragDropSource();
                    }
                    dropOn(entity, id);
                    ImGui::PopClipRect();
                    ImGui::SameLine();
                    ImGui::SetCursorScreenPos({max.x - side, min.y});
                    ImGui::BeginDisabled(hiddenByParent);
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                    if (ImGui::Button("##RowVisibility", {side, side}))
                    {
                        visibility = !visibility;
                        edited = true;
                    }
                    ImGui::PopStyleColor();
                    DrawIcon(visible ? Icon::Eye : Icon::EyeOff, {max.x - side * .5f, center}, visible ? ImGuiCol_Text : ImGuiCol_TextDisabled);
                    ImGui::EndDisabled();
                    if (hiddenByParent && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                    { ImGui::SetTooltip("Hidden by parent"); }
                    else { ImGui::SetItemTooltip(visible ? "Hide entity and children" : "Show entity and children"); }
                    if (branch && open)
                    {
                        ImGui::Indent();
                        for (const SceneEntity child : children.at(entity)) { self(self, child); }
                        ImGui::Unindent();
                    }
                    ImGui::PopID();
                };
                for (const auto entity : children[NullSceneEntity]) { drawRow(drawRow, entity); }
                ImGui::TreePop();
            };
            // Expanding search results must not change the user's normal fold state.
            if (!filter.empty()) { ImGui::PushID("Filtered"); }
            drawLevel(nullptr);
            for (const auto& level : registry.GetStreamingLevels()) { drawLevel(&level); }
            if (!filter.empty()) { ImGui::PopID(); }
            if (clicked != NullSceneEntity)
            {
                if (ImGui::GetIO().KeyShift) { SelectRange(visibleRows, clicked, ImGui::GetIO().KeyCtrl); }
                else if (ImGui::GetIO().KeyCtrl) { ToggleSelection(clicked); }
                else { SelectEntity(clicked); }
            }
            if (registry.IsValid(source) && registry.GetLevelId(source) != destination)
            {
                if (parent != NullSceneEntity) { levelError = "Move entities to the same level before attaching them."; }
                else if (levels.document)
                {
                    if (std::find(selection.begin(), selection.end(), source) == selection.end()) { SelectEntity(source); }
                    action.execute = [entities = GetSelectedHierarchy(registry), destination](EditorSceneDocument& document) {
                        return document.MoveEntitiesToLevel(entities, destination);
                    };
                }
            }
            else if (registry.IsValid(source) && registry.GetParent(source) != parent)
            {
                if (registry.SetParent(source, parent, AttachmentRule::KeepWorld)) { edited = true; levelError.clear(); }
                else { levelError = "Cannot attach these entities while preserving the world transform."; }
            }
        }
        ImGui::EndChild();
        return edited;
    }
}
