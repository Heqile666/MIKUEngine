#pragma once
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/ShaderParameterBindings.h"
#include "Rendering/Renderer/SceneRendering.h"
#include "Rendering/Renderer/ShaderCollection.h"
#include "ScreenPassData.h"
#include <array>

namespace MIKU
{
    struct SceneRenderContext;

    struct AuthoredScreenPassInputs
    {
        RenderGraphTextureHandle color, bloom, depth, normals, shadingMask, shadowDepth;
        RenderGraphTextureHandle lighting;
        glm::uvec2 outputExtent{0, 0};
    };

    // Shared fullscreen submission; each caller owns the purpose and ordering of its pass.
    bool AddScreenPass(SceneRenderContext& context, const char* name, RenderBackendShaderHandle pixelShader,
        const ShaderParameterBindings& parameters, const AuthoredScreenPassInputs& inputs, RenderGraphTextureHandle output);

    RenderGraphTextureHandle CreateScreenPassTarget(SceneRenderContext& context, const char* name,
        uint32 width, uint32 height, RenderBackendTextureFormat format);
    void AddScreenPass(SceneRenderContext& context, const char* name, ShaderID pixelShader,
        const std::array<RenderGraphTextureHandle, 4>& inputs, RenderGraphTextureHandle output,
        uint32 width, uint32 height, SceneShader::ScreenPassConstants constants);
    void AddScreenPassMrt(SceneRenderContext& context, const char* name, ShaderID pixelShader,
        const std::array<RenderGraphTextureHandle, 4>& inputs, const std::array<RenderGraphTextureHandle, 2>& outputs,
        uint32 width, uint32 height, SceneShader::ScreenPassConstants constants);
}
