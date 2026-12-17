#pragma once
#include "MeshDrawCommand.h"
#include "Rendering/Renderer/Resources/ShaderArguments.h"

namespace MIKU
{
    class RenderBackendCommandList;
    struct SceneShadowProjection;
    struct MeshViewData;

    class MeshDrawList
    {
    public:
        RenderGraphBufferHandle GetViewUniforms() const { return surfaceArguments.view; }
        RenderGraphBufferHandle GetLightBuffer() const { return lights; }
        RenderGraphBufferHandle GetLightParameters() const { return lightParameters; }
        uint32 GetLightCount() const { return lightCount; }
        bool HasTranslucency() const { return !translucent.empty(); }
        void DeclareReads(RenderGraphBuilder& builder) const;
        void DeclareDepthReads(RenderGraphBuilder& builder) const;
        void DrawOpaque(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawSky(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawTranslucent(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawDepth(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
    private:
        friend class SceneRenderer;
        bool Collect(RenderGraph& graph, MeshViewData& shared, const glm::mat4* shadowClip,
                     const SceneShadowProjection* shadowProjection);
        std::vector<MeshDrawCommand> opaque, sky, translucent, depth;
        ShaderArguments surfaceArguments, depthArguments;
        RenderGraphBufferHandle lights, lightParameters;
        uint32 lightCount = 0;
        RenderBackendShaderHandle vertexShader;
    };
}
