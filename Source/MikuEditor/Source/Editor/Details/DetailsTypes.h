#pragma once
#include "Engine/Materials/Material.h"
#include "Engine/World/EntityRegistry.h"
#include "Rendering/Shader/ShaderLayout.h"
#include "Rendering/Shader/Shader.h"
#include "Framework/UI/TextureThumbnail.h"
#include <cstdint>
#include <filesystem>
#include <functional>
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
