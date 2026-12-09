#include "mikupch.h"
#include "SceneRenderer.h"
#include "SceneRendering.h"
#include "ShaderCollection.h"

namespace MIKU
{
    bool SceneRenderer::InitViews(SceneRenderContext& context) const
    {
        if (!context.view.IsValid() || !context.textures.Initialize(context.graph, context.view)) { return false; }
        context.settings = context.view.GetRenderScene()->GetRenderSettings();
        context.depthPrepass = context.settings.UsesHdr() || context.textures.separateDepth;
        if (context.depthPrepass || context.settings.shadows)
        {
            if (!shaders.GetOrLoadShader(ShaderID::DepthOnlyPS) || !shaders.GetOrLoadShader(ShaderID::DepthNormalsPS)) { return false; }
        }
        if (!PrepareShadowDepths(context)) { return false; }
        context.meshes = std::make_shared<MeshDrawList>(context.graph, context.view, context.shaders,
            &context.shadows, context.depthPrepass, nullptr, &context.textures);
        if (!context.meshes->IsValid()) { return false; }
        if (context.view.environment != SceneViewEnvironment::None)
        {
            context.environment.emplace(context.view, context.shaders);
            const bool requiresGrid = context.view.environment == SceneViewEnvironment::StudioWithGrid;
            if (!context.environment->IsValid(requiresGrid)) { return false; }
        }
        return context.graph.IsValid();
    }
}
