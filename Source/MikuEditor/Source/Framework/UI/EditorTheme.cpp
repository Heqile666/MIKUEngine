#include "EditorTheme.h"
#include "EditorIcons.h"
#include <imgui.h>
#include <Windows.h>
#include <filesystem>
#include <cstdio>
#include <cstring>

namespace MIKU
{
    static constexpr float EditorFontSize = 14.0f;
    static constexpr char HeadingFace[] = "Editor semibold";
    static constexpr char CodeFace[] = "Editor monospace";

    ImVec2 GetWindowFramebufferScale()
    {
        const ImVec2 scale = ImGui::GetWindowViewport()->FramebufferScale;
        if (scale.x > 0.0f && scale.y > 0.0f) { return scale; }
        // A newly detached window receives its own scale after GLFW creates its platform window.
        const ImVec2 mainScale = ImGui::GetIO().DisplayFramebufferScale;
        return mainScale.x > 0.0f && mainScale.y > 0.0f ? mainScale : ImVec2(1.0f, 1.0f);
    }

    void LoadEditorFonts(ImGuiIO& io)
    {
        wchar_t windows[MAX_PATH];
        const UINT length = GetWindowsDirectoryW(windows, MAX_PATH);
        if (length && length < MAX_PATH)
        {
            const std::filesystem::path directory = std::filesystem::path(windows) / L"Fonts";
            auto addFont = [&](const wchar_t* name, bool merge, const char* label = nullptr)
            {
                const std::filesystem::path path = directory / name;
                std::error_code error;
                if (!std::filesystem::is_regular_file(path, error)) { return false; }
                ImFontConfig config;
                config.MergeMode = merge;
                if (label) { std::snprintf(config.Name, sizeof(config.Name), "%s", label); }
                return io.Fonts->AddFontFromFileTTF(path.u8string().c_str(), EditorFontSize, &config) != nullptr;
            };
            auto addCjk = [&] {
                if (!addFont(L"msyh.ttc", true) && !addFont(L"msjh.ttc", true)) { addFont(L"simsun.ttc", true); }
            };
            if (!addFont(L"segoeui.ttf", false)) { io.Fonts->AddFontDefault(); }
            addCjk();
            if (addFont(L"seguisb.ttf", false, HeadingFace)) { addCjk(); }
            if (addFont(L"consola.ttf", false, CodeFace)) { addCjk(); }
        }
        if (io.Fonts->Fonts.empty()) { io.Fonts->AddFontDefault(); }
        EditorIcons::LoadSceneFont(*io.Fonts, EditorFontSize);
    }

    static ImFont* FindFont(const char* face)
    {
        for (ImFont* const font : ImGui::GetIO().Fonts->Fonts)
        {
            if (std::strcmp(font->GetDebugName(), face) == 0) { return font; }
        }
        return ImGui::GetFont();
    }

    ImFont* GetEditorHeadingFont() { return FindFont(HeadingFace); }
    ImFont* GetEditorCodeFont() { return FindFont(CodeFace); }

    static ImVec4 Rgb(unsigned hex, float alpha = 1.0f)
    {
        return {((hex >> 16) & 255) / 255.0f, ((hex >> 8) & 255) / 255.0f, (hex & 255) / 255.0f, alpha};
    }

    void ApplyEditorTheme(ImGuiStyle& style, float dpi)
    {
        // Scale from the original metrics on each monitor change to avoid cumulative rounding.
        style = ImGuiStyle();
        style.FontSizeBase = EditorFontSize;
        style.FontScaleDpi = dpi;
        style.WindowPadding = {8, 6};
        style.FramePadding = {6, 3};
        style.CellPadding = {5, 2};
        style.ItemSpacing = {5, 3};
        style.ItemInnerSpacing = {5, 3};
        style.WindowRounding = 0;
        style.ChildRounding = 2;
        style.PopupRounding = 3;
        style.FrameRounding = 3;
        style.GrabRounding = 4;
        style.ScrollbarRounding = 4;
        style.TabRounding = 3;
        style.TabBarBorderSize = 1;
        style.TabBarOverlineSize = 1;
        style.DockingSeparatorSize = 3;
        style.IndentSpacing = 15;
        style.ScrollbarSize = 10;
        style.WindowMenuButtonPosition = ImGuiDir_Right;
        style.TreeLinesFlags = ImGuiTreeNodeFlags_DrawLinesToNodes;
        style.SeparatorTextPadding = {6, 4};
        style.ScaleAllSizes(dpi);

        // Neutral surfaces keep viewport colors separate from editor selection and focus.
        const ImVec4 workspace = Rgb(0x151515);
        const ImVec4 panel = Rgb(0x242424);
        const ImVec4 raised = Rgb(0x2F2F2F);
        const ImVec4 field = Rgb(0x161616);
        const ImVec4 rule = Rgb(0x383838);
        const ImVec4 hover = Rgb(0x393E43);
        const ImVec4 selection = Rgb(0x245884);
        const ImVec4 accent = Rgb(0x69B2F1);
        ImVec4* c = style.Colors;
        c[ImGuiCol_Text] = Rgb(0xE9EAEB);
        c[ImGuiCol_TextDisabled] = Rgb(0xB0B2B5);
        c[ImGuiCol_WindowBg] = panel;
        c[ImGuiCol_ChildBg] = Rgb(0x1A1A1A);
        c[ImGuiCol_PopupBg] = Rgb(0x282828);
        c[ImGuiCol_Border] = c[ImGuiCol_Separator] = rule;
        c[ImGuiCol_FrameBg] = c[ImGuiCol_ScrollbarBg] = field;
        c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_ButtonHovered] = c[ImGuiCol_HeaderHovered] = hover;
        c[ImGuiCol_FrameBgActive] = c[ImGuiCol_ButtonActive] = c[ImGuiCol_HeaderActive] = selection;
        c[ImGuiCol_Button] = raised;
        c[ImGuiCol_Header] = selection;
        c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgCollapsed] = c[ImGuiCol_MenuBarBg] = workspace;
        c[ImGuiCol_TitleBgActive] = raised;
        c[ImGuiCol_ScrollbarGrab] = Rgb(0x45474B);
        c[ImGuiCol_ScrollbarGrabHovered] = Rgb(0x666B70);
        c[ImGuiCol_ScrollbarGrabActive] = Rgb(0x858A91);
        c[ImGuiCol_CheckMark] = c[ImGuiCol_SliderGrabActive] = c[ImGuiCol_NavCursor] = accent;
        c[ImGuiCol_SliderGrab] = Rgb(0x6094BC);
        c[ImGuiCol_SeparatorHovered] = c[ImGuiCol_ResizeGripHovered] = Rgb(0x5681A2);
        c[ImGuiCol_SeparatorActive] = c[ImGuiCol_ResizeGripActive] = accent;
        c[ImGuiCol_ResizeGrip] = Rgb(0x8393A0, 0.25f);
        c[ImGuiCol_Tab] = c[ImGuiCol_TabDimmed] = workspace;
        c[ImGuiCol_TabHovered] = hover;
        c[ImGuiCol_TabSelected] = raised;
        c[ImGuiCol_TabDimmedSelected] = panel;
        c[ImGuiCol_TabSelectedOverline] = accent;
        c[ImGuiCol_TabDimmedSelectedOverline] = Rgb(0x454B50);
        c[ImGuiCol_DockingPreview] = Rgb(0x4387B7, 0.38f);
        c[ImGuiCol_DockingEmptyBg] = workspace;
        c[ImGuiCol_TableHeaderBg] = raised;
        c[ImGuiCol_TableBorderStrong] = rule;
        c[ImGuiCol_TableBorderLight] = Rgb(0x303133);
        c[ImGuiCol_TableRowBgAlt] = Rgb(0xFFFFFF, 0.025f);
        c[ImGuiCol_TextSelectedBg] = Rgb(0x3173A3, 0.6f);
        c[ImGuiCol_TextLink] = c[ImGuiCol_DragDropTarget] = accent;
        c[ImGuiCol_PlotLines] = Rgb(0x8DDAC7);
        c[ImGuiCol_PlotHistogram] = Rgb(0xEBC67F);
    }
}
