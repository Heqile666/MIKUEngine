#include "AnimationRuler.h"
#include "Engine/Animation/AnimationClip.h"
#include "Engine/Animation/AnimationFrameGrid.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace MIKU
{
    namespace
    {
        struct TimeAxis
        {
            float left, right, duration;

            float Position(float seconds) const
            {
                return left + static_cast<float>(static_cast<double>(seconds) / duration * (right - left));
            }

            float Seconds(float x) const
            {
                const double fraction = std::clamp(static_cast<double>(x - left) / (right - left), 0., 1.);
                return static_cast<float>(fraction * duration);
            }
        };

        // Steps of 1, 2, or 5 times a power of ten keep frame numbers easy to scan at any width.
        double TickStep(double minimum)
        {
            const double magnitude = std::pow(10., std::floor(std::log10(minimum)));
            const double fraction = minimum / magnitude;
            if (fraction <= 1.) { return magnitude; }
            if (fraction <= 2.) { return 2. * magnitude; }
            if (fraction <= 5.) { return 5. * magnitude; }
            return 10. * magnitude;
        }

        void FormatTick(char (&text)[32], double value, bool frames)
        {
            if (frames) { std::snprintf(text, sizeof(text), "%.0f", value); }
            else { std::snprintf(text, sizeof(text), "%.4g s", value); }
        }

        void DrawTicks(ImDrawList& draw, const TimeAxis& axis, const AnimationFrameGrid& grid, float top, float baseline)
        {
            const int last = grid.LastFrame();
            const bool frames = last > 0;
            const double end = frames ? static_cast<double>(last) : axis.duration;
            const float width = axis.right - axis.left;
            const float font = ImGui::GetFontSize();
            const ImU32 lines = ImGui::GetColorU32(ImGuiCol_Separator);
            const ImU32 text = ImGui::GetColorU32(ImGuiCol_TextDisabled);
            char label[32];
            FormatTick(label, end, frames);
            const float endWidth = ImGui::CalcTextSize(label).x;
            const float endLeft = axis.right - endWidth;
            const float firstWidth = ImGui::CalcTextSize(frames ? "0" : "0 s").x;
            const float padding = ImGui::GetStyle().ItemInnerSpacing.x;
            draw.AddLine(ImVec2(axis.left, baseline), ImVec2(axis.right, baseline), lines);
            draw.AddText(ImVec2(axis.left, top), text, frames ? "0" : "0 s");
            if (endLeft >= axis.left + firstWidth + padding) { draw.AddText(ImVec2(endLeft, top), text, label); }
            draw.AddLine(ImVec2(axis.right, baseline - font * .34f), ImVec2(axis.right, baseline), lines);
            draw.AddLine(ImVec2(axis.left, baseline - font * .34f), ImVec2(axis.left, baseline), lines);

            const double spacing = std::max(font * 2.5f, endWidth + 2.f * padding);
            const double major = TickStep(std::max(frames ? 1. : 0., end * spacing / width));
            double minor = major / 5.;
            if (frames && std::floor(minor) != minor) { minor = major >= 2. ? major / 2. : major; }
            if (width * minor / end < 4.f) { minor = major; }
            const int subdivisions = static_cast<int>(std::lround(major / minor));
            float lastLabelRight = axis.left + firstWidth;
            for (int tick = 1; tick * minor < end; ++tick)
            {
                const double value = tick * minor;
                const float seconds = frames ? grid.Time(static_cast<int>(value)) : static_cast<float>(value);
                const float x = axis.Position(seconds);
                const bool numbered = tick % subdivisions == 0;
                draw.AddLine(ImVec2(x, baseline - font * (numbered ? .34f : .18f)), ImVec2(x, baseline), lines);
                if (!numbered) { continue; }
                FormatTick(label, value, frames);
                const float labelWidth = ImGui::CalcTextSize(label).x;
                const float left = x - labelWidth * .5f;
                if (left < lastLabelRight + padding || left + labelWidth + padding > endLeft) { continue; }
                draw.AddText(ImVec2(left, top), text, label);
                lastLabelRight = left + labelWidth;
            }
        }

        using KeyIterator = std::vector<BoneKeyframe>::const_iterator;

        KeyIterator FirstKeyAtOrAfter(KeyIterator begin, KeyIterator end, float seconds)
        {
            return std::lower_bound(begin, end, seconds,
                [](const BoneKeyframe& key, float value) { return key.time < value; });
        }

        const BoneKeyframe* NearestKey(const BoneTrack& track, float seconds)
        {
            KeyIterator key = FirstKeyAtOrAfter(track.keys.begin(), track.keys.end(), seconds);
            if (key != track.keys.begin() && (key == track.keys.end() || seconds - (key - 1)->time <= key->time - seconds)) { --key; }
            return key == track.keys.end() ? nullptr : &*key;
        }

        void DrawKey(ImDrawList& draw, float x, float y, float radius, ImU32 color)
        {
            draw.AddQuadFilled(ImVec2(x, y - radius), ImVec2(x + radius, y),
                ImVec2(x, y + radius), ImVec2(x - radius, y), color);
        }

        void DrawKeys(ImDrawList& draw, const TimeAxis& axis, const BoneTrack& track, float y, float radius)
        {
            const ImU32 color = ImGui::GetColorU32(ImGuiCol_PlotHistogram);
            KeyIterator key = track.keys.begin();
            while (key != track.keys.end())
            {
                const float x = axis.Position(key->time);
                DrawKey(draw, x, y, radius, color);
                ++key;
                // MMD imports can have a key per sample. Skip keys occupying the same pixels.
                if (key != track.keys.end() && axis.Position(key->time) < x + radius)
                {
                    key = FirstKeyAtOrAfter(key, track.keys.end(), axis.Seconds(x + radius));
                }
            }
        }
    }

    bool DrawAnimationRuler(const char* id, const AnimationFrameGrid& grid, const BoneTrack* track, bool snapFrames, float& time)
    {
        const float width = std::max(1.f, ImGui::GetContentRegionAvail().x);
        const float font = ImGui::GetFontSize();
        const ImGuiStyle& style = ImGui::GetStyle();
        const float radius = std::max(3.f, font * .27f);
        const bool hasKeys = track && !track->keys.empty();
        const float ticksHeight = font * 1.5f + style.FramePadding.y;
        const float keysHeight = hasKeys ? radius * 2.f + style.FramePadding.y * 2.f : 0.f;
        ImGui::InvisibleButton(id, ImVec2(width, ticksHeight + keysHeight + style.FramePadding.y), ImGuiButtonFlags_EnableNav);
        if (!ImGui::IsItemVisible() || !(grid.duration > 0.f) || !std::isfinite(grid.duration)) { return false; }
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        const float margin = std::min(width * .25f, style.FramePadding.x + radius);
        const TimeAxis axis{min.x + margin, max.x - margin, grid.duration};
        if (axis.left >= axis.right) { return false; }
        const float baseline = min.y + ticksHeight;
        const float keyY = baseline + keysHeight * .5f;
        const bool hovered = ImGui::IsItemHovered();
        const bool dragging = ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left);
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const float cursorTime = axis.Seconds(mouse.x);
        const BoneKeyframe* hitKey = nullptr;
        if (hasKeys && (hovered || dragging) && std::abs(mouse.y - keyY) <= radius + style.FramePadding.y)
        {
            const BoneKeyframe* candidate = NearestKey(*track, cursorTime);
            if (candidate && std::abs(axis.Position(candidate->time) - mouse.x) <= radius + style.FramePadding.x)
            { hitKey = candidate; }
        }
        const int last = grid.LastFrame();
        bool seek = dragging;
        if (dragging)
        {
            time = hitKey ? hitKey->time : cursorTime;
            if (!hitKey && snapFrames && last > 0) { time = grid.Time(grid.Nearest(time)); }
        }
        else if (ImGui::IsItemFocused())
        {
            if (ImGui::Shortcut(ImGuiKey_Home)) { time = 0.f; seek = true; }
            if (ImGui::Shortcut(ImGuiKey_End)) { time = grid.duration; seek = true; }
            if (last > 0)
            {
                const int frame = grid.Nearest(time);
                if (ImGui::Shortcut(ImGuiKey_LeftArrow, ImGuiInputFlags_Repeat)) { time = grid.Time(std::max(0, frame - 1)); seek = true; }
                if (ImGui::Shortcut(ImGuiKey_RightArrow, ImGuiInputFlags_Repeat)) { time = grid.Time(frame < last ? frame + 1 : last); seek = true; }
            }
        }

        ImDrawList& draw = *ImGui::GetWindowDrawList();
        draw.PushClipRect(min, max, true);
        draw.AddRectFilled(min, max, ImGui::GetColorU32(ImGuiCol_FrameBg), style.FrameRounding);
        DrawTicks(draw, axis, grid, min.y + style.FramePadding.y, baseline);
        if (hasKeys) { DrawKeys(draw, axis, *track, keyY, radius); }
        const float head = axis.Position(std::clamp(time, 0.f, grid.duration));
        const ImU32 accent = ImGui::GetColorU32(ImGuiCol_CheckMark);
        draw.AddLine(ImVec2(head, min.y), ImVec2(head, max.y), accent, 1.5f);
        draw.AddTriangleFilled(ImVec2(head - radius, min.y), ImVec2(head + radius, min.y), ImVec2(head, min.y + radius * 1.5f), accent);
        if (hitKey) { DrawKey(draw, axis.Position(hitKey->time), keyY, radius + 1.f, ImGui::GetColorU32(ImGuiCol_Text)); }
        draw.PopClipRect();
        if (hovered)
        {
            const float seconds = hitKey ? hitKey->time : cursorTime;
            if (last > 0) { ImGui::SetTooltip("%sFrame %d   %.4f s", hitKey ? "Key   " : "", grid.Nearest(seconds), seconds); }
            else { ImGui::SetTooltip("%s%.4f s", hitKey ? "Key   " : "", seconds); }
        }
        return seek;
    }
}
