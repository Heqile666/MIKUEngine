#include "MeshDetails.h"
#include "ShaderParameterDetails.h"
#include "TextureProperty.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/BoneDisplayName.h"
#include "Framework/UI/EditorIcons.h"
#include "Framework/UI/EditorTheme.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "Rendering/Renderer/Scene/PrimitiveSceneProxy.h"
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

    namespace
    {
        const MeshSlotOverrides& SlotOverride(const MeshComponent& mesh, const std::string& slot)
        {
            static const MeshSlotOverrides defaults;
            const auto* overrides = mesh.FindSlotOverride(slot);
            return overrides ? *overrides : defaults;
        }

        std::string_view SlotShaderOrigin(const MeshSlotOverrides& slot, const std::string& effectiveShader)
        {
            if (!slot.shaderAsset.empty()) { return "Overridden on this slot"; }
            return effectiveShader.empty() ? "Built into the engine" : "Assigned on the mesh asset";
        }

        bool DrawSlotHeading(const std::string& slot, const std::vector<size_t>& batches, const PrimitiveSceneProxy* primitive)
        {
            const ImGuiStyle& style = ImGui::GetStyle();
            const float font = ImGui::GetFontSize();
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            ImGui::PushStyleColor(ImGuiCol_Header, style.Colors[ImGuiCol_ChildBg]);
            const bool open = ImGui::TreeNodeEx("##MeshSlot", ImGuiTreeNodeFlags_Framed |
                ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth, "");
            ImGui::PopStyleColor();
            if (!ImGui::IsItemVisible()) { ImGui::PopFont(); return open; }

            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            const float midY = (min.y + max.y) * .5f;
            const float iconX = min.x + ImGui::GetTreeNodeToLabelSpacing();
            ImDrawList& draw = *ImGui::GetWindowDrawList();
            EditorIcons::Draw(draw, EditorIcons::Icon::Layers, {iconX + font * .5f, midY}, font,
                              ImGui::GetColorU32(open ? ImGuiCol_CheckMark : ImGuiCol_TextDisabled));
            const ImVec2 labelStart{iconX + font + style.ItemInnerSpacing.x, midY - font * .5f};
            float labelEnd = max.x - style.FramePadding.x;
            if (open) { draw.AddRectFilled(min, {min.x + font * .16f, max.y}, ImGui::GetColorU32(ImGuiCol_CheckMark)); }
            if (primitive)
            {
                char summary[48];
                if (!primitive->visible) { ImFormatString(summary, sizeof(summary), "Hidden"); }
                else if (batches.size() == 1) { ImFormatString(summary, sizeof(summary), "Batch #%zu", batches.front()); }
                else { ImFormatString(summary, sizeof(summary), "%zu batches", batches.size()); }
                const float x = labelEnd - ImGui::CalcTextSize(summary).x - style.FramePadding.x;
                if (x > labelStart.x + font * 4.f)
                {
                    draw.AddText({x, labelStart.y}, ImGui::GetColorU32(ImGuiCol_TextDisabled), summary);
                    labelEnd = x - font * .8f;
                }
            }
            if (labelStart.x < labelEnd)
            { ImGui::RenderTextEllipsis(&draw, labelStart, {labelEnd, max.y}, labelEnd, slot.data(), slot.data() + slot.size(), nullptr); }
            ImGui::PopFont();
            return open;
        }

        template<class Draw>
        void DrawSlotSection(const char* id, const char* label, const char* hint, Draw draw)
        {
            const auto& style = ImGui::GetStyle();
            const float indent = ImGui::GetFontSize() * 1.2f;
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            ImGui::PushStyleColor(ImGuiCol_Header, style.Colors[ImGuiCol_TableHeaderBg]);
            const bool open = ImGui::TreeNodeEx(id, ImGuiTreeNodeFlags_NoTreePushOnOpen | ImGuiTreeNodeFlags_SpanAvailWidth |
                ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_Framed, "%s", label);
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::SetItemTooltip("%s", hint);
            if (!open) { return; }
            const ImVec2 guide{ImGui::GetItemRectMin().x + indent * .5f, ImGui::GetItemRectMax().y};
            ImGui::Indent(indent);
            draw(indent);
            ImGui::Unindent(indent);
            ImGui::GetWindowDrawList()->AddLine(guide, {guide.x, ImGui::GetCursorScreenPos().y - style.ItemSpacing.y},
                                                ImGui::GetColorU32(ImGuiCol_Separator));
        }

        void DrawMeshBatches(const MeshGroup& group, const MeshAssetInfo& info, const InspectorAssets& assets,
                             const std::vector<size_t>& batches, bool slotVisible)
        {
            const auto* primitive = assets.primitive;
            if (!group.filter.empty() && Matches("Mesh Batches", group.filter)) { ImGui::SetNextItemOpen(true); }
            DrawSlotSection("##MeshBatchesGroup", "Mesh Batches",
                "Indices in the component's last synchronized render proxy. Triangle counts are per instance.",
                [&](float indent) {
                if (group.targets.size() > 1)
                {
                    const auto* name = group.registry.TryGet<NameComponent>(group.targets.back());
                    ImGui::TextWrapped("Batches for %s", name ? name->name.c_str() : "primary selection");
                }
                if (!slotVisible) { ImGui::TextDisabled("Slot hidden"); return; }
                if (!primitive) { ImGui::TextDisabled("No synchronized mesh"); return; }
                if (!primitive->visible) { ImGui::TextDisabled("Component hidden"); }
                if (batches.empty()) { ImGui::TextDisabled("No mesh batches"); return; }
                if (!BeginProperties("Mesh batches", indent)) { return; }
                for (const size_t index : batches)
                {
                    const MeshBatch& batch = primitive->meshBatches[index];
                    const std::string section = batch.sectionIndex < info.sectionNames.size() ?
                        info.sectionNames[batch.sectionIndex] : "Section " + std::to_string(batch.sectionIndex + 1);
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::PushID(static_cast<int>(index));
                    const float side = std::clamp(ImGui::GetContentRegionAvail().x, 3.f, ImGui::GetFontSize() * 5.f);
                    const bool view = ImGui::InvisibleButton("##ViewBatch", {side, side}, ImGuiButtonFlags_EnableNav);
                    if (ImGui::IsItemVisible() && assets.selection.batchThumbnail)
                    {
                        const auto thumbnail = assets.selection.batchThumbnail(*primitive, index);
                        PaintTextureThumbnail(thumbnail, ImGui::GetItemRectMin(), side);
                        if (ImGui::IsItemHovered())
                        {
                            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                            ImGui::GetWindowDrawList()->AddRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
                                                                ImGui::GetColorU32(ImGuiCol_CheckMark), 2.f);
                        }
                        if (ImGui::BeginItemTooltip())
                        {
                            DrawTextureTooltipPreview(thumbnail);
                            ImGui::Text("View Batch #%zu in Asset Viewer", index);
                            ImGui::EndTooltip();
                        }
                    }
                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("Batch #%zu", index);
                    if (assets.selection.openBatch)
                    {
                        if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 4.f) { ImGui::SameLine(); }
                        if (ImGui::SmallButton("View") || view)
                        { assets.selection.openBatch(std::filesystem::u8path(group.primary.asset), *primitive, index, section); }
                    }
                    ImGui::TextWrapped("%s", section.c_str());
                    ImGui::TextWrapped("%u triangles  ·  %zu instance%s", batch.vertexCount / 3,
                                       primitive->DrawInstanceCapacity(), primitive->DrawInstanceCapacity() == 1 ? "" : "s");
                    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                    ImGui::TextWrapped("First vertex %u  ·  %u vertices", batch.firstVertex, batch.vertexCount);
                    ImGui::PopStyleColor();
                    ImGui::PopID();
                }
                ImGui::EndTable();
            });
        }

        void QueueShader(MeshGroup& group, const std::vector<SceneEntity>& targets, const std::string& slot,
                         ShaderAssignment& request, ShaderAssignment& pending)
        {
            request.targets = targets;
            request.slotName = slot;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *group.registry.GetMesh(entity);
                request.modelBindings.emplace_back(mesh.asset, mesh.sectionIndex);
            }
            pending = std::move(request);
        }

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

        template<class T>
        void SetSlotProperty(MeshGroup& group, const std::vector<SceneEntity>& targets, const std::string& slot,
                             T MeshSlotOverrides::*property, const T& value)
        {
            for (const SceneEntity entity : targets)
            {
                MeshComponent& mesh = *group.registry.GetMesh(entity);
                if (SlotOverride(mesh, slot).*property == value) { continue; }
                MeshSlotOverrides& entry = mesh.slotOverrides[slot];
                entry.*property = value;
                if (entry.IsDefault()) { mesh.slotOverrides.erase(slot); }
                group.edited = true;
            }
        }

        std::vector<SceneEntity> SlotTargets(const MeshGroup& group, const MeshAssetInfo& info, std::size_t index)
        {
            std::vector<SceneEntity> targets;
            for (const SceneEntity entity : group.targets)
            {
                const MeshComponent* mesh = group.registry.GetMesh(entity);
                if (mesh && mesh->asset == group.primary.asset && mesh->UsesSlot(info, index)) { targets.push_back(entity); }
            }
            return targets;
        }

        const std::string* FindTextureOverride(const MeshSlotOverrides& overrides)
        {
            return overrides.baseColorTexture ? &*overrides.baseColorTexture : nullptr;
        }

        TextureThumbnailSource ResolveModelTexture(const TextureThumbnailSource& imported, const std::string* overridePath)
        {
            return overridePath ? TextureThumbnailSource{std::filesystem::u8path(*overridePath)} : imported;
        }

        void DrawModelTexture(const char* label, const TextureThumbnailSource& imported,
                              const MeshGroup& group, const std::vector<SceneEntity>& targets, const std::string& slot,
                              const InspectorAssets& assets, SlotTextureEdit& pending)
        {
            const std::string* primary = FindTextureOverride(SlotOverride(group.primary, slot));
            const TextureThumbnailSource source = ResolveModelTexture(imported, primary);
            bool mixed = false, mixedOrigin = false, hasOverride = false;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *group.registry.GetMesh(entity);
                const std::string* overridePath = FindTextureOverride(SlotOverride(mesh, slot));
                const TextureThumbnailSource effective = ResolveModelTexture(imported, overridePath);
                mixed |= effective.file != source.file || effective.embedded != source.embedded;
                mixedOrigin |= (overridePath == nullptr) != (primary == nullptr);
                hasOverride |= overridePath != nullptr;
            }

            const bool noImage = source.file.empty() && !source.embedded;
            const std::filesystem::path target = mixed ? std::filesystem::path{} :
                source.embedded ? std::filesystem::u8path(group.primary.asset) : source.file;
            const std::string name = mixed ? "Multiple values" : source.embedded ? "Embedded image" :
                noImage ? "White" : source.file.filename().u8string();
            std::string subtitle = mixedOrigin ? "Mixed sources" : !primary ? "Model default" :
                primary->empty() ? "Cleared" : "Slot override";
            if (!mixed && !target.empty())
            {
                const std::string folder = source.embedded ? target.filename().u8string() : target.parent_path().filename().u8string();
                if (!folder.empty()) { subtitle = folder + "  ·  " + subtitle; }
            }
            Property(label);
            const TextureReference reference{source, target, name, subtitle, mixed, false};
            const TexturePropertyEdit edit = DrawTextureProperty(label, reference, assets, hasOverride, "Clear texture");
            if (edit.action == TextureEditAction::None) { return; }
            pending = {targets, slot, edit.texture, edit.action == TextureEditAction::ChooseFile};
            if (edit.action == TextureEditAction::Reset) { pending.texture.reset(); }
        }

        void DrawModelTextures(const MeshSlot& textures, const MeshGroup& group,
                               const std::vector<SceneEntity>& targets, const std::string& slot,
                               const InspectorAssets& assets, SlotTextureEdit& pending)
        {
            DrawSlotSection("##ModelTexturesGroup", "Model textures",
                "Override a texture for this mesh slot. Reset restores the imported image.", [&](float indent) {
                if (!BeginProperties("Model textures", indent)) { return; }
                DrawModelTexture("Base color", {textures.baseColor, textures.embeddedBaseColor},
                                 group, targets, slot, assets, pending);
                ImGui::EndTable();
            });
        }

        void DrawOcclusionCapsules(MeshGroup& group)
        {
            auto& shapes = group.primary.occlusionCapsules;
            if (group.targets.size() != 1 || group.primary.isSky || !group.Shows("Occlusion capsules")) { return; }
            if (!group.filter.empty()) { ImGui::SetNextItemOpen(true); }
            const bool open = ImGui::TreeNodeEx("##OcclusionCapsules", ImGuiTreeNodeFlags_SpanAvailWidth,
                                                "Occlusion capsules (%zu)", shapes.size());
            ImGui::SetItemTooltip("Local shapes for indirect shadows. Each mesh instance supplies its own transform.");
            if (!open) { return; }
            if (!group.primary.castsShadow) { ImGui::TextDisabled("Enable Cast shadows to use these shapes."); }
            for (size_t i = 0; i < shapes.size(); ++i)
            {
                auto& shape = shapes[i];
                ImGui::PushID(static_cast<int>(i));
                ImGui::AlignTextToFramePadding();
                ImGui::Text("Capsule %zu", i + 1);
                ImGui::SameLine();
                const bool remove = ImGui::SmallButton("Remove");
                if (BeginProperties("Capsule properties"))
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
            ImGui::TreePop();
        }

        void DrawSlotProperties(MeshGroup& group, const MeshAssetInfo& info, size_t slotIndex,
                                const std::vector<size_t>& batches, bool expanded,
                                const std::vector<SceneEntity>& targets, ShaderAssignment& pending,
                                const InspectorAssets& assets, ShaderParameterEdit& pendingParameter, SlotTextureEdit& pendingTexture)
        {
            const auto& defaults = info.slots[slotIndex];
            const std::string& slot = defaults.name;
            const MeshSlotOverrides& primary = SlotOverride(group.primary, slot);
            const auto& effectiveShader = ResolveSurfaceShader(defaults, &primary);
            const std::string_view origin = SlotShaderOrigin(primary, effectiveShader);
            glm::vec4 tint = primary.tint;
            bool mixedShader = false, mixedVisible = false, mixedTint = false;
            bool mixedOrigin = false, hasShaderOverride = false;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *group.registry.GetMesh(entity);
                const MeshSlotOverrides& entry = SlotOverride(mesh, slot);
                const auto& shader = ResolveSurfaceShader(defaults, &entry);
                mixedShader |= shader != effectiveShader;
                mixedOrigin |= SlotShaderOrigin(entry, shader) != origin;
                hasShaderOverride |= !entry.shaderAsset.empty();
                mixedVisible |= entry.visible != primary.visible;
                mixedTint |= entry.tint != tint;
            }
            if (targets.size() < group.targets.size()) { ImGui::TextDisabled("Applies to %zu of %zu selected", targets.size(), group.targets.size()); }
            if (!BeginProperties("Slot properties")) { return; }
            if (expanded)
            {
                Property("Pass state");
                if (mixedShader) { ImGui::TextDisabled("Multiple shaders"); }
                else
                {
                    const auto* layout = assets.layouts && !effectiveShader.empty() ? assets.layouts(effectiveShader) : nullptr;
                    const auto state = ResolveSurfaceState(defaults.renderState, layout);
                    const char* mode = state.alphaMode == SurfaceBlendMode::Blend ? "Translucent" :
                        state.alphaMode == SurfaceBlendMode::Mask ? "Masked" : "Opaque";
                    ImGui::TextWrapped("%s / %s%s", mode, state.doubleSided ? "Two-sided" : "One-sided",
                        state.depthStencil || state.colorBlend || state.prepassDepthStencil ? " / Custom state" : "");
                    ImGui::SetItemTooltip("%s", layout && layout->blendMode ? "Pass selected by the shader" : "Pass inherited from the mesh slot");
                }
            }
            Property("Shader");
            ShaderAssignment request;
            if (DrawShaderReference(assets, effectiveShader, mixedOrigin ? "Multiple sources" : origin,
                                        mixedShader, hasShaderOverride, request))
            { QueueShader(group, targets, slot, request, pending); }
            if (!expanded) { ImGui::EndTable(); return; }
            Property("Visible");
            bool visible = SlotOverride(group.primary, slot).visible;
            if (mixedVisible) { ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, true); }
            if (ImGui::Checkbox("##Visible", &visible)) { SetSlotProperty(group, targets, slot, &MeshSlotOverrides::visible, visible); }
            if (mixedVisible) { ImGui::PopItemFlag(); }
            ImGui::EndTable();
            DrawMeshBatches(group, info, assets, batches, visible);
            DrawSlotSection("##SurfaceParametersGroup", "Surface parameters",
                "Edit tint and shader inputs for this slot.", [&](float indent) {
                if (!BeginProperties("Slot surface parameters", indent)) { return; }
                Property("Base color tint");
                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, mixedTint);
                if (ImGui::ColorEdit4("##Tint", &tint.x, ColorFieldLayout(4))) { SetSlotProperty(group, targets, slot, &MeshSlotOverrides::tint, tint); }
                ImGui::PopItemFlag();
                ImGui::SetItemTooltip("Multiplies the imported base color and model tint when the shader uses SampleSurface.");
                if (!mixedShader)
                {
                    DrawShaderParameters(assets, effectiveShader, slot, defaults.shaderParameters,
                                         group.registry, targets, group.primary, pendingParameter);
                }
                ImGui::EndTable();
            });
            DrawModelTextures(defaults, group, targets, slot, assets, pendingTexture);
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

    bool DrawMeshDetails(MeshGroup& group, const std::vector<PanelMeshOption>& models,
                         MeshAssignment& pendingModel, std::string& selectedBone, const InspectorAssets& assets)
    {
        if (!BeginProperties("Mesh properties")) { return false; }
        bool openInstances = false;
        if (group.Shows("Model")) { DrawModel(group, models, assets, pendingModel); }
        const MeshComponent& mesh = group.primary;
        const MeshAssetInfo* info = FindModelInfo(models, mesh);
        if (mesh.sectionIndex != MeshComponent::AllSections && group.Shows("Source section"))
        {
            Property("Source section");
            const std::string label = info && mesh.sectionIndex < info->sectionNames.size() ? info->sectionNames[mesh.sectionIndex] :
                std::to_string(mesh.sectionIndex);
            ImGui::TextUnformatted(label.c_str());
        }
        if (group.Shows("Cast shadows") && !mesh.isSky)
        {
            const bool billboard = group.targets.size() == 1 && mesh.particleEmitter && mesh.particleEmitter->faceCamera;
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
            (Matches("Instances", group.filter) || Matches("Particle emitter", group.filter));
        if (group.targets.size() == 1 && (searchingInstances || (group.Shows("Instances") &&
            (!mesh.instances.empty() || mesh.particleEmitter))))
        {
            Property("Instances", "Copies share the same mesh, shader bindings and skeletal pose.");
            const size_t count = mesh.InstanceCount();
            const std::string label = mesh.particleEmitter ? "Edit particle emitter" :
                "Edit " + std::to_string(count) + (count == 1 ? " instance" : " instances");
            openInstances = ImGui::SmallButton((label + "###EditInstances").c_str());
            if (count > 1 && std::all_of(mesh.instances.begin() + 1, mesh.instances.end(), [&](const MeshInstance& item)
                { return item.transform == mesh.instances.front().transform; }))
            { ImGui::TextWrapped("All %zu share the same transform.", count); }
        }
        ImGui::EndTable();
        DrawOcclusionCapsules(group);
        DrawMeshInputs(group, info, assets);
        if (info && (group.Shows("Bone pose") || group.Shows("Rotation"))) { DrawBonePose(group, *info, selectedBone); }
        return openInstances;
    }

    void DrawMeshSlots(MeshGroup& group, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets,
                           ShaderAssignment& pendingShader, ShaderParameterEdit& pendingParameter, SlotTextureEdit& pendingTexture)
    {
        const MeshComponent& mesh = group.primary;
        const MeshAssetInfo* info = FindModelInfo(models, mesh);
        if (!info || info->slots.empty()) { return; }
        const bool showAllSlots = group.Shows("Mesh slots") || group.Shows("Shader") || group.Shows("Visible") ||
            group.Shows("Slot tint") || group.Shows("Surface parameters") || group.Shows("Model textures") ||
            group.Shows("Base color tint") || group.Shows("Mesh Batches") || group.Shows("Pass state");
        if (!showAllSlots && std::none_of(info->slots.begin(), info->slots.end(),
            [&](const MeshSlot& slot) { return Matches(slot.name.c_str(), group.filter); })) { return; }
        ImGui::PushFont(GetEditorHeadingFont(), 0.f);
        ImGui::PushStyleColor(ImGuiCol_Header, ImGui::GetStyleColorVec4(ImGuiCol_TableHeaderBg));
        const bool findBatches = !group.filter.empty() && Matches("Mesh Batches", group.filter);
        if (findBatches) { ImGui::SetNextItemOpen(true); }
        const bool showSlots = ImGui::TreeNodeEx("Mesh slots", ImGuiTreeNodeFlags_CollapsingHeader |
                                                 ImGuiTreeNodeFlags_DefaultOpen, "Surface Shaders");
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::SetItemTooltip("Choose a shader for each slot. Reset to Default restores the model's shader for that slot.");
        if (!showSlots) { return; }
        std::vector<std::vector<size_t>> batchesBySlot(info->slots.size());
        if (assets.primitive)
        {
            const auto& batches = assets.primitive->meshBatches;
            for (size_t i = 0; i < batches.size(); ++i)
            {
                const auto section = batches[i].sectionIndex;
                if (section < info->sectionSlots.size() && info->sectionSlots[section] < batchesBySlot.size())
                { batchesBySlot[info->sectionSlots[section]].push_back(i); }
            }
        }
        const float slotIndent = ImGui::GetFontSize() * .6f;
        const float indent = ImGui::GetFontSize() * 1.4f;
        ImGui::Indent(slotIndent);
        for (std::size_t index = 0; index < info->slots.size(); ++index)
        {
            if (!mesh.UsesSlot(*info, index)) { continue; }
            const std::string& slot = info->slots[index].name;
            if (!showAllSlots && !Matches(slot.c_str(), group.filter)) { continue; }
            ImGui::PushID(slot.data(), slot.data() + slot.size());
            const auto& batches = batchesBySlot[index];
            if (findBatches) { ImGui::SetNextItemOpen(true); }
            const bool open = DrawSlotHeading(slot, batches, assets.primitive);
            const std::string dropped = AcceptShaderDrop();
            ImGui::SetItemTooltip("Show slot parameters or drop a shader on %s", slot.c_str());
            const std::vector<SceneEntity> targets = SlotTargets(group, *info, index);
            if (!dropped.empty())
            {
                ShaderAssignment request;
                request.asset = dropped;
                QueueShader(group, targets, slot, request, pendingShader);
            }
            const ImVec2 guide{ImGui::GetCursorScreenPos().x + indent * .4f, ImGui::GetCursorScreenPos().y};
            ImGui::Indent(indent);
            DrawSlotProperties(group, *info, index, batches, open, targets, pendingShader, assets, pendingParameter, pendingTexture);
            ImGui::Unindent(indent);
            if (open) { ImGui::GetWindowDrawList()->AddLine(guide, {guide.x, ImGui::GetCursorScreenPos().y}, ImGui::GetColorU32(ImGuiCol_CheckMark, .48f)); }
            ImGui::PopID();
        }
        ImGui::Unindent(slotIndent);
    }
}
