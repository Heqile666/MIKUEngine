#pragma once
#include "AnimationPreviewMode.h"
#include "Engine/Animation/AnimationClip.h"
#include "Engine/Animation/AnimationFrameGrid.h"
#include "Editor/Import/MmdMotionImport.h"
#include "Engine/World/EntityRegistry.h"
#include <imgui.h>
#include <filesystem>
#include <functional>
#include <future>
#include <map>
#include <optional>

namespace MIKU
{
    class AssetBrowser;
    class EditorSceneDocument;
    struct MeshAssetInfo;
    class World;

    class AnimationEditor
    {
    public:
        AnimationEditor(World& world, EditorSceneDocument& document, AssetBrowser& browser,
                        void* owner);
        ~AnimationEditor();
        void Open(SceneEntity character = NullSceneEntity);
        using PreviewDrawer = std::function<void(SceneEntity, ImVec2, AnimationPreviewMode, const std::string&)>;
        bool Draw(SceneEntity selection, const PreviewDrawer& drawPreview = {});
        bool DrawAssignment(SceneEntity entity);
        // An empty path removes the assignment. Only scene changes return true.
        bool Assign(SceneEntity entity, const std::filesystem::path& file);
        bool IsDirty() const { return dirty; }
        SceneEntity GetUnsavedTarget() const { return dirty ? target : NullSceneEntity; }
        const std::string& GetClipKey() const { return clipKey; }
        bool Save();
        void ResetDocument();
        const std::string& GetStatus() const { return status; }
    private:
        bool Bind(SceneEntity entity, const std::filesystem::path& file, const AnimationClip& source, bool saveNew = false);
        bool SelectClip(SceneEntity entity, SkeletalMeshComponent& mesh, const std::string& key, const AnimationClip& source);
        void LoadSelection(SceneEntity entity, const SkeletalMeshComponent* mesh);
        void ClearPreview();
        void DrawTransport(SkeletalMeshComponent& mesh, bool& changed);
        void DrawTimeRuler();
        void DrawPreviewModePicker(float width = 0.f);
        void DrawWindowBar(SceneEntity& selection, bool compact, bool workspace);
        ImGuiWindowFlags ApplyWindowSize();
        void SelectBone(const std::string& name);
        AnimationFrameGrid FrameGrid() const;
        void DrawClipPicker(SceneEntity entity);
        std::optional<std::filesystem::path> DrawClipChoices(const std::string& meshAsset,
                                                            const std::string& current, bool allowClear);
        SceneEntity FindCharacter(SceneEntity preferred, const AnimationClip* requested = nullptr,
                                  const std::string& requestedKey = {}) const;
        SceneEntity ResolveCharacter(SceneEntity selection);
        SceneEntity DrawCharacterPicker(SceneEntity character);
        bool OpenClipPreview(const std::filesystem::path& file, SceneEntity character, bool findCompatible);
        const std::vector<std::string>& EditableBones(const MeshAssetInfo& mesh);
        struct ClipChoice
        {
            std::filesystem::path file;
            std::string key, label, reason;
            bool compatible = false, hasSkeleton = false;
        };
        void InspectClip(ClipChoice& choice);
        void DrawKeys(const MeshAssetInfo& info);
        void DrawPreviewWorkspace(const MeshAssetInfo& info, const PreviewDrawer& drawPreview, bool sideBySide);
        void DrawTrackBindings(const MeshAssetInfo& info, float height);
        void DrawKeyEditor(const MeshAssetInfo& info);
        void PreviewEdits();
        bool CheckDestination(const std::filesystem::path& file, std::filesystem::path& path);
        void StartImport(SceneEntity entity, const SkeletalMeshComponent& mesh, const std::filesystem::path& sourceMotion = {});
        void StartReimport(const std::filesystem::path& file);
        bool StartImportJob(const MmdImportRequest& request, const std::filesystem::path& file, std::string previousSkeleton);
        std::filesystem::path ModelPath(const SkeletalMeshComponent& mesh) const;
        std::filesystem::path SourceDirectory(const std::filesystem::path& targetModel) const;
        void DrawMmdSourceMenu(const SkeletalMeshComponent& mesh);
        bool PollImport(SceneEntity selection);
        World& world;
        EditorSceneDocument& document;
        AssetBrowser& browser;
        void* owner;
        std::filesystem::path sourceRoot, suggestedSource;
        std::uint32_t bakeRate = 60;
        std::map<std::filesystem::path, std::filesystem::path> sourceOverrides;
        SceneEntity target = NullSceneEntity;
        SceneEntity chosenCharacter = NullSceneEntity, lastOutlinerSelection = NullSceneEntity;
        struct CharacterPlayback
        {
            std::string assignedClip;
            float time;
            bool playing;
        };
        std::optional<CharacterPlayback> assetPreviewPlayback;
        std::optional<bool> previewLoop;
        bool previewAutoPlay = true;
        std::map<std::string, std::string> characterCompatibility;
        std::string meshKey, clipKey, bone, boneFilter, status;
        AnimationClip clip;
        std::vector<ClipChoice> clipChoices;
        std::string pickerMesh, assignmentError;
        SceneEntity assignmentTarget = NullSceneEntity;
        std::size_t inspectedChoices = 0;
        std::map<std::string, std::string> skeletonCompatibility;
        std::vector<std::string> skeletonBones;
        std::string inspectedSkeleton;
        std::string clipFilter;
        bool showIncompatible = false, sourceFrames = true, snapFrames = true;
        bool revealKeyEditor = false;
        AnimationPreviewMode previewMode = AnimationPreviewMode::Character;
        ImVec2 previewSplit{}; // Fractions of the available space. Zero selects the default split.
        bool expandedWorkspace = false;
        struct WindowPlacement
        {
            ImGuiID viewport;
            ImVec2 offset, size;
            bool fromDock;
            bool restore = false;
        };
        std::optional<WindowPlacement> maximized;
        glm::vec3 position{}, eulerDegrees{}, localScale{1.f};
        float fieldTime = -1.f, moveTime = 0.f, durationInput = 1.f;
        bool open = false, focus = false, loaded = false, dirty = false, preview = false, resumePreview = false;
        std::atomic_bool cancelImport{false};
        std::future<MmdImportResult> importJob;
        std::filesystem::path importFile, importModel;
        std::optional<std::filesystem::file_time_type> importFileTime;
        SceneEntity importTarget = NullSceneEntity;
        std::string importMeshKey, importPreviousClip, importPreviousSkeleton;
    };
}
