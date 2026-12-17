#include "InspectorProperties.h"
#include "Framework/UI/EditorIcons.h"
#include <ImGuizmo.h>
#include <cmath>

namespace MIKU::Inspector
{
    namespace
    {
        struct TransformProperty
        {
            const char* label;
            const char* hint;
            glm::vec3 TransformComponent::* member;
            float speed;
            const char* format;
        };

        const char* TransformNumberFormat(float value, const TransformProperty& row)
        {
            return std::abs(value) >= 1.e6f ? "%.6g" : row.format;
        }

        bool DrawTransformReset(bool enabled)
        {
            ImGui::BeginDisabled(!enabled);
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            const bool reset = EditorIcons::ToolButton("##Reset", EditorIcons::Icon::Undo, nullptr, "Reset this property to its default");
            ImGui::PopStyleColor();
            ImGui::EndDisabled();
            return reset;
        }

        bool DrawTransformAxis(const TransformProperty& row, int axis, bool mixed, float width, float& next)
        {
            constexpr const char* axes[] = {"X", "Y", "Z"};
            const char* numericFormat = TransformNumberFormat(next, row);
            char number[32];
            ImFormatString(number, IM_ARRAYSIZE(number), numericFormat, next);
            const bool showLetter = width >= ImGui::CalcTextSize(number).x + ImGui::CalcTextSize("X  ").x +
                                             2.f * ImGui::GetStyle().FramePadding.x;
            char format[24];
            ImFormatString(format, IM_ARRAYSIZE(format), "%s%s%s", showLetter ? axes[axis] : "", showLetter ? "  " : "",
                           mixed ? "—" : numericFormat);
            ImGui::PushID(axis);
            const bool commit = mixed && ImGui::TempInputIsActive(ImGui::GetID("##value")) &&
                                (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter));
            ImGui::SetNextItemWidth(width);
            const bool changed = ImGui::DragFloat("##value", &next, row.speed, 0.f, 0.f, format,
                                                 ImGuiSliderFlags_NoRoundToFormat) || commit;
            const ImVec2 left = ImGui::GetItemRectMin();
            const ImVec2 bottom = ImGui::GetItemRectMax();
            const ImVec4 color = ImGuizmo::GetStyle().Colors[ImGuizmo::DIRECTION_X + axis];
            const float stripe = (std::max)(2.f, ImGui::GetFontSize() * .15f);
            ImGui::GetWindowDrawList()->AddRectFilled(left, {left.x + stripe, bottom.y}, ImGui::GetColorU32(color));
            if (ImGui::BeginItemTooltip())
            {
                ImGui::Text("%s %s", row.label, axes[axis]);
                ImGui::TextUnformatted(mixed ? "Multiple values" : row.hint);
                ImGui::EndTooltip();
            }
            ImGui::PopID();
            return changed;
        }
    }

    bool DrawTransformFields(TransformComponent& transform, const std::string& filter,
                             const std::vector<TransformComponent*>& others)
    {
        bool edited = false;
        constexpr TransformProperty properties[] = {
            {"Location", "Position relative to the parent", &TransformComponent::position, .01f, "%.2f"},
            {"Rotation", "Local rotation in degrees", &TransformComponent::rotationDegrees, .5f, "%.1f"},
            {"Scale", "Scale relative to the parent", &TransformComponent::scale, .01f, "%.2f"}
        };
        const ImGuiStyle& style = ImGui::GetStyle();
        const float gap = style.ItemInnerSpacing.x;
        const float axisWidth = ImGui::CalcTextSize("-0.00").x + 2.f * style.FramePadding.x;
        const float resetWidth = ImGui::GetFontSize() + 2.f * style.FramePadding.x;
        const float labelWidth = ImGui::CalcTextSize("Location").x + 2.f * style.CellPadding.x;
        const float paneWidth = ImGui::GetContentRegionAvail().x;
        const float valueWidth = axisWidth * 3.f + resetWidth + gap * 3.f + style.CellPadding.x * 4.f;
        const bool stacked = paneWidth < labelWidth + valueWidth;
        if (!ImGui::BeginTable("Transform axes", stacked ? 1 : 2, PropertyTableFlags)) { return false; }
        if (!stacked)
        {
            const float column = std::clamp(paneWidth * .35f, labelWidth, paneWidth - valueWidth);
            ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, column);
        }
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);
        for (const TransformProperty& row : properties)
        {
            const bool positionAlias = row.member == &TransformComponent::position && Matches("Position", filter);
            if (!Matches(row.label, filter) && !positionAlias) { continue; }
            glm::vec3& primary = transform.*row.member;
            const glm::vec3 defaults = TransformComponent{}.*row.member;
            bool canReset = primary != defaults;
            bool reset = false;
            bool mixed[3]{};
            for (const auto* target : others)
            {
                const glm::vec3& value = target->*row.member;
                canReset |= value != defaults;
                for (int axis = 0; axis < 3; ++axis) { mixed[axis] |= value[axis] != primary[axis]; }
            }
            ImGui::PushID(row.label);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", row.label);
            ImGui::SetItemTooltip("%s", row.hint);
            if (stacked)
            {
                ImGui::SameLine();
                ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (std::max)(0.f, ImGui::GetContentRegionAvail().x - resetWidth));
                reset = DrawTransformReset(canReset);
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
            }
            else { ImGui::TableSetColumnIndex(1); }
            const float available = ImGui::GetContentRegionAvail().x - (stacked ? 0.f : resetWidth + gap);
            const float cellWidth = (available - gap * 2.f) / 3.f;
            float required = axisWidth;
            for (int axis = 0; axis < 3; ++axis)
            {
                char text[32];
                ImFormatString(text, IM_ARRAYSIZE(text), TransformNumberFormat(primary[axis], row), primary[axis]);
                required = (std::max)(required, ImGui::CalcTextSize(text).x + 2.f * style.FramePadding.x);
            }
            const bool inlineAxes = cellWidth >= required;
            for (int axis = 0; axis < 3; ++axis)
            {
                if (inlineAxes && axis > 0) { ImGui::SameLine(0.f, gap); }
                if (DrawTransformAxis(row, axis, mixed[axis], inlineAxes ? cellWidth : available, primary[axis]))
                {
                    for (auto* target : others) { (target->*row.member)[axis] = primary[axis]; }
                    edited = true;
                }
            }
            if (!stacked) { ImGui::SameLine(0.f, gap); reset = DrawTransformReset(canReset); }
            if (reset)
            {
                primary = defaults;
                for (auto* target : others) { target->*row.member = defaults; }
                edited = true;
            }
            ImGui::PopID();
        }
        ImGui::EndTable();
        return edited;
    }
}
