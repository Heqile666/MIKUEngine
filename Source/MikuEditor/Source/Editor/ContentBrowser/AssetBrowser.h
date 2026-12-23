#pragma once
#include "AssetPreview.h"
#include "Editor/Thumbnails/CpuThumbnail.h"
#include "Rendering/Renderer/Resources/TextureSource.h"
#include "Rendering/Renderer/Thumbnails/MeshThumbnailGeometry.h"
#include "ContentDirectoryHistory.h"
#include "Editor/AssetTools/ProjectContent.h"
#include "Framework/UI/TextureThumbnail.h"
#include <array>
#include <set>
#include <filesystem>
#include <future>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <variant>

namespace MIKU
{
    class EditorSceneDocument;
    class EditorSession;
    class Renderer;
    class EditorImages;
    struct WorkspacePanels;
    struct ContentShortcutRequest;
    struct AnimationReloadRequest
    {
        std::filesystem::path file;
        bool fromSource = true;
    };

    class AssetBrowser
    {
    public:
        AssetBrowser(const std::filesystem::path& contentDirectory, EditorImages& images, Renderer& renderer, EditorSceneDocument& document,
                     EditorSession& session, void* owner);
        ~AssetBrowser();
        bool BrowseDirectory(const std::filesystem::path& folder);
        bool Select(const std::filesystem::path& asset);
        bool OpenAsset(const std::filesystem::path& asset);
        bool SaveShader(const std::filesystem::path& file);
        std::filesystem::path ModifiedShader(const std::filesystem::path& after = {}) const
        { return preview.GetShaderEditor().FirstModified(after); }
        bool IsShaderSourceVisible() const { return preview.IsShaderSourceVisible(); }
        void Refresh();
        void Reveal(const std::filesystem::path& file) { pendingReveal = file; }
        void ShowViewer();
        TextureThumbnail GetBatchThumbnail(const PrimitiveSceneProxy& primitive, size_t index, const World& source)
        { return preview.GetBatchThumbnail(primitive, index, source); }
        void OpenBatch(const std::filesystem::path& model, const PrimitiveSceneProxy& primitive,
                       size_t index, const std::string& section, World& source)
        { preview.OpenBatch(root / model, primitive, index, section, source); }
        bool ConsumeSectionEdit() { return preview.ConsumeSectionEdit(); }
        void OpenClothPaint() { preview.OpenClothPaint(); }
        void OpenEmbeddedTexture(const TextureThumbnailSource& source, const std::filesystem::path& model);
        const std::vector<std::filesystem::path>& GetAssets(AssetFileKind kind);
        const std::vector<std::filesystem::path>& GetTextureAssets() { return GetAssets(AssetFileKind::Texture); }
        std::filesystem::path GetSelectedTexture() const;
        std::filesystem::path GetSelectedAsset(AssetFileKind kind) const;
        TextureThumbnail GetTextureThumbnail(const TextureThumbnailSource& source);
        void Draw(WorkspacePanels& panels);
        void HandleShortcut(const ContentShortcutRequest& request);
        std::filesystem::path ConsumeMeshToAdd();
        std::filesystem::path ConsumeShaderToAssign();
        std::filesystem::path ConsumeSceneToOpen();
        std::filesystem::path ConsumeAnimationToOpen();
        AnimationReloadRequest ConsumeAnimationReload();

    private:
        struct Entry
        {
            std::filesystem::path path;
            std::string displayName;
            AssetFileKind kind;
        };
        struct Thumbnail
        {
            ImTextureRef image;
            float aspect = 1.0f;
            int lastUsed = 0;
        };
        bool Contains(const std::filesystem::path& path) const;
        bool SelectEntry(const std::filesystem::path& asset, bool openViewer);
        void SelectPath(const std::filesystem::path& asset, AssetFileKind kind);
        void ScrollToSelection(const Entry& entry);
        const std::vector<Entry>& ReadDirectory(const std::filesystem::path& path);
        void DrawFolder(const std::filesystem::path& path, std::filesystem::path& requested);
        bool DrawTile(const Entry& entry, float rowSpace);
        bool DrawRow(const Entry& entry);
        enum class Action { None, NewFolder, NewFile, Rename, Move, Copy, Delete, References, Reimport, Reload, CreateMaterial, AssignSkeleton };
        void DrawFilters();
        void DrawViewSettings();
        void DrawCreateActions(bool includeImport = true);
        void ImportAsset();
        void DrawLocationActions(const std::filesystem::path& path, bool folder);
        void DrawItemMenu(const Entry& entry);
        void DrawOperation();
        void Request(Action action, const std::filesystem::path& item, const char* suggestedName = nullptr);
        void Favorite(const std::filesystem::path& item);
        void LoadFavorites();
        void SaveFavorites();
        bool PassesFilter(const Entry& entry) const;
        const std::vector<Entry>& VisibleEntries();
        void IndexProject();
        void HandleEntryClick(const Entry& entry, bool pressed, std::filesystem::path& requested);
        void DrawDragSource(const Entry& entry);
        int DrawEntries(std::filesystem::path& requested);
        void DrawNavigation(WorkspacePanels& panels, std::filesystem::path& requested);
        void DrawBreadcrumbs(float width, std::filesystem::path& requested);
        void NavigateHistory(ContentDirectoryHistory::Direction direction);
        std::filesystem::path ResolveDirectory(const std::filesystem::path& folder) const;
        void EnterDirectory(const std::filesystem::path& folder);
        void DrawFileControls();
        AssetFileKind FileKind(const std::filesystem::path& file) const;
        void DrawFiles(WorkspacePanels& panels);
        void DrawContentPanel(WorkspacePanels& panels);
        void FinishThumbnail();
        const Thumbnail* RequestThumbnail(const TextureThumbnailSource& source);

        ProjectContent content;
        EditorSceneDocument& document;
        EditorSession& session;
        void* owner;
        std::filesystem::path root, directory, selection, favoritesFile;
        AssetFileKind selectedKind = AssetFileKind::File;
        std::filesystem::path pendingReveal;
        bool scrollToSelection = false;
        ContentDirectoryHistory directoryHistory;
        std::set<std::filesystem::path> favorites;
        std::vector<Entry> index;
        std::map<AssetFileKind, std::vector<std::filesystem::path>> assetsByKind;
        bool indexed = false;
        bool projectSearch = true;
        bool favoritesOnly = false;
        int kindFilter = -1;
        Action pendingAction = Action::None;
        bool openAction = false;
        std::filesystem::path subject;
        bool postProcessMaterial = false, requiresToneMapper = false;
        PostProcessStage materialStage = PostProcessStage::AfterTonemapping;
        std::array<char, 1024> inputName{};
        std::string actionError;
        std::vector<std::filesystem::path> dependencies, referencers;
        std::filesystem::path meshToAdd, shaderToAssign, sceneToOpen, animationToOpen;
        AnimationReloadRequest animationReload;
        using DirectoryCache = std::map<std::filesystem::path, std::vector<Entry>>;
        using ThumbnailCache = std::map<TextureThumbnailSource, Thumbnail>;
        DirectoryCache directories;
        ThumbnailCache thumbnails;
        using ThumbnailData = std::variant<CpuThumbnail, MeshThumbnailGeometry, TextureSource>;
        std::future<ThumbnailData> loading;
        std::optional<TextureThumbnailSource> loadingSource;
        bool draggingFromDrawer = false;
        bool movingDrawer = false;
        bool drawerHadPopup = false;
        bool revealDirectory = true;
        bool tileView = true;
        ImGuiTextFilter filter;
        std::string error;
        EditorImages& images;
        AssetPreview preview;
    };
}

