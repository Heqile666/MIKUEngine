#include "mikupch.h"
#include "Shared/SceneDrawData.h"
#include "Rendering/Renderer/Passes/ScreenPass.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Renderer/View/SceneViewState.h"

namespace MIKU
{
    // Index a filter by its destination level and a material by its order within the stage.
    std::string SceneRenderer::IndexedPostProcessEvent(const char* name, size_t index)
    {
        return std::string(name) + "[" + std::to_string(index) + "]";
    }

    // The project supplies the coverage and response. Filter only its isolated
    // background radiance, at scene resolution before late translucency.
    void SceneRenderer::AddLightWrapPasses(RenderGraph& graph, const PostProcessMaterialPass& pass)
    {
        const auto& bindings = pass.bindings;
        constexpr auto format = RenderBackendTextureFormat::R16G16B16A16Float;
        const glm::uvec2 full{view.renderWidth, view.renderHeight};
        std::array<glm::uvec2, 5> sizes{};
        auto size = full;
        for (auto& level : sizes)
        {
            size = (size + 1u) / 2u;
            level = size;
        }
        ScenePassInputs inputs{};
        inputs.color = textures.color;
        inputs.depth = textures.depth;
        inputs.layerDepth = textures.layerDepth;
        inputs.surfaceMask = textures.surfaceMask;
        // A point sample on the boundary of a 2x2 footprint depends on the
        // physical texture extent. Keep the coverage grid aligned to the
        // half-resolution pass, even when the last footprint is incomplete.
        const glm::uvec2 extent = sizes[0] * 2u;
        const auto mode = bindings.shader->layout.lightWrapMask;
        if (mode != LightWrapMaskMode::Native && extent != full)
        {
            const auto mask = textures.surfaceMask;
            const bool offsets = mode == LightWrapMaskMode::PixelOffsets;
            const auto padded = CreateScreenPassTarget(graph, "LightWrapCoverage", extent.x, extent.y,
                offsets ? RenderBackendTextureFormat::R8G8B8A8Unorm : graph.GetTextureDesc(mask).format);
            SceneShader::ScreenPassConstants params{};
            params.parameters.x = offsets ? 1.f : 0.f;
            AddScreenPass(graph, "LightWrap::PadCoverage", ShaderID::LightWrapCoveragePS,
                ScreenPassInputs{}.Color(mask), padded, extent.x, extent.y, params);
            inputs.surfaceMask = padded;
        }
        auto setup = CreateScreenPassTarget(graph, "LightWrapSetup", sizes[0].x, sizes[0].y, format);
        if (!AddScreenPass(graph, "LightWrap::Setup", bindings, inputs, setup, ScreenPassEntry::LightWrapSetup))
        { valid = false; return; }

        auto source = setup;
        auto filter = [&](size_t from, size_t to) {
            const bool up = to < from;
            const auto eventName = IndexedPostProcessEvent(up ? "LightWrap::Upsample" : "LightWrap::Downsample", to);
            const auto dest = sizes[to];
            auto target = CreateScreenPassTarget(graph, up ? "LightWrapUp" : "LightWrapDown", dest.x, dest.y, format);
            SceneShader::ScreenPassConstants params{};
            params.inverseSize = 1.f / glm::vec2(sizes[from]);
            params.direction = 1.f / glm::vec2(dest);
            ScreenPassInputs samples{};
            samples.color = source;
            if (to == 0) { samples.blurred = setup; }
            AddScreenPass(graph, eventName.c_str(), up ? ShaderID::LightWrapUpPS : ShaderID::LightWrapDownPS,
                          samples, target, dest.x, dest.y, params);
            source = target;
        };
        for (size_t i = 1; i < sizes.size(); ++i) { filter(i - 1, i); }
        for (size_t i = sizes.size() - 1; i != 0; --i) { filter(i, i - 1); }

        inputs.layerDepth = {};
        inputs.lightWrap = source;
        auto result = CreateScreenPassTarget(graph, "LightWrapComposite", full.x, full.y, format);
        if (!AddScreenPass(graph, "LightWrap::Composite", bindings, inputs, result, ScreenPassEntry::LightWrapComposite))
        { valid = false; return; }
        textures.color = BlendPostProcessMaterial(graph, textures.color, result, pass.weight, "LightWrap");
    }

    void SceneRenderer::AddLocalExposurePasses(RenderGraph& graph, ScenePassInputs& inputs, const ShaderBindings& bindings)
    {
        using Format = RenderBackendTextureFormat;
        using Data = SceneShader::ScreenPassConstants;
        glm::uvec2 size{view.displayWidth, view.displayHeight};
        auto source = inputs.color;
        // Accumulate the bilateral grid at quarter resolution. The low-frequency
        // path continues reducing linear color before applying the logarithm.
        for (uint32 level = 0; level < 4; ++level)
        {
            // Use a 4x4 box for the grid input. Later reductions use the
            // overlapping four-tap filter at half the destination texel size.
            const uint32 scale = level ? 2u : 4u;
            Data settings{};
            settings.inverseSize = 1.0f / glm::vec2(size);
            size = (size + (scale - 1u)) / scale;
            settings.direction = (level ? 0.5f : 0.25f) / glm::vec2(size);
            const auto target = CreateScreenPassTarget(graph, "ExposureReduce", size.x, size.y, Format::R11G11B10Float);
            const auto eventName = IndexedPostProcessEvent("LocalExposure::Downsample", level);
            AddScreenPass(graph, eventName.c_str(), ShaderID::ExposureReducePS,
                ScreenPassInputs{}.Color(source), target, size.x, size.y, settings);
            source = target;
            if (level != 0) { continue; }

            const glm::uvec2 tiles = (size + 63u) / 64u;
            const auto shader = shaders.GetOrLoadShader(ShaderID::LocalExposureGridCS);
            if (!shader) { valid = false; return; }
            auto desc = RenderBackendTextureDesc::CreateTexture2D(tiles.x * 32u, tiles.y, 1, Format::R32G32Float);
            desc.flags = RenderBackendTextureCreateFlags::UnorderedAccess | RenderBackendTextureCreateFlags::ShaderResource;
            inputs.localExposureGrid = graph.CreateTexture(desc, "LocalExposureGrid");
            RenderGraphParameters block;
            block.Append(Data{});
            block.Bind(offsetof(Data, colorIndex), source);
            block.Bind(offsetof(Data, outputIndex), inputs.localExposureGrid, RenderGraphParameters::Access::UAV, 0);
            ShaderArguments args;
            args.pass = graph.CreateParameterBuffer(std::move(block), "LocalExposureGridConstants", sizeof(Data));
            graph.AddPass("LocalExposure::BuildBilateralGrid", RenderGraphPassFlags::Compute, [=](RenderGraphBuilder& builder) {
                args.Declare(builder);
                return [=](RenderBackendCommandList& commands, const RenderGraphResourceRegistry& registry) {
                    commands.Dispatch(shader, args.Resolve(registry), tiles.x, tiles.y, 1);
                };
            });
        }

        // An optional project entry supplies the log luminance and a second
        // scalar field to filter with the same separable kernel.
        const auto format = bindings.shader->localExposure ? Format::R16G16Float : Format::R16Float;
        const auto logLight = CreateScreenPassTarget(graph, "LogLuminance", size.x, size.y, format);
        if (bindings.shader->localExposure)
        {
            ScenePassInputs reduced{};
            reduced.color = source;
            reduced.normals = inputs.normals;
            reduced.depth = inputs.depth;
            if (!AddScreenPass(graph, "LocalExposure::SetupLogLuminance", bindings, reduced, logLight, ScreenPassEntry::LocalExposure))
            { valid = false; return; }
        }
        else
        {
            AddScreenPass(graph, "LocalExposure::SetupLogLuminance", ShaderID::ExposureLogPS, ScreenPassInputs{}.Color(source),
                logLight, size.x, size.y, Data{});
        }
        const uint32 halfWidth = (size.x + 1u) / 2u;
        const auto horizontal = CreateScreenPassTarget(graph, "ExposureHorizontal", halfWidth, size.y, format);
        inputs.logLuminance = CreateScreenPassTarget(graph, "ExposureVertical", size.x, size.y, format);
        Data blur{};
        blur.direction = {1.0f / size.x, 0};
        AddScreenPass(graph, "LocalExposure::BlurHorizontal", ShaderID::ExposureBlurPS, ScreenPassInputs{}.Color(logLight),
            horizontal, halfWidth, size.y, blur);
        blur.direction = {0, 1.0f / size.y};
        AddScreenPass(graph, "LocalExposure::BlurVertical", ShaderID::ExposureBlurPS, ScreenPassInputs{}.Color(horizontal),
            inputs.logLuminance, size.x, size.y, blur);
    }

    RenderGraphTextureHandle SceneRenderer::BlendPostProcessMaterial(RenderGraph& graph, RenderGraphTextureHandle base,
        RenderGraphTextureHandle result, float weight, const char* eventName)
    {
        if (weight >= 1.f || !valid) { return result; }
        const auto desc = graph.GetTextureDesc(result);
        const auto output = CreateScreenPassTarget(graph, "BlendedPostProcessColor", desc.width, desc.height, desc.format);
        SceneShader::ScreenPassConstants params{};
        params.parameters.x = weight;
        const auto blendEvent = std::string(eventName) + "::Blend";
        AddScreenPass(graph, blendEvent.c_str(), ShaderID::PostProcessBlendPS,
            ScreenPassInputs{}.Color(result).HistoryColor(base), output, desc.width, desc.height, params);
        return output;
    }

    RenderGraphTextureHandle SceneRenderer::AddPostProcessMaterialPass(RenderGraph& graph, const char* eventName,
        const PostProcessMaterialPass& pass, RenderGraphTextureHandle color, RenderGraphTextureHandle bloom)
    {
        const auto& bindings = pass.bindings;
        const auto& program = bindings.shader;
        ScenePassInputs inputs{};
        inputs.color = color;
        inputs.bloom = bloom;
        inputs.depth = textures.depth;
        inputs.normals = textures.normals;
        inputs.shadingMask = textures.shadingMask;
        inputs.shadowDepth = shadows.depth;
        inputs.lighting = textures.lighting;
        if (program->layout.localExposure)
        {
            AddLocalExposurePasses(graph, inputs, bindings);
            if (!valid) { return color; }
        }
        if (program->colorGrading)
        {
            // The view state owns one persistent LUT. Other material passes own graph-local LUTs.
            auto* state = view.GetViewState();
            auto** cache = pass.stage == PostProcessStage::ReplacingTonemapper && state && program->layout.staticColorGrading
                ? &state->PrepareColorGrading(program->id) : nullptr;
            if (cache && *cache) { inputs.colorGrading = graph.ImportExternalTexture(*cache, "ColorGradingLUT"); }
            else
            {
                constexpr uint32 side = SceneShader::ColorGradingLUTSide;
                inputs.colorGrading = CreateScreenPassTarget(graph, "ColorGradingLUT", side * side, side,
                    RenderBackendTextureFormat::R16G16B16A16Float);
                if (!AddScreenPass(graph, "CombineLUTs", bindings, {}, inputs.colorGrading, ScreenPassEntry::ColorGrading))
                { valid = false; return color; }
                if (cache) { graph.ExportTextureDeferred(inputs.colorGrading, cache); }
            }
        }
        const bool hdr = pass.stage == PostProcessStage::BeforeBloom || pass.stage == PostProcessStage::BeforeTonemapping;
        const auto output = CreateScreenPassTarget(graph, "PostProcessColor", view.displayWidth, view.displayHeight,
            hdr ? RenderBackendTextureFormat::R16G16B16A16Float : RenderBackendTextureFormat::R8G8B8A8Unorm);
        if (!AddScreenPass(graph, eventName, bindings, inputs, output)) { valid = false; return color; }
        return output;
    }

    void SceneRenderer::RenderPostProcessing(RenderGraph& graph)
    {
        if (!valid || !view.UsesHdr()) { return; }
        const auto outlined = AddScreenSpaceOutlinePass(graph, textures.color);
        auto color = AddTemporalAAPasses(graph, outlined);
        RenderGraphTextureHandle bloom;
        const auto insert = [&](PostProcessStage stage, const char* stageName)
        {
            if (!valid) { return; }
            size_t index = 0;
            // Every pass reads its predecessor and writes a separate target, in authored order.
            for (const auto& pass : postProcess.materials)
            {
                if (pass.stage != stage) { continue; }
                const auto eventName = IndexedPostProcessEvent(stageName, index++);
                const auto result = AddPostProcessMaterialPass(graph, eventName.c_str(), pass, color, bloom);
                color = BlendPostProcessMaterial(graph, color, result, pass.weight, eventName.c_str());
                if (!valid) { return; }
            }
        };
        using Stage = PostProcessStage;
        insert(Stage::BeforeBloom, "PostProcessMaterial::BeforeBloom");
        if (!valid) { return; }
        const auto* tonemapper = view.GetReplacingTonemapper();
        const bool convolution = tonemapper && !tonemapper->bindings.shader->layout.convolutionBloom.empty() &&
            postProcess.bloomIntensity > 0.f;
        const auto bloomSource = color;
        bloom = convolution ? AddConvolutionBloomPasses(graph, color, tonemapper->bindings) : AddBloomPasses(graph, color);
        insert(Stage::BeforeTonemapping, "PostProcessMaterial::BeforeTonemapping");
        if (!valid) { return; }

        // A replacement converts HDR to display color. Crossfade two display results, never HDR and LDR.
        RenderGraphTextureHandle display;
        if (!tonemapper || tonemapper->weight < 1.f)
        {
            const auto regularBloom = convolution ? AddBloomPasses(graph, bloomSource) : bloom;
            display = AddTonemapPass(graph, color, regularBloom);
            if (!valid) { return; }
        }
        if (tonemapper)
        {
            constexpr auto eventName = "PostProcessMaterial::ReplacingTonemapper";
            const auto result = AddPostProcessMaterialPass(graph, eventName, *tonemapper, color, bloom);
            display = BlendPostProcessMaterial(graph, display, result, tonemapper->weight, eventName);
        }
        color = display;
        insert(Stage::AfterTonemapping, "PostProcessMaterial::AfterTonemapping");
        if (valid) { textures.color = AddFXAAPass(graph, color); }
    }
}
