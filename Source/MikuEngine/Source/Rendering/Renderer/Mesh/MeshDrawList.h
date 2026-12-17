#pragma once
#include "MeshDrawCommand.h"
#include <map>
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
        RenderGraphBufferHandle GetShadowRegions() const { return surfaceInputs.shadowRegions; }
        RenderGraphBufferHandle GetLightParameters() const { return lightParameters; }
        uint32 GetLightCount() const { return lightCount; }
        void DeclareReads(RenderGraphBuilder& builder) const;
        void DeclareDepthReads(RenderGraphBuilder& builder) const;
        void DrawOpaque(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawSky(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
        void DrawDepth(RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) const;
    private:
        friend class SceneRenderer;
        bool Collect(RenderGraph& graph, MeshViewData& shared, const glm::mat4* shadowClip,
                     const SceneShadowProjection* shadowProjection, bool directionalShadow, uint32 layerMask,
                     glm::uvec4 rasterViewport);
        std::vector<MeshDrawCommand> opaque, sky, beforeFog, translucent, afterFocus, depth;
        struct SurfaceLayer
        {
            std::vector<MeshDrawCommand> base, color;
        };
        std::map<uint8, SurfaceLayer> layers;
        std::vector<MeshDrawCommand> receivers, reflectionSky, reflectionLayers, distortion, customDepth;
        bool reflectTranslucency = false;
        bool needsReflections = false, needsReflectionPyramid = false, needsSurfaceContact = false;
        ShaderArguments surfaceArguments, depthArguments, customDepthArguments;
        ScenePassInputs surfaceInputs;
        ShaderArguments velocityArguments;
        std::vector<MeshDrawCommand> velocity;
        RenderGraphBufferHandle indirect, sourceInputs;
        void DeclareInstances(RenderGraphBuilder& builder) const;
        RenderGraphBufferHandle lights, lightParameters;
        uint32 lightCount = 0;
        RenderBackendShaderHandle vertexShader;
    };
}
