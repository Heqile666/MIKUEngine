#pragma once

struct ImGuiIO;
struct ImGuiStyle;
struct ImFont;
struct ImVec2;

namespace MIKU
{
    void LoadEditorFonts(ImGuiIO& io);
    ImFont* GetEditorHeadingFont();
    ImVec2 GetWindowFramebufferScale();
    void ApplyEditorTheme(ImGuiStyle& style, float dpi);
}
