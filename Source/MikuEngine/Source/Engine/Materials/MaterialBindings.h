#pragma once
#include "Rendering/Renderer/Resources/RenderResources.h"
#include <cstddef>
#include <string>

namespace MIKU
{
    class AssetManager;
    struct MeshAsset;
    struct MeshComponent;
    struct MeshSlotOverrides;
    struct PostProcessSettings;
    struct SceneEnvironmentProxy;
    struct WorldEnvironmentSettings;

    // Resolve authored component values into renderer-owned snapshots during scene extraction.
    namespace MaterialBindings
    {
        bool BindingsChanged(const AssetManager& assets, const std::string& shader, const ShaderParameterValues& values);
        bool SurfaceBindingsChanged(const AssetManager& assets, const MeshAsset& asset, const MeshComponent& mesh);
        SurfaceRef BindSurface(const AssetManager& assets, const MeshAsset& asset, std::size_t section, const MeshSlotOverrides* slot);
        SceneEnvironmentProxy ResolveEnvironment(const AssetManager& assets, const WorldEnvironmentSettings& settings);
        ShaderBindings BindPostProcess(const AssetManager& assets, const PostProcessSettings& settings);
    }
}
