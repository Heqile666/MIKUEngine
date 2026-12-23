#include "Foundation/Mathematics/MathUtility.h"
#include "AssetBrowser.h"
#include "Editor/Thumbnails/MeshThumbnailLoader.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/DdsTexture.h"
#include "Framework/UI/AssetDragDrop.h"
#include "Editor/Workspace/WorkspacePanels.h"
#include <imgui_internal.h>
#include "Editor/Workspace/EditorSession.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/Log/Log.h"
#include "Framework/UI/EditorTheme.h"
#include "Framework/UI/EditorImages.h"
#include "Rendering/Renderer/Renderer.h"
#include "Editor/AssetTools/ProjectContent.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <utility>

namespace MIKU
{
    namespace fs = std::filesystem;

    namespace
    {
        using EditorIcons::Icon;

        bool IconButton(const char* tooltip, Icon icon, bool selected = false)
        {
            const float size = ImGui::GetFrameHeight();
            ImGui::PushStyleColor(ImGuiCol_Button, selected ? ImGui::GetStyleColorVec4(ImGuiCol_Header) : ImVec4(0, 0, 0, 0));
            ImGui::PushID(tooltip);
            const bool pressed = ImGui::Button("##Action", {size, size});
            ImGui::PopID();
            ImGui::PopStyleColor();
            const ImVec2 a = ImGui::GetItemRectMin();
            EditorIcons::Draw(*ImGui::GetWindowDrawList(), icon, {a.x + size * 0.5f, a.y + size * 0.5f},
                              ImGui::GetFontSize(), ImGui::GetColorU32(selected ? ImGuiCol_NavCursor : ImGuiCol_Text));
            ImGui::SetItemTooltip("%s", tooltip);
            return pressed;
        }

        void DrawName(ImDrawList& draw, ImVec2 pos, float width, const std::string& name)
        {
            if (width <= 0.0f) { return; }
            const ImU32 text = ImGui::GetColorU32(ImGuiCol_Text);
            if (ImGui::CalcTextSize(name.c_str()).x <= width) { draw.AddText(pos, text, name.c_str()); return; }
            const float ellipsis = ImGui::CalcTextSize("…").x;
            if (width < ellipsis) { return; }
            const char* end = name.data();
            const ImVec2 measured = ImGui::GetFont()->CalcTextSizeA(ImGui::GetFontSize(),
                width - ellipsis, 0.0f, name.data(), name.data() + name.size(), &end);
            draw.AddText(pos, text, name.data(), end);
            draw.AddText({pos.x + measured.x, pos.y}, text, "…");
        }
    }

    AssetBrowser::AssetBrowser(const fs::path& contentDirectory, EditorImages& images, Renderer& renderer, EditorSceneDocument& document,
                               EditorSession& session, void* owner)
        : content(contentDirectory, renderer.shaderDirectory), document(document), session(session), owner(owner), images(images), preview(images, renderer)
    {
        std::error_code ec;
        root = fs::canonical(contentDirectory, ec);
        if (ec) { Log::Error("Cannot resolve the project content directory: " + contentDirectory.u8string(), &error); }
        directory = root;
        const std::optional<ProjectDescriptor> project = root.empty() ? std::nullopt : ProjectDescriptor::FindOwner(root);
        favoritesFile = (project ? project->rootDirectory : root.parent_path()) / "Saved" / "ContentFavorites.json";
        LoadFavorites();
    }

    AssetBrowser::~AssetBrowser()
    {
        for (const ThumbnailCache::value_type& entry : thumbnails) { images.ReleaseImage(entry.second.image); }
    }

    bool AssetBrowser::Contains(const fs::path& path) const
    {
        const fs::path relative = path.lexically_relative(root);
        return !relative.empty() && !relative.is_absolute() && *relative.begin() != "..";
    }

    AssetFileKind AssetBrowser::FileKind(const fs::path& file) const
    {
        return GetAssetFileKind(file);
    }

    const std::vector<AssetBrowser::Entry>& AssetBrowser::ReadDirectory(const fs::path& path)
    {
        const std::pair<DirectoryCache::iterator, bool> insertion = directories.try_emplace(path);
        std::vector<Entry>& items = insertion.first->second;
        if (!insertion.second) { return items; }
        std::error_code iterationError;
        for (fs::directory_iterator it(path, fs::directory_options::skip_permission_denied, iterationError), end;
             !iterationError && it != end; it.increment(iterationError))
        {
            const fs::directory_entry& item = *it;
            std::error_code ec;
            const fs::path resolved = fs::canonical(item.path(), ec);
            if (ec || !Contains(resolved)) { continue; }
            const bool folder = item.is_directory(ec);
            // Directory aliases can lead back to an ancestor. Navigate their real location in the tree.
            if (ec || (folder && resolved != item.path()) || (!folder && !item.is_regular_file(ec))) { continue; }
            const AssetFileKind kind = folder ? AssetFileKind::Folder : FileKind(resolved);
            items.push_back({resolved, item.path().filename().u8string(), kind});
        }
        if (iterationError) { error = iterationError.message(); }
        std::sort(items.begin(), items.end(), [](const Entry& a, const Entry& b) {
            if ((a.kind == AssetFileKind::Folder) != (b.kind == AssetFileKind::Folder)) { return a.kind == AssetFileKind::Folder; }
            if (a.displayName != b.displayName) { return a.displayName < b.displayName; }
            return a.path < b.path;
        });
        return items;
    }

    fs::path AssetBrowser::ResolveDirectory(const fs::path& folder) const
    {
        std::error_code ec;
        const fs::path resolved = fs::canonical(folder.is_absolute() ? folder : root / folder, ec);
        if (ec || !Contains(resolved) || !fs::is_directory(resolved, ec)) { return {}; }
        return resolved;
    }

    void AssetBrowser::EnterDirectory(const fs::path& folder)
    {
        directory = folder;
        filter.Clear();
        revealDirectory = true;
    }

    bool AssetBrowser::BrowseDirectory(const fs::path& folder)
    {
        const fs::path resolved = ResolveDirectory(folder);
        if (resolved.empty()) { return false; }
        if (resolved != directory)
        {
            directoryHistory.Visit(directory);
            EnterDirectory(resolved);
        }
        return true;
    }

    void AssetBrowser::NavigateHistory(ContentDirectoryHistory::Direction direction)
    {
        const fs::path target = directoryHistory.Move(direction, directory, [this](const fs::path& entry)
        {
            return ResolveDirectory(entry) == entry;
        });
        if (!target.empty())
        {
            EnterDirectory(target);
            SelectPath(target, AssetFileKind::Folder);
            error.clear();
        }
    }

    bool AssetBrowser::Select(const fs::path& asset)
    {
        return SelectEntry(asset, true);
    }

    bool AssetBrowser::OpenAsset(const fs::path& asset)
    {
        if (!SelectEntry(asset, false)) { return false; }
        if (selectedKind == AssetFileKind::Animation) { animationToOpen = selection; }
        else if (selectedKind == AssetFileKind::Map) { sceneToOpen = selection; }
        else if (selectedKind != AssetFileKind::Folder) { preview.Open(selection, selectedKind); }
        return true;
    }

    void AssetBrowser::ShowViewer()
    {
        if (!selection.empty() && selection != directory && selection != preview.GetSourceFile()) { Select(selection); }
        else { preview.Show(); }
    }

    fs::path AssetBrowser::GetSelectedTexture() const
    {
        return GetSelectedAsset(AssetFileKind::Texture);
    }

    fs::path AssetBrowser::GetSelectedAsset(AssetFileKind kind) const
    {
        if (selection.empty() || selection == directory || selectedKind != kind) { return {}; }
        return selection.lexically_relative(root);
    }

    void AssetBrowser::SelectPath(const fs::path& asset, AssetFileKind kind)
    {
        selection = asset;
        selectedKind = kind;
    }

    void AssetBrowser::OpenEmbeddedTexture(const TextureThumbnailSource& source, const fs::path& model)
    {
        if (source.embedded && SelectEntry(model, false)) { preview.OpenEmbeddedTexture(source, selection); }
    }

    bool AssetBrowser::SelectEntry(const fs::path& asset, bool openViewer)
    {
        std::error_code ec;
        const fs::path resolved = fs::canonical(asset.is_absolute() ? asset : root / asset, ec);
        if (ec || !Contains(resolved)) { return Log::Error("Asset is outside or missing from project content: " + asset.u8string(), &error); }
        const bool isDirectory = fs::is_directory(resolved, ec);
        const fs::path parent = isDirectory ? resolved : resolved.parent_path();
        if (!BrowseDirectory(parent)) { return Log::Error("Cannot browse the asset directory", &error); }
        const AssetFileKind kind = isDirectory ? AssetFileKind::Folder : FileKind(resolved);
        SelectPath(resolved, kind);
        if (!isDirectory && openViewer) { preview.Open(resolved, kind); }
        return true;
    }

    void AssetBrowser::DrawFolder(const fs::path& path, fs::path& requested)
    {
        const std::vector<Entry>& entries = ReadDirectory(path);
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_OpenOnArrow;
        if (path == root) { flags |= ImGuiTreeNodeFlags_DefaultOpen; }
        if (path == directory) { flags |= ImGuiTreeNodeFlags_Selected; }
        const bool leaf = entries.empty() || entries.front().kind != AssetFileKind::Folder;
        if (leaf) { flags |= ImGuiTreeNodeFlags_Leaf; }
        const fs::path relative = directory.lexically_relative(path);
        if (revealDirectory && path != directory && !relative.empty() && *relative.begin() != "..")
        { ImGui::SetNextItemOpen(true); }
        const ImVec2 origin = ImGui::GetCursorScreenPos();
        const std::string id = path.u8string();
        const bool expanded = ImGui::TreeNodeEx(id.c_str(), flags, " ");
        const bool clicked = ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen();
        const ImVec2 rowEnd = ImGui::GetItemRectMax();
        const ImVec2 rowStart = ImGui::GetItemRectMin();
        const float font = ImGui::GetFontSize();
        const float left = origin.x + ImGui::GetTreeNodeToLabelSpacing();
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        EditorIcons::Draw(draw, Icon::Folder, {left + font * 0.5f, (rowStart.y + rowEnd.y) * 0.5f},
                          font, GetAssetAppearance(AssetFileKind::Folder).color);
        const float labelX = left + font * 1.1f;
        if (rowEnd.x > labelX)
        { DrawName(draw, {labelX, (rowStart.y + rowEnd.y - font) * 0.5f}, rowEnd.x - labelX, path.filename().u8string()); }
        ImGui::SetItemTooltip("%s", id.c_str());
        if (revealDirectory && path == directory) { ImGui::SetScrollHereY(0.5f); }
        if (clicked) { requested = path; }
        if (ImGui::BeginPopupContextItem())
        {
            DrawLocationActions(path, true);
            ImGui::EndPopup();
        }
        if (!expanded) { return; }
        for (const Entry& entry : entries)
        {
            if (entry.kind != AssetFileKind::Folder) { break; }
            DrawFolder(entry.path, requested);
        }
        ImGui::TreePop();
    }

    void AssetBrowser::FinishThumbnail()
    {
        using namespace std::chrono_literals;
        if (!loading.valid() || loading.wait_for(0s) == std::future_status::timeout) { return; }
        const ThumbnailData data = loading.get();
        if (!loadingSource) { return; }
        constexpr size_t cacheLimit = 64;
        while (thumbnails.size() >= cacheLimit)
        {
            ThumbnailCache::iterator oldest = std::min_element(thumbnails.begin(), thumbnails.end(),
                [](const ThumbnailCache::value_type& a, const ThumbnailCache::value_type& b) { return a.second.lastUsed < b.second.lastUsed; });
            if (oldest->second.lastUsed >= ImGui::GetFrameCount() - 1) { break; }
            images.ReleaseImage(oldest->second.image);
            thumbnails.erase(oldest);
        }
        Thumbnail& item = thumbnails[*loadingSource];
        loadingSource.reset();
        item.lastUsed = ImGui::GetFrameCount();
        if (const MeshThumbnailGeometry* mesh = std::get_if<MeshThumbnailGeometry>(&data))
        {
            constexpr uint32 meshPreviewSize = 256;
            item.image = images.CreateMeshThumbnail(*mesh, meshPreviewSize);
            if (item.image.GetTexID() == ImTextureID_Invalid) { error = "Cannot render mesh thumbnail."; }
            return;
        }
        if (const auto* texture = std::get_if<TextureSource>(&data))
        {
            item.image = images.CreateTextureThumbnail(*texture);
            if (item.image.GetTexID() == ImTextureID_Invalid) { error = "Cannot upload DDS thumbnail."; }
            item.aspect = texture->height == 1 && texture->width > 1 ? 2.f : float(texture->width) / texture->height;
            return;
        }
        const CpuThumbnail& cpu = std::get<CpuThumbnail>(data);
        if (!cpu.error.empty()) { error = cpu.error; }
        if (!cpu.rgba.empty())
        {
            item.image = images.CreateImage(cpu.rgba.data(), cpu.width, cpu.height);
            if (item.image.GetTexID() == ImTextureID_Invalid) { error = "Cannot upload asset thumbnail."; }
            // Make one-row lookup textures readable without altering the source pixels.
            item.aspect = cpu.originalHeight == 1 && cpu.originalWidth > 1 ? 2.f : float(cpu.width) / cpu.height;
        }
    }

    const AssetBrowser::Thumbnail* AssetBrowser::RequestThumbnail(const TextureThumbnailSource& source)
    {
        const ThumbnailCache::iterator it = thumbnails.find(source);
        if (it != thumbnails.end()) { it->second.lastUsed = ImGui::GetFrameCount(); return &it->second; }
        if (!loading.valid())
        {
            loadingSource = source;
            loading = std::async(std::launch::async, [source]() -> ThumbnailData {
                constexpr int textureThumbnailExtent = 256;
                if (source.embedded) { return CpuThumbnail::FromImage(DecodedImage(source.embedded->data(), source.embedded->size()), textureThumbnailExtent); }
                const AssetFileKind kind = GetAssetFileKind(source.file);
                if (HasMeshPreview(kind))
                {
                    CpuThumbnail failure;
                    std::optional<MeshThumbnailGeometry> mesh = LoadMeshThumbnailGeometry(source.file, &failure.error);
                    if (mesh) { return std::move(*mesh); }
                    return failure;
                }
                if (AssetFileExtensions::Equals(source.file.extension().u8string(), AssetFileExtensions::Dds))
                {
                    if (auto mip = LoadDdsThumbnail(source.file, textureThumbnailExtent)) { return std::move(*mip); }
                }
                return CpuThumbnail::Load(source.file, textureThumbnailExtent);
            });
        }
        return nullptr;
    }

    TextureThumbnail AssetBrowser::GetTextureThumbnail(const TextureThumbnailSource& source)
    {
        if (source.file.empty() && !source.embedded) { return {TextureThumbnail::State::Unavailable}; }
        const TextureThumbnailSource key{source.embedded ? fs::path{} : (root / source.file).lexically_normal(), source.embedded};
        const Thumbnail* item = RequestThumbnail(key);
        if (!item) { return {}; }
        if (item->image.GetTexID() == ImTextureID_Invalid) { return {TextureThumbnail::State::Unavailable}; }
        return {TextureThumbnail::State::Image, item->image, item->aspect};
    }

    bool AssetBrowser::DrawTile(const Entry& entry, float rowSpace)
    {
        const float font = ImGui::GetFontSize();
        const float width = Math::Max(1.0f, ImGui::GetContentRegionAvail().x);
        const bool showType = rowSpace >= font * 3.8f;
        const float captionHeight = font * (showType ? 2.45f : 1.45f);
        const float artHeight = std::clamp(width * .88f, font * 1.2f, Math::Max(font * 1.2f, rowSpace - captionHeight));
        const float height = artHeight + captionHeight;
        const bool selected = entry.path == selection;
        const bool pressed = ImGui::InvisibleButton("##Asset", {width, height}, ImGuiButtonFlags_EnableNav);
        if (!ImGui::IsItemVisible()) { return pressed; }

        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const AssetAppearance style = GetAssetAppearance(entry.kind);
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        const bool hovered = ImGui::IsItemHovered();
        const float rounding = ImGui::GetStyle().FrameRounding;
        draw.AddRectFilled(a, b, ImGui::GetColorU32(selected ? ImGuiCol_Header : hovered ? ImGuiCol_HeaderHovered : ImGuiCol_Button), rounding);
        const ImVec2 artEnd{b.x - 1, a.y + artHeight};
        draw.AddRectFilled({a.x + 1, a.y + 1}, artEnd, ImGui::GetColorU32(ImGuiCol_FrameBg), rounding, ImDrawFlags_RoundCornersTop);
        const ImVec2 center{a.x + width * 0.5f, a.y + artHeight * 0.5f};
        const Thumbnail* thumbnail = (entry.kind == AssetFileKind::Texture || HasMeshPreview(entry.kind))
                                  ? RequestThumbnail({entry.path, {}}) : nullptr;
        const TextureThumbnail art = thumbnail ? TextureThumbnail{TextureThumbnail::State::Image, thumbnail->image, thumbnail->aspect} :
            IsMaterialKind(entry.kind) ? preview.GetMaterialThumbnail(root, entry.path) : TextureThumbnail{};
        if (art.image.GetTexID() != ImTextureID_Invalid)
        {
            const float imageWidth = Math::Max(1.0f, Math::Min(width - 4, (artHeight - 4) * art.aspect));
            const float imageHeight = imageWidth / art.aspect;
            draw.AddImage(art.image, {center.x - imageWidth/2, center.y - imageHeight/2},
                          {center.x + imageWidth/2, center.y + imageHeight/2});
        }
        else { EditorIcons::Draw(draw, style.icon, center, font * 1.8f, style.color); }
        draw.AddLine({a.x + 1, artEnd.y}, {b.x - 1, artEnd.y}, style.color, Math::Max(1.0f, font / 9));
        const float pad = font * .45f;
        ImGui::PushFont(GetEditorHeadingFont(), 0.f);
        DrawName(draw, {a.x + pad, artEnd.y + font * .16f}, width - pad * 2, entry.displayName);
        ImGui::PopFont();
        if (showType)
        {
            draw.PushClipRect(a, b, true);
            draw.AddText(ImGui::GetFont(), font * .84f, {a.x + pad, b.y - font * 1.01f},
                         ImGui::GetColorU32(ImGuiCol_TextDisabled), style.label);
            draw.PopClipRect();
        }
        if (selected || ImGui::IsItemFocused()) { draw.AddRect(a, b, ImGui::GetColorU32(ImGuiCol_NavCursor), rounding); }
        if (ImGui::BeginItemTooltip())
        {
            ImGui::TextUnformatted(entry.path.lexically_relative(root).generic_u8string().c_str());
            ImGui::EndTooltip();
        }
        return pressed;
    }

    bool AssetBrowser::DrawRow(const Entry& entry)
    {
        const float font = ImGui::GetFontSize();
        const AssetAppearance look = GetAssetAppearance(entry.kind);
        const bool selected = entry.path == selection;
        const bool pressed = ImGui::Selectable("##Asset", selected, ImGuiSelectableFlags_None, {0, font * 1.5f});
        if (!ImGui::IsItemVisible()) { return pressed; }
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
        const float centerY = (a.y + b.y) * 0.5f;
        EditorIcons::Draw(draw, look.icon, {a.x + font * 0.9f, centerY}, font * 1.05f, look.color);
        float right = b.x - font * 0.45f;
        if (entry.kind == AssetFileKind::Folder)
        {
            EditorIcons::Draw(draw, Icon::ChevronRight, {right - font * 0.4f, centerY},
                              font * 0.65f, ImGui::GetColorU32(ImGuiCol_TextDisabled));
            right -= font * 1.2f;
        }
        else if (b.x - a.x > font * 20.0f)
        {
            right -= font * 5.5f;
            draw.AddText(ImGui::GetFont(), font * .84f, {right, centerY - font * .42f},
                         ImGui::GetColorU32(ImGuiCol_TextDisabled), look.label);
            right -= font;
        }
        const float labelX = a.x + font * 1.9f;
        ImGui::PushFont(GetEditorHeadingFont(), 0.f);
        DrawName(draw, {labelX, centerY - font * 0.5f}, right - labelX, entry.displayName);
        ImGui::PopFont();
        if (ImGui::BeginItemTooltip())
        {
            ImGui::TextUnformatted(entry.path.lexically_relative(root).generic_u8string().c_str());
            ImGui::EndTooltip();
        }
        return pressed;
    }

    void AssetBrowser::DrawDragSource(const Entry& entry)
    {
        if (!ImGui::IsItemActive() || !ImGui::IsMouseDragging(ImGuiMouseButton_Left)) { return; }
        const char* payload = nullptr;
        switch (entry.kind)
        {
        case AssetFileKind::AudioLibrary:
        case AssetFileKind::Wave: payload = AudioAssetPayloadType; break;
        case AssetFileKind::SecondaryMotion: payload = MotionPresetPayloadType; break;
        case AssetFileKind::Animation:
        case AssetFileKind::MmdMotion: payload = AnimationAssetPayloadType; break;
        case AssetFileKind::Texture: payload = TextureAssetPayloadType; break;
        case AssetFileKind::Buffer: payload = BufferAssetPayloadType; break;
        case AssetFileKind::PostProcessMaterial: payload = PostProcessMaterialPayloadType; break;
        case AssetFileKind::Material: payload = MaterialAssetPayloadType; break;
        case AssetFileKind::Mesh: payload = MeshAssetPayloadType; break;
        case AssetFileKind::Shader: payload = ShaderAssetPayloadType; break;
        default: return;
        }
        const std::string key = entry.path.lexically_relative(root).generic_u8string();
        DrawAssetDragSource(payload, key, entry.displayName.c_str());
    }

    void AssetBrowser::HandleEntryClick(const Entry& entry, bool pressed, fs::path& requested)
    {
        const bool doubleClick = selection == entry.path && ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
        const bool openFromKeyboard = ImGui::IsItemFocused() &&
            (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
        if (doubleClick || openFromKeyboard || (pressed && entry.kind == AssetFileKind::Folder)) { requested = entry.path; }
        else if (pressed)
        {
            SelectPath(entry.path, entry.kind);
            if (AssetFileExtensions::IsShader(entry.path.extension().u8string()))
            {
                preview.Open(entry.path, entry.kind);
            }
            else if (entry.kind == AssetFileKind::Animation && preview.IsOpen() && preview.GetFile() != entry.path)
            {
                preview.Open(entry.path, entry.kind, false);
            }
        }
    }

    int AssetBrowser::DrawEntries(fs::path& requested)
    {
        const std::vector<Entry>& entries = VisibleEntries();
        int matches = 0;
        const float font = ImGui::GetFontSize();
        const float tileWidth = font * (6.0f + 2.75f * session.contentThumbnailSize);
        const int columns = std::clamp(int(ImGui::GetContentRegionAvail().x / tileWidth), 1, 24);
        if (tileView)
        {
            // Use the pane's visible height even when it contains several scrollable rows.
            const float rowSpace = ImGui::GetWindowHeight() - font * 0.55f;
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, {font * 0.25f, font * 0.25f});
            if (ImGui::BeginTable("##Thumbnails", columns, ImGuiTableFlags_SizingStretchSame | ImGuiTableFlags_NoPadOuterX))
            {
                for (const Entry& entry : entries)
                {
                    if (!PassesFilter(entry)) { continue; }
                    ++matches;
                    ImGui::TableNextColumn();
                    ImGui::PushID(entry.path.u8string().c_str());
                    HandleEntryClick(entry, DrawTile(entry, rowSpace), requested);
                    ScrollToSelection(entry);
                    DrawDragSource(entry);
                    DrawItemMenu(entry);
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            ImGui::PopStyleVar();
        }
        else
        {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0, 0});
            for (const Entry& entry : entries)
            {
                if (!PassesFilter(entry)) { continue; }
                ++matches;
                ImGui::PushID(entry.path.u8string().c_str());
                HandleEntryClick(entry, DrawRow(entry), requested);
                ScrollToSelection(entry);
                DrawDragSource(entry);
                DrawItemMenu(entry);
                ImGui::PopID();
            }
            ImGui::PopStyleVar();
        }
        if (!matches)
        {
            const bool filtered = filter.IsActive() || kindFilter >= 0 || favoritesOnly;
            ImGui::TextDisabled(filtered ? "No matching files or folders" : "Empty folder");
        }
        return matches;
    }

    bool AssetBrowser::SaveShader(const fs::path& file)
    {
        bool saved = false;
        const bool compiled = preview.SaveShader(document, file, saved);
        if (saved)
        {
            preview.InvalidateMaterialThumbnails();
            // The shader target, and thus its asset filter and drag payload, may have changed.
            if (selection == file) { selectedKind = FileKind(file); }
            indexed = false;
            index.clear();
            assetsByKind.clear();
            directories.erase(file.parent_path());
        }
        return compiled;
    }

    void AssetBrowser::Refresh()
    {
        preview.InvalidateMaterialThumbnails();
        indexed = false;
        index.clear();
        assetsByKind.clear();
        directories.clear();
        loadingSource.reset();
        for (const ThumbnailCache::value_type& entry : thumbnails) { images.ReleaseImage(entry.second.image); }
        thumbnails.clear();
        error.clear();
        std::error_code ec;
        while (directory != root && !fs::is_directory(directory, ec))
        {
            directory = directory.parent_path();
            revealDirectory = true;
        }
        if (!selection.empty() && fs::canonical(selection, ec) != selection)
        {
            preview.Clear();
            selection.clear();
        }
        else if (!selection.empty()) { SelectPath(selection, selection == directory ? AssetFileKind::Folder : FileKind(selection)); }
    }

    void AssetBrowser::DrawNavigation(WorkspacePanels& panels, fs::path& requested)
    {
        using Direction = ContentDirectoryHistory::Direction;
        const float font = ImGui::GetFontSize();
        const float button = ImGui::GetFrameHeight();
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        const float width = ImGui::GetContentRegionAvail().x;
        const float right = ImGui::GetCursorPosX() + width;
        const bool wide = width >= font * 38.f;
        const bool labels = width >= font * 17.f;
        if (EditorIcons::ToolButton("##CreateAsset", Icon::Add, labels ? "Add" : nullptr,
                                    wide ? "Create an asset or folder" : "Create or import an asset", true))
        { ImGui::OpenPopup("Add to Content"); }
        if (ImGui::BeginPopup("Add to Content"))
        {
            DrawCreateActions(!wide);
            ImGui::EndPopup();
        }
        if (wide)
        {
            ImGui::SameLine();
            if (EditorIcons::ToolButton("##ImportAsset", Icon::Import, "Import", "Import into the current folder")) { ImportAsset(); }
        }
        ImGui::SameLine(0, gap * 2.f);
        ImGui::BeginDisabled(!directoryHistory.CanMove(Direction::Back));
        if (IconButton("Back", Icon::Back)) { NavigateHistory(Direction::Back); }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(!directoryHistory.CanMove(Direction::Forward));
        if (IconButton("Forward", Icon::Forward)) { NavigateHistory(Direction::Forward); }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(directory == root);
        if (IconButton("Parent folder", Icon::Up)) { requested = directory.parent_path(); }
        ImGui::EndDisabled();

        const char* dockCaption = wide && !panels.contentDocked ? "Dock in Layout" : nullptr;
        const float dockWidth = font + ImGui::GetStyle().FramePadding.x * 2 +
            (dockCaption ? ImGui::CalcTextSize(dockCaption).x + ImGui::GetStyle().ItemInnerSpacing.x : 0.f);
        const float toolsWidth = button + gap + dockWidth;
        const float consumed = ImGui::GetItemRectMax().x - ImGui::GetWindowPos().x + gap;
        if (consumed + font * 5.f + toolsWidth <= right) { ImGui::SameLine(); }
        DrawBreadcrumbs(std::max(1.f, right - ImGui::GetCursorPosX() - gap - toolsWidth), requested);
        ImGui::SameLine(right - toolsWidth, 0);
        if (IconButton("View settings", Icon::Settings)) { ImGui::OpenPopup("View settings"); }
        DrawViewSettings();
        ImGui::SameLine();
        if (EditorIcons::ToolButton("##ContentDockMode", Icon::PanelBottom, dockCaption,
            panels.contentDocked ? "Use as Content Drawer" : "Dock in Layout"))
        { panels.SetContentDocked(!panels.contentDocked); }
    }

    void AssetBrowser::DrawBreadcrumbs(float width, fs::path& requested)
    {
        const float font = ImGui::GetFontSize();
        const float button = ImGui::GetFrameHeight();
        const float gap = ImGui::GetStyle().ItemSpacing.x;
        std::vector<fs::path> crumbs;
        for (fs::path path = directory; path != root; path = path.parent_path()) { crumbs.push_back(path); }
        crumbs.push_back(root);
        std::reverse(crumbs.begin(), crumbs.end());
        const ImVec2 padding = ImGui::GetStyle().FramePadding;
        float crumbWidth = 0;
        for (const fs::path& path : crumbs)
        {
            crumbWidth += ImGui::CalcTextSize(path.filename().u8string().c_str()).x + padding.x * 2 + gap;
        }
        crumbWidth += static_cast<float>(crumbs.size() - 1) * (font * 0.8f + gap);
        bool openPicker = false;
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        if (crumbWidth <= width)
        {
            for (size_t i = 0; i < crumbs.size(); ++i)
            {
                if (i)
                {
                    ImGui::SameLine();
                    const ImVec2 start = ImGui::GetCursorScreenPos();
                    ImGui::Dummy({font * 0.8f, button});
                    EditorIcons::Draw(*ImGui::GetWindowDrawList(), Icon::ChevronRight,
                        {start.x + font * 0.4f, start.y + button * 0.5f}, font * 0.65f, ImGui::GetColorU32(ImGuiCol_TextDisabled));
                    ImGui::SameLine();
                }
                const fs::path& path = crumbs[i];
                ImGui::PushID(static_cast<int>(i));
                ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(path == directory ? ImGuiCol_Text : ImGuiCol_TextDisabled));
                if (ImGui::Button(path.filename().u8string().c_str()))
                {
                    if (path == directory) { openPicker = true; }
                    else { requested = path; }
                }
                ImGui::PopStyleColor();
                ImGui::PopID();
                ImGui::SetItemTooltip("%s", path.u8string().c_str());
            }
        }
        else
        {
            openPicker = ImGui::Button("##CurrentDirectory", {width, button});
            const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
            ImDrawList& draw = *ImGui::GetWindowDrawList();
            const float centerY = (a.y + b.y) * 0.5f;
            EditorIcons::Draw(draw, Icon::Folder, {a.x + font * 0.85f, centerY}, font,
                              GetAssetAppearance(AssetFileKind::Folder).color);
            const float labelX = a.x + font * 1.65f;
            DrawName(draw, {labelX, centerY - font * 0.5f}, b.x - labelX - font * 1.2f, directory.filename().u8string());
            EditorIcons::Draw(draw, Icon::ChevronRight, {b.x - font * 0.6f, centerY}, font * 0.7f,
                              ImGui::GetColorU32(ImGuiCol_TextDisabled));
            ImGui::SetItemTooltip("%s", directory.u8string().c_str());
        }
        ImGui::PopStyleColor();
        if (openPicker)
        {
            revealDirectory = true;
            ImGui::OpenPopup("##FolderPicker");
        }
        ImGui::SetNextWindowSizeConstraints({font * 12, 0}, {font * 28, font * 18});
        if (ImGui::BeginPopup("##FolderPicker"))
        {
            DrawFolder(root, requested);
            revealDirectory = false;
            if (!requested.empty()) { ImGui::CloseCurrentPopup(); }
            ImGui::EndPopup();
        }
    }

    void AssetBrowser::DrawFileControls()
    {
        const float font = ImGui::GetFontSize();
        const float button = ImGui::GetFrameHeight();
        ImDrawList& draw = *ImGui::GetWindowDrawList();
        DrawFilters();
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {font * 1.65f, ImGui::GetStyle().FramePadding.y});
        const char* hint = projectSearch ? "Search project assets" : "Search this folder";
        if (ImGui::InputTextWithHint("##SearchAssets", hint, filter.InputBuf, sizeof(filter.InputBuf))) { filter.Build(); }
        ImGui::PopStyleVar();
        const ImVec2 field = ImGui::GetItemRectMin();
        EditorIcons::Draw(draw, Icon::Search, {field.x + font * 0.85f, field.y + button * 0.5f}, font * 0.9f,
                          ImGui::GetColorU32(ImGuiCol_TextDisabled));
    }

    void AssetBrowser::DrawFiles(WorkspacePanels& panels)
    {
        fs::path requested;
        DrawNavigation(panels, requested);
        ImGui::Separator();
        if (!error.empty()) { ImGui::TextWrapped("%s", error.c_str()); }
        const float font = ImGui::GetFontSize();
        const float width = ImGui::GetContentRegionAvail().x;
        const bool wide = width >= font * 31;
        const bool columns = wide && ImGui::BeginTable("##BrowserColumns", 2, ImGuiTableFlags_Resizable |
            ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_NoPadOuterX | ImGuiTableFlags_BordersInnerV);
        if (columns)
        {
            ImGui::TableSetupColumn("Folders", ImGuiTableColumnFlags_WidthStretch, 0.21f);
            ImGui::TableSetupColumn("Files", ImGuiTableColumnFlags_WidthStretch, 0.79f);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {font * 0.25f, font * 0.2f});
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {font * 0.15f, ImGui::GetStyle().FramePadding.y});
            ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing, font * 0.54f);
            if (ImGui::BeginChild("##Folders", {0, 0}, ImGuiChildFlags_AlwaysUseWindowPadding))
            {
                ImGui::PushFont(GetEditorHeadingFont(), 0.f);
                ImGui::AlignTextToFramePadding();
                ImGui::TextUnformatted("Folders");
                ImGui::PopFont();
                ImGui::Separator();
                DrawFolder(root, requested);
                revealDirectory = false;
            }
            ImGui::EndChild();
            ImGui::PopStyleVar(3);
            ImGui::TableSetColumnIndex(1);
        }
        DrawFileControls();
        const bool showCount = ImGui::GetContentRegionAvail().y >= font * 7.f;
        int visibleEntries = 0;
        if (ImGui::BeginChild("##Assets", {0, showCount ? -ImGui::GetTextLineHeightWithSpacing() : 0.f}))
        {
            visibleEntries = DrawEntries(requested);
            if (ImGui::BeginPopupContextWindow("Folder actions", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
            {
                DrawCreateActions();
                ImGui::Separator();
                DrawLocationActions(directory, true);
                ImGui::EndPopup();
            }
        }
        ImGui::EndChild();
        if (showCount) { ImGui::TextDisabled("%d %s", visibleEntries, visibleEntries == 1 ? "item" : "items"); }
        if (columns) { ImGui::EndTable(); }
        if (!requested.empty())
        {
            error.clear();
            OpenAsset(requested);
        }
    }

    void AssetBrowser::ScrollToSelection(const Entry& entry)
    {
        if (!scrollToSelection || entry.path != selection) { return; }
        ImGui::SetScrollHereY(.5f);
        scrollToSelection = false;
    }

    void AssetBrowser::DrawContentPanel(WorkspacePanels& panels)
    {
        if (!panels.contentDocked && !panels.drawerOpen) { movingDrawer = draggingFromDrawer = drawerHadPopup = false; return; }
        ImGuiContext& context = *ImGui::GetCurrentContext();
        ImGuiWindow* drawer = ImGui::FindWindowByName(WorkspacePanels::DrawerTitle);
        const bool movingWindow = drawer && context.MovingWindow == drawer;
        if (movingWindow && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) { movingDrawer = true; }
        // ImGui resolves a docking drop at the start of the frame following release.
        if (movingDrawer && drawer && !ImGui::IsMouseDown(ImGuiMouseButton_Left) && !ImGui::IsMouseReleased(ImGuiMouseButton_Left))
        {
            ImGui::SetNextWindowDockID(drawer->DockId);
            if (!drawer->DockId)
            {
                ImGui::SetNextWindowPos(drawer->Pos);
                ImGui::SetNextWindowSize(drawer->Size);
            }
            panels.SetContentDocked(true);
            movingDrawer = false;
        }
        const bool panel = panels.contentDocked || panels.drawerAsTab;
        const bool focus = std::exchange(panels.focusContent, false);
        const float font = ImGui::GetFontSize();
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoCollapse;
        if (!panel && !movingDrawer && !movingWindow)
        {
            const ImGuiViewportP* viewport = static_cast<const ImGuiViewportP*>(ImGui::GetMainViewport());
            const ImRect work = viewport->GetBuildWorkRect();
            // Leave the inspector exposed so textures can be dragged straight onto a mesh slot.
            const ImGuiWindow* view = ImGui::FindWindowByName("Viewport");
            ImRect column = work;
            if (view && view->DockIsActive && view->Viewport == viewport)
            {
                column.Min.x = std::clamp(view->Pos.x, work.Min.x, work.Max.x);
                column.Max.x = std::clamp(view->Pos.x + view->Size.x, column.Min.x, work.Max.x);
            }
            const float height = std::min(work.GetHeight(), std::max(font * 11.0f, work.GetHeight() * .42f));
            ImGui::SetNextWindowViewport(viewport->ID);
            ImGui::SetNextWindowPos({column.Min.x, work.Max.y - height});
            ImGui::SetNextWindowSize({std::max(column.GetWidth(), ImGui::GetStyle().WindowMinSize.x), height});
            ImGui::SetNextWindowDockID(0);
        }
        if (!panel) { flags |= ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings; }
        if (focus) { ImGui::SetNextWindowCollapsed(false); ImGui::SetNextWindowFocus(); }
        bool visible = true;
        if (ImGui::Begin(panel ? WorkspacePanels::BrowserTitle : WorkspacePanels::DrawerTitle, &visible, flags))
        {
            DrawFiles(panels);
            // Moving a temporary tab makes its new floating or docked placement part of the workspace.
            if (panels.drawerAsTab && context.MovingWindow &&
                context.MovingWindow->RootWindow == ImGui::GetCurrentWindow()->RootWindow && ImGui::IsMouseDragging(ImGuiMouseButton_Left))
            { panels.SetContentDocked(true); }
            const bool popup = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopupId | ImGuiPopupFlags_AnyPopupLevel);
            // ImGui dismisses a popup on Escape before its parent window processes input.
            const bool dismissedPopup = drawerHadPopup && ImGui::IsKeyPressed(ImGuiKey_Escape, false);
            drawerHadPopup = !panels.contentDocked && popup;
            if (!panels.contentDocked && !focus && !movingDrawer && !popup && !dismissedPopup && pendingAction == Action::None)
            {
                const bool focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
                const bool escape = focused && ImGui::IsKeyPressed(ImGuiKey_Escape, false) &&
                                    !ImGui::GetIO().WantTextInput;
                const ImRect rect = ImGui::GetCurrentWindow()->Rect();
                const bool outside = (context.MouseViewport && context.MouseViewport != ImGui::GetWindowViewport()) ||
                                     !ImGui::IsMouseHoveringRect(rect.Min, rect.Max, false);
                // Details and Viewport draw first and consume the payload on the release frame.
                const bool releasedDrag = outside && draggingFromDrawer && ImGui::IsMouseReleased(ImGuiMouseButton_Left);
                // A dock splitter also takes focus. Dismiss an overlay on a completed click, not on a layout drag.
                const bool clickedOutside = !panel && !focused && outside && ImGui::IsMouseReleased(ImGuiMouseButton_Left) &&
                    !ImGui::IsMouseDragPastThreshold(ImGuiMouseButton_Left);
                if (clickedOutside || escape || releasedDrag) { panels.CloseContent(); }
                if (escape) { ImGui::SetWindowFocus("Viewport"); }
            }
            const ImGuiWindow* dragSource = ImGui::GetCurrentContext()->ActiveIdWindow;
            draggingFromDrawer = !panel && ImGui::GetDragDropPayload() && dragSource && dragSource->RootWindow == ImGui::GetCurrentWindow();
        }
        ImGui::End();
        if (!visible) { panels.CloseContent(); }
    }

    void AssetBrowser::Draw(WorkspacePanels& panels)
    {
        FinishThumbnail();
        if (!pendingReveal.empty())
        {
            const fs::path file = std::exchange(pendingReveal, {});
            if (SelectEntry(file, false))
            {
                filter.Clear();
                // A project-wide type or favorites filter also prevents showing the immediate folder.
                kindFilter = -1;
                favoritesOnly = false;
                directories.erase(directory);
                revealDirectory = true;
                scrollToSelection = true;
                error.clear();
                panels.ShowContent();
            }
        }
        DrawContentPanel(panels);
        DrawOperation();
        const AssetRequest request = preview.Draw([this](const TextureThumbnailSource& source) { return GetTextureThumbnail(source); },
                                                 [this](const fs::path& file) { Reveal(file); },
                                                 session.shortcuts.Get(EditorShortcut::Save));
        if (request.operation == AssetOperation::None) { return; }
        if (request.operation == AssetOperation::SaveShader) { SaveShader(request.file); return; }
        std::error_code ec;
        const fs::path resolved = fs::canonical(request.file, ec);
        if (ec || !Contains(resolved) || !fs::is_regular_file(resolved, ec))
        {
            error = "The selected file is no longer available in project content.";
            return;
        }
        if (request.operation == AssetOperation::AddMesh) { meshToAdd = resolved; }
        if (request.operation == AssetOperation::AssignShader) { shaderToAssign = resolved; }
        if (request.operation == AssetOperation::OpenScene) { sceneToOpen = resolved; }
        if (request.operation == AssetOperation::OpenAnimation) { animationToOpen = resolved; }
    }

    fs::path AssetBrowser::ConsumeMeshToAdd()
    {
        return std::exchange(meshToAdd, fs::path{});
    }

    fs::path AssetBrowser::ConsumeShaderToAssign()
    {
        return std::exchange(shaderToAssign, fs::path{});
    }

    AnimationReloadRequest AssetBrowser::ConsumeAnimationReload()
    {
        return std::exchange(animationReload, AnimationReloadRequest{});
    }

    fs::path AssetBrowser::ConsumeSceneToOpen()
    {
        return std::exchange(sceneToOpen, fs::path{});
    }

    fs::path AssetBrowser::ConsumeAnimationToOpen()
    {
        return std::exchange(animationToOpen, fs::path{});
    }
}
