#include "EditorIcons.h"
#include <cstddef>

namespace MIKU::EditorIcons
{
    namespace
    {
        enum class Op { Move, Line, Cubic, Close, End };
        struct Command
        {
            Op op;
            float x1, y1, x2, y2, x3, y3;
        };
        struct Glyph
        {
            Icon icon;
            const Command* commands;
            size_t count;
        };
        template<size_t N> constexpr Glyph MakeGlyph(Icon icon, const Command (&commands)[N])
        {
            return {icon, commands, N};
        }

        #include <lucide/EditorPaths.inl>

        constexpr bool MatchesIconOrder()
        {
            for (size_t i = 0; i < sizeof(Glyphs) / sizeof(Glyph); ++i)
            {
                if (static_cast<size_t>(Glyphs[i].icon) != i) { return false; }
            }
            return sizeof(Glyphs) / sizeof(Glyph) == static_cast<size_t>(Icon::SkeletalMesh);
        }
        static_assert(MatchesIconOrder());

        void DrawGodotMeshInstance(ImDrawList& draw, ImVec2 center, float size, ImU32 color)
        {
            // Godot's 16 px MeshInstance3D.svg has four radius-2 vertices joined by 2 px edges.
            const float scale = size / 16.0f;
            const float cornerOffset = 5.0f * scale;
            const float edgeWidth = 2.0f * scale;
            const ImVec2 corners[] = {
                {center.x - cornerOffset, center.y - cornerOffset},
                {center.x + cornerOffset, center.y - cornerOffset},
                {center.x + cornerOffset, center.y + cornerOffset},
                {center.x - cornerOffset, center.y + cornerOffset}
            };
            const ImVec2 diagonal[] = {corners[0], corners[2]};
            draw.AddPolyline(corners, IM_ARRAYSIZE(corners), color, ImDrawFlags_Closed, edgeWidth);
            draw.AddPolyline(diagonal, IM_ARRAYSIZE(diagonal), color, ImDrawFlags_None, edgeWidth);
            for (const ImVec2& corner : corners) { draw.AddCircleFilled(corner, 2.0f * scale, color); }
        }
    }

    void Draw(ImDrawList& draw, Icon icon, ImVec2 center, float size, ImU32 color)
    {
        if (icon == Icon::MaximizeWindow || icon == Icon::RestoreWindow)
        {
            const float extent = size * .36f;
            const float inset = icon == Icon::RestoreWindow ? extent * .55f : 0.f;
            const ImVec2 topLeft(center.x - extent, center.y - extent);
            const ImVec2 bottomRight(center.x + extent, center.y + extent);
            if (inset > 0.f)
            {
                const ImVec2 back[] = {{topLeft.x + inset, topLeft.y + inset}, {topLeft.x + inset, topLeft.y},
                                       {bottomRight.x, topLeft.y}, {bottomRight.x, bottomRight.y - inset},
                                       {bottomRight.x - inset, bottomRight.y - inset}};
                draw.AddPolyline(back, IM_ARRAYSIZE(back), color, 0, size * .085f);
            }
            draw.AddRect({topLeft.x, topLeft.y + inset}, {bottomRight.x - inset, bottomRight.y}, color, 0.f, 0, size * .085f);
            return;
        }
        if (icon == Icon::SkeletalMesh)
        {
            DrawGodotMeshInstance(draw, center, size, color);
            return;
        }
        constexpr float viewBox = 24.0f;
        const float scale = size / viewBox;
        const float stroke = 2.0f * scale;
        const auto point = [&](float x, float y) {
            return ImVec2(center.x + (x - viewBox * 0.5f) * scale, center.y + (y - viewBox * 0.5f) * scale);
        };
        const Glyph& glyph = Glyphs[static_cast<size_t>(icon)];
        ImVec2 start{}, end{};
        for (size_t i = 0; i < glyph.count; ++i)
        {
            const Command& c = glyph.commands[i];
            switch (c.op)
            {
            case Op::Move:
                start = end = point(c.x1, c.y1);
                draw.PathLineTo(start);
                break;
            case Op::Line:
                end = point(c.x1, c.y1);
                draw.PathLineTo(end);
                break;
            case Op::Cubic:
                end = point(c.x3, c.y3);
                draw.PathBezierCubicCurveTo(point(c.x1, c.y1), point(c.x2, c.y2), end);
                break;
            case Op::Close:
                draw.PathStroke(color, ImDrawFlags_Closed, stroke);
                break;
            case Op::End:
                draw.PathStroke(color, ImDrawFlags_None, stroke);
                draw.AddCircleFilled(start, stroke * 0.5f, color);
                draw.AddCircleFilled(end, stroke * 0.5f, color);
                break;
            }
        }
    }

    bool ToolButton(const char* id, Icon icon, const char* caption, const char* hint, bool accented, ImTextureRef image)
    {
        const ImGuiStyle& style = ImGui::GetStyle();
        const float font = ImGui::GetFontSize();
        const bool hasImage = image.GetTexID() != ImTextureID_Invalid;
        const float iconSize = hasImage ? ImGui::GetFrameHeight() - style.FramePadding.y : font;
        const float padding = style.FramePadding.x;
        const float textWidth = caption ? style.ItemInnerSpacing.x + ImGui::CalcTextSize(caption).x : 0.f;
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0, 0, 0, 0));
        const bool pressed = ImGui::Button(id, {2 * padding + iconSize + textWidth, ImGui::GetFrameHeight()});
        ImGui::PopStyleColor();
        const ImVec2 min = ImGui::GetItemRectMin(), max = ImGui::GetItemRectMax();
        const float mid = (min.y + max.y) * .5f;
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        const float left = min.x + padding;
        if (hasImage)
        {
            draw.AddImage(image, {left, mid - iconSize * .5f}, {left + iconSize, mid + iconSize * .5f},
                          {0, 0}, {1, 1}, ImGui::GetColorU32(ImVec4(1, 1, 1, 1)));
        }
        else
        {
            Draw(draw, icon, {left + iconSize * .5f, mid}, iconSize, ImGui::GetColorU32(accented ? ImGuiCol_CheckMark : ImGuiCol_Text));
        }
        if (caption) { draw.AddText({left + iconSize + style.ItemInnerSpacing.x, mid - font * .5f}, ImGui::GetColorU32(ImGuiCol_Text), caption); }
        ImGui::SetItemTooltip("%s", hint);
        return pressed;
    }
}
