#pragma once

#include "Rendering/RenderGraph/RenderGraphHandles.h"
#include "Rendering/Renderer/RenderScene.h"

namespace MIKU
{
    class RenderGraph;
    class RenderGraphBuilder;
    class RenderGraphResourceRegistry;
    class RenderBackendCommandList;
    class SceneView;
    class ShaderCollection;
    enum class SceneViewMode;

    // All per-section inputs to one draw, captured before the graph executes.
    struct MeshDrawCommand
    {
        RenderGraphBufferHandle vertices;
        RenderGraphTextureHandle albedo;
        uint32 firstVertex, vertexCount, transformIndex;
        glm::vec4 baseColorFactor;
        MaterialAlphaMode alphaMode;
        float alphaCutoff;
        bool doubleSided, mirrored;
        float viewDepth;
        RenderBackendShaderHandle pixelShader;
        RenderGraphTextureHandle rampTexture;
        RenderGraphTextureHandle sphereTexture;
        SphereMapMode sphereMode;
        uint32 surfaceParametersOffset = 0;
    };

    class MeshDrawList
    {
    public:
        MeshDrawList(RenderGraph& graph, const SceneView& view, const ShaderCollection& shaders);
        bool IsValid() const { return valid; }
        void DeclareReads(RenderGraphBuilder& builder) const;
        void DrawOpaque(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawTranslucent(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
    private:
        void Record(const std::vector<MeshDrawCommand>& draws, RenderBackendCommandList& commands,
                    const RenderGraphResourceRegistry& registry) const;
        std::vector<MeshDrawCommand> opaque, translucent;
        RenderGraphBufferHandle transforms;
        RenderGraphBufferHandle surfaceParameters;
        std::vector<RenderGraphTextureHandle> surfaceTextures;
        bool valid = true;
        RenderGraphBufferHandle lights;
        uint32 lightCount = 0;
        SceneViewMode viewMode;
        RenderBackendShaderHandle vertexShader, pixelShader;
    };
}
