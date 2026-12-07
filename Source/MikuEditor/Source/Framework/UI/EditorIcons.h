#pragma once
#include <imgui.h>

namespace MIKU::EditorIcons
{
    enum class Icon
    {
        Scene, Mesh, Camera, Light, Folder, Texture, File, Search, Save, Add, Focus, Frame,
        Grid, ChevronRight, Transform, Eye, Settings, Cube, Layers, Refresh, Up, List, Tiles,
        Back, Forward, EyeOff, Move, Rotate, Scale, World, Local, Snap, View,
        Browse, Undo, Redo, PanelBottom, PanelBottomOpen, Terminal, Filter, Import, Lock, Unlock, SkeletalMesh,
        MaximizeWindow, RestoreWindow
    };

    // Draws a square, scalable outline glyph centered on a point in screen coordinates.
    void Draw(ImDrawList& draw, Icon icon, ImVec2 center, float size, ImU32 color);
    bool ToolButton(const char* id, Icon icon, const char* caption, const char* hint, bool accented = false, ImTextureRef image = {});
}
