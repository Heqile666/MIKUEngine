#pragma once
#include <imgui.h>
#include <array>

namespace MIKU
{
    enum class EditorShortcut
    {
        New, Open, Save, SaveAs, Undo, Redo, Cut, Copy, Paste, Duplicate, Rename, Delete,
        BrowseMesh, FrameSelection, GameView, RefreshContent, ContentDrawer, Count
    };
    struct ContentShortcutRequest
    {
        EditorShortcut action;
        bool fromViewer;
    };

    struct ShortcutBinding
    {
        const char* name;
        ImGuiKeyChord chord;
    };
    class EditorShortcuts
    {
    public:
        ImGuiKeyChord Get(EditorShortcut action) const { return entries[static_cast<unsigned>(action)].chord; }
        bool Pressed(EditorShortcut action) const
        {
            const ImGuiKeyChord chord = Get(action);
            return chord && ImGui::IsKeyChordPressed(chord);
        }
        bool Uses(ImGuiKeyChord chord) const
        {
            for (const ShortcutBinding& binding : entries) { if (binding.chord == chord) { return true; } }
            return false;
        }
        bool Assign(EditorShortcut action, ImGuiKeyChord chord)
        {
            const int key = chord & ~ImGuiMod_Mask_;
            if (key < ImGuiKey_NamedKey_BEGIN || key >= ImGuiKey_GamepadStart ||
                (key >= ImGuiKey_LeftCtrl && key <= ImGuiKey_RightSuper) || key == ImGuiKey_Escape) { return false; }
            for (unsigned i = 0; i < entries.size(); ++i)
            { if (i != static_cast<unsigned>(action) && entries[i].chord == chord) { return false; } }
            entries[static_cast<unsigned>(action)].chord = chord;
            return true;
        }
        std::array<ShortcutBinding, static_cast<unsigned>(EditorShortcut::Count)> entries{{
            {"New scene", ImGuiMod_Ctrl | ImGuiKey_N}, {"Open scene", ImGuiMod_Ctrl | ImGuiKey_O},
            {"Save scene", ImGuiMod_Ctrl | ImGuiKey_S}, {"Save scene as", ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S},
            {"Undo", ImGuiMod_Ctrl | ImGuiKey_Z}, {"Redo", ImGuiMod_Ctrl | ImGuiKey_Y},
            {"Cut", ImGuiMod_Ctrl | ImGuiKey_X}, {"Copy", ImGuiMod_Ctrl | ImGuiKey_C}, {"Paste", ImGuiMod_Ctrl | ImGuiKey_V},
            {"Duplicate", ImGuiMod_Ctrl | ImGuiKey_D}, {"Rename", ImGuiKey_F2}, {"Delete", ImGuiKey_Delete},
            {"Browse to selected mesh", ImGuiMod_Ctrl | ImGuiKey_B}, {"Frame selection", ImGuiKey_F},
            {"Game View", ImGuiKey_G},
            {"Refresh content", ImGuiKey_F5}, {"Content Drawer", ImGuiMod_Ctrl | ImGuiKey_Space}
        }};
    };
}
