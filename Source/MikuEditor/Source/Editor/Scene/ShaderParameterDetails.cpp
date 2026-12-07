#include "ShaderParameterDetails.h"
#include "TextureProperty.h"
#include "InspectorProperties.h"
#include "Editor/Content/AssetDragDrop.h"
#include "Editor/Content/AssetFileKind.h"
#include "Rendering/Renderer/SurfaceShader.h"
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>
#include <filesystem>

namespace MIKU::Inspector
{
    namespace
    {
        const ShaderParameterValues* SlotValues(const MeshComponent& mesh, const std::string& slot)
        {
            if (slot.empty()) { return nullptr; }
            const std::map<std::string, MeshMaterialOverride>::const_iterator item = mesh.materialOverrides.find(slot);
            return item == mesh.materialOverrides.end() ? nullptr : &item->second.shaderParameters;
        }

        std::string_view TextureOrigin(const ShaderParameterValue& value, const ShaderParameter& parameter,
                                      const ShaderParameterValues& imported, const ShaderParameterValues& mesh)
        {
            if (&value == &parameter.defaultValue) { return "Shader default"; }
            const ShaderParameterValues::const_iterator modelValue = imported.find(parameter.name);
            if (modelValue != imported.end() && &modelValue->second == &value) { return "Model default"; }
            const ShaderParameterValues::const_iterator meshValue = mesh.find(parameter.name);
            if (meshValue != mesh.end() && &meshValue->second == &value) { return "Mesh override"; }
            return "Slot override";
        }

        bool DrawNumbers(const ShaderParameter& parameter, ShaderParameterValue& value)
        {
            const int count = static_cast<int>(ShaderParameterComponents(value.type));
            float* numbers = value.numbers.data();
            if (parameter.color && count == 3) { return ImGui::ColorEdit3("##Value", numbers, ColorFieldLayout(count)); }
            if (parameter.color && count == 4) { return ImGui::ColorEdit4("##Value", numbers, ColorFieldLayout(count)); }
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

        bool DrawShaderChoices(const InspectorAssets& assets, const std::string& current, ShaderAssignment& request)
        {
            if (!assets.selection.listShaders) { return false; }
            if (ImGui::IsWindowAppearing())
            {
                assets.picker.filter.clear();
                ImGui::SetKeyboardFocusHere();
            }
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputTextWithHint("##FindShader", "Search project shaders", &assets.picker.filter);
            const std::vector<std::filesystem::path>& files = assets.selection.listShaders();
            const float rows = static_cast<float>(std::clamp<std::size_t>(files.size(), 1, 5));
            const float rowHeight = ImGui::GetTextLineHeight() + ImGui::GetTextLineHeightWithSpacing();
            bool assigned = false;
            if (ImGui::BeginChild("##ProjectShaders", {0.f, rows * (rowHeight + ImGui::GetStyle().ItemSpacing.y)}))
            {
                bool found = false;
                for (const std::filesystem::path& file : files)
                {
                    const std::string key = file.generic_u8string();
                    if (!Matches(key.c_str(), assets.picker.filter)) { continue; }
                    found = true;
                    const ImVec2 start = ImGui::GetCursorScreenPos();
                    ImGui::PushID(key.c_str());
                    if (ImGui::Selectable("##ShaderChoice", key == current, 0, {0.f, rowHeight}))
                    {
                        request.asset = key;
                        assigned = true;
                        ImGui::CloseCurrentPopup();
                    }
                    if (ImGui::IsItemVisible())
                    {
                        const std::string name = GetShaderDisplayName(file);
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
                if (!found) { ImGui::TextDisabled("No matching shaders"); }
            }
            ImGui::EndChild();
            ImGui::Separator();
            return assigned;
        }
    }

    bool DrawSlotShaderReference(const InspectorAssets& assets, const std::string& effectiveShader,
                                 std::string_view origin, bool mixed, bool hasOverride, ShaderAssignment& request)
    {
        const std::filesystem::path file = mixed ? std::filesystem::path{} : std::filesystem::u8path(effectiveShader);
        const std::string name = mixed ? "Multiple values" : file.empty() ? GetSurfaceProgramType(SurfaceProgram::Lit).displayName : GetShaderDisplayName(file);
        const std::string& reference = file.empty() ? name : effectiveShader;
        const AssetAppearance look = GetAssetAppearance(AssetFileKind::Shader);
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
        ImGui::BeginDisabled(assets.selection.shader.empty());
        if (EditorIcons::ToolButton("##UseSelectedShader", EditorIcons::Icon::Back, nullptr, "Use selected shader from Content Browser"))
        { request.asset = assets.selection.shader.generic_u8string(); changed = true; }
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

    void DrawShaderParameters(const InspectorAssets& assets, const std::string& shader,
        const std::string& slot, const ShaderParameterValues& imported, const EntityRegistry& registry,
        const std::vector<SceneEntity>& targets, const MeshComponent& primary, ShaderParameterEdit& pending)
    {
        const ShaderParameterLayout* layout = assets.layouts && !shader.empty() ? assets.layouts(shader) : nullptr;
        if (!layout || targets.empty()) { return; }
        for (const ShaderParameter& parameter : layout->parameters)
        {
            const ShaderParameterValue& effective = ResolveShaderParameterValue(parameter, imported,
                primary.shaderParameters, SlotValues(primary, slot));
            const bool isTexture = effective.type == ShaderParameterType::Texture2D;
            const std::string_view origin = isTexture ? TextureOrigin(effective, parameter, imported, primary.shaderParameters) : std::string_view{};
            bool mixed = false;
            bool mixedOrigin = false;
            bool hasOverride = false;
            for (const SceneEntity entity : targets)
            {
                const MeshComponent& mesh = *registry.GetMesh(entity);
                const ShaderParameterValues* slotValues = SlotValues(mesh, slot);
                const ShaderParameterValues* editedValues = slot.empty() ? &mesh.shaderParameters : slotValues;
                hasOverride |= editedValues && editedValues->count(parameter.name) != 0;
                const ShaderParameterValue& resolved = ResolveShaderParameterValue(parameter, imported, mesh.shaderParameters, slotValues);
                mixed |= effective != resolved;
                mixedOrigin |= isTexture && origin != TextureOrigin(resolved, parameter, imported, mesh.shaderParameters);
            }

            Property(parameter.GetDisplayName().c_str());
            ImGui::PushID(parameter.name.c_str());
            ShaderParameterValue value = effective;
            bool changed = false, chooseTexture = false, reset = false;
            const float resetWidth = ImGui::CalcTextSize("Reset").x +
                2.f * ImGui::GetStyle().FramePadding.x + ImGui::GetStyle().ItemSpacing.x;
            if (isTexture)
            {
                const std::string display = mixed ? "Multiple values" : value.texture == ShaderDefaultWhiteTexture ? "White" :
                    std::filesystem::u8path(value.texture).filename().u8string();
                const std::filesystem::path file = mixed || value.texture == ShaderDefaultWhiteTexture ? std::filesystem::path{} :
                    std::filesystem::u8path(value.texture);
                const TextureReference reference{{file}, file, display, mixedOrigin ? "Mixed sources" : origin, mixed};
                const TexturePropertyEdit edit = DrawTextureProperty(nullptr, reference, assets, hasOverride, "White texture");
                changed = edit.action == TextureEditAction::Assign || edit.action == TextureEditAction::Clear;
                if (changed) { value.texture = edit.action == TextureEditAction::Clear ? ShaderDefaultWhiteTexture : edit.texture; }
                chooseTexture = edit.action == TextureEditAction::ChooseFile;
                reset = edit.action == TextureEditAction::Reset;
            }
            else
            {
                ImGui::SetNextItemWidth((std::max)(1.f, ImGui::GetContentRegionAvail().x - resetWidth));
                ImGui::PushItemFlag(ImGuiItemFlags_MixedValue, mixed);
                changed = DrawNumbers(parameter, value);
                ImGui::PopItemFlag();
                ImGui::SameLine();
                ImGui::BeginDisabled(!hasOverride);
                reset = ImGui::SmallButton("Reset");
                ImGui::SetItemTooltip("Restore the inherited value");
                ImGui::EndDisabled();
            }
            if (changed || reset || chooseTexture)
            {
                pending = {targets, slot, shader, parameter.name, reset ? std::nullopt : std::optional<ShaderParameterValue>(value), chooseTexture};
            }
            ImGui::PopID();
        }
    }
}
