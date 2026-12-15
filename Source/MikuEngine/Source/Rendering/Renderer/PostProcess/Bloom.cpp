#include "mikupch.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"

namespace MIKU
{
    RenderGraphTextureHandle SceneRenderer::AddBloomPyramid(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (!postProcess.bloomMipCount || postProcess.bloomMipCount > 12)
        { valid = Log::Error("Bloom mip count must be between 1 and 12"); return {}; }
        std::vector<RenderGraphTextureHandle> levels;
        std::vector<glm::uvec2> extents;
        glm::uvec2 extent{view.displayWidth, view.displayHeight};
        RenderGraphTextureHandle source = color;
        SceneShader::ScreenPassConstants settings{};
        for (uint32 mip = 0; mip < postProcess.bloomMipCount; ++mip)
        {
            const glm::uvec2 sourceExtent = extent;
            extent = glm::max((extent + 1u) / 2u, glm::uvec2(1));
            const RenderGraphTextureHandle level = CreateScreenPassTarget(graph, "BloomDownsample",
                extent.x, extent.y, RenderBackendTextureFormat::R11G11B10Float);
            settings.inverseSize = 1.0f / glm::vec2(mip ? extent : sourceExtent);
            const float knee = postProcess.bloomThreshold * postProcess.bloomKnee + 0.00001f;
            settings.parameters = {postProcess.bloomThreshold, postProcess.bloomThreshold - knee, knee * 2, 0.25f / knee};
            AddScreenPass(graph, mip ? "BloomReduce" : "BloomPrefilter",
                mip ? ShaderID::BloomReducePS : ShaderID::BloomPrefilterPS,
                ScreenPassInputs{}.Color(source), level, extent.x, extent.y, settings);
            levels.push_back(level);
            extents.push_back(extent);
            source = level;
            if (extent == glm::uvec2(1)) { break; }
        }
        for (size_t mip = levels.size() - 1; mip > 0; --mip)
        {
            const glm::uvec2 outputExtent = extents[mip - 1];
            const RenderGraphTextureHandle output = CreateScreenPassTarget(graph, "BloomUpsample",
                outputExtent.x, outputExtent.y, RenderBackendTextureFormat::R11G11B10Float);
            settings.inverseSize = 1.0f / glm::vec2(outputExtent);
            settings.parameters = {postProcess.bloomScatter, 0, 0, 0};
            AddScreenPass(graph, "BloomUpsample", ShaderID::BloomUpsamplePS,
                ScreenPassInputs{}.Color(source).Bloom(levels[mip - 1]), output, outputExtent.x, outputExtent.y, settings);
            source = output;
        }
        return source;
    }

    RenderGraphTextureHandle SceneRenderer::AddBloomPasses(RenderGraph& graph, RenderGraphTextureHandle color)
    {
        if (postProcess.bloomIntensity <= 0.0f) { return {}; }
        if (postProcess.bloomMipCount > 1) { return AddBloomPyramid(graph, color); }
        const uint32 width = (std::max)(view.displayWidth / 4, 1u);
        const uint32 height = (std::max)(view.displayHeight / 4, 1u);
        const RenderBackendTextureFormat format = RenderBackendTextureFormat::R16G16B16A16Float;
        const RenderGraphTextureHandle downsample = CreateScreenPassTarget(graph, "BloomDownsample", width, height, format);
        const RenderGraphTextureHandle horizontal = CreateScreenPassTarget(graph, "BloomHorizontal", width, height, format);
        const RenderGraphTextureHandle vertical = CreateScreenPassTarget(graph, "BloomVertical", width, height, format);
        SceneShader::ScreenPassConstants settings{};
        settings.inverseSize = {1.0f / view.displayWidth, 1.0f / view.displayHeight};
        settings.parameters.x = postProcess.bloomThreshold;
        AddScreenPass(graph, "BloomDownsample", ShaderID::BloomDownsamplePS, ScreenPassInputs{}.Color(color), downsample, width, height, settings);
        settings.inverseSize = {1.0f / width, 1.0f / height};
        settings.direction = {1, 0};
        AddScreenPass(graph, "BloomBlurHorizontal", ShaderID::BloomBlurPS, ScreenPassInputs{}.Color(downsample), horizontal, width, height, settings);
        settings.direction = {0, 1};
        AddScreenPass(graph, "BloomBlurVertical", ShaderID::BloomBlurPS, ScreenPassInputs{}.Color(horizontal), vertical, width, height, settings);
        return vertical;
    }
}
