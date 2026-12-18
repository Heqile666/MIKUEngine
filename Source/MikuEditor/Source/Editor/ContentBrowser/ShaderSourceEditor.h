#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <imgui.h>

namespace MIKU
{
    class EditorSceneDocument;

    // Keep changes in memory when the shared Asset Viewer switches to another file.
    class ShaderSourceEditor
    {
    public:
        void Open(const std::filesystem::path& path);
        void Leave();
        bool IsOpen() const { return !current.empty(); }
        bool IsModified() const;
        std::filesystem::path FirstModified(const std::filesystem::path& after) const;
        bool HasChangesUnder(const std::filesystem::path& path) const;
        bool Save(EditorSceneDocument& document, const std::filesystem::path& path, bool& saved);
        enum class Action { None, Save, Reload };
        Action Draw(ImGuiKeyChord saveShortcut);
        void Reload();

    private:
        struct Source
        {
            enum class Status { Ready, Compiled, ReadError, WriteError, CompileError };
            std::string original;
            std::string baseline;
            std::string text;
            std::string diagnostic;
            Status status = Status::Ready;
            bool modified = false;
            int lines = 1;
            void Load(const std::filesystem::path& path);
            std::string Encode() const;
        };

        std::filesystem::path current;
        std::map<std::filesystem::path, Source> sources;
    };
}
