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
    struct SceneTextures;
    enum class SceneViewMode;

    struct SceneShadowData
    {
        RenderGraphTextureHandle depth;
        glm::mat4 worldToShadow{1.0f};
        uint32 lightIndex = 0;
        glm::uvec2 atlasExtent{0, 0};
        glm::uvec4 viewport{0, 0, 0, 0};
    };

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
        bool isSky = false;
        RenderGraphBufferHandle customVertexAttributes;
        uint32 customVertexStride = 0;
        SurfaceRenderState renderState;
        RenderBackendShaderHandle depthNormalsProgram;
    };

    class MeshDrawList
    {
    public:
        RenderGraphBufferHandle GetViewUniforms() const { return viewUniforms; }
        RenderGraphBufferHandle GetLightBuffer() const { return lights; }
        uint32 GetLightCount() const { return lightCount; }
        MeshDrawList(RenderGraph& graph, const SceneView& view, const ShaderCollection& shaders,
                     const SceneShadowData* shadows = nullptr, bool depthPrimed = false,
                     const glm::mat4* worldToClipOverride = nullptr, const SceneTextures* sceneTextures = nullptr);
        bool IsValid() const { return valid; }
        bool HasTranslucency() const { return !translucent.empty(); }
        void DeclareReads(RenderGraphBuilder& builder) const;
        void DeclareDepthReads(RenderGraphBuilder& builder) const;
        void DrawOpaque(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawSky(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawTranslucent(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawDepth(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawDepthNormals(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
    private:
        enum class MeshPass { Base, Depth, DepthNormals };
        void DeclareResources(RenderGraphBuilder& builder, bool surfacePass) const;
        void Record(const std::vector<MeshDrawCommand>& draws, RenderBackendCommandList& commands,
                    const RenderGraphResourceRegistry& registry, MeshPass pass = MeshPass::Base) const;
        std::vector<MeshDrawCommand> opaque, sky, translucent;
        RenderGraphBufferHandle transforms;
        RenderGraphBufferHandle surfaceParameters;
        RenderGraphBufferHandle viewUniforms;
        RenderGraphTextureHandle shadowDepth;
        RenderGraphTextureHandle sceneDepth, sceneNormals, sceneShadingMask, sceneLighting;
        std::vector<RenderGraphTextureHandle> surfaceTextures;
        std::vector<RenderGraphBufferHandle> surfaceBuffers;
        bool valid = true;
        RenderGraphBufferHandle lights;
        uint32 lightCount = 0;
        SceneViewMode viewMode;
        RenderBackendShaderHandle vertexShader, pixelShader;
        RenderBackendShaderHandle depthShader, depthNormalsShader;
        bool depthPrimed = false;
    };
}
