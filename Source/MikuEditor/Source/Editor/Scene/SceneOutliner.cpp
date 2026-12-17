#include "ScenePanels.h"
#include "ScenePanelWidgets.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Framework/UI/EditorTheme.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cfloat>
#include <cctype>
#include <filesystem>
#include <optional>
#include <unordered_map>

namespace MIKU
{
    using EditorIcons::Icon;
    using ScenePanelWidgets::DrawIcon;
    using ScenePanelWidgets::DrawSearchField;
    using ScenePanelWidgets::EntityType;
    using ScenePanelWidgets::GetEntityType;

    namespace
    {
        std::optional<float> DrawHierarchyColumns()
        {
            const ImVec2 start = ImGui::GetCursorScreenPos();
            const float width = ImGui::GetContentRegionAvail().x;
            const float height = ImGui::GetFrameHeight();
            const ImGuiStyle& style = ImGui::GetStyle();
            const float font = ImGui::GetFontSize();
            const float typeWidth = std::clamp(width * .30f, font * 6.f, font * 9.f);
            const float typeX = start.x + width - height - typeWidth;
            const bool showType = typeX - start.x >= font * 11.f;
            ImDrawList& draw = *ImGui::GetWindowDrawList();
            draw.AddRectFilled(start, {start.x + width, start.y + height}, ImGui::GetColorU32(ImGuiCol_TableHeaderBg));
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            const float y = start.y + (height - ImGui::GetFontSize()) * .5f;
            const ImU32 text = ImGui::GetColorU32(ImGuiCol_Text);
            draw.AddText({start.x + style.FramePadding.x, y}, text, "Item label");
            if (showType) { draw.AddText({typeX, y}, text, "Type"); }
            ImGui::PopFont();
            ImGui::Dummy({width, height});
            return showType ? std::optional<float>(typeX) : std::nullopt;
        }
    }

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
        if (ImGui::MenuItem("Move Selected Actors to Level", nullptr, false, canMove))
        { action.execute = [this, id](EditorSceneDocument& document) { return document.MoveActorsToLevel(selection, id); }; }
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
        DrawSearchField("##EntityFilter", "Search Outliner", filter);
        if (!levelError.empty())
        {
            if (ImGui::SmallButton("Dismiss")) { levelError.clear(); }
            ImGui::SameLine();
            ImGui::TextWrapped("%s", levelError.c_str());
        }
        bool edited = false;
        if (ImGui::BeginChild("Scene tree", {0, 0}))
        {
            const float treeLeft = ImGui::GetCursorScreenPos().x;
            const std::optional<float> typeColumn = DrawHierarchyColumns();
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
                std::string label = level ? std::filesystem::u8path(level->map).stem().u8string() : "Persistent Level";
                if (level && !levelVisible) { label += level->loaded ? " (hidden)" : " (unloaded)"; }
                if (markCurrent) { label += " (current)"; }
                ImGui::PushFont(GetEditorHeadingFont(), 0.f);
                if (!levelVisible || markCurrent)
                { ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(levelVisible ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled)); }
                ImGuiTreeNodeFlags levelFlags = rootFlags | ImGuiTreeNodeFlags_OpenOnArrow;
                if (!levelVisible) { levelFlags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen; }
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
                const auto& actors = registry.GetLevel(id)->GetActors();
                std::unordered_map<SceneEntity, std::vector<SceneEntity>> children;
                if (filter.empty())
                {
                    for (const auto actor : actors) { children[registry.GetParent(actor)].push_back(actor); }
                }
                const auto drawRow = [&](const auto& self, SceneEntity entity) -> void
                {
                    const std::string& name = registry.TryGet<NameComponent>(entity)->name;
                    if (!filter.empty() && std::search(name.begin(), name.end(), filter.begin(), filter.end(),
                        [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) == name.end())
                    { return; }
                    visibleRows.push_back(entity);
                    ImGui::PushID(static_cast<int>(entity));
                    const bool branch = filter.empty() && children.count(entity);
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
                    const bool open = ImGui::TreeNodeEx("##Entity", flags, "");
                    if (ImGui::IsItemClicked() || (ImGui::IsItemActivated() && !ImGui::GetIO().MouseDown[0])) { clicked = entity; }
                    const EntityType type = GetEntityType(registry, entity);
                    const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
                    const float center = (min.y + max.y) * 0.5f;
                    const float x = min.x + (branch ? font * 1.75f : font * 0.7f);
                    const bool visible = registry.TryGet<VisibilityComponent>(entity)->visible;
                    DrawIcon(type.icon, {x, center}, visible ? type.color : ImGuiCol_TextDisabled);
                    const MeshComponent* mesh = registry.GetMesh(entity);
                    const ImRect iconBounds(x - font * .65f, min.y, x + font * .65f, max.y);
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
                    const float right = max.x - side - ImGui::GetStyle().FramePadding.x;
                    const float labelLeft = x + font * .85f;
                    const bool showRowType = typeColumn && *typeColumn - labelLeft > font * 3.f;
                    const float labelRight = showRowType ? *typeColumn - ImGui::GetStyle().ItemSpacing.x : right;
                    if (labelRight > labelLeft)
                    {
                        if (!visible) { ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled)); }
                        ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), {labelLeft, center - font * .5f},
                            {labelRight, max.y}, labelRight, text, nullptr, nullptr);
                        if (!visible) { ImGui::PopStyleColor(); }
                    }
                    if (showRowType && right > *typeColumn)
                    {
                        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                        ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), {*typeColumn, center - font * .5f},
                            {right, max.y}, right, type.name, nullptr, nullptr);
                        ImGui::PopStyleColor();
                    }
                    if (ImGui::IsItemHovered() && !iconBounds.Contains(ImGui::GetMousePos()) &&
                        ImGui::CalcTextSize(text).x > labelRight - labelLeft)
                    { ImGui::SetItemTooltip("%s", text); }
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
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
                    if (ImGui::Button("##RowVisibility", {side, side}))
                    {
                        registry.TryGet<VisibilityComponent>(entity)->visible = !visible;
                        edited = true;
                    }
                    ImGui::PopStyleColor();
                    DrawIcon(visible ? Icon::Eye : Icon::EyeOff, {max.x - side * .5f, center}, visible ? ImGuiCol_Text : ImGuiCol_TextDisabled);
                    ImGui::SetItemTooltip(visible ? "Hide entity" : "Show entity");
                    if (branch && open)
                    {
                        ImGui::Indent();
                        for (const SceneEntity child : children.at(entity)) { self(self, child); }
                        ImGui::Unindent();
                    }
                    ImGui::PopID();
                };
                const auto& rows = filter.empty() ? children[NullSceneEntity] : actors;
                for (const auto entity : rows) { drawRow(drawRow, entity); }
                ImGui::TreePop();
            };
            drawLevel(nullptr);
            for (const auto& level : registry.GetStreamingLevels()) { drawLevel(&level); }
            if (clicked != NullSceneEntity)
            {
                if (ImGui::GetIO().KeyShift) { SelectRange(visibleRows, clicked, ImGui::GetIO().KeyCtrl); }
                else if (ImGui::GetIO().KeyCtrl) { ToggleSelection(clicked); }
                else { SelectEntity(clicked); }
            }
            if (registry.IsValid(source) && registry.GetLevelId(source) != destination)
            {
                if (parent != NullSceneEntity) { levelError = "Move actors to the same level before attaching them."; }
                else if (levels.document)
                {
                    action.execute = [this, source, destination](EditorSceneDocument& document) {
                        if (std::find(selection.begin(), selection.end(), source) != selection.end())
                        { return document.MoveActorsToLevel(selection, destination); }
                        return document.MoveActorsToLevel({source}, destination);
                    };
                }
            }
            else if (registry.IsValid(source) && registry.GetParent(source) != parent)
            {
                if (registry.SetParent(source, parent, AttachmentRule::KeepWorld)) { edited = true; levelError.clear(); }
                else { levelError = "Cannot attach these actors while preserving the world transform."; }
            }
        }
        ImGui::EndChild();
        return edited;
    }
}
