#include "ShaderParameterDetails.h"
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
            if (modelValue != imported.end() && &modelValue->second == &value) { return "Model default"; }
            return "Slot override";
        }

        const char* FallbackLabel(TextureFallback fallback)
        {
            switch (fallback)
            {
            case TextureFallback::BaseColor: return "Slot base color";
            case TextureFallback::Normal: return "Flat normal";
            case TextureFallback::Gray: return "Gray";
            case TextureFallback::Black: return "Black";
            default: return "White";
            }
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

        void ShowShaderReferenceTooltip(const std::string& reference, std::string_view source, const char* action)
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
            if (ImGui::IsWindowAppearing())
            {
                picker.filter.clear();
                ImGui::SetKeyboardFocusHere();
            }
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputTextWithHint("##FindAsset", buffer ? "Search project buffers" : "Search project shaders", &picker.filter);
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
                    if (ImGui::Selectable(buffer ? "##BufferChoice" : "##ShaderChoice", key == current, 0, {0.f, rowHeight}))
                    {
                        choice = key;
                        assigned = true;
                        ImGui::CloseCurrentPopup();
                    }
                    if (ImGui::IsItemVisible())
                    {
                        const std::string name = buffer ? file.filename().u8string() : GetShaderDisplayName(file);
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
                if (!found) { ImGui::TextDisabled("%s", buffer ? "No matching buffers" : "No matching shaders"); }
            }
            ImGui::EndChild();
            ImGui::Separator();
            return assigned;
        }

        bool DrawShaderChoices(const InspectorAssets& assets, const std::string& current, ShaderAssignment& request)
        {
            const bool surface = request.domain == ShaderTarget::Surface;
            if (surface ? !assets.selection.listShaders : !assets.selection.listPassShaders) { return false; }
            const auto& files = surface ? assets.selection.listShaders() : assets.selection.listPassShaders(request.domain);
            return DrawAssetChoices(files, assets.picker, AssetFileKind::Shader, current, request.asset);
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

    bool DrawShaderReference(const InspectorAssets& assets, const std::string& effectiveShader,
                             std::string_view origin, bool mixed, bool hasOverride, ShaderAssignment& request)
    {
        const std::filesystem::path file = mixed ? std::filesystem::path{} : std::filesystem::u8path(effectiveShader);
        const bool surface = request.domain == ShaderTarget::Surface;
        const char* emptyLabel = surface ? "Lit" : request.domain == ShaderTarget::PostProcess ? "Built-in" : "None";
        const std::string name = mixed ? "Multiple values" : file.empty() ? emptyLabel : GetShaderDisplayName(file);
        const auto selected = surface ? assets.selection.shader : assets.selection.selectedPassShader
            ? assets.selection.selectedPassShader(request.domain) : std::filesystem::path{};
        const std::string& reference = file.empty() ? name : effectiveShader;
        const AssetAppearance look = GetAssetAppearance(ShaderFileKind(request.domain));
        const float font = ImGui::GetFontSize(), width = ImGui::GetContentRegionAvail().x;
        const float side = std::max(1.f, std::min(width, font * 3.5f));
        ImGui::Button("##ShaderPreview", {side, side});
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        if (ImGui::IsItemVisible())
        {
            const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
            draw.AddRectFilled(min, max, ImGui::GetColorU32(ImGui::IsItemHovered() ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg),
                               ImGui::GetStyle().FrameRounding);
            EditorIcons::Draw(draw, look.icon, {(min.x + max.x) * .5f, (min.y + max.y) * .5f}, side * .49f, look.color);
            draw.AddLine({min.x, max.y - 1.f}, {max.x, max.y - 1.f}, look.color, std::max(1.f, font * .12f));
            if (!file.empty() && assets.selection.open && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            { assets.selection.open(file); }
            ShowShaderReferenceTooltip(reference, origin, file.empty() ? "Drop a shader from the Content Browser" :
                "Double-click to open the shader, or drop a replacement");
        }
        request.asset = AcceptShaderDrop();
        bool changed = !request.asset.empty();

        const float padding = font * .15f;
        const ImGuiStyle& style = ImGui::GetStyle();
        const float buttonWidth = font + 2.f * padding;
        const float minFieldWidth = ImGui::CalcTextSize("Shader").x + ImGui::GetFrameHeight() + 2.f * style.FramePadding.x;
        if (width >= side + style.ItemSpacing.x + minFieldWidth) { ImGui::SameLine(); }
        ImGui::BeginGroup();
        ImGui::SetNextItemWidth(-FLT_MIN);
        const ImVec2 viewport = ImGui::GetWindowViewport()->WorkSize;
        ImGui::SetNextWindowSizeConstraints({std::min(font * 23.f, viewport.x), 0.f}, {viewport.x, viewport.y * .85f});
        if (ImGui::BeginCombo("##Shader", name.c_str()))
        {
            changed |= DrawShaderChoices(assets, mixed ? std::string{} : effectiveShader, request);
            if (ImGui::Selectable("Choose shader...")) { request.chooseFile = true; changed = true; }
            if (hasOverride && ImGui::Selectable("Reset to Default")) { changed = true; }
            ImGui::EndCombo();
        }
        const std::string dropped = AcceptShaderDrop();
        if (!dropped.empty()) { request.asset = dropped; changed = true; }
        ShowShaderReferenceTooltip(reference, origin, nullptr);
        const float rowRight = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {padding, style.FramePadding.y});
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, style.ItemInnerSpacing);
        ImGui::BeginDisabled(selected.empty());
        if (EditorIcons::ToolButton("##UseSelectedShader", EditorIcons::Icon::Back, nullptr, "Use selected shader from Content Browser"))
        { request.asset = selected.generic_u8string(); changed = true; }
        ImGui::EndDisabled();
        if (ImGui::GetItemRectMax().x + style.ItemInnerSpacing.x + buttonWidth <= rowRight + 1.f) { ImGui::SameLine(); }
        ImGui::BeginDisabled(file.empty() || !assets.reveal);
        if (EditorIcons::ToolButton("##BrowseShader", EditorIcons::Icon::Search, nullptr, "Locate this shader in Content Browser"))
        { assets.reveal(file); }
        ImGui::EndDisabled();
        if (hasOverride)
        {
            if (ImGui::GetItemRectMax().x + style.ItemInnerSpacing.x + buttonWidth <= rowRight) { ImGui::SameLine(); }
            ImGui::SetCursorScreenPos({std::max(ImGui::GetCursorScreenPos().x, rowRight - buttonWidth), ImGui::GetCursorScreenPos().y});
            if (EditorIcons::ToolButton("##ResetShader", EditorIcons::Icon::Undo, nullptr, "Reset to Default")) { changed = true; }
        }
        ImGui::PopStyleVar(2);
        ImGui::EndGroup();
        return changed;
    }

    static void DrawParameter(const InspectorAssets& assets, const ShaderParameter& parameter,
                              const ShaderParameterValue& effective, bool hasOverride, bool mixed, std::string_view origin,
                              ShaderTarget domain, const std::vector<SceneEntity>& targets, const std::string& slot,
                              const std::string& shader, ShaderParameterEdit& pending)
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
            const std::string display = mixed ? "Multiple values" : !builtIn ?
                std::filesystem::u8path(value.resourceKey).filename().u8string() :
                FallbackLabel(&effective == &parameter.defaultValue ? parameter.fallback : TextureFallback::White);
            const std::filesystem::path file = mixed || builtIn ? std::filesystem::path{} :
                std::filesystem::u8path(value.resourceKey);
            const TextureReference reference{{file}, file, display, origin, mixed};
            const auto edit = DrawTextureProperty(nullptr, reference, assets, hasOverride, "White texture");
            changed = edit.action == TextureEditAction::Assign || edit.action == TextureEditAction::Clear;
            if (changed) { value.resourceKey = edit.action == TextureEditAction::Clear ? DefaultShaderResource(value.type) : edit.texture; }
            chooseResource = edit.action == TextureEditAction::ChooseFile;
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

    void DrawPassShader(const InspectorAssets& assets, ShaderTarget domain, const std::string& shader,
                        const ShaderParameterValues& values, const EntityRegistry& registry, const std::vector<SceneEntity>& targets,
                        ShaderAssignment& assignment, ShaderParameterEdit& pending)
    {
        ImGui::PushID(static_cast<int>(domain));
        bool mixedShaders = false;
        std::vector<const ShaderParameterValues*> sources;
        for (const auto entity : targets)
        {
            if (domain == ShaderTarget::PostProcess)
            {
                const auto* volume = registry.TryGet<PostProcessVolumeComponent>(entity);
                if (!volume) { continue; }
                mixedShaders |= volume->settings.postProcessShader != shader;
                sources.push_back(&volume->settings.postProcessParameters);
            }
            else
            {
                const auto* environment = registry.TryGet<WorldEnvironmentComponent>(entity);
                if (!environment) { continue; }
                const auto& settings = environment->settings;
                const auto& pass = domain == ShaderTarget::SceneLighting ? settings.sceneLighting : settings.shadingMask;
                mixedShaders |= pass.shader != shader;
                sources.push_back(&pass.parameters);
            }
        }
        ShaderAssignment request;
        request.domain = domain;
        if (DrawShaderReference(assets, shader, ShaderTargetName(domain), mixedShaders, !shader.empty() || mixedShaders, request))
        {
            request.targets = targets;
            assignment = std::move(request);
        }
        const auto* layout = !mixedShaders && !shader.empty() && assets.layouts ? assets.layouts(shader) : nullptr;
        if (layout) for (const auto& field : layout->parameters)
        {
            if (!field.usedByEntry) { continue; }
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
        ImGui::PopID();
    }

    void DrawShaderParameters(const InspectorAssets& assets, const std::string& shader,
        const std::string& slot, const ShaderParameterValues& imported, const EntityRegistry& registry,
        const std::vector<SceneEntity>& targets, const MeshComponent& primary, ShaderParameterEdit& pending)
    {
        const ShaderParameterLayout* layout = assets.layouts && !shader.empty() ? assets.layouts(shader) : nullptr;
        if (!layout || targets.empty()) { return; }
        bool expanded = true;
        float labelIndent = 0.f;
        const std::string* pendingGroup = nullptr;
        for (const ShaderParameter& parameter : layout->parameters)
        {
            if (!parameter.group.empty()) { pendingGroup = &parameter.group; }
            if (!parameter.usedByEntry) { continue; }
            if (pendingGroup)
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, ImGui::GetColorU32(ImGuiCol_TableHeaderBg, .65f));
                ImGui::PushID(parameter.name.c_str());
                ImGui::PushFont(GetEditorHeadingFont(), 0.f);
                expanded = ImGui::TreeNodeEx(pendingGroup->c_str(), ImGuiTreeNodeFlags_SpanAllColumns |
                    ImGuiTreeNodeFlags_LabelSpanAllColumns | ImGuiTreeNodeFlags_NoTreePushOnOpen |
                    ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_FramePadding);
                ImGui::PopFont();
                ImGui::PopID();
                // Give the indent back to the label first when the Details dock gets narrow.
                labelIndent = std::clamp(ImGui::GetContentRegionAvail().x - 7.f * ImGui::GetFontSize(),
                                         0.f, ImGui::GetTreeNodeToLabelSpacing());
                pendingGroup = nullptr;
            }
            if (!expanded) { continue; }
            const ShaderParameterValue& effective = ResolveShaderParameterValue(parameter, imported, SlotValues(primary, slot));
            const bool isTexture = IsShaderTextureParameter(effective.type);
            const std::string_view origin = isTexture ? TextureOrigin(effective, parameter, imported) : std::string_view{};
            bool mixed = false;
            bool mixedOrigin = false;
            bool hasOverride = false;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *registry.GetMesh(entity);
                const ShaderParameterValues* slotValues = SlotValues(mesh, slot);
                if (slotValues)
                {
                    const auto entry = slotValues->find(parameter.name);
                    hasOverride |= entry != slotValues->end() && parameter.Accepts(entry->second);
                }
                const ShaderParameterValue& resolved = ResolveShaderParameterValue(parameter, imported, slotValues);
                mixed |= effective != resolved || (parameter.fallback != TextureFallback::White &&
                    (&effective == &parameter.defaultValue) != (&resolved == &parameter.defaultValue));
                mixedOrigin |= isTexture && origin != TextureOrigin(resolved, parameter, imported);
            }

            if (labelIndent > 0.f) { ImGui::Indent(labelIndent); }
            DrawParameter(assets, parameter, effective, hasOverride, mixed, mixedOrigin ? "Mixed sources" : origin,
                          ShaderTarget::Surface, targets, slot, shader, pending);
            if (labelIndent > 0.f) { ImGui::Unindent(labelIndent); }
        }
    }
}
