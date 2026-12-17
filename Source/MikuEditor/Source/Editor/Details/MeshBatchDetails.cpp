#include "MeshDetails.h"
#include "ShaderParameterDetails.h"
#include "TextureProperty.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/AssetFileKind.h"
#include "Framework/UI/EditorTheme.h"
#include "Rendering/Renderer/Scene/PrimitiveSceneProxy.h"
#include <imgui_internal.h>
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
            return effectiveShader.empty() ? "Built into the engine" : "Assigned on the mesh asset";
        }

        struct BatchRow
        {
            size_t section;
            size_t slot;
            std::optional<size_t> index;
            size_t sharedSections;
        };

        std::string BatchLabel(size_t index)
        {
            return "Batch #" + std::to_string(index);
        }

        bool IncludesSection(const MeshComponent& mesh, size_t section, const MeshSlot& slot)
        {
            return mesh.sectionIndex == MeshComponent::AllSections ? !slot.outlineOnly : mesh.sectionIndex == section;
        }

        std::string SectionName(const MeshAssetInfo& info, size_t section)
        {
            return section < info.sectionNames.size() ? info.sectionNames[section] : "Section " + std::to_string(section + 1);
        }

        bool MatchesBatch(const BatchRow& row, const MeshAssetInfo& info, const MeshComponent& mesh,
                          const std::string& filter)
        {
            const auto& slot = info.slots[row.slot];
            if (Matches(slot.name.c_str(), filter) || Matches(SectionName(info, row.section).c_str(), filter)) { return true; }
            if (row.index && Matches(BatchLabel(*row.index).c_str(), filter)) { return true; }
            if (!row.index && Matches(SlotOverride(mesh, slot.name).visible ? "Pending" : "Hidden", filter)) { return true; }
            const auto& shader = ResolveSurfaceShader(slot, mesh.FindSlotOverride(slot.name));
            return Matches(shader.empty() ? "Lit" : GetShaderDisplayName(std::filesystem::u8path(shader)).c_str(), filter);
        }

        std::vector<BatchRow> CollectBatches(const MeshComponent& mesh, const MeshAssetInfo& info,
                                             const PrimitiveSceneProxy* primitive, const std::string& filter)
        {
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

            const bool all = filter.empty() || Matches("Mesh Batches", filter) || Matches("Shader parameters", filter) ||
                Matches("Shaders", filter) || Matches("Preview", filter) || Matches("Visible", filter) ||
                Matches("Textures", filter) || Matches("Base color tint", filter) || Matches("Pass state", filter);
            std::vector<size_t> uses(info.slots.size());
            std::vector<BatchRow> rows;
            for (size_t section = 0; section < info.sectionSlots.size(); ++section)
            {
                const auto slot = info.sectionSlots[section];
                if (slot >= info.slots.size() || !IncludesSection(mesh, section, info.slots[slot])) { continue; }
                ++uses[slot];
                BatchRow row{section, slot, indices[section], 0};
                if (!SlotOverride(mesh, info.slots[slot].name).visible) { row.index.reset(); }
                if (all || MatchesBatch(row, info, mesh, filter)) { rows.push_back(row); }
            }
            for (auto& row : rows) { row.sharedSections = uses[row.slot]; }
            return rows;
        }

        bool DrawBatchHeading(const BatchRow& row, const MeshAssetInfo& info, bool visible, const PrimitiveSceneProxy* primitive)
        {
            const float font = ImGui::GetFontSize();
            const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
            const float padding = font * .2f;
            const float height = font * 3.5f;
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {padding, (height - font) * .5f});
            const bool open = ImGui::TreeNodeEx("##MeshBatch", ImGuiTreeNodeFlags_NoTreePushOnOpen |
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
            const std::string label = row.index ? BatchLabel(*row.index) : visible ? "Pending" : "Hidden";
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            const std::string title = label + "  ·  " + slot;
            const bool compact = ImGui::CalcTextSize(title.c_str()).x > right - x;
            const std::string& heading = compact ? label : title;
            ImGui::RenderTextEllipsis(draw, {x, y - font - padding}, {right, y}, right, heading.c_str(), nullptr, nullptr);
            ImGui::PopFont();

            std::string detail;
            if (row.sharedSections > 1) { detail = "Shared ×" + std::to_string(row.sharedSections) + "  ·  " + SectionName(info, row.section); }
            else if (compact) { detail = slot; }
            else if (!row.index) { detail = visible ? "Awaiting mesh sync" : "Enable Visible to restore"; }
            else if (!primitive->visible) { detail = "Component hidden"; }
            else if (open) { detail = SectionName(info, row.section); }
            else { detail = std::to_string(primitive->meshBatches[*row.index].vertexCount / 3) + " triangles"; }
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::RenderTextEllipsis(draw, {x, y + padding}, {right, max.y}, right, detail.c_str(), nullptr, nullptr);
            ImGui::PopStyleColor();
            return open;
        }

        template<class Draw>
        void DrawBatchSection(const char* id, const char* label, const char* hint, Draw draw)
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

        void DrawBatchPreview(const MeshGroup& group, const MeshAssetInfo& info, const InspectorAssets& assets,
                              const BatchRow& row, bool visible)
        {
            const auto* primitive = assets.primitive;
            const auto section = SectionName(info, row.section);
            if (!row.index)
            {
                Property("Preview");
                ImGui::TextWrapped("%s  ·  %s", section.c_str(), visible ? "No synchronized batch" : "Hidden");
                return;
            }
            const size_t index = *row.index;
            const MeshBatch& batch = primitive->meshBatches[index];
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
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

        std::vector<SceneEntity> BatchTargets(const MeshGroup& group, size_t section, const MeshSlot& slot)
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
            DrawBatchSection("##TexturesGroup", "Textures",
                "Override a texture for this mesh slot. Reset restores the imported image.", [&](float indent) {
                if (!BeginProperties("Textures", indent)) { return; }
                DrawModelTexture("Base color", {textures.baseColor, textures.embeddedBaseColor},
                                 group, targets, slot, assets, pending);
                ImGui::EndTable();
            });
        }

        void DrawBatch(MeshGroup& group, const MeshAssetInfo& info, const BatchRow& row, float indent,
                       ShaderAssignment& pending, const InspectorAssets& assets,
                       ShaderParameterEdit& pendingParameter, SlotTextureEdit& pendingTexture)
        {
            const auto& defaults = info.slots[row.slot];
            const auto targets = BatchTargets(group, row.section, defaults);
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
            if (targets.size() < group.targets.size())
            { ImGui::TextDisabled("Applies to %zu of %zu selected", targets.size(), group.targets.size()); }
            if (!BeginProperties("Batch properties", indent)) { return; }
            ImGui::TableNextRow();
            // The tall disclosure button sets a text baseline for the row. Lay out the picker before it.
            ImGui::TableSetColumnIndex(1);
            ShaderAssignment assignment;
            if (DrawShaderReference(assets, effectiveShader, mixedOrigin ? "Multiple sources" : origin,
                                    mixedShader, hasShaderOverride, assignment))
            { QueueShader(group, targets, slot, assignment, pending); }

            ImGui::TableSetColumnIndex(0);
            const bool search = !group.filter.empty();
            const bool findParameters = search && !Matches("Shaders", group.filter) && (Matches("Shader parameters", group.filter) ||
                Matches("Base color tint", group.filter));
            const bool findTextures = search && Matches("Textures", group.filter);
            if (findParameters || findTextures || (search && (Matches("Preview", group.filter) ||
                Matches("Pass state", group.filter) || Matches("Visible", group.filter))))
            {
                ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredBatch"));
                ImGui::SetNextItemOpen(true, ImGuiCond_Once);
            }
            const bool expanded = DrawBatchHeading(row, info, primary.visible, assets.primitive);
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_ChildBg, expanded ? 1.f : .55f));
            ShaderAssignment request;
            request.asset = AcceptShaderDrop();
            if (!request.asset.empty()) { QueueShader(group, targets, slot, request, pending); }
            if (ImGui::BeginItemTooltip())
            {
                ImGui::Text("%s  ·  %s", slot.c_str(), SectionName(info, row.section).c_str());
                ImGui::TextUnformatted("Expand for preview and settings, or drop a shader here.");
                if (row.sharedSections > 1) { ImGui::Text("Shared settings affect %zu sections.", row.sharedSections); }
                ImGui::EndTooltip();
            }
            if (!expanded) { ImGui::EndTable(); return; }

            const float childIndent = ImGui::GetStyle().IndentSpacing;
            ImGui::Indent(childIndent);
            DrawBatchPreview(group, info, assets, row, primary.visible);
            if (row.sharedSections > 1)
            {
                Property("Shared slot");
                ImGui::TextWrapped("Visibility, shader, parameters and textures apply to all %zu sections using %s.",
                                   row.sharedSections, slot.c_str());
            }
            Property("Visible");
            bool visible = primary.visible;
            if (mixedVisible) { ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, true); }
            if (ImGui::Checkbox("##Visible", &visible)) { SetSlotProperty(group, targets, slot, &MeshSlotOverrides::visible, visible); }
            if (mixedVisible) { ImGui::PopItemFlag(); }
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
            ImGui::Unindent(childIndent);
            ImGui::EndTable();
            const ImVec2 guide{ImGui::GetCursorScreenPos().x + childIndent * .4f, ImGui::GetCursorScreenPos().y};
            ImGui::Indent(childIndent);
            if (findParameters) { ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredParameters")); }
            DrawBatchSection("##ShaderParametersGroup", "Shader parameters",
                "Edit tint and shader inputs for this slot.", [&](float indent) {
                if (!BeginProperties("Shader parameters", indent)) { return; }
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
            if (findTextures) { ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredTextures")); }
            DrawModelTextures(defaults, group, targets, slot, assets, pendingTexture);
            ImGui::Unindent(childIndent);
            ImGui::GetWindowDrawList()->AddLine(guide, {guide.x, ImGui::GetCursorScreenPos().y - ImGui::GetStyle().ItemSpacing.y},
                                                ImGui::GetColorU32(ImGuiCol_CheckMark, .48f));
        }

    }

    bool MatchesMeshBatches(const MeshComponent& mesh, const std::vector<PanelMeshOption>& models,
                            const PrimitiveSceneProxy* primitive, const std::string& filter)
    {
        const MeshAssetInfo* info = FindModelInfo(models, mesh);
        return info && !CollectBatches(mesh, *info, primitive, filter).empty();
    }

    void DrawMeshBatches(MeshGroup& group, const std::vector<PanelMeshOption>& models,
                         const InspectorAssets& assets, ShaderAssignment& pendingShader,
                         ShaderParameterEdit& pendingParameter, SlotTextureEdit& pendingTexture)
    {
        const MeshAssetInfo* info = FindModelInfo(models, group.primary);
        if (!info) { return; }
        const auto rows = CollectBatches(group.primary, *info, assets.primitive, group.matchesSection ? "" : group.filter);
        if (rows.empty()) { return; }
        const auto active = std::count_if(rows.begin(), rows.end(), [](const BatchRow& row) { return row.index.has_value(); });
        const float indent = ImGui::GetStyle().IndentSpacing;
        ImGui::Indent(indent);
        bool open = false;
        if (BeginProperties("Batch headings", indent))
        {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_TableHeaderBg, .65f));
            ImGui::PushFont(GetEditorHeadingFont(), 0.f);
            const auto title = "Mesh Batches (" + std::to_string(active) + ")";
            const float end = ImGui::GetCursorScreenPos().x + ImGui::GetTreeNodeToLabelSpacing() +
                ImGui::CalcTextSize(title.c_str()).x + ImGui::GetStyle().ItemInnerSpacing.x;
            if (!group.filter.empty()) { ImGui::SetNextItemStorageID(ImGui::GetID("##FilteredBatches")); }
            open = ImGui::TreeNodeEx("Mesh Batches", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_NoTreePushOnOpen |
                ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_LabelSpanAllColumns | ImGuiTreeNodeFlags_FramePadding,
                "%s", title.c_str());
            ImGui::PopFont();
            ImGui::SetItemTooltip("Count and indices reflect synchronized batches. Hidden sections remain editable.");
            ImGui::TableSetColumnIndex(1);
            const float labelX = std::max(ImGui::GetCursorScreenPos().x, end + ImGui::GetStyle().ItemSpacing.x);
            if (open && labelX + ImGui::CalcTextSize("Shader").x <= ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x)
            {
                ImGui::SetCursorScreenPos({labelX, ImGui::GetCursorScreenPos().y});
                ImGui::AlignTextToFramePadding();
                ImGui::TextDisabled("Shader");
            }
            ImGui::EndTable();
        }
        if (open)
        {
            if (group.targets.size() > 1)
            {
                const auto* name = group.registry.TryGet<NameComponent>(group.targets.back());
                ImGui::TextDisabled("Batches for %s", name ? name->name.c_str() : "primary selection");
            }
            ImGui::PushID(group.primary.asset.c_str());
            for (const BatchRow& row : rows)
            {
                ImGui::PushID(static_cast<int>(row.section));
                DrawBatch(group, *info, row, indent, pendingShader, assets, pendingParameter, pendingTexture);
                ImGui::PopID();
            }
            ImGui::PopID();
        }
        ImGui::Unindent(indent);
    }
}
