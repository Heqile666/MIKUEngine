#include "ShaderParameterDetails.h"
#include "Engine/AssetManagement/MeshSlot.h"
#include "TextureProperty.h"
#include "InspectorProperties.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Framework/UI/AssetFileKind.h"
#include "Framework/UI/EditorTheme.h"
#include "Rendering/Shader/Shader.h"
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>
#include <filesystem>

namespace MIKU::Inspector
{
    namespace
    {
        const ShaderParameterValues* SlotValues(const MeshComponent& mesh, const std::string& slot)
        {
            const auto* overrides = mesh.FindSlotOverride(slot);
            return overrides ? &overrides->shaderParameters : nullptr;
        }

        std::string_view TextureOrigin(const ShaderParameterValue& value, const ShaderParameter& parameter,
                                      const ShaderParameterValues& imported)
        {
            if (&value == &parameter.defaultValue) { return "Shader default"; }
            const ShaderParameterValues::const_iterator modelValue = imported.find(parameter.name);
            if (modelValue != imported.end() && &modelValue->second == &value) { return "Material default"; }
            return "Slot override";
        }

        bool DrawNumbers(const ShaderParameter& parameter, ShaderParameterValue& value)
        {
            const int count = static_cast<int>(ShaderParameterComponents(value.type));
            float* numbers = value.numbers.data();
            if (parameter.color && count == 3) { return ImGui::ColorEdit3("##Value", numbers, ColorFieldLayout(count) | ImGuiColorEditFlags_HDR | ImGuiColorEditFlags_Float); }
            if (parameter.color && count == 4) { return ImGui::ColorEdit4("##Value", numbers, ColorFieldLayout(count) | ImGuiColorEditFlags_HDR | ImGuiColorEditFlags_Float); }
            if (parameter.range)
            {
                if (count == 1)
                {
                    return ImGui::SliderFloat("##Value", numbers, (*parameter.range)[0], (*parameter.range)[1],
                                              "%.3f", ImGuiSliderFlags_AlwaysClamp);
                }
                return ImGui::SliderScalarN("##Value", ImGuiDataType_Float, numbers, count,
                    &(*parameter.range)[0], &(*parameter.range)[1], "%.3f", ImGuiSliderFlags_AlwaysClamp);
            }
            if (count == 1) { return ImGui::DragFloat("##Value", numbers, .01f, 0.f, 0.f, "%.3f"); }
            return ImGui::DragScalarN("##Value", ImGuiDataType_Float, numbers, count, .01f, nullptr, nullptr, "%.3f");
        }

        void ShowReferenceTooltip(const std::string& reference, std::string_view source, const char* action)
        {
            if (!ImGui::BeginItemTooltip()) { return; }
            ImGui::TextUnformatted(reference.c_str());
            ImGui::TextUnformatted(source.data(), source.data() + source.size());
            if (action) { ImGui::TextDisabled("%s", action); }
            ImGui::EndTooltip();
        }

        bool DrawAssetChoices(const std::vector<std::filesystem::path>& files, AssetPickerState& picker,
                              AssetFileKind kind, const std::string& current, std::string& choice)
        {
            const bool buffer = kind == AssetFileKind::Buffer;
            const bool material = IsMaterialKind(kind);
            if (ImGui::IsWindowAppearing())
            {
                picker.filter.clear();
                ImGui::SetKeyboardFocusHere();
            }
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputTextWithHint("##FindAsset", buffer ? "Search project buffers" :
                material ? "Search project materials" : "Search project shaders", &picker.filter);
            const float rows = static_cast<float>(std::clamp<std::size_t>(files.size(), 1, 5));
            const float rowHeight = ImGui::GetTextLineHeight() + ImGui::GetTextLineHeightWithSpacing();
            bool assigned = false;
            if (ImGui::BeginChild("##ProjectAssets", {0.f, rows * (rowHeight + ImGui::GetStyle().ItemSpacing.y)}))
            {
                bool found = false;
                for (const std::filesystem::path& file : files)
                {
                    const std::string key = file.generic_u8string();
                    if (!Matches(key.c_str(), picker.filter)) { continue; }
                    found = true;
                    const ImVec2 start = ImGui::GetCursorScreenPos();
                    ImGui::PushID(key.c_str());
                    if (ImGui::Selectable(buffer ? "##BufferChoice" : material ? "##MaterialChoice" : "##ShaderChoice", key == current, 0, {0.f, rowHeight}))
                    {
                        choice = key;
                        assigned = true;
                        ImGui::CloseCurrentPopup();
                    }
                    if (ImGui::IsItemVisible())
                    {
                        const std::string name = file.filename().u8string();
                        const ImVec2 end = ImGui::GetItemRectMax();
                        ImDrawList* draw = ImGui::GetWindowDrawList();
                        ImGui::RenderTextEllipsis(draw, start, end, end.x, name.c_str(), nullptr, nullptr);
                        ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                        ImGui::RenderTextEllipsis(draw, {start.x, start.y + ImGui::GetTextLineHeightWithSpacing()},
                                                  end, end.x, key.c_str(), nullptr, nullptr);
                        ImGui::PopStyleColor();
                        ImGui::SetItemTooltip("%s", key.c_str());
                    }
                    ImGui::PopID();
                }
                if (!found) { ImGui::TextDisabled("%s", buffer ? "No matching buffers" : material ? "No matching materials" : "No matching shaders"); }
            }
            ImGui::EndChild();
            ImGui::Separator();
            return assigned;
        }

        bool DrawReferenceChoices(const InspectorAssets& assets, const std::string& current, ShaderAssignment& request)
        {
            const bool post = request.domain == ShaderTarget::PostProcess;
            const auto& list = post ? assets.selection.listPostProcessMaterials :
                request.material ? assets.selection.listMaterials : assets.selection.listShaders;
            const auto kind = post ? AssetFileKind::PostProcessMaterial :
                request.material ? AssetFileKind::Material : AssetFileKind::Shader;
            return list && DrawAssetChoices(list(), assets.picker, kind, current, request.asset);
        }

        bool DrawBufferProperty(const InspectorAssets& assets, ShaderParameterValue& value, bool mixed,
                                bool hasOverride, bool& chooseFile, bool& reset)
        {
            const bool builtin = value.resourceKey == DefaultShaderResource(value.type);
            const std::string display = mixed ? "Multiple values" : builtin ? "Zero buffer" :
                std::filesystem::u8path(value.resourceKey).filename().u8string();
            bool changed = false;
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (ImGui::BeginCombo("##Buffer", display.c_str()))
            {
                if (assets.selection.listBuffers)
                {
                    changed = DrawAssetChoices(assets.selection.listBuffers(), assets.picker, AssetFileKind::Buffer,
                                               mixed ? std::string{} : value.resourceKey, value.resourceKey);
                }
                chooseFile = ImGui::Selectable("Choose buffer...");
                if (ImGui::Selectable("Zero buffer")) { value.resourceKey = DefaultShaderResource(value.type); changed = true; }
                if (hasOverride) { reset = ImGui::Selectable("Reset to Default"); }
                ImGui::EndCombo();
            }
            const auto dropped = AcceptAssetDrop(BufferAssetPayloadType);
            if (!dropped.empty()) { value.resourceKey = dropped; changed = true; }
            if (!mixed && !builtin) { ImGui::SetItemTooltip("%s", value.resourceKey.c_str()); }
            return changed;
        }
    }

    bool DrawNumericParameter(const ShaderParameter& parameter, ShaderParameterValue& value,
                              bool hasOverride, bool& reset, bool mixed)
    {
        const float resetWidth = ImGui::CalcTextSize("Reset").x +
            2.f * ImGui::GetStyle().FramePadding.x + ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetNextItemWidth((std::max)(1.f, ImGui::GetContentRegionAvail().x - resetWidth));
        ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, mixed);
        const bool changed = DrawNumbers(parameter, value);
        ImGui::PopItemFlag();
        ImGui::SameLine();
        ImGui::BeginDisabled(!hasOverride);
        reset = ImGui::SmallButton("Reset");
        ImGui::SetItemTooltip("Restore the inherited value");
        ImGui::EndDisabled();
        return changed;
    }

    bool DrawAssetReference(const InspectorAssets& assets, const std::string& key,
                             std::string_view origin, bool mixed, bool hasOverride, ShaderAssignment& request,
                            bool offerSaveMaterial)
    {
        const bool material = request.material;
        const bool post = request.domain == ShaderTarget::PostProcess;
        const std::filesystem::path file = mixed ? std::filesystem::path{} : std::filesystem::u8path(key);
        const char* emptyLabel = post ? "Choose material..." : material ? "Embedded material" : "Built-in Lit";
        const std::string name = mixed ? "Multiple values" : file.empty() ? emptyLabel : file.filename().u8string();
        const auto& selected = post ? assets.selection.postProcessMaterial :
            material ? assets.selection.material : assets.selection.shader;
        const std::string& reference = file.empty() ? name : key;
        const AssetAppearance look = GetAssetAppearance(post ? AssetFileKind::PostProcessMaterial :
            material ? AssetFileKind::Material : AssetFileKind::Shader);
        const auto acceptDrop = [&]() {
            const auto* payload = ImGui::GetDragDropPayload();
            if (!payload) { return false; }
            const bool droppedMaterial = post || (material && payload->IsDataType(MaterialAssetPayloadType));
            const auto dropped = AcceptAssetDrop(post ? PostProcessMaterialPayloadType :
                droppedMaterial ? MaterialAssetPayloadType : ShaderAssetPayloadType);
            if (dropped.empty()) { return false; }
            request.material = droppedMaterial;
            request.asset = dropped;
            return true;
        };
        const float font = ImGui::GetFontSize(), width = ImGui::GetContentRegionAvail().x;
        const float side = std::max(1.f, std::min(width, font * 3.5f));
        if (ImGui::ButtonEx(material ? "##MaterialPreview" : "##ShaderPreview", {side, side},
                            ImGuiButtonFlags_PressedOnClickRelease | ImGuiButtonFlags_PressedOnDoubleClick) && !file.empty())
        {
            if (assets.selection.open && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            { assets.selection.open(file); }
            else if (assets.reveal) { assets.reveal(file); }
        }
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        if (ImGui::IsItemVisible())
        {
            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            draw.AddRectFilled(min, max, ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg),
                               ImGui::GetStyle().FrameRounding);
            EditorIcons::Draw(draw, look.icon, {(min.x + max.x) * .5f, (min.y + max.y) * .5f}, side * .49f, look.color);
            draw.AddLine({min.x, max.y - 1.f}, {max.x, max.y - 1.f}, look.color, std::max(1.f, font * .12f));
            if (!file.empty() && assets.reveal && ImGui::IsItemHovered()) { ImGui::SetMouseCursor(ImGuiMouseCursor_Hand); }
            if (post)
            {
                ShowReferenceTooltip(reference, origin, file.empty() ? "Drop a post process material here" :
                    "Click to locate, double-click to open, or drop a post process material to replace");
            }
            else if (material)
            {
                ShowReferenceTooltip(reference, origin, file.empty() ? "Drop a material or shader here" :
                    "Click to locate the material, or drop a material or shader here");
            }
            else
            {
                ShowReferenceTooltip(reference, origin, file.empty() ? "Drop a shader from the Content Browser" :
                    "Click to locate the shader, double-click to open it, or drop a replacement");
            }
        }
        bool changed = acceptDrop();

        const float padding = font * .15f;
        const ImGuiStyle& style = ImGui::GetStyle();
        const float buttonWidth = font + 2.f * padding;
        const float minFieldWidth = ImGui::CalcTextSize(material ? "Material" : "Shader").x + ImGui::GetFrameHeight() + 2.f * style.FramePadding.x;
        if (width >= side + style.ItemSpacing.x + minFieldWidth) { ImGui::SameLine(); }
        ImGui::BeginGroup();
        ImGui::SetNextItemWidth(-FLT_MIN);
        const ImVec2 viewport = ImGui::GetWindowViewport()->WorkSize;
        ImGui::SetNextWindowSizeConstraints({std::min(font * 23.f, viewport.x), 0.f}, {viewport.x, viewport.y * .85f});
        if (ImGui::BeginCombo(material ? "##Material" : "##Shader", name.c_str()))
        {
            changed |= DrawReferenceChoices(assets, mixed ? std::string{} : key, request);
            if (!material && ImGui::Selectable("Choose shader...")) { request.chooseFile = true; changed = true; }
            if (hasOverride && ImGui::Selectable(material ? "Reset material and edits" : "Reset to Default")) { changed = true; }
            ImGui::EndCombo();
        }
        changed |= acceptDrop();
        ShowReferenceTooltip(reference, origin, nullptr);
        const float rowRight = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {padding, style.FramePadding.y});
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, style.ItemInnerSpacing);
        ImGui::BeginDisabled(selected.empty());
        if (EditorIcons::ToolButton(material ? "##UseSelectedMaterial" : "##UseSelectedShader", EditorIcons::Icon::Back, nullptr,
                                    material ? "Use selected material from Content Browser" : "Use selected shader from Content Browser"))
        { request.asset = selected.generic_u8string(); changed = true; }
        ImGui::EndDisabled();
        if (ImGui::GetItemRectMax().x + style.ItemInnerSpacing.x + buttonWidth <= rowRight + 1.f) { ImGui::SameLine(); }
        ImGui::BeginDisabled(file.empty() || !assets.reveal);
        if (EditorIcons::ToolButton(material ? "##BrowseMaterial" : "##BrowseShader", EditorIcons::Icon::Search, nullptr,
                                    material ? "Locate this material in Content Browser" : "Locate this shader in Content Browser"))
        { assets.reveal(file); }
        ImGui::EndDisabled();
        if (offerSaveMaterial)
        {
            if (ImGui::GetItemRectMax().x + style.ItemInnerSpacing.x + buttonWidth <= rowRight) { ImGui::SameLine(); }
            if (EditorIcons::ToolButton("##SaveMaterialAs", EditorIcons::Icon::Save, nullptr,
                    "Save material as...\nSave current settings to a new .mat file and assign it to this slot. Existing files are preserved."))
            {
                request.material = true;
                request.saveMaterialAs = true;
                changed = true;
            }
        }
        if (hasOverride)
        {
            if (ImGui::GetItemRectMax().x + style.ItemInnerSpacing.x + buttonWidth <= rowRight) { ImGui::SameLine(); }
            ImGui::SetCursorScreenPos({std::max(ImGui::GetCursorScreenPos().x, rowRight - buttonWidth), ImGui::GetCursorScreenPos().y});
            if (EditorIcons::ToolButton(material ? "##ResetMaterial" : "##ResetShader", EditorIcons::Icon::Undo, nullptr,
                    material ? "Restore the mesh material and clear local edits" : "Reset to Default")) { changed = true; }
        }
        ImGui::PopStyleVar(2);
        ImGui::EndGroup();
        return changed;
    }

    static void DrawParameter(const InspectorAssets& assets, const ShaderParameter& parameter,
                              const ShaderParameterValue& effective, bool hasOverride, bool mixed, std::string_view origin,
                              ShaderTarget domain, const std::vector<SceneEntity>& targets, const std::string& slot,
                              const std::string& shader, ShaderParameterEdit& pending, const std::string& model = {})
    {
        Property(parameter.GetDisplayName().c_str());
        ImGui::PushID(parameter.name.c_str());
        ShaderParameterValue value = effective;
        bool changed = false, chooseResource = false, reset = false;
        if (value.type == ShaderParameterType::ByteAddressBuffer)
        {
            changed = DrawBufferProperty(assets, value, mixed, hasOverride, chooseResource, reset);
        }
        else if (IsShaderTextureParameter(value.type))
        {
            const bool builtIn = value.resourceKey == DefaultShaderResource(value.type);
            const auto fallback = &effective == &parameter.defaultValue ? parameter.fallback : TextureFallback::White;
            const std::filesystem::path file = mixed || builtIn || value.embeddedImage ? std::filesystem::path{} :
                std::filesystem::u8path(value.resourceKey);
            const auto target = !mixed && value.embeddedImage ? std::filesystem::u8path(model) : file;
            const std::string display = mixed ? "Multiple values" : value.embeddedImage ? "Embedded image" :
                builtIn ? TextureFallbackLabel(fallback) : file.filename().u8string();
            const TextureReference reference{{file, value.embeddedImage}, target, display, origin, mixed, fallback};
            const auto edit = DrawTextureProperty(reference, assets, hasOverride);
            changed = edit.action == TextureEditAction::Assign || edit.action == TextureEditAction::Clear;
            if (changed) { value.resourceKey = edit.action == TextureEditAction::Clear ? DefaultShaderResource(value.type) : edit.texture; }
            chooseResource = edit.action == TextureEditAction::ChooseFile;
            if (changed || chooseResource) { value.embeddedImage.reset(); }
            reset = edit.action == TextureEditAction::Reset;
        }
        else
        {
            changed = DrawNumericParameter(parameter, value, hasOverride, reset, mixed);
        }
        if (changed || reset || chooseResource)
        {
            pending = {targets, slot, shader, parameter.name, reset ? std::nullopt : std::optional<ShaderParameterValue>(value), chooseResource, domain};
        }
        ImGui::PopID();
    }

    static bool DrawParameterGroup(const char* label)
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_TableHeaderBg, .65f));
        ImGui::PushFont(GetEditorHeadingFont(), 0.f);
        const bool open = ImGui::TreeNodeEx(label, ImGuiTreeNodeFlags_SpanAllColumns |
            ImGuiTreeNodeFlags_LabelSpanAllColumns | ImGuiTreeNodeFlags_NoTreePushOnOpen |
            ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_FramePadding);
        ImGui::PopFont();
        return open;
    }

    static bool InSection(const ShaderParameter& field, ShaderParameterSection section)
    {
        return field.usedByEntry && IsShaderTextureParameter(field.defaultValue.type) == (section == ShaderParameterSection::Textures);
    }

    void DrawPostProcessMaterialEditor(const InspectorAssets& assets, PostProcessMaterialDraft& draft,
                                       ShaderAssignment& assignment, ShaderParameterEdit& pending)
    {
        const auto area = ImGui::GetWindowViewport()->WorkSize;
        const float font = ImGui::GetFontSize();
        ImGui::SetNextWindowSize({std::min(font * 40.f, area.x * .9f), std::min(font * 30.f, area.y * .9f)},
                                 ImGuiCond_Appearing);
        if (!ImGui::BeginPopupModal("Edit Post Process Material")) { return; }
        const auto& material = draft.value;
        ImGui::TextWrapped("%s", material.asset.c_str());
        ImGui::TextWrapped("Save a new material and assign it to the selected volumes. The original asset will be unchanged.");
        const auto* layout = assets.layouts && !material.asset.empty() ? assets.layouts(material.shader) : nullptr;
        ImGui::BeginDisabled(!layout);
        if (ImGui::Button("Save As..."))
        {
            assignment.domain = ShaderTarget::PostProcess;
            assignment.material = true;
            assignment.saveMaterialAs = true;
            assignment.slotName = std::filesystem::u8path(material.asset).stem().u8string();
            assignment.targets = draft.targets;
            assignment.postProcessIndex = draft.index;
        }
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("Cancel") || material.asset.empty())
        {
            draft = {};
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }
        if (!draft.error.empty()) { ImGui::TextWrapped("%s", draft.error.c_str()); }
        ImGui::Separator();
        if (ImGui::BeginChild("Material settings") && layout && BeginProperties("Draft parameters"))
        {
            Property("Stage");
            DrawPostProcessStagePicker(draft.value.stage, layout->RequiresReplacingTonemapper());
            for (const auto section : {ShaderParameterSection::Values, ShaderParameterSection::Textures})
            {
                bool first = true;
                for (const auto& field : layout->parameters)
                {
                    if (!InSection(field, section)) { continue; }
                    if (first && !DrawParameterGroup(section == ShaderParameterSection::Textures ? "Textures" : "Parameters")) { break; }
                    first = false;
                    const auto& value = ResolveShaderParameterValue(field, material.parameters);
                    const bool overridden = material.parameters.count(field.name) != 0;
                    DrawParameter(assets, field, value, overridden, false, overridden ? "Material" : "Shader default",
                                  ShaderTarget::PostProcess, draft.targets, {}, material.shader, pending);
                }
            }
            ImGui::EndTable();
        }
        ImGui::EndChild();
        ImGui::EndPopup();
    }

    void DrawEnvironmentParameters(const InspectorAssets& assets, ShaderTarget domain, const std::string& shader,
                        const ShaderParameterValues& values, const EntityRegistry& registry, const std::vector<SceneEntity>& targets,
                        ShaderParameterEdit& pending)
    {
        ImGui::PushID(static_cast<int>(domain));
        const bool lighting = domain == ShaderTarget::SceneLighting;
        std::vector<const ShaderParameterValues*> sources;
        for (const auto entity : targets)
        {
            const auto* environment = registry.TryGet<WorldEnvironmentComponent>(entity);
            if (!environment) { continue; }
            const auto& settings = environment->settings;
            sources.push_back(lighting ? &settings.lightingParameters : &settings.shadowParameters);
        }
        const auto* layout = !shader.empty() && assets.layouts ? assets.layouts(shader) : nullptr;
        if (layout)
        {
            for (auto section : {ShaderParameterSection::Values, ShaderParameterSection::Textures})
            {
                bool first = true;
                for (const auto& field : layout->parameters)
                {
                    if (!InSection(field, section)) { continue; }
                    if (first)
                    {
                        const bool textures = section == ShaderParameterSection::Textures;
                        if (!DrawParameterGroup(lighting ? (textures ? "Lighting textures" : "Scene lighting") :
                            (textures ? "Shadow textures" : "Shadow mask"))) { break; }
                        first = false;
                    }
                    const auto& value = ResolveShaderParameterValue(field, values);
                    bool mixed = false, overridden = values.count(field.name) != 0;
                    for (const auto* other : sources)
                    {
                        overridden |= other->count(field.name) != 0;
                        mixed |= value != ResolveShaderParameterValue(field, *other);
                    }
                    DrawParameter(assets, field, value, overridden, mixed, overridden ? "Override" : "Shader default",
                                  domain, targets, {}, shader, pending);
                }
            }
        }
        ImGui::PopID();
    }

    void DrawShaderParameters(ShaderParameterSection section, const ShaderParameterLayout& layout,
                              const InspectorAssets& assets, const std::string& shader, const MeshSlot& slot,
                              const InspectorGroup<MeshComponent>& group, const std::vector<SceneEntity>& targets,
                              ShaderParameterEdit& pending)
    {
        const auto& primary = group.primary;
        const auto& imported = assets.ResolveMaterial(slot, primary.FindSlotOverride(slot.name)).ParametersFor(shader);
        bool expanded = true;
        float labelIndent = 0.f;
        const std::string* pendingGroup = nullptr;
        for (const ShaderParameter& parameter : layout.parameters)
        {
            // A group may start on a texture or an unused field. Carry its title to the first
            // visible value, but never nest texture bindings under a numeric group.
            if (section == ShaderParameterSection::Values && !parameter.group.empty()) { pendingGroup = &parameter.group; }
            if (!InSection(parameter, section)) { continue; }
            if (pendingGroup)
            {
                ImGui::PushID(parameter.name.c_str());
                expanded = DrawParameterGroup(pendingGroup->c_str());
                ImGui::PopID();
                // Give the indent back to the label first when the Details dock gets narrow.
                labelIndent = std::clamp(ImGui::GetContentRegionAvail().x - 7.f * ImGui::GetFontSize(),
                                         0.f, ImGui::GetTreeNodeToLabelSpacing());
                pendingGroup = nullptr;
            }
            if (!expanded) { continue; }
            const ShaderParameterValue& effective = ResolveShaderParameterValue(parameter, imported, SlotValues(primary, slot.name));
            const bool isTexture = IsShaderTextureParameter(effective.type);
            const std::string_view origin = isTexture ? TextureOrigin(effective, parameter, imported) : std::string_view{};
            bool mixed = false;
            bool mixedOrigin = false;
            bool hasOverride = false;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *group.registry.GetMesh(entity);
                const ShaderParameterValues* slotValues = SlotValues(mesh, slot.name);
                const auto& defaults = assets.ResolveMaterial(slot, mesh.FindSlotOverride(slot.name)).ParametersFor(shader);
                if (slotValues)
                {
                    const auto entry = slotValues->find(parameter.name);
                    hasOverride |= entry != slotValues->end() && parameter.Accepts(entry->second);
                }
                const ShaderParameterValue& resolved = ResolveShaderParameterValue(parameter, defaults, slotValues);
                mixed |= effective != resolved || (parameter.fallback != TextureFallback::White &&
                    (&effective == &parameter.defaultValue) != (&resolved == &parameter.defaultValue));
                mixedOrigin |= isTexture && origin != TextureOrigin(resolved, parameter, defaults);
            }

            if (labelIndent > 0.f) { ImGui::Indent(labelIndent); }
            DrawParameter(assets, parameter, effective, hasOverride, mixed, mixedOrigin ? "Mixed sources" : origin,
                          ShaderTarget::Surface, targets, slot.name, shader, pending, primary.asset);
            if (labelIndent > 0.f) { ImGui::Unindent(labelIndent); }
        }
    }
}
