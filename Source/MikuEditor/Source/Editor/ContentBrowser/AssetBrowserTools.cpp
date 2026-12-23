#include "AssetBrowser.h"
#include "Engine/AssetManagement/ShaderAsset.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Foundation/IO/TextFile.h"
#include "Editor/Document/EditorSceneDocument.h"
#include "Editor/Workspace/EditorSession.h"
#include "Editor/Workspace/EditorShortcuts.h"
#include "Framework/Platform/FileDialogs.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cstdio>
#include <fstream>

namespace MIKU
{
    namespace fs = std::filesystem;

    void AssetBrowser::LoadFavorites()
    {
        std::ifstream stream(favoritesFile);
        if (!stream) { return; }
        const nlohmann::json data = nlohmann::json::parse(stream, nullptr, false);
        if (!data.is_array()) { return; }
        for (const nlohmann::json& key : data)
        {
            if (!key.is_string()) { continue; }
            const fs::path path = (root / fs::u8path(key.get<std::string>())).lexically_normal();
            if (Contains(path)) { favorites.insert(path); }
        }
    }

    void AssetBrowser::SaveFavorites()
    {
        std::error_code ec;
        fs::create_directories(favoritesFile.parent_path(), ec);
        if (ec) { error = "Cannot save content favorites: " + ec.message(); return; }
        nlohmann::json data = nlohmann::json::array();
        for (const fs::path& item : favorites) { data.push_back(item.lexically_relative(root).generic_u8string()); }
        WriteTextFileAtomically(favoritesFile, data.dump(2), &error);
    }

    void AssetBrowser::Favorite(const fs::path& item)
    {
        if (!favorites.erase(item)) { favorites.insert(item); }
        SaveFavorites();
    }

    bool AssetBrowser::PassesFilter(const Entry& entry) const
    {
        if (favoritesOnly && !favorites.count(entry.path)) { return false; }
        if (kindFilter >= 0 && int(entry.kind) != kindFilter) { return false; }
        if (!filter.IsActive()) { return true; }
        const bool matchesName = filter.PassFilter(entry.displayName.c_str());
        return matchesName || (projectSearch && filter.PassFilter(entry.path.lexically_relative(root).generic_u8string().c_str()));
    }

    const std::vector<AssetBrowser::Entry>& AssetBrowser::VisibleEntries()
    {
        if (!favoritesOnly && (!projectSearch || (!filter.IsActive() && kindFilter < 0))) { return ReadDirectory(directory); }
        IndexProject();
        return index;
    }

    const std::vector<fs::path>& AssetBrowser::GetAssets(AssetFileKind kind)
    {
        IndexProject();
        using AssetLists = decltype(assetsByKind);
        const std::pair<AssetLists::iterator, bool> inserted = assetsByKind.try_emplace(kind);
        std::vector<fs::path>& matches = inserted.first->second;
        if (!inserted.second) { return matches; }
        for (const Entry& entry : index)
        {
            if (entry.kind != kind) { continue; }
            const fs::path key = entry.path.lexically_relative(root);
            if (matches.empty() || matches.back() != key) { matches.push_back(key); }
        }
        return matches;
    }

    void AssetBrowser::IndexProject()
    {
        if (indexed) { return; }
        std::vector<fs::path> pending{root};
        while (!pending.empty())
        {
            const fs::path folder = std::move(pending.back());
            pending.pop_back();
            for (const Entry& entry : ReadDirectory(folder))
            {
                index.push_back(entry);
                if (entry.kind == AssetFileKind::Folder) { pending.push_back(entry.path); }
            }
        }
        std::sort(index.begin(), index.end(), [](const Entry& a, const Entry& b) { return a.path < b.path; });
        indexed = true;
    }

    void AssetBrowser::ImportAsset()
    {
        const fs::path file = ChooseImportFile(owner, directory);
        fs::path imported;
        if (!file.empty() && content.Import(file, directory, imported, error)) { Refresh(); Select(imported); }
    }

    void AssetBrowser::DrawCreateActions(bool includeImport)
    {
        if (includeImport && ImGui::MenuItem("Import asset...")) { ImportAsset(); }
        if (ImGui::MenuItem("New folder...")) { Request(Action::NewFolder, directory); }
        if (ImGui::MenuItem("New file...")) { Request(Action::NewFile, directory); }
        if (ImGui::MenuItem("New material...")) { Request(Action::NewFile, directory, "New Material.mat"); }
        if (ImGui::MenuItem("New shader...")) { Request(Action::NewFile, directory, "New Shader.hlsl"); }
    }

    void AssetBrowser::DrawLocationActions(const fs::path& path, bool folder)
    {
        if (ImGui::MenuItem("Show in File Explorer"))
        { ShowInFileExplorer(path, error); }
        if (ImGui::MenuItem("Copy Content-relative path"))
        { ImGui::SetClipboardText(path.lexically_relative(root).generic_u8string().c_str()); }
        if (ImGui::MenuItem("Copy absolute path"))
        { ImGui::SetClipboardText(path.u8string().c_str()); }
        if (!folder && ImGui::MenuItem("Copy folder path"))
        { ImGui::SetClipboardText(path.parent_path().u8string().c_str()); }
    }

    void AssetBrowser::DrawViewSettings()
    {
        if (!ImGui::BeginPopup("View settings")) { return; }
        if (ImGui::MenuItem("List view", nullptr, !tileView)) { tileView = false; }
        if (ImGui::MenuItem("Thumbnail view", nullptr, tileView)) { tileView = true; }
        if (ImGui::BeginMenu("Thumbnail size"))
        {
            constexpr const char* sizes[] = {"Small", "Medium", "Large"};
            for (int size = 0; size < IM_ARRAYSIZE(sizes); ++size)
            {
                if (ImGui::MenuItem(sizes[size], nullptr, session.contentThumbnailSize == size))
                {
                    tileView = true;
                    session.contentThumbnailSize = size;
                    session.SavePreferences();
                }
            }
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Refresh files")) { Refresh(); }
        ImGui::EndPopup();
    }

    void AssetBrowser::DrawFilters()
    {
        const bool filtered = kindFilter >= 0 || favoritesOnly;
        const char* caption = "Filters";
        if (kindFilter >= 0) { caption = GetAssetAppearance(static_cast<AssetFileKind>(kindFilter)).label; }
        else if (favoritesOnly) { caption = "Favorites"; }
        if (ImGui::GetContentRegionAvail().x < ImGui::GetFontSize() * 17.f) { caption = nullptr; }
        if (EditorIcons::ToolButton("##AssetFilters", EditorIcons::Icon::Filter, caption, "Filter assets and choose search scope", filtered))
        { ImGui::OpenPopup("Asset filters"); }
        if (!ImGui::BeginPopup("Asset filters")) { return; }
        ImGui::MenuItem("Search entire project", nullptr, &projectSearch);
        ImGui::MenuItem("Favorites only", nullptr, &favoritesOnly);
        if (ImGui::BeginMenu("File type"))
        {
            if (ImGui::MenuItem("All types", nullptr, kindFilter < 0)) { kindFilter = -1; }
            for (const AssetFileKind type : {AssetFileKind::Folder, AssetFileKind::Mesh, AssetFileKind::FbxSource, AssetFileKind::Texture, AssetFileKind::Buffer,
                 AssetFileKind::Material, AssetFileKind::PostProcessMaterial, AssetFileKind::Shader, AssetFileKind::PostProcessShader,
                 AssetFileKind::AudioLibrary, AssetFileKind::Wave, AssetFileKind::Skeleton, AssetFileKind::Animation, AssetFileKind::SecondaryMotion,
                 AssetFileKind::MmdMotion, AssetFileKind::Map, AssetFileKind::Json, AssetFileKind::Text, AssetFileKind::File})
            {
                if (ImGui::MenuItem(GetAssetAppearance(type).label, nullptr, int(type) == kindFilter)) { kindFilter = int(type); }
            }
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
    }

    void AssetBrowser::DrawItemMenu(const Entry& entry)
    {
        if (!ImGui::BeginPopupContextItem("Content item")) { return; }
        if (entry.kind == AssetFileKind::Map && ImGui::MenuItem("Open Map")) { OpenAsset(entry.path); }
        if (entry.kind == AssetFileKind::Animation && ImGui::MenuItem("Open in Animation Editor")) { OpenAsset(entry.path); }
        if (entry.kind != AssetFileKind::Folder && ImGui::MenuItem("Open in Asset Viewer")) { Select(entry.path); }
        DrawLocationActions(entry.path, entry.kind == AssetFileKind::Folder);
        ImGui::Separator();
        if (ImGui::MenuItem(favorites.count(entry.path) ? "Remove from favorites" : "Add to favorites")) { Favorite(entry.path); }
        if ((entry.kind == AssetFileKind::Shader || entry.kind == AssetFileKind::PostProcessShader) &&
            ImGui::MenuItem("Create material..."))
        { Request(Action::CreateMaterial, entry.path); }
        if (entry.kind == AssetFileKind::Shader && ImGui::MenuItem("Apply to all slots")) { shaderToAssign = entry.path; }
        if (entry.kind == AssetFileKind::Mesh && AssetFileExtensions::IsGltf(entry.path.extension().u8string()) &&
            ImGui::MenuItem("Create or assign skeleton...")) { Request(Action::AssignSkeleton, entry.path); }
        if (ImGui::MenuItem("Dependencies and referencers")) { Request(Action::References, entry.path); }
        const bool canReimport = IsMaterialKind(entry.kind) || IsResourceKind(entry.kind) || IsShaderKind(entry.kind) ||
                                 entry.kind == AssetFileKind::Animation || entry.kind == AssetFileKind::Mesh;
        if (ImGui::MenuItem(entry.kind == AssetFileKind::Animation ? "Reimport from source" : "Reimport", nullptr, false, canReimport))
        { Request(Action::Reimport, entry.path); }
        if (entry.kind == AssetFileKind::Animation && ImGui::MenuItem("Reload saved clip")) { Request(Action::Reload, entry.path); }
        ImGui::Separator();
        if (ImGui::MenuItem("Rename...")) { Request(Action::Rename, entry.path); }
        if (ImGui::MenuItem("Move to...")) { Request(Action::Move, entry.path); }
        if (ImGui::MenuItem("Copy to...")) { Request(Action::Copy, entry.path); }
        if (ImGui::MenuItem("Delete...")) { Request(Action::Delete, entry.path); }
        ImGui::EndPopup();
    }

    void AssetBrowser::HandleShortcut(const ContentShortcutRequest& request)
    {
        if (pendingAction != Action::None) { return; }
        if (request.action == EditorShortcut::RefreshContent) { Refresh(); return; }
        if (selection.empty() || selection == root || (request.fromViewer && selection != preview.GetFile())) { return; }
        std::error_code ec;
        if (fs::canonical(selection, ec) != selection || ec || !Contains(selection)) { Refresh(); return; }

        // A filter, folder change, or refresh can hide the previous selection.
        const bool selectedFolder = selection == directory && !filter.IsActive() && kindFilter < 0 && !favoritesOnly;
        if (!selectedFolder)
        {
            const std::vector<Entry>& entries = VisibleEntries();
            const bool visible = std::any_of(entries.begin(), entries.end(), [this](const Entry& entry)
            { return entry.path == selection && PassesFilter(entry); });
            if (!visible) { return; }
        }
        if (request.action == EditorShortcut::Rename) { Request(Action::Rename, selection); }
        if (request.action == EditorShortcut::Delete) { Request(Action::Delete, selection); }
        if (request.action == EditorShortcut::Duplicate)
        {
            const fs::path destination = content.SuggestDuplicate(selection, error);
            if (destination.empty()) { return; }
            const std::string key = destination.lexically_relative(root).generic_u8string();
            Request(Action::Copy, selection, key.c_str());
        }
    }

    void AssetBrowser::Request(Action action, const fs::path& item, const char* suggestedName)
    {
        if ((action == Action::Move || action == Action::Rename || action == Action::Delete ||
             action == Action::Reimport) && preview.GetShaderEditor().HasChangesUnder(item))
        {
            error = "Save or reload the edited shader before changing this asset.";
            return;
        }
        pendingAction = action;
        subject = item;
        actionError.clear();
        openAction = true;
        std::string name;
        if (action == Action::Rename) { name = item.filename().u8string(); }
        if (action == Action::Copy || action == Action::Move)
        { name = suggestedName ? suggestedName : item.lexically_relative(root).generic_u8string(); }
        if (action == Action::NewFolder) { name = "New Folder"; }
        if (action == Action::NewFile) { name = suggestedName ? suggestedName : "Untitled.txt"; }
        if (action == Action::CreateMaterial)
        {
            materialStage = PostProcessStage::AfterTonemapping;
            postProcessMaterial = FileKind(item) == AssetFileKind::PostProcessShader;
            if (postProcessMaterial)
            {
                const auto shader = ShaderAsset::Load(item, &actionError);
                requiresToneMapper = shader && shader->layout.RequiresReplacingTonemapper();
            }
            name = item.lexically_relative(root).replace_extension(AssetFileExtensions::Material).generic_u8string();
        }
        if (action == Action::AssignSkeleton)
        { name = item.lexically_relative(root).replace_extension(AssetFileExtensions::Skeleton).generic_u8string(); }
        std::snprintf(inputName.data(), inputName.size(), "%s", name.c_str());
    }

    void AssetBrowser::DrawOperation()
    {
        if (pendingAction == Action::None) { return; }
        if ((pendingAction == Action::Reimport || pendingAction == Action::Reload) && FileKind(subject) == AssetFileKind::Animation)
        {
            animationReload = {subject, pendingAction == Action::Reimport};
            pendingAction = Action::None;
            return;
        }
        if (pendingAction == Action::Reimport)
        {
            pendingAction = Action::None;
            if (IsResourceKind(FileKind(subject)))
            {
                if (!document.ReimportResource(subject)) { error = document.GetLastError(); return; }
                std::vector<fs::path> refs;
                if (!content.Referencers(subject, refs, error)) { return; }
                for (const fs::path& ref : refs)
                {
                    const auto kind = FileKind(ref);
                    if ((IsShaderKind(kind) || IsMaterialKind(kind) || AssetFileExtensions::IsMeshAssetFile(ref)) && !document.Reimport(ref))
                    { error = document.GetLastError(); return; }
                }
            }
            else if (!document.Reimport(subject)) { error = document.GetLastError(); return; }
            Refresh();
            Select(subject);
            return;
        }
        const char* title = pendingAction == Action::NewFolder ? "New folder" : pendingAction == Action::NewFile ? "New file" :
            pendingAction == Action::Rename ? "Rename content item" : pendingAction == Action::Move ? "Move content item" :
            pendingAction == Action::Copy ? "Copy content item" : pendingAction == Action::Delete ? "Delete content item" :
            pendingAction == Action::CreateMaterial ? "Create material" :
            pendingAction == Action::AssignSkeleton ? "Create or assign skeleton" : "Asset references";
        if (openAction)
        {
            ImGui::OpenPopup(title);
            openAction = false;
            if (pendingAction == Action::References)
            {
                dependencies.clear(); referencers.clear();
                if (content.Dependencies(subject, dependencies, actionError)) { content.Referencers(subject, referencers, actionError); }
            }
        }
        ImGui::SetNextWindowSizeConstraints({ImGui::GetFontSize()*23, 0}, {ImGui::GetFontSize()*50, ImGui::GetMainViewport()->WorkSize.y*0.8f});
        if (!ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) { return; }
        ImGui::TextWrapped("%s", subject.lexically_relative(root).generic_u8string().c_str());
        if (pendingAction == Action::References)
        {
            for (const bool incoming : {false, true})
            {
                ImGui::SeparatorText(incoming ? "Referenced by" : "Depends on");
                const std::vector<fs::path>& list = incoming ? referencers : dependencies;
                if (list.empty()) { ImGui::TextDisabled("None"); }
                for (const fs::path& file : list)
                {
                    const std::string key = file.lexically_relative(root).generic_u8string();
                    if (Contains(file) && ImGui::Selectable(key.c_str())) { Select(file); pendingAction = Action::None; ImGui::CloseCurrentPopup(); }
                }
            }
        }
        else
        {
            bool enter = false;
            if (pendingAction == Action::Delete) { ImGui::TextWrapped("Delete this item and its contents from disk?"); }
            else
            {
                const bool full = pendingAction == Action::Move || pendingAction == Action::Copy ||
                                  pendingAction == Action::CreateMaterial || pendingAction == Action::AssignSkeleton;
                if (pendingAction == Action::AssignSkeleton)
                { ImGui::TextWrapped("Enter an existing .skeleton to share, or a new filename to save this mesh's reference pose."); }
                ImGui::TextUnformatted(full ? "Destination path relative to Content" : "Name");
                if (ImGui::IsWindowAppearing()) { ImGui::SetKeyboardFocusHere(); }
                ImGui::SetNextItemWidth(-1);
                enter = ImGui::InputText("##Destination", inputName.data(), inputName.size(), ImGuiInputTextFlags_EnterReturnsTrue |
                                         ImGuiInputTextFlags_AutoSelectAll);
            }
            if (pendingAction == Action::CreateMaterial && postProcessMaterial)
            {
                ImGui::TextUnformatted("Stage");
                ImGui::SetNextItemWidth(-1.f);
                DrawPostProcessStagePicker(materialStage, requiresToneMapper);
            }
            if (ImGui::Button(pendingAction == Action::Delete ? "Delete" : "Apply") || enter)
            {
                const fs::path text = fs::u8path(inputName.data());
                fs::path dest;
                bool ok = false;
                if (pendingAction == Action::CreateMaterial)
                {
                    dest = root / text;
                    ok = content.Create(dest, false, actionError, subject, materialStage);
                }
                else if (pendingAction == Action::AssignSkeleton)
                {
                    dest = root / text;
                    ok = content.AssignSkeleton(subject, dest, actionError, [&]() {
                        if (document.Reimport(subject)) { return true; }
                        actionError = document.GetLastError();
                        return false;
                    });
                }
                else if (pendingAction == Action::NewFile || pendingAction == Action::NewFolder || pendingAction == Action::Rename)
                {
                    if (text.empty() || text != text.filename()) { actionError = "Enter a filename without directories."; }
                    else
                    {
                        dest = (pendingAction == Action::Rename ? subject.parent_path() : subject) / text;
                        ok = pendingAction == Action::Rename ?
                             content.Change(ContentChange::Move, subject, dest, document.ReferencedFiles(), actionError) :
                             content.Create(dest, pendingAction == Action::NewFolder, actionError);
                    }
                }
                else
                {
                    const ContentChange change = pendingAction == Action::Delete ? ContentChange::Delete :
                                                 pendingAction == Action::Move ? ContentChange::Move : ContentChange::Copy;
                    dest = change == ContentChange::Delete ? fs::path{} : root / text;
                    ok = content.Change(change, subject, dest, document.ReferencedFiles(), actionError);
                }
                if (ok)
                {
                    if (pendingAction == Action::Delete || pendingAction == Action::Move || pendingAction == Action::Rename)
                    {
                        std::set<fs::path> retained;
                        for (const fs::path& favorite : favorites)
                        {
                            const fs::path relative = favorite.lexically_relative(subject);
                            if (relative.empty() || relative.is_absolute() || *relative.begin() == "..") { retained.insert(favorite); }
                            else if (!dest.empty()) { retained.insert(favorite == subject ? dest : dest / relative); }
                        }
                        if (retained != favorites) { favorites = std::move(retained); SaveFavorites(); }
                    }
                    Refresh();
                    if (dest.empty()) { preview.Clear(); selection.clear(); BrowseDirectory(subject.parent_path()); }
                    else { Select(dest); }
                    pendingAction = Action::None;
                    ImGui::CloseCurrentPopup();
                }
            }
            ImGui::SameLine();
        }
        if (ImGui::Button(pendingAction == Action::References ? "Close" : "Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape))
        { pendingAction = Action::None; ImGui::CloseCurrentPopup(); }
        if (!actionError.empty()) { ImGui::TextWrapped("%s", actionError.c_str()); }
        ImGui::EndPopup();
    }
}
