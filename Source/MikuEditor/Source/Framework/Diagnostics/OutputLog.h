#pragma once
#include <imgui.h>
#include <string>
#include <vector>

namespace MIKU
{
    class OutputLog
    {
    public:
        static constexpr const char* Title = "Output Log";
        void Open() { requestFocus = true; }
        std::string Draw(bool& open);

    private:
        struct Line
        {
            int level;
            std::string text;
        };

        void RefreshLines();
        void DrawMessages(bool jumpToEnd);
        bool requestFocus = false;
        bool follow = true;
        int minimumLevel = 0;
        ImGuiTextFilter filter;
        char commandBuffer[192]{};
        double nextRefresh = 0;
        std::vector<Line> lines;
    };
}
