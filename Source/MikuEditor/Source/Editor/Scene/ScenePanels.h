#pragma once
#include "Engine/Scene/EntityRegistry.h"
#include "Rendering/Shader/ShaderLayout.h"
#include "Rendering/Shader/Shader.h"
#include "Framework/UI/TextureThumbnail.h"
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include <variant>

namespace MIKU
{
    class World;
    struct MeshAssetInfo;

    struct PanelMeshOption
    {
        std::string key;
        const MeshAssetInfo& info;
    };

    enum class SceneFileAction { None, New, Open, Save, SaveAs, Reload, Close, Undo, Redo };

    struct MeshAssignment
    {
        std::string asset;
        std::vector<SceneEntity> targets;
    };

    struct LightDirectionDrag
    {
        unsigned int widget = 0;
        unsigned int activeField = 0;
        glm::vec3 value{};
    };

    struct ShaderAssignment
    {
        std::string asset;
        std::vector<SceneEntity> targets;
        bool chooseFile = false;
        std::string slotName;
        std::vector<std::pair<std::string, std::uint32_t>> modelBindings;
        ShaderTarget domain = ShaderTarget::Surface;
        bool MatchesTargets(const EntityRegistry& registry) const;
    };

    using ShaderLayoutLookup = std::function<const ShaderLayout*(const std::string&)>;

    struct AssetPickerState
    {
        std::string filter;
        std::vector<std::filesystem::path> matches;
        std::size_t fileCount = 0;
        bool invalidClipboard = false;
    };

    struct InspectorAssetSelection
    {
        std::filesystem::path model, shader;
        std::function<const std::vector<std::filesystem::path>&()> listModels, listShaders;
        AssetReveal open;
        std::function<const std::vector<std::filesystem::path>&(ShaderTarget)> listPassShaders;
        std::function<std::filesystem::path(ShaderTarget)> selectedPassShader;
        std::function<const std::vector<std::filesystem::path>&()> listBuffers;
    };

    struct InspectorAssets
    {
        const ShaderLayoutLookup& layouts;
        const TextureThumbnailLookup& thumbnails;
        const AssetReveal& reveal;
        const TextureBrowserActions& textures;
        AssetPickerState& picker;
        const InspectorAssetSelection& selection;
        const ShaderParameterLayout* lightLayout = nullptr;
    };

    struct ShaderParameterEdit
    {
        std::vector<SceneEntity> targets;
        std::string slot, shader, name;
        std::optional<ShaderParameterValue> value; // An empty value restores inheritance.
        bool chooseResource = false;
        ShaderTarget domain = ShaderTarget::Surface;
    };

    struct SlotTextureEdit
    {
        std::vector<SceneEntity> targets;
        std::string slot;
        std::optional<std::string> texture;
        bool chooseFile = false;
    };

    class ScenePanels
    {
    public:
        bool Draw(World& world, const TextureThumbnailLookup& thumbnails = {}, const AssetReveal& reveal = {},
                  const TextureBrowserActions& textures = {}, const InspectorAssetSelection& assets = {});
        bool Draw(EntityRegistry& registry, const std::vector<PanelMeshOption>& models, const ShaderLayoutLookup& layouts = {},
                  const TextureThumbnailLookup& thumbnails = {}, const AssetReveal& reveal = {},
                  const TextureBrowserActions& textures = {}, const InspectorAssetSelection& assets = {},
                  const ShaderParameterLayout* lightLayout = nullptr);
        void SelectEntity(SceneEntity entity);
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
        MeshAssignment TakeMeshAssignment() { return std::exchange(pendingMesh, {}); }
        SceneEntity TakeAnimationEditorTarget() { return std::exchange(animationTarget, NullSceneEntity); }
        std::string TakeAnimationDrop() { return std::exchange(animationDrop, {}); }
        ShaderAssignment TakeShaderAssignment() { return std::exchange(pendingShader, {}); }
        ShaderParameterEdit TakeShaderParameterEdit() { return std::exchange(pendingParameter, {}); }
        SlotTextureEdit TakeSlotTextureEdit() { return std::exchange(pendingTexture, {}); }
        std::vector<SceneEntity> GetSelectedMeshes(const EntityRegistry& registry) const;
        bool HideUnselected(EntityRegistry& registry) const;
        bool ShowAll(EntityRegistry& registry) const;
        const std::vector<SceneEntity>& GetSelection() const { return selection; }
        SceneEntity GetSelectedEntity() const { return selection.empty() ? NullSceneEntity : selection.back(); }
        SceneEntity GetViewportCamera() const { return viewportCamera; }
        void SetViewportCamera(SceneEntity entity) { viewportCamera = entity; }
        void RenameSelection();
    private:
        enum class DetailsCategory { All, Transform, Mesh, Shaders, Instances, Camera, Light, Environment, PostProcess };
        void DrawDetailsCategories(const EntityRegistry& registry, SceneEntity entity, bool singleSelection);
        bool DrawHierarchy(EntityRegistry& registry, const AssetReveal& reveal);
        bool DrawInspector(EntityRegistry& registry, const std::vector<PanelMeshOption>& models, const InspectorAssets& assets);
        void SelectRange(const std::vector<SceneEntity>& visible, SceneEntity target, bool additive);
        std::vector<SceneEntity> selection;
        SceneEntity anchor = NullSceneEntity;
        SceneEntity viewportCamera = NullSceneEntity;
        bool focusName = false;
        bool focusDetails = false;
        std::string filter, propertyFilter, componentFilter;
        DetailsCategory detailsCategory = DetailsCategory::All;
        std::string selectedBone;
        LightDirectionDrag lightDirectionDrag;
        MeshAssignment pendingMesh;
        SceneEntity animationTarget = NullSceneEntity;
        std::string animationDrop;
        ShaderAssignment pendingShader;
        ShaderParameterEdit pendingParameter;
        SlotTextureEdit pendingTexture;
        AssetPickerState assetPicker;
        SceneEntity locked = NullSceneEntity;
        EntityRegistry clipboard;
        std::vector<SceneEntity> clipboardParents;
        std::variant<std::monostate, TransformComponent, CameraComponent, StaticMeshComponent, SkeletalMeshComponent, DirectionalLightComponent,
                     PointLightComponent, SpotLightComponent, WorldEnvironmentComponent, PostProcessVolumeComponent> propertyClipboard;
    };
}
