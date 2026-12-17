#pragma once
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
    struct MeshAssetInfo;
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
        std::function<TextureThumbnail(const PrimitiveSceneProxy&, size_t)> batchThumbnail;
        std::function<void(const std::filesystem::path&, const PrimitiveSceneProxy&, size_t, const std::string&)> openBatch;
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
}
