#pragma once

// Private frame assembly shared by pass implementations; not an editor/RHI interface.
#include "SceneTextures.h"
#include "SceneView.h"
#include "RasterizationRenderer/MeshDrawCommand.h"
#include "RasterizationRenderer/ViewportEnvironment.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include <memory>
#include <optional>

namespace MIKU
{
    struct SceneRenderContext
    {
        SceneRenderContext(RenderGraph& graph, const SceneView& view, ShaderCollection& shaders)
            : graph(graph), view(view), shaders(shaders) {}

        RenderGraph& graph;
        const SceneView& view;
        ShaderCollection& shaders;
        SceneTextures textures;
        SceneRenderSettings settings;
        SceneShadowData shadows;
        bool depthPrepass = false;
        bool valid = true;
        // Execution callbacks retain draw data after the Render() setup stack has returned.
        std::shared_ptr<const MeshDrawList> meshes;
        std::shared_ptr<const MeshDrawList> shadowMeshes;
        std::optional<ViewportEnvironment> environment;
    };

    inline void SetSceneViewport(RenderBackendCommandList& commands, uint32 width, uint32 height)
    {
        const RenderBackendViewport viewport{static_cast<float>(width), static_cast<float>(height)};
        const RenderBackendScissor scissor(width, height);
        commands.SetViewports(&viewport, 1);
        commands.SetScissors(&scissor, 1);
    }
}
