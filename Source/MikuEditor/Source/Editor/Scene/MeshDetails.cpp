#include "MeshDetails.h"
#include "ShaderParameterDetails.h"
#include "TextureProperty.h"
#include "Editor/Content/AssetDragDrop.h"
#include "Editor/Content/AssetFileKind.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Framework/UI/EditorIcons.h"
#include "Framework/UI/EditorTheme.h"
#include "Engine/Scene/World.h"
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>
#include <filesystem>

namespace MIKU
{
    bool ShaderAssignment::MatchesTargets(const EntityRegistry& registry) const
    {
        if (modelBindings.empty()) { return true; } // Browser actions use the current selection immediately.
        if (modelBindings.size() != targets.size()) { return false; }
        for (std::size_t index = 0; index < targets.size(); ++index)
        {
            const MeshComponent* mesh = registry.GetMesh(targets[index]);
            const std::pair<std::string, std::uint32_t>& binding = modelBindings[index];
            if (!mesh || mesh->asset != binding.first || mesh->sectionIndex != binding.second) { return false; }
        }
        return true;
    }
}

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

    namespace
    {
        const MeshAssetInfo* FindModelInfo(const std::vector<PanelMeshOption>& models, const MeshComponent& mesh,
                                          const InspectorAssets& assets)
        {
            for (const PanelMeshOption& model : models)
            {
                if (model.key == mesh.asset) { return &model.info; }
            }
            if (mesh.asset.empty() && !assets.selection.primaryModel.empty())
            {
                const std::string primary = assets.selection.primaryModel.generic_u8string();
                for (const PanelMeshOption& model : models)
                {
                    if (model.key == primary) { return &model.info; }
                }
            }
            return nullptr;
        }

        const MeshMaterialOverride& SlotOverride(const MeshComponent& mesh, const std::string& slot)
        {
            static const MeshMaterialOverride defaults;
            const std::map<std::string, MeshMaterialOverride>::const_iterator found = mesh.materialOverrides.find(slot);
            return found == mesh.materialOverrides.end() ? defaults : found->second;
        }

        const std::string& InheritedSlotShader(const MeshComponent& mesh, const MeshAssetInfo& info, std::size_t index)
        {
            if (mesh.shaderAsset.empty() && index < info.defaultShaders.size()) { return info.defaultShaders[index]; }
            return mesh.shaderAsset;
        }

        std::string_view SlotShaderOrigin(const MeshComponent& mesh, const MeshMaterialOverride& slot, const std::string& effectiveShader)
        {
            if (!slot.shaderAsset.empty()) { return "Overridden on this slot"; }
            if (!mesh.shaderAsset.empty()) { return "Overridden on the mesh component"; }
            return effectiveShader.empty() ? "Built into the engine" : "Assigned on the mesh asset";
        }

        bool DrawSlotHeading(const std::string& slot)
        {
            const ImGuiStyle& style = ImGui::GetStyle();
            const float font = ImGui::GetFontSize();
            ImGui::PushStyleColor(ImGuiCol_Header, style.Colors[ImGuiCol_ChildBg]);
            const bool open = ImGui::TreeNodeEx("##MaterialSlot", ImGuiTreeNodeFlags_Framed |
                ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth, "");
            ImGui::PopStyleColor();
            if (!ImGui::IsItemVisible()) { return open; }

            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            const float midY = (min.y + max.y) * .5f;
            const float iconX = min.x + ImGui::GetTreeNodeToLabelSpacing();
            ImDrawList& draw = *ImGui::GetWindowDrawList();
            EditorIcons::Draw(draw, EditorIcons::Icon::Layers, {iconX + font * .5f, midY}, font,
                              ImGui::GetColorU32(open ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled));
            const ImVec2 labelStart{iconX + font + style.ItemInnerSpacing.x, midY - font * .5f};
            const float labelEnd = max.x - style.FramePadding.x;
            if (labelStart.x < labelEnd)
            { ImGui::RenderTextEllipsis(&draw, labelStart, {labelEnd, max.y}, labelEnd, slot.data(), slot.data() + slot.size(), nullptr); }
            return open;
        }

        bool SlotSection(const char* id, const char* label)
        {
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            const bool open = ImGui::TreeNodeEx(id, ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth |
                ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_FramePadding, "%s", label);
            ImGui::PopFont();
            return open;
        }

        bool DrawShaderPicker(const std::string& shader, const std::string& inherited, bool mixed,
                              const char* resetLabel, ShaderAssignment& request)
        {
            const std::string display = mixed ? "Multiple values" : shader.empty() ? inherited :
                GetShaderDisplayName(std::filesystem::u8path(shader));
            bool changed = false;
            if (ImGui::BeginCombo("##Shader", display.c_str()))
            {
                if (ImGui::Selectable("Choose shader...")) { request.chooseFile = true; changed = true; }
                ImGui::BeginDisabled(!mixed && shader.empty());
                if (ImGui::Selectable(resetLabel)) { changed = true; }
                ImGui::EndDisabled();
                ImGui::EndCombo();
            }
            request.asset = AcceptShaderDrop();
            ImGui::SetItemTooltip("%s\nDrop a shader from the Content Browser", mixed || shader.empty() ? display.c_str() : shader.c_str());
            return changed || !request.asset.empty();
        }

        void QueueShader(MeshGroup& group, const std::vector<SceneEntity>& targets, const std::string& slot,
                         ShaderAssignment& request, ShaderAssignment& pending)
        {
            request.targets = targets;
            request.materialSlot = slot;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *group.registry.GetMesh(entity);
                request.modelBindings.emplace_back(mesh.asset, mesh.sectionIndex);
            }
            pending = std::move(request);
        }

        void DrawModelShaderOverride(MeshGroup& group, const InspectorAssets& assets,
                                     ShaderAssignment& pendingShader, ShaderParameterEdit& pendingParameter)
        {
            const MeshComponent& mesh = group.primary;
            const std::vector<SceneEntity> targets = MeshEntities(group.registry, group.targets);
            const bool mixed = std::any_of(targets.begin(), targets.end(), [&](SceneEntity entity)
            { return group.registry.GetMesh(entity)->shaderAsset != mesh.shaderAsset; });
            const std::string current = mixed ? "Multiple values" : GetShaderDisplayName(std::filesystem::u8path(mesh.shaderAsset));
            if (!group.filter.empty() && !group.matchesSection) { ImGui::SetNextItemOpen(true); }
            const bool expanded = ImGui::TreeNodeEx("##ModelShaderOverride",
                ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_NoTreePushOnOpen, "Model-wide shader override%s%s",
                current.empty() ? "" : "  ·  ", current.c_str());
            ShaderAssignment request;
            request.asset = AcceptShaderDrop();
            ImGui::SetItemTooltip("Sets the surface shader for slots that have no individual override.");
            if (!request.asset.empty()) { QueueShader(group, targets, {}, request, pendingShader); }
            if (!expanded || !BeginProperties("Model shader override")) { return; }
            Property("Surface shader");
            if (DrawShaderPicker(mesh.shaderAsset, "Use each slot's default", mixed, "Restore per-slot defaults", request))
            { QueueShader(group, targets, {}, request, pendingShader); }
            if (!mixed) { DrawShaderParameters(assets, mesh.shaderAsset, {}, {}, group.registry, targets, mesh, pendingParameter); }
            ImGui::EndTable();
        }

        void DrawModel(MeshGroup& group, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets,
                       MeshAssignment& pending)
        {
            const std::vector<SceneEntity> targets = MeshEntities(group.registry, group.targets);
            const bool mixed = std::any_of(targets.begin(), targets.end(), [&](SceneEntity entity) {
                return group.registry.GetMesh(entity)->asset != group.primary.asset;
            });
            const std::filesystem::path file = mixed ? std::filesystem::path{} : group.primary.asset.empty() ?
                assets.selection.primaryModel : std::filesystem::u8path(group.primary.asset);
            const std::string key = file.generic_u8string();
            const std::string display = mixed ? "Multiple values" : file.empty() ? "Startup model" : file.filename().u8string();
            Property("Model", "The mesh asset used by this component");
            const float font = ImGui::GetFontSize(), width = ImGui::GetContentRegionAvail().x;
            const float side = std::clamp(width, 1.f, font * 3.5f);
            const ImGuiStyle& style = ImGui::GetStyle();
            ImGui::Button("##ModelPreview", {side, side});
            if (ImGui::IsItemVisible())
            {
                const TextureThumbnail thumbnail = !file.empty() && assets.thumbnails ? assets.thumbnails({file}) :
                    TextureThumbnail{mixed ? TextureThumbnail::State::Mixed : TextureThumbnail::State::Unavailable};
                PaintTextureThumbnail(thumbnail, ImGui::GetItemRectMin(), side);
                if (!file.empty() && assets.selection.open && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                { assets.selection.open(file); }
                if (ImGui::BeginItemTooltip())
                {
                    ImGui::TextUnformatted(key.empty() ? display.c_str() : key.c_str());
                    DrawTextureTooltipPreview(thumbnail);
                    if (!file.empty()) { ImGui::TextDisabled("Double-click to open the model"); }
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
                    const char* label = option.empty() ? "Startup model" : option.c_str();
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
            ImGui::BeginDisabled(file.empty() || !assets.reveal);
            if (EditorIcons::ToolButton("##BrowseModel", EditorIcons::Icon::Search, nullptr, "Locate this model in Content Browser"))
            { assets.reveal(file); }
            ImGui::EndDisabled();
            ImGui::PopStyleVar(2);
            ImGui::EndGroup();
        }

        template<class T>
        void SetSlotProperty(MeshGroup& group, const std::vector<SceneEntity>& targets, const std::string& slot,
                             T MeshMaterialOverride::*property, const T& value)
        {
            for (const SceneEntity entity : targets)
            {
                MeshComponent& mesh = *group.registry.GetMesh(entity);
                if (SlotOverride(mesh, slot).*property == value) { continue; }
                MeshMaterialOverride& entry = mesh.materialOverrides[slot];
                entry.*property = value;
                if (entry.IsDefault()) { mesh.materialOverrides.erase(slot); }
                group.edited = true;
            }
        }

        bool UsesSlot(const MeshComponent& mesh, const MeshAssetInfo& info, std::size_t slot)
        {
            if (mesh.sectionIndex != MeshComponent::AllSections)
            {
                return mesh.sectionIndex < info.sectionMaterialSlots.size() && info.sectionMaterialSlots[mesh.sectionIndex] == slot;
            }
            return std::find(info.sectionMaterialSlots.begin(), info.sectionMaterialSlots.end(), slot) != info.sectionMaterialSlots.end();
        }

        std::vector<SceneEntity> SlotTargets(const MeshGroup& group, const MeshAssetInfo& info, std::size_t index)
        {
            std::vector<SceneEntity> targets;
            for (const SceneEntity entity : group.targets)
            {
                const MeshComponent* mesh = group.registry.GetMesh(entity);
                if (mesh && mesh->asset == group.primary.asset && UsesSlot(*mesh, info, index)) { targets.push_back(entity); }
            }
            return targets;
        }

        const std::string* FindTextureOverride(const MeshMaterialOverride& material, MeshTextureChannel channel)
        {
            const std::map<MeshTextureChannel, std::string>::const_iterator entry = material.textures.find(channel);
            return entry == material.textures.end() ? nullptr : &entry->second;
        }

        TextureThumbnailSource ResolveModelTexture(const TextureThumbnailSource& imported, const std::string* overridePath)
        {
            return overridePath ? TextureThumbnailSource{std::filesystem::u8path(*overridePath)} : imported;
        }

        void DrawModelTexture(const char* label, MeshTextureChannel channel, const TextureThumbnailSource& imported,
                              const MeshGroup& group, const std::vector<SceneEntity>& targets, const std::string& slot,
                              const InspectorAssets& assets, MaterialSlotTextureEdit& pending)
        {
            const std::string* primary = FindTextureOverride(SlotOverride(group.primary, slot), channel);
            const TextureThumbnailSource source = ResolveModelTexture(imported, primary);
            bool mixed = false, mixedOrigin = false, hasOverride = false;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *group.registry.GetMesh(entity);
                const std::string* overridePath = FindTextureOverride(SlotOverride(mesh, slot), channel);
                const TextureThumbnailSource effective = ResolveModelTexture(imported, overridePath);
                mixed |= effective.file != source.file || effective.embedded != source.embedded;
                mixedOrigin |= (overridePath == nullptr) != (primary == nullptr);
                hasOverride |= overridePath != nullptr;
            }

            const bool noImage = source.file.empty() && !source.embedded;
            const bool white = channel == MeshTextureChannel::BaseColor;
            const std::filesystem::path target = mixed ? std::filesystem::path{} :
                source.embedded ? std::filesystem::u8path(group.primary.asset) : source.file;
            const std::string name = mixed ? "Multiple values" : source.embedded ? "Embedded image" :
                noImage ? (white ? "White" : "None") : source.file.filename().u8string();
            std::string subtitle = mixedOrigin ? "Mixed sources" : !primary ? "Model default" :
                primary->empty() ? "Cleared" : "Slot override";
            if (!mixed && !target.empty())
            {
                const std::string folder = source.embedded ? target.filename().u8string() : target.parent_path().filename().u8string();
                if (!folder.empty()) { subtitle = folder + "  ·  " + subtitle; }
            }
            const char* tooltip = channel == MeshTextureChannel::ToonRamp ? "Used by shaders that sample a toon ramp." :
                channel == MeshTextureChannel::SphereMap ? "Used by shaders that sample a sphere map. New maps use Multiply unless the model specifies Add." : nullptr;
            Property(label, tooltip);
            const TextureReference reference{source, target, name, subtitle, mixed, noImage && !white};
            const TexturePropertyEdit edit = DrawTextureProperty(label, reference, assets, hasOverride, "Clear texture");
            if (edit.action == TextureEditAction::None) { return; }
            pending = {targets, slot, channel, edit.texture, edit.action == TextureEditAction::ChooseFile};
            if (edit.action == TextureEditAction::Reset) { pending.texture.reset(); }
        }

        void DrawModelTextures(const MeshSlotTextures& textures, const MeshGroup& group,
                               const std::vector<SceneEntity>& targets, const std::string& slot,
                               const InspectorAssets& assets, MaterialSlotTextureEdit& pending)
        {
            const bool expanded = SlotSection("##ModelTexturesGroup", "Model textures");
            ImGui::SetItemTooltip("Override a texture for this material slot. Reset restores the imported image.");
            if (!expanded || !BeginProperties("Model textures")) { return; }
            DrawModelTexture("Base color", MeshTextureChannel::BaseColor, {textures.baseColor, textures.embeddedBaseColor},
                             group, targets, slot, assets, pending);
            DrawModelTexture("Toon ramp", MeshTextureChannel::ToonRamp, {textures.ramp}, group, targets, slot, assets, pending);
            const char* sphere = textures.sphereMode == SphereMapMode::Add ? "Sphere map (add)" :
                textures.sphereMode == SphereMapMode::Multiply ? "Sphere map (multiply)" : "Sphere map";
            DrawModelTexture(sphere, MeshTextureChannel::SphereMap, {textures.sphere}, group, targets, slot, assets, pending);
            ImGui::EndTable();
        }

        void DrawSlotProperties(MeshGroup& group, const MeshAssetInfo& info, std::size_t index, bool expanded,
                                const std::vector<SceneEntity>& targets, ShaderAssignment& pending,
                                const InspectorAssets& assets, ShaderParameterEdit& pendingParameter, MaterialSlotTextureEdit& pendingTexture)
        {
            const std::string& slot = info.materialSlots[index];
            const MeshMaterialOverride& primary = SlotOverride(group.primary, slot);
            const std::string& effectiveShader = primary.shaderAsset.empty() ? InheritedSlotShader(group.primary, info, index) : primary.shaderAsset;
            const std::string_view origin = SlotShaderOrigin(group.primary, primary, effectiveShader);
            glm::vec4 tint = primary.tint;
            bool mixedShader = false, mixedVisible = false, mixedTint = false;
            bool mixedOrigin = false, hasShaderOverride = false;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *group.registry.GetMesh(entity);
                const MeshMaterialOverride& entry = SlotOverride(mesh, slot);
                const std::string& shader = entry.shaderAsset.empty() ? InheritedSlotShader(mesh, info, index) : entry.shaderAsset;
                mixedShader |= shader != effectiveShader;
                mixedOrigin |= SlotShaderOrigin(mesh, entry, shader) != origin;
                hasShaderOverride |= !entry.shaderAsset.empty();
                mixedVisible |= entry.visible != primary.visible;
                mixedTint |= entry.tint != tint;
            }
            if (targets.size() < group.targets.size()) { ImGui::TextDisabled("Applies to %zu of %zu selected", targets.size(), group.targets.size()); }
            if (!BeginProperties("Slot properties")) { return; }
            Property("Shader");
            ShaderAssignment request;
            if (DrawSlotShaderReference(assets, effectiveShader, mixedOrigin ? "Multiple sources" : origin,
                                        mixedShader, hasShaderOverride, request))
            { QueueShader(group, targets, slot, request, pending); }
            if (!expanded) { ImGui::EndTable(); return; }
            Property("Visible");
            bool visible = SlotOverride(group.primary, slot).visible;
            if (mixedVisible) { ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, true); }
            if (ImGui::Checkbox("##Visible", &visible)) { SetSlotProperty(group, targets, slot, &MeshMaterialOverride::visible, visible); }
            if (mixedVisible) { ImGui::PopItemFlag(); }
            ImGui::EndTable();
            if (SlotSection("##SurfaceParametersGroup", "Surface parameters") && BeginProperties("Slot surface parameters"))
            {
                Property("Base color tint");
                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, mixedTint);
                if (ImGui::ColorEdit4("##Tint", &tint.x, ColorFieldLayout(4))) { SetSlotProperty(group, targets, slot, &MeshMaterialOverride::tint, tint); }
                ImGui::PopItemFlag();
                ImGui::SetItemTooltip("Multiplies the imported base color and model tint when the shader uses SampleSurface.");
                if (!mixedShader)
                {
                    static const ShaderParameterValues empty;
                    DrawShaderParameters(assets, effectiveShader, slot, index < info.slotParameters.size() ? info.slotParameters[index] : empty,
                        group.registry, targets, group.primary, pendingParameter);
                }
                ImGui::EndTable();
            }
            static const MeshSlotTextures emptyTextures;
            DrawModelTextures(index < info.slotTextures.size() ? info.slotTextures[index] : emptyTextures,
                              group, targets, slot, assets, pendingTexture);
        }
        void DrawBonePose(MeshGroup& group, const MeshAssetInfo& info, std::string& selectedBone)
        {
            if (info.boneNames.empty() || group.targets.empty()) { return; }
            const SkeletalMeshComponent* primary = group.registry.TryGet<SkeletalMeshComponent>(group.targets.back());
            if (!primary) { return; }
            const bool open = ImGui::TreeNodeEx("Bone pose", ImGuiTreeNodeFlags_SpanAvailWidth);
            ImGui::SetItemTooltip("Pose this character by rotating a bone. The scene saves the changes on this instance.");
            if (!open) { return; }
            std::vector<std::string>::const_iterator selected = std::find(info.boneNames.begin(), info.boneNames.end(), selectedBone);
            if (selected == info.boneNames.end())
            {
                selected = info.boneNames.begin();
                selectedBone = *selected;
            }
            if (BeginProperties("Pose properties"))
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
            ImGui::TreePop();
        }
    }

    void DrawMeshDetails(MeshGroup& group, const std::vector<PanelMeshOption>& models,
                         MeshAssignment& pendingModel, ShaderAssignment& pendingShader, std::string& selectedBone,
                         const InspectorAssets& assets, ShaderParameterEdit& pendingParameter)
    {
        if (!BeginProperties("Mesh properties")) { return; }
        if (group.Shows("Model")) { DrawModel(group, models, assets, pendingModel); }
        const MeshComponent& mesh = group.primary;
        const MeshAssetInfo* info = FindModelInfo(models, mesh, assets);
        if (mesh.sectionIndex != MeshComponent::AllSections && group.Shows("Source section"))
        {
            Property("Source section");
            const std::string label = info && mesh.sectionIndex < info->sectionNames.size() ? info->sectionNames[mesh.sectionIndex] :
                std::to_string(mesh.sectionIndex);
            ImGui::TextUnformatted(label.c_str());
        }
        if (group.Shows("Material tint") || group.Shows("Mesh tint"))
        {
            Property("Mesh tint");
            glm::vec4 tint = mesh.materialTint;
            if (ImGui::ColorEdit4("##Tint", &tint.x, ColorFieldLayout(4))) { group.Set(&MeshComponent::materialTint, tint); }
            if (ImGui::BeginPopupContextItem("Tint actions"))
            {
                if (ImGui::MenuItem("Reset tint")) { group.Set(&MeshComponent::materialTint, glm::vec4(1.f)); }
                ImGui::EndPopup();
            }
        }
        ImGui::EndTable();
        if (info && (group.Shows("Bone pose") || group.Shows("Rotation"))) { DrawBonePose(group, *info, selectedBone); }
        if (group.Shows("Model-wide shader override")) { DrawModelShaderOverride(group, assets, pendingShader, pendingParameter); }
    }

    void DrawMeshMaterials(MeshGroup& group, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets,
                           ShaderAssignment& pendingShader, ShaderParameterEdit& pendingParameter, MaterialSlotTextureEdit& pendingTexture)
    {
        const MeshComponent& mesh = group.primary;
        const MeshAssetInfo* info = FindModelInfo(models, mesh, assets);
        if (!info || info->materialSlots.empty()) { return; }
        const bool showAllSlots = group.Shows("Material slots") || group.Shows("Shader") || group.Shows("Visible") ||
            group.Shows("Material tint") || group.Shows("Surface parameters") || group.Shows("Model textures") ||
            group.Shows("Base color tint") || group.Shows("Toon ramp") || group.Shows("Sphere map");
        if (!showAllSlots && std::none_of(info->materialSlots.begin(), info->materialSlots.end(),
            [&](const std::string& slot) { return Matches(slot.c_str(), group.filter); })) { return; }
        ImGui::PushFont(GetEditorHeadingFont(), 0.f);
        ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_TableHeaderBg));
        const bool showSlots = ImGui::TreeNodeEx("Material slots", ImGuiTreeNodeFlags_CollapsingHeader |
                                                 ImGuiTreeNodeFlags_DefaultOpen, "Materials");
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::SetItemTooltip("A slot override takes priority over the model-wide override and the imported surface shader.");
        if (!showSlots) { return; }
        const float indent = ImGui::GetStyle().IndentSpacing * .65f;
        ImGui::Indent(indent);
        for (std::size_t index = 0; index < info->materialSlots.size(); ++index)
        {
            if (!UsesSlot(mesh, *info, index)) { continue; }
            const std::string& slot = info->materialSlots[index];
            if (!showAllSlots && !Matches(slot.c_str(), group.filter)) { continue; }
            ImGui::PushID(slot.data(), slot.data() + slot.size());
            const bool open = DrawSlotHeading(slot);
            const std::string dropped = AcceptShaderDrop();
            ImGui::SetItemTooltip("Show slot parameters or drop a shader on %s", slot.c_str());
            const std::vector<SceneEntity> targets = SlotTargets(group, *info, index);
            if (!dropped.empty())
            {
                ShaderAssignment request;
                request.asset = dropped;
                QueueShader(group, targets, slot, request, pendingShader);
            }
            const ImVec2 guide = ImGui::GetCursorScreenPos();
            ImGui::Indent(indent);
            DrawSlotProperties(group, *info, index, open, targets, pendingShader, assets, pendingParameter, pendingTexture);
            ImGui::Unindent(indent);
            if (open) { ImGui::GetWindowDrawList()->AddLine(guide, {guide.x, ImGui::GetCursorScreenPos().y}, ImGui::GetColorU32(ImGuiCol_Separator)); }
            ImGui::PopID();
        }
        ImGui::Unindent(indent);
    }
}
