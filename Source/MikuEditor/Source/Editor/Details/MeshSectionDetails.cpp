#include "MeshDetails.h"
#include "Editor/SectionPhysicsTarget.h"
#include "ShaderParameterDetails.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "Engine/World/World.h"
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

        enum class SectionList { Materials, Animation };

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
                            const InspectorAssets& assets, const std::string& filter, SectionList list)
        {
            const auto& slot = info.slots[row.slot];
            if (Matches(slot.name.c_str(), filter) || Matches(SectionName(info, row.section).c_str(), filter)) { return true; }
            if (Matches(SectionLabel(row.section).c_str(), filter)) { return true; }
            if (list == SectionList::Animation) { return false; }
            if (!row.batchIndex && Matches(SlotOverride(mesh, slot.name).visible ? "Pending" : "Hidden", filter)) { return true; }
            const auto* overrides = mesh.FindSlotOverride(slot.name);
            const auto& material = assets.ResolveMaterial(slot, overrides);
            if (!material.asset.empty() && Matches(material.asset.c_str(), filter)) { return true; }
            const auto& shader = ResolveSurfaceShader(material, overrides);
            return Matches(shader.empty() ? "Built-in Lit" : std::filesystem::u8path(shader).filename().u8string().c_str(), filter);
        }

        std::vector<SectionRow> CollectSections(const MeshComponent& mesh, const MeshAssetInfo& info,
                                               const InspectorAssets& assets, const std::string& filter,
                                               SectionList list = SectionList::Materials)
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

            const bool all = filter.empty() || Matches("Preview", filter) || (list == SectionList::Animation ?
                Matches("Animation Mesh Sections", filter) || Matches("Motion source", filter) || Matches(SectionPhysicsSearchTerms, filter) :
                Matches("Mesh Sections", filter) || Matches("Shader parameters", filter) || Matches("Materials", filter) ||
                Matches("Shaders", filter) || Matches("Visible", filter) || Matches("Textures", filter) ||
                Matches("Base color tint", filter) || Matches("Pass state", filter));
            std::vector<size_t> uses(info.slots.size());
            std::vector<SectionRow> rows;
            for (size_t section = 0; section < info.sectionSlots.size(); ++section)
            {
                const auto slot = info.sectionSlots[section];
                if (slot >= info.slots.size()) { continue; }
                const bool included = list == SectionList::Animation ?
                    mesh.sectionIndex == MeshComponent::AllSections || mesh.sectionIndex == section :
                    IncludesSection(mesh, section, info.slots[slot]);
                if (!included) { continue; }
                ++uses[slot];
                SectionRow row{section, slot, indices[section], 0};
                if (!SlotOverride(mesh, info.slots[slot].name).visible) { row.batchIndex.reset(); }
                if (all || MatchesSection(row, info, mesh, assets, filter, list)) { rows.push_back(row); }
            }
            for (auto& row : rows) { row.sharedSections = uses[row.slot]; }
            return rows;
        }

        struct SectionHeading
        {
            bool open, clicked, doubleClicked;
        };

        SectionHeading DrawSectionHeading(const SectionRow& row, const MeshAssetInfo& info, bool visible,
                                          const PrimitiveSceneProxy* primitive, bool selected, bool autoOpen,
                                          SectionList list = SectionList::Materials)
        {
            const float font = ImGui::GetFontSize();
            const float gap = ImGui::GetStyle().ItemInnerSpacing.x;
            const float padding = font * .2f;
            const float height = list == SectionList::Animation ? ImGui::GetFrameHeight() : font * 3.5f;
            const ImGuiID storageId = ImGui::GetID(autoOpen ? "##FilteredSection" : "##MeshSection");
            if (autoOpen)
            {
                ImGui::SetNextItemStorageID(storageId);
                ImGui::SetNextItemOpen(true, ImGuiCond_Once);
            }
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {padding, (height - font) * .5f});
            bool open = ImGui::TreeNodeEx("##MeshSection", ImGuiTreeNodeFlags_NoTreePushOnOpen |
                ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding |
                (selected ? ImGuiTreeNodeFlags_Selected : ImGuiTreeNodeFlags_None), "");
            const float offset = ImGui::GetTreeNodeToLabelSpacing();
            ImGui::PopStyleVar();
            const bool clicked = ImGui::IsItemClicked() && ImGui::IsItemActive();
            const bool doubleClicked = clicked && selected && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
            if (doubleClicked)
            {
                // The first click handles disclosure. The second opens View, without another toggle on release.
                if (ImGui::IsItemToggledOpen()) // Arrow presses toggle on mouse down.
                {
                    open = !open;
                    ImGui::TreeNodeSetOpen(storageId, open);
                }
                ImGui::ClearActiveID();
            }
            const SectionHeading headingState{open, clicked, doubleClicked};
            if (!ImGui::IsItemVisible()) { return headingState; }

            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            const float x = min.x + offset;
            const float y = (min.y + max.y) * .5f;
            const float right = max.x - gap;
            if (right <= x) { return headingState; }
            ImDrawList* draw = ImGui::GetWindowDrawList();
            const auto& slot = info.slots[row.slot].name;
            const std::string label = SectionLabel(row.section);
            if (list == SectionList::Animation)
            {
                // Keep the source picker and disclosure on one line, even in a narrow Details panel.
                const auto name = slot.empty() ? SectionName(info, row.section) : slot;
                const auto title = label + "  ·  " + name;
                const auto text = ImGui::CalcTextSize(title.c_str()).x <= right - x ?
                    title : "#" + std::to_string(row.section) + "  " + name;
                ImGui::RenderTextEllipsis(draw, {x, y - font * .5f}, {right, max.y}, right, text.c_str(), nullptr, nullptr);
                return headingState;
            }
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
            return headingState;
        }

        void OpenSectionView(const MeshComponent& mesh, const MeshAssetInfo& info, const InspectorAssets& assets,
                             const SectionRow& row)
        {
            if (!row.batchIndex || !assets.selection.openBatch) { return; }
            auto section = SectionName(info, row.section);
            const auto& slot = info.slots[row.slot].name;
            // Some importers give every surface the same character name.
            if (section.empty()) { section = slot; }
            else if (!slot.empty() && slot != section)
            {
                for (size_t i = 0; i < info.sectionNames.size(); ++i)
                {
                    if (i != row.section && SectionName(info, i) == section)
                    { section = slot + "  /  " + section; break; }
                }
            }
            assets.selection.openBatch(std::filesystem::u8path(mesh.asset), *assets.primitive, *row.batchIndex, section);
        }

        void HandleSectionClick(const SectionHeading& heading, const MeshComponent& mesh, const MeshAssetInfo& info,
                                const InspectorAssets& assets, const SectionRow& row)
        {
            if (heading.clicked && assets.selectMeshSection) { assets.selectMeshSection(static_cast<uint32>(row.section)); }
            if (heading.doubleClicked) { OpenSectionView(mesh, info, assets, row); }
        }

        void DrawSectionPreview(const MeshComponent& mesh, const MeshAssetInfo& info, const InspectorAssets& assets,
                                const SectionRow& row, bool visible)
        {
            const auto* primitive = assets.primitive;
            if (!row.batchIndex)
            {
                auto section = SectionName(info, row.section);
                if (section.empty()) { section = info.slots[row.slot].name; }
                Property("Preview");
                const bool excluded = mesh.sectionIndex == MeshComponent::AllSections && info.slots[row.slot].outlineOnly;
                ImGui::TextWrapped("%s  ·  %s", section.c_str(), excluded ? "Outline only" : visible ? "Awaiting mesh sync" : "Hidden");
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
                if (ImGui::SmallButton("View") || view) { OpenSectionView(mesh, info, assets, row); }
            }
            ImGui::TextWrapped("%u triangles  ·  %zu instance%s", batch.vertexCount / 3,
                               primitive->DrawInstanceCapacity(), primitive->DrawInstanceCapacity() == 1 ? "" : "s");
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::TextWrapped("First vertex %u  ·  %u vertices", batch.firstVertex, batch.vertexCount);
            ImGui::PopStyleColor();
        }

        void DrawAnimationSection(InspectorGroup<SkeletalMeshComponent>& group, const MeshAssetInfo& info,
                                  const InspectorAssets& assets, const SectionRow& row, const SectionMotionHistory& history)
        {
            auto& mesh = group.primary;
            const auto section = static_cast<uint32>(row.section);
            const auto& slot = info.slots[row.slot].name;
            const bool visible = SlotOverride(mesh, slot).visible;
            const bool autoOpen = !group.filter.empty() &&
                (Matches(SectionPhysicsSearchTerms, group.filter) || Matches("Preview", group.filter));
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            const auto heading = DrawSectionHeading(row, info, visible, assets.primitive,
                assets.selectedMeshSection == section, autoOpen, SectionList::Animation);
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_ChildBg, heading.open ? 1.f : .55f));
            if (ImGui::BeginItemTooltip())
            {
                ImGui::Text("%s  ·  %s", slot.c_str(), SectionName(info, section).c_str());
                ImGui::TextUnformatted("Click to highlight and toggle settings.");
                if (row.batchIndex) { ImGui::TextUnformatted("Double-click to open the mesh in Asset Viewer."); }
                ImGui::EndTooltip();
            }
            HandleSectionClick(heading, mesh, info, assets, row);

            ImGui::TableSetColumnIndex(1);
            const auto& style = ImGui::GetStyle();
            const float viewWidth = ImGui::CalcTextSize("View").x + 2.f * style.FramePadding.x + style.ItemSpacing.x;
            const bool shortcut = !heading.open && row.batchIndex && assets.selection.openBatch &&
                ImGui::GetContentRegionAvail().x > viewWidth + ImGui::GetFontSize() * 8.f;
            ImGui::SetNextItemWidth(shortcut ? -viewWidth : -1.f);
            const bool animation = mesh.animationOnlySections.count(section) != 0;
            if (ImGui::BeginCombo("##SectionMotionSource", animation ? "Animation" : "Physics"))
            {
                for (bool animationOnly : {false, true})
                {
                    const bool current = animationOnly == animation;
                    if (ImGui::Selectable(animationOnly ? "Animation" : "Physics", current) && !current)
                    {
                        SetSectionAnimationOnly(group, info, assets, section, animationOnly);
                        group.edited = true;
                    }
                    if (current) { ImGui::SetItemDefaultFocus(); }
                }
                ImGui::EndCombo();
            }
            ImGui::SetItemTooltip("Animation uses the original clip pose. Physics applies the active secondary motion preset.");
            if (shortcut)
            {
                ImGui::SameLine();
                if (ImGui::Button("View")) { OpenSectionView(mesh, info, assets, row); }
            }
            if (!heading.open) { return; }
            ImGui::Indent();
            DrawSectionPreview(mesh, info, assets, row, visible);
            if (assets.world && row.batchIndex && assets.selection.openBatch && assets.selection.openClothPaint)
            {
                const auto* profile = assets.world->GetSectionPhysicsProfile(group.targets.back(), section);
                const auto* panel = FindClothSection(profile, info, section);
                const auto& models = assets.world->GetAssetManager().GetMeshes();
                const auto model = models.find(mesh.asset);
                if (model != models.end() && model->second.skin)
                {
                    const auto surface = PaintSurfaces(&model->second, section, panel).surface;
                    const bool hair = profile && surface < profile->groups.size() &&
                                      (profile->groups[surface] & SectionPhysicsProfile::Hair);
                    Property("Physics paint", hair ?
                        "Use Hair > Motion weight to blend simulation per vertex, even along a single bone.\n"
                        "0 uses the base pose before physics. Replace removes hair keys from that pose.\n"
                        "1 uses the full simulation. Mask 0 or Attachment 1 retains the original animation." :
                        "Paint a mask, anchors and material properties directly on this section.");
                    if (ImGui::SmallButton("Paint weights"))
                    {
                        OpenSectionView(mesh, info, assets, row);
                        assets.selection.openClothPaint();
                    }
                    if (hair) { ImGui::SetItemTooltip("Choose Hair > Motion weight to paint the simulation blend per vertex."); }
                    const auto& settings = mesh.PhysicsSettings(section);
                    const auto it = settings.physicsPaint.find(surface);
                    const bool cloth = settings.clothPaint.count(surface) != 0;
                    const char* label = cloth ? "Cloth" : "Automatic";
                    if (it != settings.physicsPaint.end())
                    {
                        const auto kind = it->second.kind;
                        if (kind == PhysicsKind::Hair) { label = it->second.motionWeight.empty() ? "Hair" : "Hair / Motion weight"; }
                        else { label = kind == PhysicsKind::SoftBody ? "Soft body" : "Chain"; }
                    }
                    const char* prefix = cloth && it != settings.physicsPaint.end() ? "Cloth + " : "";
                    const float width = ImGui::CalcTextSize(prefix).x + ImGui::CalcTextSize(label).x;
                    if (ImGui::GetItemRectSize().x + style.ItemSpacing.x + width <= ImGui::GetContentRegionAvail().x)
                    { ImGui::SameLine(); }
                    ImGui::TextDisabled("%s%s", prefix, label);
                }
            }
            DrawSectionPhysics(group, info, assets, section, history);
            ImGui::Unindent();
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
            const bool autoOpen = findShader || findParameters || findTextures || (search && (Matches("Preview", group.filter) ||
                Matches("Pass state", group.filter) || Matches("Visible", group.filter)));
            const auto heading = DrawSectionHeading(row, info, primary.visible, assets.primitive,
                                                    assets.selectedMeshSection == row.section, autoOpen);
            ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_ChildBg, heading.open ? 1.f : .55f));
            ShaderAssignment request;
            const auto* payload = ImGui::GetDragDropPayload();
            request.material = payload && payload->IsDataType(MaterialAssetPayloadType);
            request.asset = request.material ? AcceptAssetDrop(MaterialAssetPayloadType) : AcceptShaderDrop();
            if (!request.asset.empty()) { QueueAssignment(group, targets, slot, request, pending); }
            if (ImGui::BeginItemTooltip())
            {
                ImGui::Text("%s  ·  %s", slot.c_str(), SectionName(info, row.section).c_str());
                ImGui::TextUnformatted("Click to highlight and toggle settings. Double-click to open View.");
                ImGui::TextUnformatted("Drop a material or shader here to assign it.");
                if (row.sharedSections > 1) { ImGui::Text("Shared settings affect %zu sections.", row.sharedSections); }
                ImGui::EndTooltip();
            }
            HandleSectionClick(heading, group.primary, info, assets, row);
            if (!heading.open) { ImGui::EndTable(); return; }

            const float childIndent = ImGui::GetStyle().IndentSpacing;
            ImGui::Indent(childIndent);
            DrawSectionPreview(group.primary, info, assets, row, primary.visible);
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
        if (!info) { return false; }
        if (!CollectSections(mesh, *info, assets, filter).empty()) { return true; }
        // A skeletal model can also expose outline-only sections in the animation list.
        return !info->boneNames.empty() && !CollectSections(mesh, *info, assets, filter, SectionList::Animation).empty();
    }

    void DrawAnimationMeshSections(InspectorGroup<SkeletalMeshComponent>& group, const MeshAssetInfo& info,
                                   const InspectorAssets& assets, const SectionMotionHistory& history)
    {
        const auto rows = CollectSections(group.primary, info, assets, group.matchesSection ? "" : group.filter,
                                          SectionList::Animation);
        constexpr MeshGroupHeading heading{"Animation Section headings", "Animation Mesh Sections",
            "Animation Mesh Sections", "Choose which sections use the animation pose and which receive secondary motion.",
            false, "Motion source"};
        if (rows.empty() || !BeginMeshGroup(heading, rows.size(), !group.filter.empty())) { return; }
        ImGui::PushID(heading.id);
        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
        ImGui::TextWrapped("Expand a section to preview its mesh. Edits apply to that section and its linked outline.");
        ImGui::PopStyleColor();
        if (BeginProperties("Animation section modes", ImGui::GetStyle().IndentSpacing))
        {
            for (const auto& row : rows)
            {
                ImGui::PushID(static_cast<int>(row.section));
                DrawAnimationSection(group, info, assets, row, history);
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
        ImGui::PopID();
        EndMeshGroup();
    }

    void DrawMeshSections(MeshGroup& group, const MeshAssetInfo& info,
                         const InspectorAssets& assets, ShaderAssignment& pendingShader,
                         ShaderParameterEdit& pendingParameter)
    {
        const auto rows = CollectSections(group.primary, info, assets, group.matchesSection ? "" : group.filter);
        if (rows.empty()) { return; }
        // Keep pose and animation controls within reach on characters with many materials.
        const MeshGroupHeading heading{"Section headings", "Mesh Sections", "Mesh Sections",
            "Section numbers follow the mesh, including hidden sections.", info.boneNames.empty(), "Material"};
        if (!BeginMeshGroup(heading, rows.size(), !group.filter.empty())) { return; }
        if (group.targets.size() > 1)
        {
            const auto* name = group.registry.TryGet<NameComponent>(group.targets.back());
            ImGui::TextDisabled("Sections for %s", name ? name->name.c_str() : "primary selection");
        }
        ImGui::PushID(group.primary.asset.c_str());
        for (const SectionRow& row : rows)
        {
            ImGui::PushID(static_cast<int>(row.section));
            DrawSection(group, info, row, ImGui::GetStyle().IndentSpacing, pendingShader, assets, pendingParameter);
            ImGui::PopID();
        }
        ImGui::PopID();
        EndMeshGroup();
    }
}
