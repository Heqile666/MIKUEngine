#pragma once
#include "Engine/Materials/Material.h"
#include "Engine/World/EntityRegistry.h"
#include "Rendering/Shader/ShaderLayout.h"
#include "Rendering/Shader/Shader.h"
#include "Framework/UI/TextureThumbnail.h"
#include <array>
#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace MIKU
{
    class AssetManager;
    class World;
    struct MeshAssetInfo;
    struct MeshSlot;
    struct MeshSlotOverrides;
    struct PrimitiveSceneProxy;
    using PrimitiveLookup = std::function<const PrimitiveSceneProxy*(SceneEntity)>;

    struct PanelMeshOption
    {
        std::string key;
        const MeshAssetInfo& info;
    };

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

    // Owned by one Details panel. Debug samples never enter the scene or its undo history.
    struct MotionResponseHistory
    {
        static constexpr unsigned windowSteps = 240; // Two seconds of 120 Hz simulation.
        struct Sample
        {
            std::uint64_t step;
            std::array<float, 4> verticalMm{}; // Chest L/R, thigh L/R.
        };
        SceneEntity subject = NullSceneEntity;
        unsigned channels = 0;
        std::deque<Sample> samples;
        void Update(SceneEntity entity, const SecondaryMotionDebug* debug);
    };
    using SectionMotionHistory = std::map<uint32, MotionResponseHistory>;

    // The copy exists only while the Save As dialog is open. No per-volume parameter overrides.
    struct PostProcessMaterialDraft
    {
        Material value;
        std::vector<SceneEntity> targets;
        size_t index = 0;
        std::string error;
    };

    struct LightingModelAssignment
    {
        std::vector<SceneEntity> targets;
        LightingModel model = LightingModel::Default;
    };

    struct ShaderAssignment
    {
        std::string asset;
        std::vector<SceneEntity> targets;
        bool chooseFile = false;
        std::string slotName;
        std::vector<std::pair<std::string, std::uint32_t>> modelBindings;
        ShaderTarget domain = ShaderTarget::Surface;
        bool material = false;
        bool saveMaterialAs = false;
        std::optional<size_t> postProcessIndex; // No index appends a material to each volume.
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
        std::filesystem::path postProcessMaterial;
        std::function<const std::vector<std::filesystem::path>&()> listPostProcessMaterials;
        std::function<const std::vector<std::filesystem::path>&()> listBuffers;
        std::function<TextureThumbnail(const PrimitiveSceneProxy&, size_t)> batchThumbnail;
        std::function<void(const std::filesystem::path&, const PrimitiveSceneProxy&, size_t, const std::string&)> openBatch;
        std::filesystem::path material;
        std::function<const std::vector<std::filesystem::path>&()> listMaterials;
        const AssetManager* assetManager = nullptr;
        std::function<const std::vector<std::filesystem::path>&()> listVoiceLibraries;
        std::function<const std::vector<std::filesystem::path>&()> listMotionPresets;
        std::function<bool(SceneEntity)> drawAnimationAssignment;
        std::function<void()> openClothPaint;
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
        const PrimitiveSceneProxy* primitive = nullptr;
        World* world = nullptr;
        std::optional<uint32> selectedMeshSection;
        std::function<void(uint32)> selectMeshSection;

        const Material& ResolveMaterial(const MeshSlot& slot, const MeshSlotOverrides* overrides) const;
    };

    struct ShaderParameterEdit
    {
        std::vector<SceneEntity> targets;
        std::string slot, shader, name;
        std::optional<ShaderParameterValue> value; // An empty value restores inheritance.
        bool chooseResource = false;
        ShaderTarget domain = ShaderTarget::Surface;
    };
}
