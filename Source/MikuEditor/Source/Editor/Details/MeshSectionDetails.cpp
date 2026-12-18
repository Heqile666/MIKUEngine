#include "MeshDetails.h"
#include "ShaderParameterDetails.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/AssetFileKind.h"
#include "Framework/UI/EditorTheme.h"
#include "Rendering/Renderer/Scene/PrimitiveSceneProxy.h"
#include <imgui_internal.h>
#include <algorithm>
#include <filesystem>
#include <optional>

namespace MIKU::Inspector
{
    using MeshGroup = InspectorGroup<MeshComponent>;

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
            return effectiveShader.empty() ? "Built into the engine" : "Assigned on the material";
        }

        struct SectionRow
        {
            size_t section;
            size_t slot;
            std::optional<size_t> batchIndex;
            size_t sharedSections;
        };

        std::string SectionLabel(size_t index)
        {
            return "Section #" + std::to_string(index);
        }

        bool IncludesSection(const MeshComponent& mesh, size_t section, const MeshSlot& slot)
        {
            return mesh.sectionIndex == MeshComponent::AllSections ? !slot.outlineOnly : mesh.sectionIndex == section;
        }

        bool MatchesSection(const SectionRow& row, const MeshAssetInfo& info, const MeshComponent& mesh,
                            const InspectorAssets& assets, const std::string& filter)
        {
            const auto& slot = info.slots[row.slot];
            if (Matches(slot.name.c_str(), filter) || Matches(SectionName(info, row.section).c_str(), filter)) { return true; }
            if (Matches(SectionLabel(row.section).c_str(), filter)) { return true; }
            if (!row.batchIndex && Matches(SlotOverride(mesh, slot.name).visible ? "Pending" : "Hidden", filter)) { return true; }
            const auto* overrides = mesh.FindSlotOverride(slot.name);
            const auto& material = assets.ResolveMaterial(slot, overrides);
            if (!material.asset.empty() && Matches(material.asset.c_str(), filter)) { return true; }
            const auto& shader = ResolveSurfaceShader(material, overrides);
            return Matches(shader.empty() ? "Built-in Lit" : std::filesystem::u8path(shader).filename().u8string().c_str(), filter);
        }

        std::vector<SectionRow> CollectSections(const MeshComponent& mesh, const MeshAssetInfo& info,
                                             const InspectorAssets& assets, const std::string& filter)
        {
            const auto* primitive = assets.primitive;
            // World::BuildMeshBatches publishes one batch per visible section. Hiding a section
            // compacts the proxy array, so track editor state by source section, never by draw index.
            std::vector<std::optional<size_t>> indices(info.sectionSlots.size());
            if (primitive)
            {
                for (size_t i = 0; i < primitive->meshBatches.size(); ++i)
                {
                    const auto section = primitive->meshBatches[i].sectionIndex;
                    if (section < indices.size()) { indices[section] = i; }
                }
            }

            const bool all = filter.empty() || Matches("Mesh Sections", filter) || Matches("Shader parameters", filter) ||
                Matches("Materials", filter) || Matches("Shaders", filter) || Matches("Preview", filter) || Matches("Visible", filter) ||
                Matches("Textures", filter) || Matches("Base color tint", filter) || Matches("Pass state", filter);
            std::vector<size_t> uses(info.slots.size());
            std::vector<SectionRow> rows;
            for (size_t section = 0; section < info.sectionSlots.size(); ++section)
            {
                const auto slot = info.sectionSlots[section];
                if (slot >= info.slots.size() || !IncludesSection(mesh, section, info.slots[slot])) { continue; }
                ++uses[slot];
                SectionRow row{section, slot, indices[section], 0};
                if (!SlotOverride(mesh, info.slots[slot].name).visible) { row.batchIndex.reset(); }
                if (all || MatchesSection(row, info, mesh, assets, filter)) { rows.push_back(row); }
            }
            for (auto& row : rows) { row.sharedSections = uses[row.slot]; }
            return rows;
        }

        bool DrawSectionHeading(const SectionRow& row, const MeshAssetInfo& info, bool visible, const PrimitiveSceneProxy* primitive)
        {
            const float font = ImGui::GetFontSize();
            const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
            const float padding = font * .2f;
            const float height = font * 3.5f;
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {padding, (height - font) * .5f});
            const bool open = ImGui::TreeNodeEx("##MeshSection", ImGuiTreeNodeFlags_NoTreePushOnOpen |
                ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding, "");
            const float offset = ImGui::GetTreeNodeToLabelSpacing();
            ImGui::PopStyleVar();
            if (!ImGui::IsItemVisible()) { return open; }

            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            const float x = min.x + offset;
            const float y = (min.y + max.y) * .5f;
            const float right = max.x - gap;
            if (right <= x) { return open; }
            ImDrawList* draw = ImGui::GetWindowDrawList();
            const auto& slot = info.slots[row.slot].name;
            const std::string label = SectionLabel(row.section);
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            const std::string title = label + "  ·  " + slot;
            const bool compact = ImGui::CalcTextSize(title.c_str()).x > right - x;
            const std::string& heading = compact ? label : title;
            ImGui::RenderTextEllipsis(draw, {x, y - font - padding}, {right, y}, right, heading.c_str(), nullptr, nullptr);
            ImGui::PopFont();

            std::string detail;
            if (!row.batchIndex) { detail = visible ? "Awaiting mesh sync" : "Hidden"; }
            else if (compact) { detail = slot; }
            else if (row.sharedSections > 1) { detail = "Shared ×" + std::to_string(row.sharedSections) + "  ·  " + SectionName(info, row.section); }
            else if (!primitive->visible) { detail = "Component hidden"; }
            else if (open) { detail = SectionName(info, row.section); }
            else { detail = std::to_string(primitive->meshBatches[*row.batchIndex].vertexCount / 3) + " triangles"; }
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::RenderTextEllipsis(draw, {x, y + padding}, {right, max.y}, right, detail.c_str(), nullptr, nullptr);
            ImGui::PopStyleColor();
            return open;
        }

        void DrawSectionPreview(const MeshGroup& group, const MeshAssetInfo& info, const InspectorAssets& assets,
                              const SectionRow& row, bool visible)
        {
            const auto* primitive = assets.primitive;
            auto section = SectionName(info, row.section);
            if (section.empty()) { section = info.slots[row.slot].name; }
            if (!row.batchIndex)
            {
                Property("Preview");
                ImGui::TextWrapped("%s  ·  %s", section.c_str(), visible ? "Awaiting mesh sync" : "Hidden");
                return;
            }
            const size_t index = *row.batchIndex;
            const MeshBatch& batch = primitive->meshBatches[index];
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            const float side = std::clamp(ImGui::GetContentRegionAvail().x, 3.f, ImGui::GetFontSize() * 5.f);
            const bool view = ImGui::InvisibleButton("##ViewSection", {side, side}, ImGuiButtonFlags_EnableNav);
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
                    ImGui::Text("View Section #%zu in Asset Viewer", row.section);
                    ImGui::EndTooltip();
                }
            }
            ImGui::TableSetColumnIndex(1);
            ImGui::TextUnformatted("Preview");
            if (assets.selection.openBatch)
            {
                if (ImGui::GetContentRegionAvail().x > ImGui::GetFontSize() * 4.f) { ImGui::SameLine(); }
                if (ImGui::SmallButton("View") || view)
                { assets.selection.openBatch(std::filesystem::u8path(group.primary.asset), *primitive, index, section); }
            }
            ImGui::TextWrapped("%u triangles  ·  %zu instance%s", batch.vertexCount / 3,
                               primitive->DrawInstanceCapacity(), primitive->DrawInstanceCapacity() == 1 ? "" : "s");
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextWrapped("First vertex %u  ·  %u vertices", batch.firstVertex, batch.vertexCount);
            ImGui::PopStyleColor();
        }

        void QueueAssignment(MeshGroup& group, const std::vector<SceneEntity>& targets, const std::string& slot,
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

        std::vector<SceneEntity> SectionTargets(const MeshGroup& group, size_t section, const MeshSlot& slot)
        {
            std::vector<SceneEntity> targets;
            for (const SceneEntity entity : group.targets)
            {
                const auto* mesh = group.registry.GetMesh(entity);
                if (mesh && mesh->asset == group.primary.asset && IncludesSection(*mesh, section, slot))
                { targets.push_back(entity); }
            }
            return targets;
        }

        void DrawSection(MeshGroup& group, const MeshAssetInfo& info, const SectionRow& row, float indent,
                       ShaderAssignment& pending, const InspectorAssets& assets,
                       ShaderParameterEdit& pendingParameter)
        {
            const auto& defaults = info.slots[row.slot];
            const auto targets = SectionTargets(group, row.section, defaults);
            const std::string& slot = defaults.name;
            const MeshSlotOverrides& primary = SlotOverride(group.primary, slot);
            const auto& material = assets.ResolveMaterial(defaults, &primary);
            const auto& effectiveShader = ResolveSurfaceShader(material, &primary);
            const std::string_view origin = SlotShaderOrigin(primary, effectiveShader);
            glm::vec4 tint = primary.tint;
            bool mixedMaterial = false, mixedMaterialOrigin = false, hasMaterialOverride = false;
            bool mixedShader = false, mixedVisible = false, mixedTint = false;
            bool mixedOrigin = false, hasShaderOverride = false;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *group.registry.GetMesh(entity);
                const MeshSlotOverrides& entry = SlotOverride(mesh, slot);
                const auto& otherMaterial = assets.ResolveMaterial(defaults, &entry);
                mixedMaterial |= otherMaterial.asset != material.asset;
                mixedMaterialOrigin |= entry.materialAsset.empty() != primary.materialAsset.empty();
                hasMaterialOverride |= entry.HasMaterialOverrides();
                const auto& shader = ResolveSurfaceShader(otherMaterial, &entry);
                mixedShader |= shader != effectiveShader;
                mixedOrigin |= SlotShaderOrigin(entry, shader) != origin;
                hasShaderOverride |= !entry.shaderAsset.empty();
                mixedVisible |= entry.visible != primary.visible;
                mixedTint |= entry.tint != tint;
            }
            if (targets.size() < group.targets.size())
            { ImGui::TextDisabled("Applies to %zu of %zu selected", targets.size(), group.targets.size()); }
            if (!BeginProperties("Section properties", indent)) { return; }
            ImGui::TableNextRow();
            // The tall disclosure button sets a text baseline for the row. Lay out the picker before it.
            ImGui::TableSetColumnIndex(1);
            ShaderAssignment assignment;
            assignment.material = true;
            const auto materialOrigin = mixedMaterialOrigin ? "Multiple sources" :
                primary.materialAsset.empty() ? "Assigned on the mesh asset" : "Overridden on this slot";
            if (DrawAssetReference(assets, material.asset, materialOrigin, mixedMaterial, hasMaterialOverride, assignment))
            { QueueAssignment(group, targets, slot, assignment, pending); }

            ImGui::TableSetColumnIndex(0);
            const bool search = !group.filter.empty();
            const bool findParameters = search && !Matches("Shaders", group.filter) && (Matches("Shader parameters", group.filter) ||
                Matches("Base color tint", group.filter));
            const bool findTextures = search && Matches("Textures", group.filter);
            const bool findShader = search && (Matches("Shaders", group.filter) || Matches(effectiveShader.empty() ? "Built-in Lit" : effectiveShader.c_str(), group.filter));
            if (findShader || findParameters || findTextures || (search && (Matches("Preview", group.filter) ||
                Matches("Pass state", group.filter) || Matches("Visible", group.filter))))
            {
                ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredSection"));
                ImGui::SetNextItemOpen(true, ImGuiCond_Once);
            }
            const bool expanded = DrawSectionHeading(row, info, primary.visible, assets.primitive);
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_ChildBg, expanded ? 1.f : .55f));
            ShaderAssignment request;
            const auto* payload = ImGui::GetDragDropPayload();
            request.material = payload && payload->IsDataType(MaterialAssetPayloadType);
            request.asset = request.material ? AcceptAssetDrop(MaterialAssetPayloadType) : AcceptShaderDrop();
            if (!request.asset.empty()) { QueueAssignment(group, targets, slot, request, pending); }
            if (ImGui::BeginItemTooltip())
            {
                ImGui::Text("%s  ·  %s", slot.c_str(), SectionName(info, row.section).c_str());
                ImGui::TextUnformatted("Expand for preview and settings, or drop a material or shader here.");
                if (row.sharedSections > 1) { ImGui::Text("Shared settings affect %zu sections.", row.sharedSections); }
                ImGui::EndTooltip();
            }
            if (!expanded) { ImGui::EndTable(); return; }

            const float childIndent = ImGui::GetStyle().IndentSpacing;
            ImGui::Indent(childIndent);
            DrawSectionPreview(group, info, assets, row, primary.visible);
            if (row.sharedSections > 1)
            {
                Property("Shared slot");
                ImGui::TextWrapped("Visibility and material edits apply to all %zu sections using %s.",
                                   row.sharedSections, slot.c_str());
            }
            Property("Shader", "Replacing the shader clears parameter and texture overrides. The slot tint is retained.");
            ShaderAssignment shaderAssignment;
            if (DrawAssetReference(assets, effectiveShader, mixedOrigin ? "Multiple sources" : origin,
                                   mixedShader, hasShaderOverride, shaderAssignment, group.targets.size() == 1))
            { QueueAssignment(group, targets, slot, shaderAssignment, pending); }
            Property("Visible");
            bool visible = primary.visible;
            if (mixedVisible) { ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, true); }
            if (ImGui::Checkbox("##Visible", &visible)) { SetSlotProperty(group, targets, slot, &MeshSlotOverrides::visible, visible); }
            if (mixedVisible) { ImGui::PopItemFlag(); }
            const auto* layout = !mixedShader && assets.layouts ? assets.layouts(effectiveShader) : nullptr;
            Property("Pass state");
            if (mixedShader || mixedMaterial) { ImGui::TextDisabled("Multiple values"); }
            else
            {
                const auto state = ResolveSurfaceState(material.renderState, layout);
                const char* mode = state.alphaMode == SurfaceBlendMode::Blend ? "Translucent" :
                    state.alphaMode == SurfaceBlendMode::Mask ? "Masked" : "Opaque";
                ImGui::TextWrapped("%s / %s%s", mode, state.doubleSided ? "Two-sided" : "One-sided",
                    state.depthStencil || state.colorBlend || state.prepassDepthStencil ? " / Custom state" : "");
                ImGui::SetItemTooltip("%s", layout && layout->blendMode ? "Pass selected by the shader" : "Pass inherited from the material");
            }
            ImGui::Unindent(childIndent);
            ImGui::EndTable();
            const ImVec2 guide{ImGui::GetCursorScreenPos().x + childIndent * .4f, ImGui::GetCursorScreenPos().y};
            ImGui::Indent(childIndent);
            const auto drawInputs = [&](ShaderParameterSection section) {
                if (layout) { DrawShaderParameters(section, *layout, assets, effectiveShader, defaults, group, targets, pendingParameter); }
            };
            if (findParameters) { ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredParameters")); }
            DrawPropertyGroup("##ShaderParametersGroup", "Shader parameters",
                "Edit tint and shader inputs for this slot.", [&](float indent) {
                if (!BeginProperties("Shader parameters", indent)) { return; }
                Property("Base color tint");
                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, mixedTint);
                if (ImGui::ColorEdit4("##Tint", &tint.x, ColorFieldLayout(4))) { SetSlotProperty(group, targets, slot, &MeshSlotOverrides::tint, tint); }
                ImGui::PopItemFlag();
                ImGui::SetItemTooltip("Multiplies the material color factor and mesh tint when the shader uses draw.baseColorFactor.");
                drawInputs(ShaderParameterSection::Values);
                ImGui::EndTable();
            });
            if (layout && std::any_of(layout->parameters.begin(), layout->parameters.end(), [](const ShaderParameter& field) {
                return field.usedByEntry && IsShaderTextureParameter(field.defaultValue.type);
            }))
            {
                if (findTextures) { ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredTextures")); }
                DrawPropertyGroup("##TexturesGroup", "Textures", "Edit the texture inputs used by this shader.", [&](float indent) {
                    if (!BeginProperties("Textures", indent)) { return; }
                    drawInputs(ShaderParameterSection::Textures);
                    ImGui::EndTable();
                });
            }
            ImGui::Unindent(childIndent);
            ImGui::GetWindowDrawList()->AddLine(guide, {guide.x, ImGui::GetCursorScreenPos().y - ImGui::GetStyle().ItemSpacing.y},
                                                ImGui::GetColorU32(ImGuiCol_CheckMark, .48f));
        }

    }

    bool MatchesMeshSections(const MeshComponent& mesh, const std::vector<PanelMeshOption>& models,
                            const InspectorAssets& assets, const std::string& filter)
    {
        const MeshAssetInfo* info = FindModelInfo(models, mesh);
        return info && !CollectSections(mesh, *info, assets, filter).empty();
    }

    void DrawMeshSections(MeshGroup& group, const std::vector<PanelMeshOption>& models,
                         const InspectorAssets& assets, ShaderAssignment& pendingShader,
                         ShaderParameterEdit& pendingParameter)
    {
        const MeshAssetInfo* info = FindModelInfo(models, group.primary);
        if (!info) { return; }
        const auto rows = CollectSections(group.primary, *info, assets, group.matchesSection ? "" : group.filter);
        if (rows.empty()) { return; }
        constexpr MeshGroupHeading heading{"Section headings", "Mesh Sections", "Mesh Sections",
            "Section numbers follow the mesh, including hidden sections.", true, "Material"};
        if (!BeginMeshGroup(heading, rows.size(), !group.filter.empty())) { return; }
        if (group.targets.size() > 1)
        {
            const auto* name = group.registry.TryGet<NameComponent>(group.targets.back());
            ImGui::TextDisabled("Sections for %s", name ? name->name.c_str() : "primary selection");
        }
        // Indent individual sections under the group without moving the material column.
        const float indent = ImGui::GetStyle().IndentSpacing;
        ImGui::Indent(indent);
        ImGui::PushID(group.primary.asset.c_str());
        for (const SectionRow& row : rows)
        {
            ImGui::PushID(static_cast<int>(row.section));
            DrawSection(group, *info, row, 2.f * indent, pendingShader, assets, pendingParameter);
            ImGui::PopID();
        }
        ImGui::PopID();
        ImGui::Unindent(indent);
        EndMeshGroup();
    }
}
