#include "mikupch.h"
#include "ViewUniforms.h"
#include "Rendering/Renderer/Resources/ShaderArguments.h"
#include "SceneView.h"
#include "SceneViewState.h"
#include "Rendering/Renderer/Resources/RenderResources.h"
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Shared/SceneDrawData.h"

namespace MIKU
{
    RenderGraphBufferHandle BuildViewUniforms(RenderGraph& graph, const SceneView& view, const SceneShadowData* shadows,
                                             const glm::mat4* worldToClipOverride, ViewUniformPass pass,
                                             glm::uvec4 rasterViewport)
    {
        SceneShader::ViewUniforms viewData{};
        if (worldToClipOverride)
        {
            // Authored clip-space offsets belong to the matching atlas crop.
            // A fitted frustum has a different depth span on each pose.
            viewData.shadowDepthPass = pass == ViewUniformPass::FittedDirectionalDepth ? 2u : 1u;
            viewData.worldToShadow = *worldToClipOverride;
        }
        viewData.cameraPosition = glm::vec4(view.GetCameraPosition(), 1.0f);
        const bool selection = pass == ViewUniformPass::Selection;
        const bool displayPass = pass == ViewUniformPass::Display || selection;
        viewData.customDepthPass = pass == ViewUniformPass::CustomDepth;
        const uint32 width = displayPass ? view.displayWidth : view.renderWidth;
        const uint32 height = displayPass ? view.displayHeight : view.renderHeight;
        viewData.rasterViewport = worldToClipOverride ? glm::vec4(rasterViewport) : glm::vec4(0, 0, width, height);
        viewData.viewportSize = {width, height, 1.0f / width, 1.0f / height};
        viewData.displaySize = {view.displayWidth, view.displayHeight, 1.f / view.displayWidth, 1.f / view.displayHeight};
        viewData.linearOutput = view.UsesHdr();
        viewData.additiveDistortion = view.GetScene()->GetEnvironment().additiveDistortion;
        viewData.worldTimeSeconds = view.worldTimeSeconds;
        viewData.sampleIndex = !selection && view.GetViewState() ? view.GetViewState()->GetSampleIndex() : 0;
        const auto* tonemapper = view.GetReplacingTonemapper();
        viewData.hasScreenFog = tonemapper && tonemapper->bindings.shader->screenFog;
        viewData.bloomIntensity = view.GetPostProcessSettings().bloomIntensity;
        const auto& reference = view.GetScene()->GetEnvironment().worldToReference;
        viewData.worldToReference = glm::mat4(reference);
        viewData.referenceToWorld = glm::mat4(glm::inverse(reference));
        viewData.shadowFilterScaleX = viewData.shadowFilterScaleY = 1.f;
        viewData.worldToView = view.GetViewMatrix();
        viewData.viewToWorld = glm::inverse(viewData.worldToView);
        // Selection clips geometry on the display grid. Cancelling jitter via a shifted
        // viewport happens after clip-space clipping and can lose the last row or column.
        viewData.viewToClip = selection ? view.GetUnjitteredProjectionMatrix() : view.GetProjectionMatrix();
        viewData.clipToView = glm::inverse(viewData.viewToClip);
        viewData.worldToClip = selection ? view.GetUnjitteredWorldToClipMatrix() : view.GetWorldToClipMatrix();
        viewData.clipToWorld = glm::inverse(viewData.worldToClip);
        viewData.unjitteredWorldToClip = view.GetUnjitteredWorldToClipMatrix();
        viewData.unjitteredClipToWorld = glm::inverse(viewData.unjitteredWorldToClip);
        const glm::mat4& projection = viewData.viewToClip;
        viewData.depthReconstruction = {1.f / projection[3][2], projection[2][2] / projection[3][2],
            projection[3][2] / (1.f + projection[2][2]), projection[2][2] != 0.f ? projection[3][2] / projection[2][2] : 0.f};
        const glm::vec2 jitter = selection ? glm::vec2(0.f) : view.sampleOffset;
        viewData.temporalJitter = {jitter.x, jitter.y, jitter.x / width, jitter.y / height};
        if (shadows && shadows->primaryDirectional != UINT32_MAX)
        {
            const uint32 index = shadows->primaryDirectional;
            const auto& options = view.GetScene()->GetLights()[index].shadow;
            viewData.worldToShadow = shadows->tiles[index].projection;
            viewData.shadowReceiverBias = options.receiverBias;
            viewData.shadowStrength = options.strength;
            viewData.shadowFilterRadius = options.filterRadius;
            viewData.hasShadows = 1;
            viewData.shadowLightIndex = index;
            if (options.projection)
            {
                viewData.shadowFilterScaleX = options.projection->filterScale.x;
                viewData.shadowFilterScaleY = options.projection->filterScale.y;
            }
            const glm::vec2 atlas = shadows->atlasExtent;
            const glm::uvec4& viewport = shadows->tiles[index].viewport;
            viewData.shadowAtlasTransform = {viewport.x / atlas.x, 1.f - (viewport.y + viewport.w) / atlas.y,
                viewport.z / atlas.x, viewport.w / atlas.y};
        }
        for (const LightSceneProxy& light : view.GetScene()->GetLights())
        { if (light.type == RenderLightType::Directional) { ++viewData.directionalLightCount; } }
        RenderGraphParameters uniforms;
        uniforms.Append(viewData);
        return graph.CreateParameterBuffer(std::move(uniforms), "ViewUniforms", sizeof(viewData));
    }

    bool BuildViewLights(RenderGraph& graph, const SceneView& view, const SceneShadowData* shadows, ScenePassInputs& inputs)
    {
        const auto& entries = view.GetScene()->GetLights();
        const size_t wordsPerLight = entries.empty() ? 0 : entries.front().parameters.size();
        RenderGraphParameters extensions;
        std::vector<SceneShader::SceneLight> sceneLights;
        RenderGraphParameters shadowRegions;
        for (const LightSceneProxy& entry : entries)
        {
            SceneShader::SceneLight light{};
            light.position = entry.position;
            light.type = static_cast<uint32>(entry.type);
            light.direction = entry.direction;
            light.coneCosine = entry.coneCosine;
            light.color = entry.color;
            light.intensity = entry.intensity;
            light.range = entry.range;
            light.sourceRadius = entry.sourceRadius;
            light.sourceLength = entry.sourceLength;
            light.sourceTangent = entry.GetSourceTangent();
            light.softSourceRadius = entry.softSourceRadius;
            light.falloffExponent = entry.falloffExponent;
            light.innerConeCosine = entry.innerConeCosine;
            light.inverseSquaredFalloff = entry.inverseSquaredFalloff;
            light.diffuseScale = entry.diffuseScale;
            light.specularScale = entry.specularScale;
            if (entry.parameters.size() != wordsPerLight) { return Log::Error("Inconsistent per-light layout"); }
            extensions.words.insert(extensions.words.end(), entry.parameters.begin(), entry.parameters.end());
            if (shadows && shadows->depth)
            {
                const ShadowTile& tile = shadows->tiles[sceneLights.size()];
                light.shadowRegionStart = static_cast<uint32>(shadowRegions.words.size() * sizeof(uint32) / sizeof(SceneShader::SceneShadowRegion));
                light.shadowRegionCount = static_cast<uint32>(tile.regions.size());
                light.defaultShadowMask = tile.defaultMask;
                for (const auto& region : tile.regions)
                {
                    shadowRegions.Append(SceneShader::SceneShadowRegion{region.projection, glm::vec4(region.viewport), region.mask});
                }
                light.shadowMatrix = tile.projection;
                light.shadowRect = glm::vec4(tile.viewport);
                light.shadowStrength = tile.viewport.z ? entry.shadow.strength : 0.f;
            }
            const float receiverBias = entry.shadow.receiverBias;
            const LightShadowBias bias = entry.shadowBias.value_or(LightShadowBias{receiverBias, receiverBias, receiverBias});
            light.shadowBias = {bias.slope, bias.normal, bias.depth};
            sceneLights.push_back(light);
        }
        if (!sceneLights.empty())
        {
            inputs.lightCount = static_cast<uint32>(sceneLights.size());
            const RenderBackendBufferDescription lightDesc = RenderBackendBufferDescription::Create(sizeof(SceneShader::SceneLight), inputs.lightCount,
                RenderBackendBufferCreateFlags::StructuredBuffer | RenderBackendBufferCreateFlags::ShaderResource);
            inputs.lights = graph.CreateBuffer(lightDesc, "ViewLights");
            graph.UploadBufferDeferred(inputs.lights, sceneLights.data(), lightDesc.size, RenderGraphSourceDataLifetimeHint::OnlyValidNow);
        }
        if (wordsPerLight)
        { inputs.lightParameters = graph.CreateParameterBuffer(std::move(extensions), "LightParameters", uint32(wordsPerLight * sizeof(uint32))); }
        if (!shadowRegions.words.empty())
        {
            inputs.shadowRegions = graph.CreateParameterBuffer(std::move(shadowRegions), "DirectionalShadowRegions", sizeof(SceneShader::SceneShadowRegion));
        }
        if (shadows) { inputs.shadowDepth = shadows->depth; }
        return graph.IsValid();
    }
}
