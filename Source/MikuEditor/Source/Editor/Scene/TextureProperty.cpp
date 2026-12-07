#include "TextureProperty.h"
#include "Editor/Content/AssetDragDrop.h"
#include "Framework/UI/EditorIcons.h"
#include "InspectorProperties.h"
#include <misc/cpp/imgui_stdlib.h>

namespace MIKU::Inspector
{
    namespace
    {
        void AcceptTextureDrop(TexturePropertyEdit& edit)
        {
            const std::string texture = AcceptAssetDrop(TextureAssetPayloadType);
            if (!texture.empty()) { edit = {TextureEditAction::Assign, texture}; }
        }

        void DrawTextureResults(const std::vector<std::filesystem::path>& files, const TextureReference& current,
                                const InspectorAssets& assets, TexturePropertyEdit& edit)
        {
            const float font = ImGui::GetFontSize();
            const float side = font * 3.f;
            const float height = (std::min)(side * 4.5f, ImGui::GetWindowViewport()->WorkSize.y * .37f);
            if (ImGui::BeginChild("Texture results", {0, height}))
            {
                if (files.empty()) { ImGui::TextDisabled("No matching textures"); }
                ImGuiListClipper clipper;
                clipper.Begin(static_cast<int>(files.size()), side + ImGui::GetStyle().ItemSpacing.y);
                while (clipper.Step())
                {
                    for (int index = clipper.DisplayStart; index < clipper.DisplayEnd; ++index)
                    {
                        const std::filesystem::path& file = files[index];
                        const std::string key = file.generic_u8string();
                        ImGui::PushID(key.c_str());
                        if (ImGui::Selectable("##Texture", !current.mixed && current.source.file == file, 0, {0, side}))
                        {
                            edit = {TextureEditAction::Assign, key};
                            ImGui::CloseCurrentPopup();
                        }
                        if (ImGui::IsItemVisible())
                        {
                            const ImVec2 pos = ImGui::GetItemRectMin(), end = ImGui::GetItemRectMax();
                            const TextureThumbnail thumbnail = assets.thumbnails ? assets.thumbnails({file}) : TextureThumbnail{};
                            PaintTextureThumbnail(thumbnail, pos, side);
                            const float x = pos.x + side + ImGui::GetStyle().ItemInnerSpacing.x;
                            const float y = pos.y + (side - 2.f * font) * .5f;
                            const std::string name = file.filename().u8string();
                            const std::string folder = file.parent_path().generic_u8string();
                            ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), {x, y}, end, end.x, name.c_str(), nullptr, nullptr);
                            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                            ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), {x, y + font}, end, end.x,
                                                      folder.empty() ? "Content" : folder.c_str(), nullptr, nullptr);
                            ImGui::PopStyleColor();
                            if (ImGui::BeginItemTooltip())
                            {
                                DrawTextureTooltipPreview(thumbnail);
                                ImGui::TextUnformatted(key.c_str());
                                ImGui::EndTooltip();
                            }
                        }
                        ImGui::PopID();
                    }
                }
            }
            ImGui::EndChild();
        }

        void SetTexturePickerBounds()
        {
            const ImVec2 viewport = ImGui::GetWindowViewport()->WorkSize;
            const float width = (std::min)(ImGui::GetFontSize() * 21.f, viewport.x);
            ImGui::SetNextWindowSizeConstraints({width, 0.f}, {viewport.x, viewport.y * .85f});
        }

        void DrawPicker(const TextureReference& reference, const InspectorAssets& assets, const char* clearLabel,
                        TexturePropertyEdit& edit)
        {
            if (ImGui::IsWindowAppearing()) { assets.picker = {}; }
            if (assets.textures.list)
            {
                if (ImGui::IsWindowAppearing()) { ImGui::SetKeyboardFocusHere(); }
                ImGui::SetNextItemWidth(-1.f);
                const bool changed = ImGui::InputTextWithHint("##Search", "Search project textures", &assets.picker.filter);
                const std::vector<std::filesystem::path>& files = assets.textures.list();
                if (changed || assets.picker.fileCount != files.size())
                {
                    assets.picker.fileCount = files.size();
                    assets.picker.matches.clear();
                    if (!assets.picker.filter.empty())
                    {
                        for (const std::filesystem::path& file : files)
                        {
                            if (Matches(file.generic_u8string().c_str(), assets.picker.filter)) { assets.picker.matches.push_back(file); }
                        }
                    }
                }
                DrawTextureResults(assets.picker.filter.empty() ? files : assets.picker.matches, reference, assets, edit);
                ImGui::Separator();
            }
            if (ImGui::Selectable("Choose texture...")) { edit.action = TextureEditAction::ChooseFile; }
            if (ImGui::Selectable(clearLabel)) { edit.action = TextureEditAction::Clear; }
            if (!assets.textures.list) { return; }

            ImGui::Separator();
            ImGui::BeginDisabled(!CanOpenTexture(reference, assets.textures));
            if (ImGui::Selectable("Open in Asset Viewer")) { OpenTextureReference(reference, assets.textures); }
            ImGui::EndDisabled();
            ImGui::BeginDisabled(reference.mixed || reference.source.file.empty() || reference.source.embedded);
            if (ImGui::Selectable("Copy texture reference")) { ImGui::SetClipboardText(reference.source.file.generic_u8string().c_str()); }
            ImGui::EndDisabled();
            if (ImGui::Selectable("Paste texture reference", false, ImGuiSelectableFlags_NoAutoClosePopups))
            {
                const char* key = ImGui::GetClipboardText();
                const std::vector<std::filesystem::path>& files = assets.textures.list();
                const std::vector<std::filesystem::path>::const_iterator match = std::find_if(files.begin(), files.end(),
                    [key](const std::filesystem::path& file) { return key && file.generic_u8string() == key; });
                assets.picker.invalidClipboard = match == files.end();
                if (match != files.end())
                {
                    edit = {TextureEditAction::Assign, match->generic_u8string()};
                    ImGui::CloseCurrentPopup();
                }
            }
            if (assets.picker.invalidClipboard) { ImGui::TextDisabled("Copy a texture reference from this project."); }
        }
    }

    TexturePropertyEdit DrawTextureProperty(const char* channelName, const TextureReference& reference,
                                            const InspectorAssets& assets, bool hasOverride, const char* clearLabel)
    {
        TexturePropertyEdit edit;
        const float font = ImGui::GetFontSize();
        const float width = ImGui::GetContentRegionAvail().x;
        const float preview = std::clamp(width * .36f, font * 4.25f, font * 6.f);
        const float side = (std::max)(1.f, (std::min)(width, preview));
        DrawTextureReference(channelName ? channelName : "##Preview", reference, assets.thumbnails, assets.reveal,
                             side, &assets.textures, side, "Right-click to choose a replacement");
        AcceptTextureDrop(edit);

        if (channelName) { ImGui::PushID(channelName); }
        ImGui::OpenPopupOnItemClick("Texture reference actions", ImGuiPopupFlags_MouseButtonRight);
        if (ImGui::IsPopupOpen("Texture reference actions"))
        {
            SetTexturePickerBounds();
            if (ImGui::BeginPopup("Texture reference actions"))
            {
                DrawPicker(reference, assets, clearLabel, edit);
                ImGui::EndPopup();
            }
        }
        const float buttonPadding = font * .14f;
        const float toolbarWidth = 3.f * (font + 2.f * buttonPadding) + 2.f * ImGui::GetStyle().ItemInnerSpacing.x;
        if (width >= side + ImGui::GetStyle().ItemSpacing.x + toolbarWidth) { ImGui::SameLine(); }
        ImGui::BeginGroup();
        ImGui::SetNextItemWidth(-1.f);
        SetTexturePickerBounds();
        if (ImGui::BeginCombo("##Value", reference.name.c_str()))
        {
            DrawPicker(reference, assets, clearLabel, edit);
            ImGui::EndCombo();
        }
        AcceptTextureDrop(edit);
        if (ImGui::BeginItemTooltip())
        {
            if (!reference.target.empty()) { ImGui::TextUnformatted(reference.target.generic_u8string().c_str()); }
            ImGui::TextUnformatted("Choose a project texture or drop one from the Content Browser");
            ImGui::EndTooltip();
        }
        if (!reference.subtitle.empty())
        {
            const ImVec2 textMin = ImGui::GetCursorScreenPos();
            const float available = (std::max)(1.f, ImGui::GetContentRegionAvail().x);
            ImGui::Dummy({1.f, font});
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
            ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), textMin, {textMin.x + available, textMin.y + font},
                                      textMin.x + available, reference.subtitle.data(), reference.subtitle.data() + reference.subtitle.size(), nullptr);
            ImGui::PopStyleColor();
        }
        const std::filesystem::path selected = assets.textures.selected ? assets.textures.selected() : std::filesystem::path{};
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImGui::GetStyle().ItemInnerSpacing);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {buttonPadding, ImGui::GetStyle().FramePadding.y});
        ImGui::BeginDisabled(selected.empty());
        if (EditorIcons::ToolButton("##UseSelected", EditorIcons::Icon::Back, nullptr, "Use selected texture from Content Browser"))
        { edit = {TextureEditAction::Assign, selected.generic_u8string()}; }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!assets.reveal || reference.target.empty());
        if (EditorIcons::ToolButton("##Browse", EditorIcons::Icon::Search, nullptr, "Locate in Content Browser"))
        { assets.reveal(reference.target); }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!hasOverride);
        if (EditorIcons::ToolButton("Reset", EditorIcons::Icon::Refresh, nullptr, "Restore inherited texture"))
        { edit.action = TextureEditAction::Reset; }
        ImGui::EndDisabled();
        ImGui::PopStyleVar(2);
        ImGui::EndGroup();
        if (channelName) { ImGui::PopID(); }
        return edit;
    }
}
