#include "Foundation/Mathematics/MathUtility.h"
#include "ScenePanels.h"
#include "MeshDetails.h"
#include "SceneRenderDetails.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/EditorIcons.h"
#include "Engine/Scene/World.h"
#include "Framework/UI/EditorTheme.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <limits>
#include <optional>
#include <unordered_map>
#include <string_view>

namespace MIKU
{
    using Inspector::BeginProperties;
    using Inspector::DrawMeshDetails;
    using Inspector::InspectorGroup;
    using Inspector::Matches;
    using Inspector::MeshEntities;
    using Inspector::Property;

    namespace
    {
        using EditorIcons::Icon;

        struct EntityType
        {
            const char* name;
            Icon icon;
            ImGuiCol color;
        };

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

        enum class ComponentAction { None, Copy, Paste, Reset, Remove };

        bool Section(const char* label, Icon icon, ComponentAction& action, bool removable, bool canPaste)
        {
            const float font = ImGui::GetFontSize();
            ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_TableHeaderBg));
            ImGui::PushFont(GetEditorHeadingFont(), 0.0f);
            const bool open = ImGui::TreeNodeEx(label, ImGuiTreeNodeFlags_CollapsingHeader | ImGuiTreeNodeFlags_DefaultOpen |
                ImGuiTreeNodeFlags_AllowOverlap, "");
            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            const float midY = (min.y + max.y) * 0.5f;
            const float side = max.y - min.y;
            const float iconX = min.x + ImGui::GetTreeNodeToLabelSpacing();
            DrawIcon(icon, {iconX + font * .5f, midY}, ImGuiCol_TextDisabled);
            const ImVec2 textStart{iconX + font + ImGui::GetStyle().ItemInnerSpacing.x, midY - font * .5f};
            const float textEnd = max.x - side;
            if (textStart.x < textEnd)
            { ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), textStart, {textEnd, max.y}, textEnd, label, nullptr, nullptr); }
            ImGui::PopFont();
            ImGui::PopStyleColor();
            bool showMenu = ImGui::IsItemClicked(ImGuiMouseButton_Right) ||
                (ImGui::IsItemFocused() && (ImGui::IsKeyPressed(ImGuiKey_Menu) ||
                 (ImGui::GetIO().KeyShift && ImGui::IsKeyPressed(ImGuiKey_F10))));
            ImGui::PushID(label);
            ImGui::SameLine();
            ImGui::SetCursorScreenPos({max.x - side, min.y});
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            if (ImGui::Button("##ComponentActions", {side, side})) { showMenu = true; }
            ImGui::PopStyleColor();
            DrawIcon(Icon::Settings, {max.x - side * 0.5f, midY}, ImGuiCol_TextDisabled);
            ImGui::SetItemTooltip("%s actions", label);
            if (showMenu) { ImGui::OpenPopup("Actions"); }
            if (ImGui::BeginPopup("Actions"))
            {
                if (ImGui::MenuItem("Copy properties")) { action = ComponentAction::Copy; }
                if (ImGui::MenuItem("Paste properties", nullptr, false, canPaste)) { action = ComponentAction::Paste; }
                if (ImGui::MenuItem("Reset to defaults")) { action = ComponentAction::Reset; }
                if (removable && ImGui::MenuItem("Remove component")) { action = ComponentAction::Remove; }
                ImGui::EndPopup();
            }
            ImGui::PopID();
            return open;
        }

        void DrawTransform(InspectorGroup<TransformComponent>& group)
        {
            std::vector<TransformComponent*> others;
            for (const auto entity : group.targets)
            {
                auto* transform = group.registry.TryGet<TransformComponent>(entity);
                if (transform && transform != &group.primary) { others.push_back(transform); }
            }
            group.edited |= Inspector::DrawTransformFields(group.primary, group.matchesSection ? "" : group.filter, others);
        }

        void DrawCamera(InspectorGroup<CameraComponent>& group)
        {
            if (!BeginProperties("Camera properties")) { return; }
            if (group.Shows("Vertical FOV"))
            {
                Property("Vertical FOV");
                float fov = group.primary.verticalFovDegrees;
                if (ImGui::SliderFloat("##FOV", &fov, 1.0f, 179.0f, "%.1f deg", ImGuiSliderFlags_AlwaysClamp))
                { group.Set(&CameraComponent::verticalFovDegrees, fov); }
            }
            constexpr float gap = 0.001f;
            float minimumFar = (std::numeric_limits<float>::max)(), maximumNear = 0.0f;
            for (const SceneEntity entity : group.targets)
            {
                if (const CameraComponent* camera = group.registry.TryGet<CameraComponent>(entity))
                { minimumFar = (std::min)(minimumFar, camera->farClip); maximumNear = (std::max)(maximumNear, camera->nearClip); }
            }
            group.Float("Near clip", "##Near", &CameraComponent::nearClip, .01f, gap, minimumFar - gap, "%.3f");
            if (group.Shows("Infinite far plane"))
            {
                Property("Infinite far plane");
                bool infinite = group.primary.infiniteFarPlane;
                if (ImGui::Checkbox("##InfiniteFar", &infinite)) { group.Set(&CameraComponent::infiniteFarPlane, infinite); }
            }
            ImGui::BeginDisabled(group.primary.infiniteFarPlane);
            group.Float("Far clip", "##Far", &CameraComponent::farClip, .25f, maximumNear + gap, (std::numeric_limits<float>::max)());
            ImGui::EndDisabled();
            ImGui::EndTable();
        }

        struct InspectorSelection
        {
            EntityRegistry& registry;
            const std::vector<SceneEntity>& targets;
            SceneEntity primary;
            const std::string& filter;
            bool& edited;

            template<class T, class Clipboard, class Draw>
            void Inspect(const char* label, Icon icon, std::initializer_list<const char*> names,
                         Clipboard& clipboard, Draw draw)
            {
                T* component = registry.TryGet<T>(primary);
                if (!component) { return; }
                const bool match = Matches(label, filter);
                if (!match && std::none_of(names.begin(), names.end(), [&](const char* field) { return Matches(field, filter); })) { return; }
                ComponentAction action = ComponentAction::None;
                const bool open = Section(label, icon, action, !std::is_same_v<T, TransformComponent>, std::holds_alternative<T>(clipboard));
                if (action == ComponentAction::Copy) { clipboard = *component; }
                if (action == ComponentAction::Remove)
                {
                    for (const SceneEntity entity : targets) { edited |= registry.Remove<T>(entity); }
                    return;
                }
                if (action == ComponentAction::Reset || action == ComponentAction::Paste)
                {
                    const T value = action == ComponentAction::Paste ? std::get<T>(clipboard) : T{};
                    for (const SceneEntity entity : targets)
                    {
                        T* target = registry.TryGet<T>(entity);
                        if (!target) { continue; }
                        T replacement = value;
                        if constexpr (std::is_base_of_v<MeshComponent, T>)
                        {
                            if (action == ComponentAction::Reset)
                            { replacement.asset = target->asset; replacement.sectionIndex = target->sectionIndex; }
                        }
                        *target = std::move(replacement);
                        edited = true;
                    }
                }
                if (open)
                {
                    InspectorGroup<T> group{registry, targets, *component, edited, filter, match};
                    draw(group);
                }
            }

            template<class T> void AddItem(const char* name, const T& defaults, bool available = true)
            {
                const bool missing = std::any_of(targets.begin(), targets.end(),
                    [&](SceneEntity entity) { return !registry.TryGet<T>(entity); });
                if (ImGui::MenuItem(name, nullptr, false, available && missing))
                {
                    for (const SceneEntity entity : targets)
                    { if (!registry.TryGet<T>(entity)) { registry.Add<T>(entity, defaults); edited = true; } }
                }
            }

            void AddMeshItem(const char* name, const PanelMeshOption* model, bool skeletal)
            {
                const bool missing = std::any_of(targets.begin(), targets.end(),
                    [&](SceneEntity entity) { return !registry.GetMesh(entity); });
                if (!ImGui::MenuItem(name, nullptr, false, model && missing)) { return; }
                for (const SceneEntity entity : targets)
                {
                    if (registry.GetMesh(entity)) { continue; }
                    registry.SetMeshType(entity, skeletal);
                    registry.GetMesh(entity)->SetModel(model->key);
                    edited = true;
                }
            }
        };
    }

    void ScenePanels::SelectEntity(SceneEntity entity)
    {
        selection.clear();
        AddToSelection(entity);
        anchor = entity;
    }

    void ScenePanels::RenameSelection()
    {
        if (locked != GetSelectedEntity()) { locked = NullSceneEntity; }
        focusName = GetSelectedEntity() != NullSceneEntity;
    }

    void ScenePanels::ResetForScene(const EntityRegistry& registry)
    {
        locked = NullSceneEntity;
        detailsCategory = DetailsCategory::All;
        clipboardParents.clear();
        clipboard = EntityRegistry{};
        propertyClipboard = std::monostate{};
        pendingMesh = {};
        animationTarget = NullSceneEntity;
        animationDrop.clear();
        pendingShader = {};
        pendingParameter = {};
        pendingTexture = {};
        selectedBone.clear();
        lightDirectionDrag = {};
        focusName = false;
        SelectEntity(NullSceneEntity);
        focusDetails = false;
        SetViewportCamera(registry.GetActiveCamera());
    }

    std::vector<SceneEntity> ScenePanels::GetSelectedMeshes(const EntityRegistry& registry) const
    {
        return MeshEntities(registry, selection);
    }

    bool ScenePanels::HideUnselected(EntityRegistry& registry) const
    {
        if (selection.empty()) { return false; }
        bool edited = false;
        for (const SceneEntity entity : registry.GetEntities())
        {
            VisibilityComponent& visibility = *registry.TryGet<VisibilityComponent>(entity);
            if (visibility.visible && std::find(selection.begin(), selection.end(), entity) == selection.end())
            { visibility.visible = false; edited = true; }
        }
        return edited;
    }

    bool ScenePanels::ShowAll(EntityRegistry& registry) const
    {
        bool edited = false;
        for (const SceneEntity entity : registry.GetEntities())
        {
            VisibilityComponent& visibility = *registry.TryGet<VisibilityComponent>(entity);
            if (!visibility.visible) { visibility.visible = true; edited = true; }
        }
        return edited;
    }

    void ScenePanels::SetSelection(const std::vector<SceneEntity>& entities)
    {
        std::vector<SceneEntity> restored;
        for (const SceneEntity entity : entities)
        {
            if (entity != NullSceneEntity && std::find(restored.begin(), restored.end(), entity) == restored.end())
            { restored.push_back(entity); }
        }
        selection.swap(restored);
        anchor = GetSelectedEntity();
    }

    void ScenePanels::AddToSelection(SceneEntity entity)
    {
        if (entity == NullSceneEntity) { return; }
        selection.erase(std::remove(selection.begin(), selection.end(), entity), selection.end());
        selection.push_back(entity);
        anchor = entity;
        focusDetails = true;
    }

    void ScenePanels::ToggleSelection(SceneEntity entity)
    {
        const std::vector<SceneEntity>::iterator found = std::find(selection.begin(), selection.end(), entity);
        if (found == selection.end()) { AddToSelection(entity); }
        else { selection.erase(found); anchor = GetSelectedEntity(); }
    }

    void ScenePanels::SelectRange(const std::vector<SceneEntity>& visible, SceneEntity target, bool additive)
    {
        const SceneEntity first = anchor;
        const std::vector<SceneEntity>::const_iterator a = std::find(visible.begin(), visible.end(), first);
        const std::vector<SceneEntity>::const_iterator b = std::find(visible.begin(), visible.end(), target);
        if (a == visible.end() || b == visible.end()) { SelectEntity(target); return; }
        if (!additive) { selection.clear(); }
        for (std::vector<SceneEntity>::const_iterator row = (std::min)(a,b); row <= (std::max)(a,b); ++row)
        { AddToSelection(*row); }
        AddToSelection(target);
        anchor = first;
    }

    bool ScenePanels::DeleteSelection(EntityRegistry& registry)
    {
        bool edited = false;
        for (const SceneEntity entity : selection) { edited |= registry.DestroyEntity(entity); }
        SelectEntity(NullSceneEntity);
        return edited;
    }

    bool ScenePanels::DuplicateSelection(EntityRegistry& registry)
    {
        const std::vector<SceneEntity> copies = registry.CopyEntitiesTo(selection, registry, true);
        if (copies.empty()) { return false; }
        SetSelection(copies);
        return true;
    }

    bool ScenePanels::CopySelection(const EntityRegistry& registry)
    {
        EntityRegistry next;
        if (registry.CopyEntitiesTo(selection, next).empty()) { return false; }
        std::vector<SceneEntity> parents;
        parents.reserve(selection.size());
        for (const SceneEntity entity : selection) { parents.push_back(registry.GetParent(entity)); }
        clipboard = std::move(next);
        clipboardParents.swap(parents);
        return true;
    }

    bool ScenePanels::CutSelection(EntityRegistry& registry)
    {
        return CopySelection(registry) && DeleteSelection(registry);
    }

    bool ScenePanels::PasteSelection(EntityRegistry& registry)
    {
        const std::vector<SceneEntity> copies = clipboard.CopyEntitiesTo(clipboard.GetEntities(), registry, true);
        if (copies.empty()) { return false; }
        for (std::size_t i = 0; i < copies.size() && i < clipboardParents.size(); ++i)
        {
            if (registry.GetParent(copies[i]) == NullSceneEntity && registry.IsValid(clipboardParents[i]))
            { registry.SetParent(copies[i], clipboardParents[i]); }
        }
        SetSelection(copies);
        return true;
    }

    bool ScenePanels::Draw(World& world, const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal,
                           const TextureBrowserActions& textures, const InspectorAssetSelection& assets)
    {
        std::vector<PanelMeshOption> models;
        for (const std::string& key : world.GetMeshAssetKeys())
        {
            if (const MeshAssetInfo* info = world.FindMeshAsset(key)) { models.push_back({key, *info}); }
        }
        return Draw(world.GetEntityRegistry(), models,
                    [&world](const std::string& key) { return world.GetAssets().GetShaderLayout(key); }, thumbnails, reveal, textures, assets,
                    world.GetAssets().GetLightParameterLayout(world.GetEntityRegistry().GetRenderSettings().sceneLighting.shader));
    }

    bool ScenePanels::Draw(EntityRegistry& registry, const std::vector<PanelMeshOption>& models, const ShaderLayoutLookup& layouts,
                           const TextureThumbnailLookup& thumbnails, const AssetReveal& reveal, const TextureBrowserActions& textures,
                           const InspectorAssetSelection& assets, const ShaderParameterLayout* lightLayout)
    {
        selection.erase(std::remove_if(selection.begin(), selection.end(),
            [&](SceneEntity entity) { return !registry.IsValid(entity); }), selection.end());
        if (!registry.IsValid(anchor)) { anchor = GetSelectedEntity(); }
        if (!registry.IsValid(locked)) { locked = NullSceneEntity; }
        if (!registry.TryGet<CameraComponent>(viewportCamera)) { viewportCamera = NullSceneEntity; }
        if (selection.empty()) { focusName = false; }
        bool edited = false;
        if (ImGui::Begin("Outliner")) { edited = DrawHierarchy(registry, reveal); }
        ImGui::End();
        if (focusName || focusDetails) { ImGui::SetNextWindowFocus(); focusDetails = false; }
        if (ImGui::Begin("Details")) { edited |= DrawInspector(registry, models, {layouts, thumbnails, reveal, textures, assetPicker, assets, lightLayout}); }
        ImGui::End();
        return edited;
    }

    bool ScenePanels::DrawHierarchy(EntityRegistry& registry, const AssetReveal& reveal)
    {
        const float font = ImGui::GetFontSize();
        DrawSearchField("##EntityFilter", "Search Outliner", filter);
        bool edited = false;
        if (ImGui::BeginChild("Scene tree", {0, 0}))
        {
            const float treeLeft = ImGui::GetCursorScreenPos().x;
            const std::optional<float> typeColumn = DrawHierarchyColumns();
            const ImGuiTreeNodeFlags rootFlags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth |
                ImGuiTreeNodeFlags_FramePadding | ImGuiTreeNodeFlags_DrawLinesToNodes;
            ImGui::PushFont(GetEditorHeadingFont(), 0.0f);
            const bool expanded = ImGui::TreeNodeEx("Scene root", rootFlags | ImGuiTreeNodeFlags_OpenOnArrow, "Persistent Level");
            ImGui::PopFont();
            if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            {
                locked = NullSceneEntity;
                SelectEntity(NullSceneEntity);
            }
            ImGui::SetItemTooltip("Show World Settings in Details");
            SceneEntity source = NullSceneEntity, parent = NullSceneEntity, clicked = NullSceneEntity;
            const auto dropOn = [&](SceneEntity target)
            {
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MIKU_SCENE_ENTITY"))
                    { source = *static_cast<const SceneEntity*>(payload->Data); parent = target; }
                    ImGui::EndDragDropTarget();
                }
            };
            dropOn(NullSceneEntity);
            std::vector<SceneEntity> visibleRows;
            if (expanded)
            {
                std::unordered_map<SceneEntity, std::vector<SceneEntity>> children;
                for (const SceneEntity entity : registry.GetEntities())
                { children[registry.GetParent(entity)].push_back(entity); }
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
                    dropOn(entity);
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
                if (!filter.empty()) { for (const SceneEntity entity : registry.GetEntities()) { drawRow(drawRow, entity); } }
                else if (children.count(NullSceneEntity))
                { for (const SceneEntity entity : children.at(NullSceneEntity)) { drawRow(drawRow, entity); } }
                ImGui::TreePop();
            }
            if (clicked != NullSceneEntity)
            {
                if (ImGui::GetIO().KeyShift) { SelectRange(visibleRows, clicked, ImGui::GetIO().KeyCtrl); }
                else if (ImGui::GetIO().KeyCtrl) { ToggleSelection(clicked); }
                else { SelectEntity(clicked); }
            }
            if (source != NullSceneEntity && registry.GetParent(source) != parent) { edited |= registry.SetParent(source, parent); }
        }
        ImGui::EndChild();
        return edited;
    }

    void ScenePanels::DrawDetailsCategories(const EntityRegistry& registry, SceneEntity entity, bool singleSelection)
    {
        const bool hasMesh = registry.GetMesh(entity) != nullptr;
        const bool hasLight = registry.TryGet<DirectionalLightComponent>(entity) || registry.TryGet<PointLightComponent>(entity) ||
                              registry.TryGet<SpotLightComponent>(entity);
        struct CategoryButton { DetailsCategory category; const char* label; bool available; };
        const CategoryButton buttons[] = {
            {DetailsCategory::All, "All", true}, {DetailsCategory::Transform, "Transform", registry.TryGet<TransformComponent>(entity) != nullptr},
            {DetailsCategory::Mesh, "Mesh", hasMesh}, {DetailsCategory::Shaders, "Shaders", hasMesh},
            {DetailsCategory::Instances, "Instances", hasMesh && singleSelection},
            {DetailsCategory::Environment, "Environment", registry.TryGet<WorldEnvironmentComponent>(entity) != nullptr},
            {DetailsCategory::PostProcess, "Post Process", registry.TryGet<PostProcessVolumeComponent>(entity) != nullptr},
            {DetailsCategory::Camera, "Camera", registry.TryGet<CameraComponent>(entity) != nullptr}, {DetailsCategory::Light, "Light", hasLight}
        };
        const ImGuiStyle& style = ImGui::GetStyle();
        const float available = ImGui::GetContentRegionAvail().x;
        float labels = 0.f;
        int count = 0;
        for (const CategoryButton& button : buttons)
        {
            if (button.category == detailsCategory && !button.available) { detailsCategory = DetailsCategory::All; }
            if (!button.available) { continue; }
            labels += ImGui::CalcTextSize(button.label).x;
            ++count;
        }
        // Keep the common mesh categories on one line before wrapping in very narrow panels.
        const float gap = style.ItemInnerSpacing.x;
        const float padding = (available - labels - gap * (count - 1)) / (2.f * count);
        const float padX = std::clamp(std::floor(padding), style.FramePadding.x * .4f, style.FramePadding.x);
        const float right = ImGui::GetCursorScreenPos().x + available;
        ImGui::PushID("Details categories");
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {padX, style.FramePadding.y * .5f});
        for (const CategoryButton& button : buttons)
        {
            if (!button.available) { continue; }
            const float width = ImGui::CalcTextSize(button.label).x + style.FramePadding.x * 2.f;
            if (button.category != DetailsCategory::All && ImGui::GetItemRectMax().x + gap + width <= right)
            { ImGui::SameLine(0.f, gap); }
            ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[detailsCategory == button.category ? ImGuiCol_HeaderActive : ImGuiCol_Button]);
            if (ImGui::Button(button.label)) { detailsCategory = button.category; }
            if (button.category == DetailsCategory::Shaders)
            { ImGui::SetItemTooltip("Edit surface shaders and parameters by mesh slot."); }
            if (button.category == DetailsCategory::Instances)
            { ImGui::SetItemTooltip("Place copies of this mesh and edit their local transforms and shader data."); }
            ImGui::PopStyleColor();
        }
        ImGui::PopStyleVar();
        ImGui::PopID();
    }

    bool ScenePanels::DrawInspector(EntityRegistry& registry, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets)
    {
        const SceneEntity selected = locked != NullSceneEntity ? locked : GetSelectedEntity();
        if (selected == NullSceneEntity) { return Inspector::DrawWorldSettings(registry); }
        bool edited = false;
        ImGui::PushID(static_cast<int>(selected));
        const EntityType type = GetEntityType(registry, selected);
        std::string& name = registry.TryGet<NameComponent>(selected)->name;
        const ImGuiStyle& style = ImGui::GetStyle();
        const float font = ImGui::GetFontSize();
        const float height = ImGui::GetFrameHeight();
        const float width = ImGui::GetContentRegionAvail().x;
        const bool showAddLabel = width >= font * 14.f;
        const float iconButton = font + 2.f * style.FramePadding.x;
        const float addLabel = showAddLabel ? style.ItemInnerSpacing.x + ImGui::CalcTextSize("Add").x : 0.f;
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        ImGui::Dummy({font, height});
        DrawIcon(type.icon, {pos.x + font * .5f, pos.y + height * .5f}, type.color);
        ImGui::SetItemTooltip("%s", type.name);
        ImGui::SameLine();
        ImGui::SetNextItemWidth(Math::Max(font, width - font - iconButton * 2.f - addLabel - style.ItemSpacing.x * 3.f));
        ImGui::PushFont(GetEditorHeadingFont(), 0.f);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
        if (focusName) { ImGui::SetKeyboardFocusHere(); focusName = false; }
        edited |= ImGui::InputText("##Name", &name);
        if (ImGui::IsItemDeactivatedAfterEdit() && name.empty()) { name = "Entity"; edited = true; }
        ImGui::SetItemTooltip("Rename %s", name.c_str());
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::SameLine();
        if (EditorIcons::ToolButton("Add component", Icon::Add, showAddLabel ? "Add" : nullptr,
                                    "Add a component or drop a model to assign its mesh", true))
        { componentFilter.clear(); ImGui::OpenPopup("Components"); }
        const std::string dropped = AcceptMeshDrop();
        ImGui::SameLine();
        const bool wasLocked = locked != NullSceneEntity;
        if (EditorIcons::ToolButton(wasLocked ? "Unlock" : "Lock", wasLocked ? Icon::Lock : Icon::Unlock, nullptr,
                                    wasLocked ? "Unlock Details" : "Lock Details to this entity", wasLocked))
        { locked = wasLocked ? NullSceneEntity : selected; }
        const std::vector<SceneEntity> pinned = wasLocked ? std::vector<SceneEntity>{selected} : std::vector<SceneEntity>{};
        const std::vector<SceneEntity>& targets = pinned.empty() ? selection : pinned;
        if (!dropped.empty()) { pendingMesh = {dropped, targets}; }
        if (targets.size() > 1) { ImGui::TextDisabled("%zu selected", targets.size()); }
        DrawSearchField("##PropertyFilter", "Search properties", propertyFilter);
        DrawDetailsCategories(registry, selected, targets.size() == 1);
        const bool all = detailsCategory == DetailsCategory::All;
        if (all && Matches("Visible", propertyFilter) && BeginProperties("Entity properties"))
        {
            Property("Visible");
            bool visible = registry.TryGet<VisibilityComponent>(selected)->visible;
            const bool mixed = std::any_of(targets.begin(), targets.end(), [&](SceneEntity entity)
            { return registry.TryGet<VisibilityComponent>(entity)->visible != visible; });
            if (mixed) { ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, true); }
            if (ImGui::Checkbox("##Visible", &visible))
            {
                for (const SceneEntity entity : targets) { registry.TryGet<VisibilityComponent>(entity)->visible = visible; }
                edited = true;
            }
            if (mixed) { ImGui::PopItemFlag(); }
            ImGui::EndTable();
        }
        InspectorSelection props{registry, targets, selected, propertyFilter, edited};
        if (all || detailsCategory == DetailsCategory::Transform)
        {
            props.Inspect<TransformComponent>("Transform", Icon::Transform, {"Location", "Position", "Rotation", "Scale"}, propertyClipboard, DrawTransform);
        }
        if (all || detailsCategory == DetailsCategory::Mesh)
        {
            const auto drawComponent = [&](auto& typed)
            {
                InspectorGroup<MeshComponent> group{typed.registry, typed.targets, typed.primary, typed.edited, typed.filter, typed.matchesSection};
                if (DrawMeshDetails(group, models, pendingMesh, selectedBone, assets))
                { detailsCategory = DetailsCategory::Instances; }
            };
            props.Inspect<StaticMeshComponent>("Static Mesh", Icon::Mesh, {"Model", "Source section", "Cast shadows", "Shadow only", "Occlusion capsules", "Mesh tint", "Vertex attributes", "Primitive data", "Instances"}, propertyClipboard, drawComponent);
            props.Inspect<SkeletalMeshComponent>("Skeletal Mesh", Icon::SkeletalMesh, {"Model", "Source section", "Cast shadows", "Shadow only", "Occlusion capsules", "Mesh tint", "Vertex attributes", "Primitive data", "Instances", "Bone pose", "Rotation"}, propertyClipboard, drawComponent);
            if (const SkeletalMeshComponent* skeletal = registry.TryGet<SkeletalMeshComponent>(selected);
                skeletal && targets.size() == 1 && Matches("Animation", propertyFilter) && BeginProperties("Animation properties"))
            {
                Property("Animation");
                const std::string label = skeletal->animationClip.empty() ? "Edit animation..." :
                    std::filesystem::u8path(skeletal->animationClip).stem().u8string();
                if (ImGui::Button((label + "###OpenAnimation").c_str(), {-1.f, 0.f})) { animationTarget = selected; }
                const std::string droppedClip = AcceptAssetDrop(AnimationAssetPayloadType);
                if (!droppedClip.empty()) { animationTarget = selected; animationDrop = droppedClip; }
                ImGui::SetItemTooltip("Open the animation editor, or drop an animation clip here");
                ImGui::EndTable();
            }
        }
        else if (detailsCategory == DetailsCategory::Instances)
        {
            InspectorGroup<MeshComponent> group{registry, targets, *registry.GetMesh(selected), edited, propertyFilter,
                                               Matches("Instances", propertyFilter)};
            Inspector::DrawMeshInstances(group, models, assets);
        }
        if (all || detailsCategory == DetailsCategory::Shaders)
        {
            if (MeshComponent* mesh = registry.GetMesh(selected))
            {
                InspectorGroup<MeshComponent> group{registry, targets, *mesh, edited, propertyFilter,
                    Matches("Surface Shaders", propertyFilter) || Matches("Mesh slots", propertyFilter)};
                Inspector::DrawMeshSlots(group, models, assets, pendingShader, pendingParameter, pendingTexture);
            }
        }
        if (all || detailsCategory == DetailsCategory::Camera)
        {
            props.Inspect<CameraComponent>("Camera", Icon::Camera, {"Vertical FOV", "Near clip", "Far clip", "Infinite far plane"}, propertyClipboard, DrawCamera);
            if (registry.TryGet<CameraComponent>(selected) && Matches("Scene camera", propertyFilter))
            {
                const bool active = registry.GetActiveCamera() == selected;
                if (ImGui::SmallButton(active ? "Clear scene camera" : "Set as scene camera"))
                { edited |= registry.SetActiveCamera(active ? NullSceneEntity : selected); }
                ImGui::SetItemTooltip("Choose the camera saved with the scene");
            }
        }
        if (all || detailsCategory == DetailsCategory::Environment)
        {
            props.Inspect<WorldEnvironmentComponent>("World Environment", Icon::Light,
                {"Scene color", "Clear color", "Shadow mask", "Scene lighting", "Lighting resolution", "Shader parameters"},
                propertyClipboard, [&](auto& group) { Inspector::DrawEnvironment(group, assets, pendingShader, pendingParameter); });
        }
        if (all || detailsCategory == DetailsCategory::PostProcess)
        {
            props.Inspect<PostProcessVolumeComponent>("Post Process Volume", Icon::Cube,
                {"Enabled", "Infinite extent (Unbound)", "Box extent", "Priority", "Blend weight", "Blend radius",
                 "Tone mapping", "Exposure", "Bloom", "Bloom threshold", "Bloom knee", "Bloom scatter", "Bloom mip count",
                 "Depth of field", "Focus start", "Focus end", "Blur radius", "Outline width", "Outline color",
                 "Normal threshold", "Depth threshold", "FXAA", "Post process shader", "Shader parameters"},
                propertyClipboard, [&](auto& group) { Inspector::DrawPostProcessVolume(group, assets, pendingShader, pendingParameter); });
        }
        if (all || detailsCategory == DetailsCategory::Light)
        {
            props.Inspect<DirectionalLightComponent>("Directional Light", Icon::Light,
                {"Aim direction (world)", "Color", "Intensity", "Cast shadows", "Shadow strength", "Shadow resolution", "Shadow filter radius", "Shadow priority", "Receiver bias", "Override shadow bias", "Shadow slope bias", "Shadow normal bias", "Shadow depth bias",
                 "Light parameters", "Diffuse scale", "Specular scale"}, propertyClipboard,
                [&](InspectorGroup<DirectionalLightComponent>& group) { ImGui::PushID("Directional"); Inspector::DrawLight(group, lightDirectionDrag, assets.lightLayout); ImGui::PopID(); });
            props.Inspect<PointLightComponent>("Point Light", Icon::Light,
                {"Color", "Intensity", "Range", "Cast shadows", "Shadow strength", "Shadow resolution", "Receiver bias", "Source radius", "Soft source radius", "Source axis (local)", "Source length", "Inverse squared falloff", "Falloff exponent",
                 "Light parameters", "Diffuse scale", "Specular scale"}, propertyClipboard,
                [&](InspectorGroup<PointLightComponent>& group) { ImGui::PushID("Point"); Inspector::DrawLight(group, lightDirectionDrag, assets.lightLayout); ImGui::PopID(); });
            props.Inspect<SpotLightComponent>("Spot Light", Icon::Light,
                {"Aim direction (world)", "Color", "Intensity", "Cast shadows", "Shadow strength", "Shadow resolution", "Shadow border", "Receiver bias", "Range", "Inner cone angle", "Outer cone angle", "Source radius", "Soft source radius", "Source axis (local)", "Source length",
                 "Inverse squared falloff", "Falloff exponent", "Light parameters", "Diffuse scale", "Specular scale"}, propertyClipboard,
                [&](InspectorGroup<SpotLightComponent>& group) { ImGui::PushID("Spot"); Inspector::DrawLight(group, lightDirectionDrag, assets.lightLayout); ImGui::PopID(); });
        }
        if (ImGui::BeginPopup("Components"))
        {
            ImGui::InputTextWithHint("##ComponentFilter", "Find component", &componentFilter);
            const PanelMeshOption* staticModel = nullptr;
            const PanelMeshOption* skeletalModel = nullptr;
            for (const PanelMeshOption& model : models)
            {
                const PanelMeshOption*& first = model.info.boneNames.empty() ? staticModel : skeletalModel;
                if (!first) { first = &model; }
            }
            if (Matches("Static Mesh", componentFilter)) { props.AddMeshItem("Static Mesh", staticModel, false); }
            if (Matches("Skeletal Mesh", componentFilter)) { props.AddMeshItem("Skeletal Mesh", skeletalModel, true); }
            if (Matches("World Environment", componentFilter)) { props.AddItem("World Environment", WorldEnvironmentComponent{}); }
            if (Matches("Post Process Volume", componentFilter)) { props.AddItem("Post Process Volume", PostProcessVolumeComponent{}); }
            if (Matches("Camera", componentFilter)) { props.AddItem("Camera", CameraComponent{}); }
            if (Matches("Directional Light", componentFilter)) { props.AddItem("Directional Light", DirectionalLightComponent{}); }
            if (Matches("Point Light", componentFilter)) { props.AddItem("Point Light", PointLightComponent{}); }
            if (Matches("Spot Light", componentFilter)) { props.AddItem("Spot Light", SpotLightComponent{}); }
            ImGui::EndPopup();
        }
        ImGui::PopID();
        return edited;
    }
}

