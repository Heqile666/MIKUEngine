#include "mikupch.h"
#include "Rendering/Renderer/View/SceneDepth.h"
#include "MeshPassProcessor.h"

namespace MIKU
{
    static RenderBackendBlendFactor Convert(SurfaceBlendFactor value)
    {
        switch (value)
        {
        case SurfaceBlendFactor::Zero: return RenderBackendBlendFactor::Zero;
        case SurfaceBlendFactor::One: return RenderBackendBlendFactor::One;
        case SurfaceBlendFactor::SrcColor: return RenderBackendBlendFactor::SrcColor;
        case SurfaceBlendFactor::OneMinusSrcColor: return RenderBackendBlendFactor::OneMinusSrcColor;
        case SurfaceBlendFactor::DstColor: return RenderBackendBlendFactor::DstColor;
        case SurfaceBlendFactor::OneMinusDstColor: return RenderBackendBlendFactor::OneMinusDstColor;
        case SurfaceBlendFactor::SrcAlpha: return RenderBackendBlendFactor::SrcAlpha;
        case SurfaceBlendFactor::OneMinusSrcAlpha: return RenderBackendBlendFactor::OneMinusSrcAlpha;
        case SurfaceBlendFactor::DstAlpha: return RenderBackendBlendFactor::DstAlpha;
        case SurfaceBlendFactor::OneMinusDstAlpha: return RenderBackendBlendFactor::OneMinusDstAlpha;
        }
        return RenderBackendBlendFactor::Zero;
    }

    static RenderBackendBlendOp Convert(SurfaceBlendOp value)
    {
        switch (value)
        {
        case SurfaceBlendOp::Add: return RenderBackendBlendOp::Add;
        case SurfaceBlendOp::Subtract: return RenderBackendBlendOp::Subtract;
        case SurfaceBlendOp::ReverseSubtract: return RenderBackendBlendOp::ReverseSubtract;
        case SurfaceBlendOp::Min: return RenderBackendBlendOp::Min;
        case SurfaceBlendOp::Max: return RenderBackendBlendOp::Max;
        }
        return RenderBackendBlendOp::Add;
    }

    static RenderBackendCompareOp Convert(SurfaceCompareOp value)
    {
        switch (value)
        {
        case SurfaceCompareOp::Never: return RenderBackendCompareOp::Never;
        case SurfaceCompareOp::Less: return RenderBackendCompareOp::Less;
        case SurfaceCompareOp::LessOrEqual: return RenderBackendCompareOp::LessOrEqual;
        case SurfaceCompareOp::Equal: return RenderBackendCompareOp::Equal;
        case SurfaceCompareOp::Greater: return RenderBackendCompareOp::Greater;
        case SurfaceCompareOp::GreaterOrEqual: return RenderBackendCompareOp::GreaterOrEqual;
        case SurfaceCompareOp::NotEqual: return RenderBackendCompareOp::NotEqual;
        case SurfaceCompareOp::Always: return RenderBackendCompareOp::Always;
        }
        return RenderBackendCompareOp::Never;
    }

    static RenderBackendStencilOp Convert(SurfaceStencilOp value)
    {
        switch (value)
        {
        case SurfaceStencilOp::Keep: return RenderBackendStencilOp::Keep;
        case SurfaceStencilOp::Zero: return RenderBackendStencilOp::Zero;
        case SurfaceStencilOp::Replace: return RenderBackendStencilOp::Replace;
        case SurfaceStencilOp::IncreaseAndClamp: return RenderBackendStencilOp::IncreaseAndClamp;
        case SurfaceStencilOp::DecreaseAndClamp: return RenderBackendStencilOp::DecreaseAndClamp;
        case SurfaceStencilOp::IncreaseAndWrap: return RenderBackendStencilOp::IncreaseAndWrap;
        case SurfaceStencilOp::DecreaseAndWrap: return RenderBackendStencilOp::DecreaseAndWrap;
        case SurfaceStencilOp::Invert: return RenderBackendStencilOp::Invert;
        }
        return RenderBackendStencilOp::Keep;
    }

    static RenderBackendColorBlendAttachmentState Convert(const SurfaceBlend& blend)
    {
        RenderBackendColorBlendAttachmentState result;
        result.blendEnable = blend.blendEnable;
        result.srcColorBlendFactor = Convert(blend.srcColorBlendFactor);
        result.dstColorBlendFactor = Convert(blend.dstColorBlendFactor);
        result.srcAlphaBlendFactor = Convert(blend.srcAlphaBlendFactor);
        result.dstAlphaBlendFactor = Convert(blend.dstAlphaBlendFactor);
        result.colorBlendOp = Convert(blend.colorBlendOp);
        result.alphaBlendOp = Convert(blend.alphaBlendOp);
        result.writeMask = static_cast<RenderBackendColorComponentFlags>(blend.writeMask);
        return result;
    }

    static RenderBackendDepthStencilStateDescription Convert(const SurfaceDepthStencil& state)
    {
        RenderBackendDepthStencilStateDescription result;
        result.depthTestEnable = true;
        result.depthWriteEnable = state.depthWriteEnable;
        result.depthCompareFunction = Convert(state.depthCompareFunction);
        result.stencilTestEnable = state.stencilTestEnable;
        result.stencilReadMask = state.stencilReadMask;
        result.stencilWriteMask = state.stencilWriteMask;
        result.frontFaceStencilCompareFunction = result.backFaceStencilCompareFunction = Convert(state.stencilCompare);
        result.frontFaceStencilPassOp = result.backFaceStencilPassOp = Convert(state.stencilPass);
        result.frontFaceStencilDepthFailOp = result.backFaceStencilDepthFailOp = Convert(state.stencilDepthFail);
        result.frontFaceStencilFailOp = result.backFaceStencilFailOp = Convert(state.stencilFail);
        return result;
    }

    bool MeshPassProcessor::CanCastShadow(const MeshBatch& batch, SceneViewMode mode)
    {
        const auto& state = batch.surface->renderState;
        if (state.alphaMode != SurfaceBlendMode::Blend && state.depthPrepass.value_or(true)) { return true; }
        // Implicit coverage clips eligible casters, it does not opt a translucent layer into casting.
        const auto& program = batch.surface->parameters.shader;
        return mode == SceneViewMode::Lit && program && program->shadowDepth && program->layout.hasShadowDepthEntry;
    }

    MeshDrawCommand* MeshPassProcessor::Add(std::vector<MeshDrawCommand>& list, MeshPass pass, const MeshBatch& batch,
             bool sky, bool mirrored, float distance, uint32 index) const
    {
        const bool translucent = batch.surface->renderState.alphaMode == SurfaceBlendMode::Blend;
        const bool normals = pass == MeshPass::PrePass;
        const bool receiver = pass == MeshPass::TranslucencyDepth;
        const bool distortion = pass == MeshPass::Distortion;
        const bool caster = pass == MeshPass::ShadowDepth;
        const bool custom = pass == MeshPass::CustomDepth;
        const bool selection = pass == MeshPass::SelectionDepth;
        const bool color = !normals && !caster && !custom && !selection;
        const auto& state = batch.surface->renderState;
        const auto& program = batch.surface->parameters.shader;
        const bool lit = viewMode == SceneViewMode::Lit;
        if (custom && !state.customDepth) { return nullptr; }
        if (receiver && (!lit || !program || !program->depthNormals || !program->layout.hasDepthNormalsEntry)) { return nullptr; }
        if (distortion && (!lit || !program || !program->primary)) { return nullptr; }
        const bool customShadow = lit && program && program->shadowDepth;
        if (normals && !state.depthPrepass.value_or(!translucent)) { return nullptr; }
        if (caster && !CanCastShadow(batch, viewMode)) { return nullptr; }

        auto& draw = list.emplace_back();
        if (program) { draw.surfacePass = program->layout.surfacePass; }
        draw.vertexCount = batch.vertexCount;
        draw.drawIndex = index;
        draw.sortPriority = state.translucencySortPriority;
        draw.sampleSceneColor = translucent && state.sampleSceneColor;
        draw.independentTranslucency = translucent && !state.sampleSceneColor &&
            !state.screenSpaceReflections && !state.surfaceContact;
        draw.viewDepth = distance;
        if (selection)
        {
            // Use the material coverage entry without applying its shadow bias or stencil rules.
            const auto* coverage = program && program->layout.hasCoverage ? program->shadowDepth.get() : nullptr;
            draw.pixelShader = coverage ? coverage->GetHandle() :
                shaders.GetShader(translucent ? ShaderID::TranslucentSelectionPS : ShaderID::DepthOnlyPS);
        }
        else if (custom)
        {
            draw.sortPriority = state.customDepth->priority;
            draw.sampleSceneColor = false;
            const auto* entry = program ? program->customDepth.get() : nullptr;
            if (!entry && program && program->layout.hasCoverage) { entry = program->shadowDepth.get(); }
            draw.pixelShader = entry ? entry->GetHandle() : shaders.GetShader(ShaderID::DepthOnlyPS);
        }
        else if (caster)
        {
            if (directionalShadow && state.opaqueDirectionalShadow) { draw.pixelShader = shaders.GetShader(ShaderID::OpaqueShadowPS); }
            else { draw.pixelShader = customShadow ? program->shadowDepth->GetHandle() : shaders.GetShader(ShaderID::DepthOnlyPS); }
        }
        else if (normals || receiver)
        {
            draw.pixelShader = program && program->depthNormals
                ? program->depthNormals->GetHandle() : shaders.GetShader(ShaderID::DepthNormalsPS);
        }
        else if (!lit) { draw.pixelShader = shaders.GetShader(ShaderID::UnlitPS); }
        else { draw.pixelShader = program && program->primary ? program->primary->GetHandle() : shaders.GetShader(ShaderID::ScenePS); }

        auto& raster = draw.pipeline.rasterizationState;
        if (caster && shadow) { raster.depthBiasConstantFactor = static_cast<float>(shadow->casterDepthBias); }
        raster.fillMode = !selection && viewMode == SceneViewMode::Wireframe ? RenderBackendRasterizationFillMode::Wireframe : RenderBackendRasterizationFillMode::Solid;
        raster.frontFaceCounterClockwise = !mirrored;
        bool twoSided = custom ? state.customDepth->doubleSided : state.doubleSided || (caster && shadow && shadow->twoSidedCasters);
        if (caster && directionalShadow) { twoSided = state.directionalShadowDoubleSided.value_or(twoSided); }
        raster.cullMode = twoSided ? RenderBackendRasterizationCullMode::None : RenderBackendRasterizationCullMode::Back;

        auto& blend = draw.pipeline.colorBlendState.targetBlends[0];
        blend.blendEnable = color && translucent;
        blend.srcColorBlendFactor = RenderBackendBlendFactor::SrcAlpha;
        blend.dstColorBlendFactor = RenderBackendBlendFactor::OneMinusSrcAlpha;
        blend.dstAlphaBlendFactor = RenderBackendBlendFactor::OneMinusSrcAlpha;
        // Separate translucency stores remaining background transmittance, starting at one.
        // An explicit material blend still controls both color and alpha (e.g. additive lights).
        if (color && state.afterDepthOfField && separateTranslucency)
        { blend.srcAlphaBlendFactor = RenderBackendBlendFactor::Zero; }
        if (color && state.colorBlend) { blend = Convert(*state.colorBlend); }
        if (receiver) { blend = {}; }
        if (distortion)
        {
            blend = {};
            blend.blendEnable = true;
            blend.dstColorBlendFactor = blend.dstAlphaBlendFactor = RenderBackendBlendFactor::One;
        }
        if (normals && !state.prepassNormalWrite) { blend.writeMask = RenderBackendColorComponentFlags::None; }

        auto& depth = draw.pipeline.depthStencilState;
        depth.depthTestEnable = true;
        depth.depthWriteEnable = !sky && (!color || (!translucent && !depthPrimed));
        depth.depthCompareFunction = sky || (color && depthPrimed) ? SceneDepth::TestOrEqual : SceneDepth::Test;
        if (color && state.depthStencil) { depth = Convert(*state.depthStencil); }
        if (receiver || distortion) { depth.depthWriteEnable = false; }
        if (normals && state.prepassDepthStencil) { depth = Convert(*state.prepassDepthStencil); }
        draw.stencilReference = state.stencilReference;
        if (custom)
        {
            depth = Convert(state.customDepth->depthStencil);
            draw.stencilReference = state.customDepth->stencilReference;
        }
        if (normals && state.prepassStencilReference)
        {
            if (!state.prepassDepthStencil)
            {
                depth.stencilTestEnable = true;
                depth.frontFaceStencilPassOp = RenderBackendStencilOp::Replace;
                depth.backFaceStencilPassOp = RenderBackendStencilOp::Replace;
            }
            draw.stencilReference = *state.prepassStencilReference;
        }
        return &draw;
    }
}
