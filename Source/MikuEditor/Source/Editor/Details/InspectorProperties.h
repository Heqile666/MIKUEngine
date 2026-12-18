#pragma once
#include "Framework/UI/EditorTheme.h"
#include "Engine/World/EntityRegistry.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cctype>
#include <string_view>
#include <type_traits>
#include <vector>

namespace MIKU::Inspector
{
    constexpr ImGuiTableFlags PropertyTableFlags = ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX |
                                                  ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_BordersInnerH;
    inline bool Matches(const char* text, const std::string& filter)
    {
        if (filter.empty()) { return true; }
        const std::string_view haystack(text);
        return std::search(haystack.begin(), haystack.end(), filter.begin(), filter.end(),
            [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); }) != haystack.end();
    }

    template<class Draw>
    void DrawPropertyGroup(const char* id, const char* label, const char* hint, Draw draw)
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

    inline bool BeginProperties(const char* id, float labelIndent = 0.f)
    {
        // Nested labels move inward, but their values should line up with the parent table.
        const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
        const float labelWeight = std::max(.28f, .35f - .65f * labelIndent / width);
        if (!ImGui::BeginTable(id, 2, PropertyTableFlags)) { return false; }
        ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthStretch, labelWeight);
        ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch, 1.f - labelWeight);
        return true;
    }

    inline void Property(const char* label, const char* tooltip = nullptr)
    {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::AlignTextToFramePadding();
        const bool wrap = ImGui::CalcTextSize(label).x > ImGui::GetContentRegionAvail().x;
        if (wrap) { ImGui::PushTextWrapPos(0.f); }
        ImGui::TextDisabled("%s", label);
        if (wrap) { ImGui::PopTextWrapPos(); }
        if (tooltip) { ImGui::SetItemTooltip("%s", tooltip); }
        else if (wrap) { ImGui::SetItemTooltip("%s", label); }
        ImGui::TableSetColumnIndex(1);
        ImGui::SetNextItemWidth(-1.0f);
    }

    inline ImGuiColorEditFlags ColorFieldLayout(int channels)
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        const float width = ImGui::CalcItemWidth();
        const float previewWidth = ImGui::GetFrameHeight() + style.ItemInnerSpacing.x;
        const float padding = style.FramePadding.x * 2.f;
        const bool decimal = (ImGui::GetCurrentContext()->ColorEditOptions & ImGuiColorEditFlags_Float) != 0;
        const float channelWidth = ImGui::CalcTextSize(decimal ? "0.000" : "255").x + padding;
        if (width >= previewWidth + channels * channelWidth + (channels - 1) * style.ItemInnerSpacing.x)
        { return ImGuiColorEditFlags_None; }
        const float hexWidth = ImGui::CalcTextSize(channels == 4 ? "#DDDDDDDD" : "#DDDDDD").x + padding;
        return width >= previewWidth + hexWidth ? ImGuiColorEditFlags_DisplayHex : ImGuiColorEditFlags_NoInputs;
    }

    // Entity and instance transforms share the same axis layout and defaults.
    bool DrawTransformFields(TransformComponent& transform, const std::string& filter,
                             const std::vector<TransformComponent*>& others = {});

    template<class T>
    struct InspectorGroup
    {
        EntityRegistry& registry;
        const std::vector<SceneEntity>& targets;
        T& primary;
        bool& edited;
        const std::string& filter;
        bool matchesSection;

        bool Shows(const char* name) const { return matchesSection || Matches(name, filter); }
        template<class V> void Set(V T::*member, const V& value)
        {
            for (const SceneEntity entity : targets)
            {
                T* item = nullptr;
                if constexpr (std::is_same_v<T, MeshComponent>) { item = registry.GetMesh(entity); }
                else { item = registry.TryGet<T>(entity); }
                if (item && item->*member != value) { item->*member = value; edited = true; }
            }
        }

        template<class S, class Owner, class V> void SetNested(S T::*section, V Owner::*member, const V& value)
        {
            for (const SceneEntity entity : targets)
            {
                if (T* item = registry.TryGet<T>(entity))
                {
                    (item->*section).*member = value;
                    edited = true;
                }
            }
        }

        void Float(const char* name, const char* id, float T::*member, float speed, float min, float max, const char* format = "%.2f")
        {
            if (!Shows(name)) { return; }
            Property(name);
            float value = primary.*member;
            if (ImGui::DragFloat(id, &value, speed, min, max, format, ImGuiSliderFlags_AlwaysClamp)) { Set(member, value); }
        }
    };
}
