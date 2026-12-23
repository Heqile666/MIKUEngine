#pragma once
#include "Editor/Details/DetailsTypes.h"
#include "Rendering/Renderer/View/SceneView.h"
#include <utility>
#include <variant>

namespace MIKU
{
    class World;
    class EditorSceneDocument;

    struct LevelEditor
    {
        EditorSceneDocument* document = nullptr;
        std::function<const std::vector<std::filesystem::path>&()> listMaps;
        SceneEntity unsavedAnimationTarget = NullSceneEntity;
    };

    class ScenePanels
    {
    public:
        bool Draw(World& world, const TextureThumbnailLookup& thumbnails = {}, const AssetReveal& reveal = {},
                  const TextureBrowserActions& textures = {}, const InspectorAssetSelection& assets = {},
                  const LevelEditor& levels = {});
        bool Draw(EntityRegistry& registry, const std::vector<PanelMeshOption>& models, const ShaderLayoutLookup& layouts = {},
                  const TextureThumbnailLookup& thumbnails = {}, const AssetReveal& reveal = {},
                  const TextureBrowserActions& textures = {}, const InspectorAssetSelection& assets = {},
                  const ShaderParameterLayout* lightLayout = nullptr, const LevelEditor& levels = {},
                  const PrimitiveLookup& findPrimitive = {}, World* world = nullptr);
        void SelectEntity(SceneEntity entity);
        void SelectFromViewport(SceneEntity entity, bool additive = false, bool toggle = false);
        void SetSelection(const std::vector<SceneEntity>& entities);
        void AddToSelection(SceneEntity entity);
        void ToggleSelection(SceneEntity entity);
        bool DeleteSelection(EntityRegistry& registry);
        bool CopySelection(const EntityRegistry& registry);
        bool CutSelection(EntityRegistry& registry);
        bool PasteSelection(EntityRegistry& registry);
        bool CanPaste() const { return !clipboard.GetEntities().empty(); }
        bool DuplicateSelection(EntityRegistry& registry);
        void ResetForScene(const EntityRegistry& registry);
        void UpdateLevelStreamingPreview(World& world, const glm::vec3& viewpoint);
        MeshAssignment TakeMeshAssignment() { return std::exchange(pendingMesh, {}); }
        SceneEntity TakeAnimationEditorTarget() { return std::exchange(animationTarget, NullSceneEntity); }
        PostProcessMaterialDraft& GetPostProcessDraft() { return postProcessDraft; }
        LightingModelAssignment TakeLightingModelAssignment() { return std::exchange(pendingLighting, {}); }
        ShaderAssignment TakeShaderAssignment() { return std::exchange(pendingShader, {}); }
        ShaderParameterEdit TakeShaderParameterEdit() { return std::exchange(pendingParameter, {}); }
        std::vector<SceneEntity> GetSelectedMeshes(const EntityRegistry& registry) const;
        std::vector<SceneEntity> GetOutlineMeshes(const World& world) const;
        std::optional<PrimitiveSectionSelection> GetOutlineSection(const EntityRegistry& registry) const;
        bool HideUnselected(EntityRegistry& registry) const;
        bool ShowAll(EntityRegistry& registry) const;
        const std::vector<SceneEntity>& GetSelection() const { return selection; }
        std::vector<SceneEntity> GetSelectedHierarchy(const EntityRegistry& registry) const;
        SceneEntity GetSelectedEntity() const { return selection.empty() ? NullSceneEntity : selection.back(); }
        SceneEntity GetViewportCamera() const { return viewportCamera; }
        void SetViewportCamera(SceneEntity entity) { viewportCamera = entity; }
        void RenameSelection();
    private:
        enum class DetailsCategory { All, Transform, Mesh, Instances, Camera, Light, Environment, PostProcess, Audio };
        void DrawDetailsCategories(const EntityRegistry& registry, SceneEntity entity, bool singleSelection);
        struct LevelAction
        {
            std::function<bool(EditorSceneDocument&)> execute;
            bool changesMap = true;
        };
        void PruneSelection(const EntityRegistry& registry);
        void DrawLevelPicker(const EntityRegistry& registry, const LevelEditor& levels, LevelAction& action);
        void DrawLevelMenu(const EntityRegistry& registry, const LevelStreaming* level, const LevelEditor& levels, LevelAction& action);
        void DrawStreamingVolumes(const LevelStreaming& level, LevelAction& action);
        bool DrawOutliner(EntityRegistry& registry, const AssetReveal& reveal, const LevelEditor& levels, LevelAction& action);
        bool DrawDetails(EntityRegistry& registry, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets);
        SceneEntity InspectedEntity() const { return locked != NullSceneEntity ? locked : GetSelectedEntity(); }
        void SelectRange(const std::vector<SceneEntity>& visible, SceneEntity target, bool additive);
        void SelectCopies(EntityRegistry& registry, const std::vector<SceneEntity>& copies);
        struct MeshSectionSelection
        {
            SceneEntity owner;
            std::string asset;
            uint32 componentSection, section;
            bool skeletal;
        };
        std::optional<MeshSectionSelection> meshSection;
        std::vector<SceneEntity> selection;
        SceneEntity anchor = NullSceneEntity;
        SceneEntity pendingOutlinerReveal = NullSceneEntity;
        SceneEntity viewportCamera = NullSceneEntity;
        bool focusName = false;
        bool revealDetails = false;
        bool previewStreaming = false;
        glm::vec3 streamingViewpoint{};
        std::string filter, propertyFilter, componentFilter, levelError;
        DetailsCategory detailsCategory = DetailsCategory::All;
        std::string audioFilter, audioError;
        SceneEntity audioTarget = NullSceneEntity;
        std::string selectedBone;
        SectionMotionHistory motionResponse;
        LightDirectionDrag lightDirectionDrag;
        MeshAssignment pendingMesh;
        SceneEntity animationTarget = NullSceneEntity;
        PostProcessMaterialDraft postProcessDraft;
        LightingModelAssignment pendingLighting;
        ShaderAssignment pendingShader;
        ShaderParameterEdit pendingParameter;
        AssetPickerState assetPicker;
        SceneEntity locked = NullSceneEntity;
        EntityRegistry clipboard;
        std::vector<SceneEntity> clipboardParents;
        std::variant<std::monostate, TransformComponent, CameraComponent, StaticMeshComponent, SkeletalMeshComponent, DirectionalLightComponent,
                     PointLightComponent, SpotLightComponent, WorldEnvironmentComponent, PostProcessVolumeComponent, ParticleEmitterComponent, AudioSourceComponent> propertyClipboard;
    };
}
