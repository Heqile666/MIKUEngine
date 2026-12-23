#include "MeshDetails.h"
#include "TextureProperty.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Framework/UI/EditorIcons.h"
#include "Framework/UI/EditorTheme.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "Engine/World/World.h"
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>
#include <filesystem>

namespace MIKU::Inspector
{
    using MeshGroup = InspectorGroup<MeshComponent>;

    std::vector<SceneEntity> MeshEntities(const EntityRegistry& registry, const std::vector<SceneEntity>& selection)
    {
        std::vector<SceneEntity> meshes;
        for (const SceneEntity entity : selection)
        {
            if (registry.GetMesh(entity)) { meshes.push_back(entity); }
        }
        return meshes;
    }

    const MeshAssetInfo* FindModelInfo(const std::vector<PanelMeshOption>& models, const MeshComponent& mesh)
    {
        for (const PanelMeshOption& model : models)
        {
            if (model.key == mesh.asset) { return &model.info; }
        }
        return nullptr;
    }

    std::string SectionName(const MeshAssetInfo& info, size_t section)
    {
        if (section >= info.sectionNames.size()) { return {}; }
        const auto& name = info.sectionNames[section];
        // The importer appends a one-based ordinal. The editor shows the stable zero-based section index separately.
        const auto suffix = " [" + std::to_string(section + 1) + "]";
        if (name.size() > suffix.size() && name.compare(name.size() - suffix.size(), suffix.size(), suffix) == 0)
        { return name.substr(0, name.size() - suffix.size()); }
        return name;
    }

    bool BeginMeshGroup(const MeshGroupHeading& heading, std::optional<size_t> count, bool filtered)
    {
        const auto& style = ImGui::GetStyle();
        bool open = false;
        if (BeginProperties(heading.table))
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_TableHeaderBg, .65f));
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            std::string title = heading.label;
            if (count) { title += " (" + std::to_string(*count) + ")"; }
            const float end = ImGui::GetCursorScreenPos().x + ImGui::GetTreeNodeToLabelSpacing() +
                ImGui::CalcTextSize(title.c_str()).x + style.ItemInnerSpacing.x;
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAllColumns |
                ImGuiTreeNodeFlags_LabelSpanAllColumns | ImGuiTreeNodeFlags_FramePadding;
            if (heading.defaultOpen || filtered) { flags |= ImGuiTreeNodeFlags_DefaultOpen; }
            if (filtered) { ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredGroup")); }
            open = ImGui::TreeNodeEx(heading.id, flags, "%s", title.c_str());
            ImGui::PopFont();
            ImGui::SetItemTooltip("%s", heading.hint);
            if (open && heading.valueLabel)
            {
                ImGui::TableSetColumnIndex(1);
                const auto pos = ImGui::GetCursorScreenPos();
                const float labelX = std::max(pos.x, end + style.ItemSpacing.x);
                if (labelX + ImGui::CalcTextSize(heading.valueLabel).x <= pos.x + ImGui::GetContentRegionAvail().x)
                {
                    ImGui::SetCursorScreenPos({labelX, pos.y});
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextDisabled("%s", heading.valueLabel);
                }
            }
            ImGui::EndTable();
        }
        // Headings are peers of ordinary mesh properties. Indent only the contents.
        if (open) { ImGui::Indent(); }
        return open;
    }

    void EndMeshGroup()
    {
        ImGui::Unindent();
    }

    namespace
    {
        void DrawModel(MeshGroup& group, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets,
                       MeshAssignment& pending)
        {
            const std::vector<SceneEntity> targets = MeshEntities(group.registry, group.targets);
            const bool mixed = std::any_of(targets.begin(), targets.end(), [&](SceneEntity entity) {
                return group.registry.GetMesh(entity)->asset != group.primary.asset;
            });
            const auto file = mixed ? std::filesystem::path{} : std::filesystem::u8path(group.primary.asset);
            const std::string key = file.generic_u8string();
            const std::string display = mixed ? "Multiple values" : file.empty() ? "Unassigned" : file.filename().u8string();
            Property("Model", "The mesh asset used by this component");
            const float font = ImGui::GetFontSize(), width = ImGui::GetContentRegionAvail().x;
            const float side = std::clamp(width, 1.f, font * 3.5f);
            const ImGuiStyle& style = ImGui::GetStyle();
            const bool canReveal = !file.empty() && assets.reveal;
            const bool canOpen = !file.empty() && assets.selection.open;
            // Suppress the second release so it cannot steal focus back from the asset viewer.
            if (ImGui::ButtonEx("##ModelPreview", {side, side},
                                ImGuiButtonFlags_PressedOnClickRelease | ImGuiButtonFlags_PressedOnDoubleClick))
            {
                if (canOpen && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) { assets.selection.open(file); }
                else if (canReveal) { assets.reveal(file); }
            }
            if (ImGui::IsItemVisible())
            {
                const TextureThumbnail thumbnail = !file.empty() && assets.thumbnails ? assets.thumbnails({file}) :
                    TextureThumbnail{mixed ? TextureThumbnail::State::Mixed : TextureThumbnail::State::Unavailable};
                PaintTextureThumbnail(thumbnail, ImGui::GetItemRectMin(), side);
                if (canReveal && ImGui::IsItemHovered()) { ImGui::SetMouseCursor(ImGuiMouseCursor_Hand); }
                if (ImGui::BeginItemTooltip())
                {
                    ImGui::TextUnformatted(key.empty() ? display.c_str() : key.c_str());
                    DrawTextureTooltipPreview(thumbnail);
                    if (canReveal) { ImGui::TextDisabled("Click to locate in Content Browser"); }
                    if (canOpen) { ImGui::TextDisabled("Double-click to open the model"); }
                    ImGui::EndTooltip();
                }
            }
            const std::string previewDrop = AcceptMeshDrop();
            if (!previewDrop.empty()) { pending = {previewDrop, targets}; }

            const float padding = font * .15f;
            const float toolsWidth = 2.f * (font + 2.f * padding) + style.ItemInnerSpacing.x;
            if (width >= side + style.ItemSpacing.x + std::max(toolsWidth, font * 5.f)) { ImGui::SameLine(); }
            ImGui::BeginGroup();
            ImGui::SetNextItemWidth(-FLT_MIN);
            const ImVec2 area = ImGui::GetWindowViewport()->WorkSize;
            ImGui::SetNextWindowSizeConstraints({std::min(font * 23.f, area.x), 0.f}, {area.x, area.y * .7f});
            if (ImGui::BeginCombo("##Model", display.c_str()))
            {
                if (ImGui::IsWindowAppearing())
                {
                    assets.picker.filter.clear();
                    ImGui::SetKeyboardFocusHere();
                }
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputTextWithHint("##FindModel", "Search models", &assets.picker.filter);
                bool found = false;
                const auto drawOption = [&](const std::string& option)
                {
                    if (option.empty()) { return; }
                    const char* label = option.c_str();
                    if (!Matches(label, assets.picker.filter)) { return; }
                    found = true;
                    if (ImGui::Selectable(label, !mixed && option == key)) { pending = {option, targets}; }
                    ImGui::SetItemTooltip("%s", label);
                };
                if (assets.selection.listModels)
                {
                    for (const std::filesystem::path& option : assets.selection.listModels()) { drawOption(option.generic_u8string()); }
                }
                else { for (const PanelMeshOption& option : models) { drawOption(option.key); } }
                if (!found) { ImGui::TextDisabled("No matching models"); }
                ImGui::EndCombo();
            }
            const std::string dropped = AcceptMeshDrop();
            if (!dropped.empty()) { pending = {dropped, targets}; }
            ImGui::SetItemTooltip("%s\nDrop a model from the Content Browser", key.empty() ? display.c_str() : key.c_str());
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {padding, style.FramePadding.y});
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, style.ItemInnerSpacing);
            ImGui::BeginDisabled(assets.selection.model.empty());
            if (EditorIcons::ToolButton("##UseSelectedModel", EditorIcons::Icon::Back, nullptr, "Use selected model from Content Browser"))
            { pending = {assets.selection.model.generic_u8string(), targets}; }
            ImGui::EndDisabled();
            ImGui::SameLine();
            ImGui::BeginDisabled(!canReveal);
            if (EditorIcons::ToolButton("##BrowseModel", EditorIcons::Icon::Search, nullptr, "Locate this model in Content Browser"))
            { assets.reveal(file); }
            ImGui::EndDisabled();
            ImGui::PopStyleVar(2);
            ImGui::EndGroup();
        }

        void DrawOcclusionCapsules(MeshGroup& group)
        {
            auto& shapes = group.primary.occlusionCapsules;
            if (group.targets.size() != 1 || group.primary.isSky || !group.Shows("Occlusion capsules")) { return; }
            constexpr MeshGroupHeading heading{"Occlusion headings", "##OcclusionCapsules", "Occlusion capsules",
                "Local shapes for indirect shadows. Each mesh instance supplies its own transform."};
            if (!BeginMeshGroup(heading, shapes.size(), !group.filter.empty())) { return; }
            ImGui::PushID(heading.id);
            if (!group.primary.castsShadow) { ImGui::TextDisabled("Enable Cast shadows to use these shapes."); }
            for (size_t i = 0; i < shapes.size(); ++i)
            {
                auto& shape = shapes[i];
                ImGui::PushID(static_cast<int>(i));
                ImGui::AlignTextToFramePadding();
                ImGui::Text("Capsule %zu", i + 1);
                ImGui::SameLine();
                const bool remove = ImGui::SmallButton("Remove");
                if (BeginProperties("Capsule properties", ImGui::GetStyle().IndentSpacing))
                {
                    Property("Start", "First sphere center in mesh space.");
                    group.edited |= ImGui::DragFloat3("##Start", &shape.start.x, .005f);
                    Property("End", "Last sphere center in mesh space.");
                    group.edited |= ImGui::DragFloat3("##End", &shape.end.x, .005f);
                    Property("Radius");
                    group.edited |= ImGui::DragFloat("##Radius", &shape.radius, .002f, .001f, FLT_MAX, "%.3f", ImGuiSliderFlags_AlwaysClamp);
                    Property("Range", "Falloff distance in multiples of the full capsule length.");
                    group.edited |= ImGui::DragFloat("##Range", &shape.range, .01f, .01f, FLT_MAX, "%.2f", ImGuiSliderFlags_AlwaysClamp);
                    Property("Strength");
                    group.edited |= ImGui::DragFloat("##Strength", &shape.strength, .01f, 0.f, FLT_MAX, "%.2f", ImGuiSliderFlags_AlwaysClamp);
                    ImGui::EndTable();
                }
                ImGui::PopID();
                if (remove) { shapes.erase(shapes.begin() + i); group.edited = true; break; }
            }
            if (ImGui::SmallButton("Add capsule")) { shapes.emplace_back(); group.edited = true; }
            ImGui::PopID();
            EndMeshGroup();
        }

        void DrawBonePose(MeshGroup& group, const MeshAssetInfo& info, std::string& selectedBone)
        {
            if (info.boneNames.empty() || group.targets.empty()) { return; }
            const SkeletalMeshComponent* primary = group.registry.TryGet<SkeletalMeshComponent>(group.targets.back());
            if (!primary) { return; }
            constexpr MeshGroupHeading heading{"Pose headings", "Bone pose", "Bone pose",
                "Pose this character by rotating a bone. The scene saves the changes on this instance."};
            if (!BeginMeshGroup(heading, info.boneNames.size(), !group.filter.empty())) { return; }
            ImGui::PushID(heading.id);
            std::vector<std::string>::const_iterator selected = std::find(info.boneNames.begin(), info.boneNames.end(), selectedBone);
            if (selected == info.boneNames.end())
            {
                selected = info.boneNames.begin();
                selectedBone = *selected;
            }
            if (BeginProperties("Pose properties", ImGui::GetStyle().IndentSpacing))
            {
                Property("Bone");
                const std::string selectedLabel = GetBoneDisplayName(selectedBone);
                if (ImGui::BeginCombo("##Bone", selectedLabel.c_str(), ImGuiComboFlags_HeightLarge))
                {
                    ImGuiListClipper clipper;
                    clipper.Begin(static_cast<int>(info.boneNames.size()));
                    clipper.IncludeItemByIndex(static_cast<int>(selected - info.boneNames.begin()));
                    while (clipper.Step())
                    {
                        for (int index = clipper.DisplayStart; index < clipper.DisplayEnd; ++index)
                        {
                            const std::string& name = info.boneNames[index];
                            const std::string label = GetBoneDisplayName(name);
                            ImGui::PushID(name.data(), name.data() + name.size());
                            if (ImGui::Selectable(label.c_str(), name == selectedBone)) { selectedBone = name; }
                            if (name == selectedBone) { ImGui::SetItemDefaultFocus(); }
                            ImGui::PopID();
                        }
                    }
                    ImGui::EndCombo();
                }
                Property("Local rotation (X / Y / Z)");
                const std::map<std::string, glm::vec3>::const_iterator posed = primary->boneRotations.find(selectedBone);
                glm::vec3 rotation = posed == primary->boneRotations.end() ? glm::vec3(0.f) : posed->second;
                bool changed = ImGui::DragFloat3("##Rotation", &rotation.x, .25f, 0.f, 0.f, "%.1f°");
                ImGui::SetItemTooltip("Local rotation in degrees relative to the reference pose");
                if (ImGui::SmallButton("Reset bone")) { rotation = glm::vec3(0.f); changed = true; }
                if (changed)
                {
                    for (const SceneEntity entity : group.targets)
                    {
                        SkeletalMeshComponent* target = group.registry.TryGet<SkeletalMeshComponent>(entity);
                        if (!target || target->asset != primary->asset) { continue; }
                        if (rotation == glm::vec3(0.f)) { group.edited |= target->boneRotations.erase(selectedBone) != 0; }
                        else
                        {
                            const std::map<std::string, glm::vec3>::const_iterator previous = target->boneRotations.find(selectedBone);
                            if (previous == target->boneRotations.end() || previous->second != rotation)
                            { target->boneRotations.insert_or_assign(selectedBone, rotation); group.edited = true; }
                        }
                    }
                }
                ImGui::EndTable();
            }
            ImGui::PopID();
            EndMeshGroup();
        }
    }

    bool DrawMeshDetails(MeshGroup& group, const std::vector<PanelMeshOption>& models,
                         MeshAssignment& pendingModel, std::string& selectedBone, const InspectorAssets& assets,
                         ShaderAssignment& pendingShader, ShaderParameterEdit& pendingParameter)
    {
        if (!BeginProperties("Mesh properties")) { return false; }
        bool openInstances = false;
        const auto* emitter = group.targets.size() == 1 ?
            group.registry.TryGet<ParticleEmitterComponent>(group.targets.front()) : nullptr;
        if (group.Shows("Model")) { DrawModel(group, models, assets, pendingModel); }
        const MeshComponent& mesh = group.primary;
        const MeshAssetInfo* info = FindModelInfo(models, mesh);
        if (mesh.sectionIndex != MeshComponent::AllSections && group.Shows("Source section"))
        {
            Property("Source section");
            std::string label = "Section #" + std::to_string(mesh.sectionIndex);
            if (info && mesh.sectionIndex < info->sectionNames.size()) { label += "  ·  " + SectionName(*info, mesh.sectionIndex); }
            ImGui::TextUnformatted(label.c_str());
        }
        if (group.Shows("Cast shadows") && !mesh.isSky)
        {
            const bool billboard = emitter && emitter->faceCamera;
            Property("Cast shadows", billboard ? "Camera-facing particles do not cast shadows." :
                "Include this mesh in the shadow maps of lights that cast shadows.");
            bool castsShadow = !billboard && mesh.castsShadow;
            ImGui::BeginDisabled(billboard);
            if (ImGui::Checkbox("##MeshShadows", &castsShadow)) { group.Set(&MeshComponent::castsShadow, castsShadow); }
            ImGui::EndDisabled();
        }
        if (group.Shows("Shadow only") && !mesh.isSky)
        {
            Property("Shadow only", "Hide this mesh from the camera and retain its configured shadow casts.");
            bool only = mesh.shadowOnly;
            if (ImGui::Checkbox("##MeshShadowOnly", &only)) { group.Set(&MeshComponent::shadowOnly, only); }
        }
        if (group.Shows("Mesh tint"))
        {
            Property("Mesh tint");
            glm::vec4 tint = mesh.meshTint;
            if (ImGui::ColorEdit4("##Tint", &tint.x, ColorFieldLayout(4))) { group.Set(&MeshComponent::meshTint, tint); }
            if (ImGui::BeginPopupContextItem("Tint actions"))
            {
                if (ImGui::MenuItem("Reset tint")) { group.Set(&MeshComponent::meshTint, glm::vec4(1.f)); }
                ImGui::EndPopup();
            }
        }
        const bool searchingInstances = !group.filter.empty() &&
            Matches("Instances", group.filter);
        if (group.targets.size() == 1 && (searchingInstances || (group.Shows("Instances") &&
            (!mesh.instances.empty() || emitter))))
        {
            Property("Instances", "Copies share the same mesh, shader bindings and skeletal pose.");
            const size_t count = mesh.InstanceCount();
            const std::string label = emitter ? "Edit particle sources" :
                "Edit " + std::to_string(count) + (count == 1 ? " instance" : " instances");
            openInstances = ImGui::SmallButton((label + "###EditInstances").c_str());
            if (count > 1 && std::all_of(mesh.instances.begin() + 1, mesh.instances.end(), [&](const MeshInstance& item)
                { return item.transform == mesh.instances.front().transform; }))
            { ImGui::TextWrapped("All %zu share the same transform.", count); }
        }
        ImGui::EndTable();
        DrawMeshInputs(group, info, assets);
        DrawOcclusionCapsules(group);
        if (info) { DrawMeshSections(group, *info, assets, pendingShader, pendingParameter); }
        if (info && (group.Shows("Bone pose") || group.Shows("Rotation")) &&
            (!assets.world || group.targets.empty() || assets.world->GetPoseSource(group.targets.back()) == group.targets.back()))
        { DrawBonePose(group, *info, selectedBone); }
        return openInstances;
    }
}
