#pragma once
#include "Rendering/Shader/ShaderParameters.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace MIKU
{
    inline const char* TextureFallbackLabel(TextureFallback fallback)
    {
        switch (fallback)
        {
        case TextureFallback::Normal: return "Flat normal";
        case TextureFallback::Gray: return "Gray";
        case TextureFallback::Black: return "Black";
        default: return "White";
        }
    }

    struct TextureThumbnailSource
    {
        std::filesystem::path file;
        std::shared_ptr<const std::vector<std::uint8_t>> embedded;

        bool operator<(const TextureThumbnailSource& other) const
        {
            if (file != other.file) { return file < other.file; }
            return embedded.owner_before(other.embedded);
        }
    };

    struct TextureThumbnail
    {
        enum class State { Loading, Image, Solid, Unavailable, Mixed };
        State state = State::Loading;
        ImTextureRef image;
        float aspect = 1.f;

        ImU32 color = IM_COL32_WHITE;

        static TextureThumbnail Fallback(TextureFallback fallback)
        {
            TextureThumbnail result{State::Solid};
            switch (fallback)
            {
            case TextureFallback::Normal: result.color = IM_COL32(128, 128, 255, 255); break;
            case TextureFallback::Gray: result.color = IM_COL32(128, 128, 128, 255); break;
            case TextureFallback::Black: result.color = IM_COL32_BLACK; break;
            case TextureFallback::White: break;
            }
            return result;
        }
    };

    using TextureThumbnailLookup = std::function<TextureThumbnail(const TextureThumbnailSource&)>;
    using AssetReveal = std::function<void(const std::filesystem::path&)>;

    struct TextureBrowserActions
    {
        std::function<const std::vector<std::filesystem::path>&()> list;
        std::function<std::filesystem::path()> selected;
        AssetReveal open;
        std::function<void(const TextureThumbnailSource&, const std::filesystem::path&)> openEmbedded;
    };

    struct TextureReference
    {
        TextureThumbnailSource source;
        std::filesystem::path target;
        std::string name;
        std::string_view subtitle;
        bool mixed = false;
        TextureFallback fallback = TextureFallback::White;
    };

    inline bool CanOpenTexture(const TextureReference& reference, const TextureBrowserActions& browser)
    {
        return !reference.mixed && !reference.target.empty() &&
               (reference.source.embedded ? static_cast<bool>(browser.openEmbedded) : static_cast<bool>(browser.open));
    }

    inline void OpenTextureReference(const TextureReference& reference, const TextureBrowserActions& browser)
    {
        if (reference.source.embedded) { browser.openEmbedded(reference.source, reference.target); }
        else { browser.open(reference.target); }
    }

    // Paint over the previous item when a control already supplies the hit target.
    inline void PaintTextureThumbnail(const TextureThumbnail& thumbnail, ImVec2 origin, float size)
    {
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        const ImVec2 end{origin.x + size, origin.y + size};
        const ImVec2 center{origin.x + size * .5f, origin.y + size * .5f};
        draw.AddRectFilled(origin, end, ImGui::GetColorU32(ImGuiCol_FrameBg), 2.f);
        if (thumbnail.state == TextureThumbnail::State::Solid)
        {
            draw.AddRectFilled({origin.x + 1, origin.y + 1}, {end.x - 1, end.y - 1}, thumbnail.color, 2.f);
        }
        else if (thumbnail.state == TextureThumbnail::State::Image)
        {
            const float side = size - 2.f;
            const float width = (std::min)(side, side * thumbnail.aspect);
            const float height = width / thumbnail.aspect;
            const ImVec2 topLeft{center.x - width * .5f, center.y - height * .5f};
            const ImVec2 bottomRight{center.x + width * .5f, center.y + height * .5f};
            ImGui::RenderColorRectWithAlphaCheckerboard(&draw, topLeft, bottomRight, 0, side * .2f, {0.f, 0.f});
            draw.AddImage(thumbnail.image, topLeft, bottomRight);
        }
        else
        {
            const char* symbol = thumbnail.state == TextureThumbnail::State::Mixed ? "–" :
                                 thumbnail.state == TextureThumbnail::State::Unavailable ? "?" : "…";
            const ImVec2 text = ImGui::CalcTextSize(symbol);
            draw.AddText({center.x - text.x * .5f, center.y - text.y * .5f},
                         ImGui::GetColorU32(ImGuiCol_TextDisabled), symbol);
        }
        draw.AddRect(origin, end, ImGui::GetColorU32(ImGuiCol_Border), 2.f);
    }

    inline void DrawTextureTooltipPreview(const TextureThumbnail& thumbnail)
    {
        if (thumbnail.state != TextureThumbnail::State::Image && thumbnail.state != TextureThumbnail::State::Solid) { return; }
        const ImVec2 viewport = ImGui::GetWindowViewport()->WorkSize;
        const float side = (std::min)({ImGui::GetFontSize() * 12.f, viewport.x * .6f, viewport.y * .45f});
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        ImGui::Dummy({side, side});
        PaintTextureThumbnail(thumbnail, origin, side);
    }

    // The image and its name are one reference. Drop targets and picker buttons belong to the caller.
    inline void DrawTextureReference(const char* id, const TextureReference& reference, const TextureThumbnailLookup& thumbnails,
                                     const AssetReveal& reveal, float width, const TextureBrowserActions* browser = nullptr,
                                     float imageSize = 0.f, const char* editHint = nullptr)
    {
        const bool link = reveal && !reference.target.empty();
        const bool canOpen = browser && CanOpenTexture(reference, *browser);
        const float height = imageSize > 0.f ? imageSize : ImGui::GetFontSize() * 4.f;
        const float side = (std::min)(height, (std::max)(3.f, width));
        const bool pressed = ImGui::InvisibleButton(id, {(std::max)(1.f, width), height}, ImGuiButtonFlags_EnableNav);
        if (pressed)
        {
            const ImGuiID idPressed = ImGui::GetItemID();
            const ImGuiID lastTexture = ImHashStr("##LastTextureClick", 0, ImGui::GetCurrentWindow()->ID);
            ImGuiStorage* storage = ImGui::GetStateStorage();
            const bool mouseRelease = ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Left);
            const bool openOnRelease = canOpen && mouseRelease && ImGui::GetIO().MouseClickedLastCount[ImGuiMouseButton_Left] == 2 &&
                static_cast<ImGuiID>(storage->GetInt(lastTexture)) == idPressed;
            storage->SetInt(lastTexture, mouseRelease ? static_cast<int>(idPressed) : 0);
            if (openOnRelease) { OpenTextureReference(reference, *browser); }
            else if (link) { reveal(reference.target); }
        }
        if (!ImGui::IsItemVisible()) { return; }
        const ImVec2 start = ImGui::GetItemRectMin(), end = ImGui::GetItemRectMax();
        TextureThumbnail thumbnail;
        if (reference.mixed) { thumbnail.state = TextureThumbnail::State::Mixed; }
        else if (reference.source.file.empty() && !reference.source.embedded) { thumbnail = TextureThumbnail::Fallback(reference.fallback); }
        else if (thumbnails) { thumbnail = thumbnails(reference.source); }
        PaintTextureThumbnail(thumbnail, start, side);
        const float x = start.x + side + ImGui::GetStyle().ItemInnerSpacing.x;
        if (end.x > x)
        {
            const float y = start.y + (height - ImGui::GetFontSize() * (reference.subtitle.empty() ? 1.f : 2.f)) * .5f;
            ImDrawList* draw = ImGui::GetWindowDrawList();
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(link && ImGui::IsItemHovered() ? ImGuiCol_TextLink : ImGuiCol_Text));
            ImGui::RenderTextEllipsis(draw, {x, y}, end, end.x, reference.name.c_str(), nullptr, nullptr);
            ImGui::PopStyleColor();
            if (!reference.subtitle.empty())
            {
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
                ImGui::RenderTextEllipsis(draw, {x, y + ImGui::GetFontSize()}, end, end.x, reference.subtitle.data(),
                                          reference.subtitle.data() + reference.subtitle.size(), nullptr);
                ImGui::PopStyleColor();
            }
        }
        if (link && ImGui::IsItemHovered()) { ImGui::SetMouseCursor(ImGuiMouseCursor_Hand); }
        if (ImGui::BeginItemTooltip())
        {
            DrawTextureTooltipPreview(thumbnail);
            ImGui::TextUnformatted(reference.name.c_str());
            if (link)
            {
                ImGui::TextUnformatted(reference.target.generic_u8string().c_str());
                ImGui::TextDisabled("Click to locate%s", canOpen ? "  /  Double-click to open" : "");
            }
            else if (reference.mixed) { ImGui::TextDisabled("The selected meshes use different textures."); }
            else if (reference.source.file.empty() && !reference.source.embedded) { ImGui::TextDisabled("Built-in texture"); }
            if (editHint) { ImGui::TextDisabled("%s", editHint); }
            ImGui::EndTooltip();
        }
    }
}
