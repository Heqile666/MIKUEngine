#include "mikupch.h"
#include "PostProcessing.h"
#include "ScreenPass.h"

namespace MIKU
{
    namespace
    {
        RenderGraphTextureHandle AddBloomPyramid(SceneRenderContext& context, RenderGraphTextureHandle color)
        {
            if (!context.settings.bloomMipCount || context.settings.bloomMipCount > 12)
            { context.valid = Log::Error("Bloom mip count must be between 1 and 12"); return {}; }
            std::vector<RenderGraphTextureHandle> levels;
            std::vector<glm::uvec2> extents;
            glm::uvec2 extent{context.view.displayWidth, context.view.displayHeight};
            RenderGraphTextureHandle source = color;
            SceneShader::ScreenPassConstants settings{};
            for (uint32 mip = 0; mip < context.settings.bloomMipCount; ++mip)
            {
                const glm::uvec2 sourceExtent = extent;
                extent = glm::max((extent + 1u) / 2u, glm::uvec2(1));
                const RenderGraphTextureHandle level = CreateScreenPassTarget(context, "BloomDownsample",
                    extent.x, extent.y, RenderBackendTextureFormat::R11G11B10Float);
                settings.inverseSize = 1.0f / glm::vec2(mip ? extent : sourceExtent);
                const float knee = context.settings.bloomThreshold * context.settings.bloomKnee + 0.00001f;
                settings.parameters = {context.settings.bloomThreshold, context.settings.bloomThreshold - knee, knee * 2, 0.25f / knee};
                AddScreenPass(context, mip ? "BloomReduce" : "BloomPrefilter",
                    mip ? ShaderID::BloomReducePS : ShaderID::BloomPrefilterPS,
                    {source, {}, {}, {}}, level, extent.x, extent.y, settings);
                levels.push_back(level);
                extents.push_back(extent);
                source = level;
                if (extent == glm::uvec2(1)) { break; }
            }
            for (size_t mip = levels.size() - 1; mip > 0; --mip)
            {
                const glm::uvec2 outputExtent = extents[mip - 1];
                const RenderGraphTextureHandle output = CreateScreenPassTarget(context, "BloomUpsample",
                    outputExtent.x, outputExtent.y, RenderBackendTextureFormat::R11G11B10Float);
                settings.inverseSize = 1.0f / glm::vec2(outputExtent);
                settings.parameters = {context.settings.bloomScatter, 0, 0, 0};
                AddScreenPass(context, "BloomUpsample", ShaderID::BloomUpsamplePS,
                    {source, {}, {}, levels[mip - 1]}, output, outputExtent.x, outputExtent.y, settings);
                source = output;
            }
            return source;
        }
    }

    RenderGraphTextureHandle AddBloomPasses(SceneRenderContext& context, RenderGraphTextureHandle color)
    {
        if (context.settings.bloomIntensity <= 0.0f) { return {}; }
        if (context.settings.bloomMipCount > 1) { return AddBloomPyramid(context, color); }
        const uint32 width = (std::max)(context.view.displayWidth / 4, 1u);
        const uint32 height = (std::max)(context.view.displayHeight / 4, 1u);
        const RenderBackendTextureFormat format = RenderBackendTextureFormat::R16G16B16A16Float;
        const RenderGraphTextureHandle downsample = CreateScreenPassTarget(context, "BloomDownsample", width, height, format);
        const RenderGraphTextureHandle horizontal = CreateScreenPassTarget(context, "BloomHorizontal", width, height, format);
        const RenderGraphTextureHandle vertical = CreateScreenPassTarget(context, "BloomVertical", width, height, format);
        SceneShader::ScreenPassConstants settings{};
        settings.inverseSize = {1.0f / context.view.displayWidth, 1.0f / context.view.displayHeight};
        settings.parameters.x = context.settings.bloomThreshold;
        AddScreenPass(context, "BloomDownsample", ShaderID::BloomDownsamplePS, {color, {}, {}, {}}, downsample, width, height, settings);
        settings.inverseSize = {1.0f / width, 1.0f / height};
        settings.direction = {1, 0};
        AddScreenPass(context, "BloomBlurHorizontal", ShaderID::BloomBlurPS, {downsample, {}, {}, {}}, horizontal, width, height, settings);
        settings.direction = {0, 1};
        AddScreenPass(context, "BloomBlurVertical", ShaderID::BloomBlurPS, {horizontal, {}, {}, {}}, vertical, width, height, settings);
        return vertical;
    }
}
