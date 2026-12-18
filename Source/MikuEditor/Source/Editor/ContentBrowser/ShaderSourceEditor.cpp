#include "ShaderSourceEditor.h"
#include "Editor/AssetTools/ContentReferences.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Framework/UI/EditorTheme.h"
#include "Foundation/Text/Unicode.h"
#include <imgui_internal.h>
#include <misc/cpp/imgui_stdlib.h>
#include <algorithm>
#include <cstdio>

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        constexpr char Utf8Bom[] = "\xEF\xBB\xBF";

        int LineCount(const std::string& text)
        {
            return 1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
        }

        // InputTextMultiline owns a scrolling child. Draw only the visible numbers
        // using the same font, padding and vertical scroll as the source field.
        void DrawLineNumbers(ImVec2 origin, float width, float height, int count, ImGuiID input)
        {
            const auto& children = ImGui::GetCurrentWindow()->DC.ChildWindows;
            if (children.empty() || children.back()->ChildId != input) { return; }
            const float scroll = children.back()->Scroll.y;
            const float line = ImGui::GetTextLineHeight();
            const auto padding = ImGui::GetStyle().FramePadding;
            const ImVec2 end{origin.x + width, origin.y + height};
            auto& draw = *ImGui::GetWindowDrawList();
            draw.PushClipRect(origin, end, true);
            draw.AddRectFilled(origin, end, ImGui::GetColorU32(ImGuiCol_ChildBg));
            draw.AddLine({end.x - 1.f, origin.y}, {end.x - 1.f, end.y}, ImGui::GetColorU32(ImGuiCol_Separator));
            const int first = static_cast<int>(scroll / line);
            for (int i = first; i < count; ++i)
            {
                const float y = origin.y + padding.y + i * line - scroll;
                if (y >= end.y) { break; }
                char number[16];
                std::snprintf(number, sizeof(number), "%d", i + 1);
                draw.AddText({end.x - padding.x - ImGui::CalcTextSize(number).x, y},
                             ImGui::GetColorU32(ImGuiCol_TextDisabled), number);
            }
            draw.PopClipRect();
        }
    }

    void ShaderSourceEditor::Source::Load(const fs::path& path)
    {
        if (!ContentReferences::ReadOriginalBytes(path, original, diagnostic))
        { status = Status::ReadError; return; }
        if (!IsValidUTF8(original) || original.find('\0') != std::string::npos)
        {
            status = Status::ReadError;
            diagnostic = "The source editor requires UTF-8 text.";
            return;
        }
        const size_t start = original.compare(0, 3, Utf8Bom) == 0 ? 3 : 0;
        for (size_t i = start; i < original.size(); ++i)
        {
            if (original[i] == '\r' && i + 1 < original.size() && original[i + 1] == '\n') { continue; }
            baseline += original[i];
        }
        text = baseline;
        lines = LineCount(text);
    }

    std::string ShaderSourceEditor::Source::Encode() const
    {
        if (!modified) { return original; }
        std::string bytes;
        if (original.compare(0, 3, Utf8Bom) == 0) { bytes = Utf8Bom; }
        const bool crlf = original.find("\r\n") != std::string::npos;
        bytes.reserve(text.size() + lines + 3);
        for (char c : text)
        {
            if (crlf && c == '\n') { bytes += '\r'; }
            bytes += c;
        }
        return bytes;
    }

    void ShaderSourceEditor::Open(const fs::path& path)
    {
        current = path;
        const auto [it, inserted] = sources.try_emplace(path);
        if (inserted) { it->second.Load(path); }
    }

    void ShaderSourceEditor::Leave()
    {
        if (IsOpen() && !IsModified()) { sources.erase(current); }
        current.clear();
    }

    void ShaderSourceEditor::Reload()
    {
        auto& source = sources.at(current);
        Source fresh;
        fresh.Load(current);
        if (fresh.status != Source::Status::ReadError || !source.modified) { source = std::move(fresh); }
        else { source.diagnostic = std::move(fresh.diagnostic); source.status = Source::Status::WriteError; }
    }

    bool ShaderSourceEditor::IsModified() const
    {
        return IsOpen() && sources.at(current).modified;
    }

    fs::path ShaderSourceEditor::FirstModified(const fs::path& after) const
    {
        for (auto it = after.empty() ? sources.begin() : sources.upper_bound(after); it != sources.end(); ++it)
        {
            if (it->second.modified) { return it->first; }
        }
        return {};
    }

    bool ShaderSourceEditor::HasChangesUnder(const fs::path& path) const
    {
        for (const auto& [file, source] : sources)
        {
            if (!source.modified) { continue; }
            const auto relative = file.lexically_relative(path);
            if (!relative.empty() && *relative.begin() != "..") { return true; }
        }
        return false;
    }

    bool ShaderSourceEditor::Save(EditorSceneDocument& document, const fs::path& path, bool& saved)
    {
        auto& source = sources.at(path);
        auto bytes = source.Encode();
        const bool compiled = document.SaveShaderSource(path, source.original, bytes, saved);
        if (saved)
        {
            source.original = std::move(bytes);
            source.baseline = source.text;
            source.modified = false;
        }
        source.status = compiled ? Source::Status::Compiled :
            saved ? Source::Status::CompileError : Source::Status::WriteError;
        source.diagnostic = compiled ? std::string{} : document.GetLastError();
        if (compiled && path != current) { sources.erase(path); }
        return compiled;
    }

    ShaderSourceEditor::Action ShaderSourceEditor::Draw(ImGuiKeyChord saveShortcut)
    {
        auto& source = sources.at(current);
        using Status = Source::Status;
        const float line = ImGui::GetTextLineHeight();
        const auto& style = ImGui::GetStyle();
        const bool failed = !source.diagnostic.empty();
        const float space = ImGui::GetContentRegionAvail().y - ImGui::GetFrameHeightWithSpacing();
        const float output = failed ? std::clamp(space * .28f, 3.f * line, 8.f * line) : 0.f;
        const bool readable = source.status != Status::ReadError;
        if (readable)
        {
            ImGui::PushFont(GetEditorCodeFont(), style.FontSizeBase * .88f);
            const float width = ImGui::GetContentRegionAvail().x;
            const float gutter = std::min(width * .25f, 2.f * style.FramePadding.x +
                ImGui::CalcTextSize(std::to_string(std::max(100, source.lines)).c_str()).x);
            const float height = std::max(3.f * line, space - output - style.ItemSpacing.y);
            const auto origin = ImGui::GetCursorScreenPos();
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + gutter);
            ImGui::PushID(current.generic_u8string().c_str());
            const ImGuiID input = ImGui::GetID("##ShaderSource");
            if (ImGui::InputTextMultiline("##ShaderSource", &source.text, {std::max(1.f, width - gutter), height},
                                          ImGuiInputTextFlags_AllowTabInput))
            {
                source.modified = source.baseline != source.text;
                source.lines = LineCount(source.text);
            }
            ImGui::PopID();
            DrawLineNumbers(origin, gutter, height, source.lines, input);
            ImGui::PopFont();
        }
        if (failed)
        {
            if (ImGui::BeginChild("##CompilerOutput", {0.f, output}, ImGuiChildFlags_Borders))
            {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, .57f, .48f, 1.f));
                ImGui::PushTextWrapPos(0.f);
                ImGui::TextUnformatted(source.diagnostic.c_str());
                ImGui::PopTextWrapPos();
                ImGui::PopStyleColor();
            }
            ImGui::EndChild();
        }

        Action action = Action::None;
        ImGui::BeginDisabled(!readable);
        ImGui::PushStyleColor(ImGuiCol_Button, style.Colors[ImGuiCol_Header]);
        if (ImGui::Button("Save & Compile")) { action = Action::Save; }
        ImGui::PopStyleColor();
        if (saveShortcut) { ImGui::SetItemTooltip("Save and recompile  %s", ImGui::GetKeyChordName(saveShortcut)); }
        ImGui::EndDisabled();
        if (readable && saveShortcut && ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) &&
            !ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId) &&
            ImGui::IsKeyChordPressed(saveShortcut)) { action = Action::Save; }
        ImGui::SameLine();
        if (ImGui::Button("Reload"))
        {
            if (source.modified) { ImGui::OpenPopup("Reload shader?"); }
            else { action = Action::Reload; }
        }
        ImGui::SetItemTooltip("Read the source file from disk");
        if (ImGui::BeginPopup("Reload shader?"))
        {
            ImGui::TextUnformatted("Discard unsaved edits and reload from disk?");
            if (ImGui::Button("Discard & Reload")) { action = Action::Reload; ImGui::CloseCurrentPopup(); }
            ImGui::SameLine();
            if (ImGui::Button("Cancel")) { ImGui::CloseCurrentPopup(); }
            ImGui::EndPopup();
        }
        const char* status = source.modified ? "Unsaved" : source.status == Status::Compiled ? "Compiled" :
            source.status == Status::CompileError ? "Saved, compile failed" :
            source.status == Status::WriteError ? "Save failed" : readable ? "UTF-8" : "Read failed";
        const float right = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
        if (ImGui::GetItemRectMax().x + style.ItemSpacing.x + ImGui::CalcTextSize(status).x < right)
        {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", status);
        }
        return action;
    }
}
