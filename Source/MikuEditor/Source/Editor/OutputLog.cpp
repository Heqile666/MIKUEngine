#include "Editor/OutputLog.h"
#include "Editor/EditorIcons.h"
#include "Foundation/Log/Log.h"
#include <spdlog/details/os.h>
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <string_view>

namespace MIKU
{
    void OutputLog::RefreshLines()
    {
        lines.clear();
        const std::vector<spdlog::details::log_msg_buffer> records = Log::GetHistory()->last_raw();
        for (const spdlog::details::log_msg_buffer& record : records)
        {
            if (record.level < minimumLevel) { continue; }
            const std::tm time = spdlog::details::os::localtime(spdlog::log_clock::to_time_t(record.time));
            char timestamp[16];
            std::snprintf(timestamp, sizeof(timestamp), "[%02d:%02d:%02d] ", time.tm_hour, time.tm_min, time.tm_sec);
            const spdlog::string_view_t level = spdlog::level::to_string_view(record.level);
            std::string message(timestamp);
            message.append(record.logger_name.data(), record.logger_name.size()).append(" [");
            message.append(level.data(), level.size()).append("] ");
            message.append(record.payload.data(), record.payload.size());
            if (!filter.PassFilter(message.c_str())) { continue; }

            // DXC and other diagnostics can contain multiple lines. Each visible row has the same height.
            const std::string_view text(message);
            std::size_t start = 0;
            do
            {
                const std::size_t end = text.find('\n', start);
                std::string_view line = text.substr(start, end - start);
                if (!line.empty() && line.back() == '\r') { line.remove_suffix(1); }
                lines.push_back({record.level, std::string(line)});
                if (end == std::string_view::npos) { break; }
                start = end + 1;
            } while (start < text.size());
        }
    }

    void OutputLog::DrawMessages(bool jumpToEnd)
    {
        if (ImGui::BeginChild("Messages", {0, -ImGui::GetFrameHeightWithSpacing()}, ImGuiChildFlags_Borders,
                              ImGuiWindowFlags_HorizontalScrollbar))
        {
            const bool atBottom = ImGui::GetScrollY() >= ImGui::GetScrollMaxY() - 1.f;
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(lines.size()), ImGui::GetTextLineHeightWithSpacing());
            while (clipper.Step())
            {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i)
                {
                    const Line& line = lines[i];
                    const bool warning = line.level >= spdlog::level::warn;
                    if (warning)
                    {
                        const ImVec4 color = line.level >= spdlog::level::err
                            ? ImVec4(1.0f, .48f, .45f, 1.0f) : ImVec4(.98f, .75f, .40f, 1.0f);
                        ImGui::PushStyleColor(ImGuiCol_Text, color);
                    }
                    if (line.text.empty()) { ImGui::Dummy({0, ImGui::GetTextLineHeight()}); }
                    else { ImGui::TextUnformatted(line.text.c_str()); }
                    if (warning) { ImGui::PopStyleColor(); }
                }
            }
            if (follow && (atBottom || jumpToEnd)) { ImGui::SetScrollY(ImGui::GetCursorPosY()); }
        }
        ImGui::EndChild();
    }

    std::string OutputLog::Draw(bool& open)
    {
        std::string command;
        if (requestFocus) { open = true; ImGui::SetNextWindowFocus(); requestFocus = false; }
        if (!open) { return command; }
        if (ImGui::Begin(Title, &open, ImGuiWindowFlags_NoFocusOnAppearing))
        {
            const float font = ImGui::GetFontSize();
            const float available = ImGui::GetContentRegionAvail().x;
            const ImGuiStyle& style = ImGui::GetStyle();
            const float followWidth = ImGui::GetFrameHeight() + style.ItemInnerSpacing.x + ImGui::CalcTextSize("Follow").x;
            const float levelWidth = ImGui::CalcTextSize("Warning").x + ImGui::GetFrameHeight() + style.FramePadding.x * 2;
            const float controlsWidth = levelWidth + followWidth + style.ItemSpacing.x;
            const bool compact = available < controlsWidth + style.ItemSpacing.x + font * 8;
            const float searchWidth = compact ? available : std::min(available - controlsWidth - style.ItemSpacing.x, font * 24);
            const ImVec2 search = ImGui::GetCursorScreenPos();
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {font * 1.65f, style.FramePadding.y});
            ImGui::SetNextItemWidth(searchWidth);
            const bool editFilter = ImGui::InputTextWithHint("##Filter", "Search messages", filter.InputBuf, sizeof(filter.InputBuf));
            ImGui::PopStyleVar();
            EditorIcons::Draw(*ImGui::GetWindowDrawList(), EditorIcons::Icon::Search,
                              {search.x + font * .85f, search.y + ImGui::GetFrameHeight() * .5f}, font, ImGui::GetColorU32(ImGuiCol_TextDisabled));
            if (editFilter) { filter.Build(); }
            if (!compact) { ImGui::SameLine(); }
            ImGui::SetNextItemWidth(std::min(levelWidth, available));
            const bool editLevel = ImGui::Combo("##Severity", &minimumLevel, "All\0Debug\0Info\0Warning\0Error\0Critical\0");
            if (available >= controlsWidth) { ImGui::SameLine(); }
            const bool followChanged = ImGui::Checkbox("Follow", &follow);
            const double now = ImGui::GetTime();
            if (editFilter || editLevel || ImGui::IsWindowAppearing() || now >= nextRefresh)
            {
                RefreshLines();
                nextRefresh = now + .25;
            }
            DrawMessages(followChanged);
            ImGui::SetNextItemWidth(-1);
            if (ImGui::InputTextWithHint("##Command", "Console command (help)", commandBuffer, sizeof(commandBuffer),
                                         ImGuiInputTextFlags_EnterReturnsTrue))
            {
                command = commandBuffer;
                commandBuffer[0] = '\0';
                ImGui::SetKeyboardFocusHere(-1);
            }
        }
        ImGui::End();
        return command;
    }
}
