#pragma once
#include "Rendering/RenderGraph/RenderGraphModule.h"
#include "Rendering/Renderer/Resources/ShaderArguments.h"
#include "Rendering/Renderer/SceneRenderer.h"
#include "Rendering/Shader/ShaderLibrary.h"
#include "Shared/ScreenPassData.h"
#include <array>

namespace MIKU
{
    struct ScreenPassInputs
    {
        RenderGraphTextureHandle color, depth, normal, bloom, coc, historyColor, historyCoc, historyConfidence, real, imaginary, blurred;
        RenderGraphTextureHandle quarterDepth, eighthDepth;
        RenderGraphTextureHandle rejection, spatialOffset, motion, guide;
        RenderGraphBufferHandle view;
        ScreenPassInputs& Color(RenderGraphTextureHandle value) { color = value; return *this; }
        ScreenPassInputs& Depth(RenderGraphTextureHandle value) { depth = value; return *this; }
        ScreenPassInputs& Normal(RenderGraphTextureHandle value) { normal = value; return *this; }
        ScreenPassInputs& Bloom(RenderGraphTextureHandle value) { bloom = value; return *this; }
        ScreenPassInputs& Coc(RenderGraphTextureHandle value) { coc = value; return *this; }
        ScreenPassInputs& HistoryColor(RenderGraphTextureHandle value) { historyColor = value; return *this; }
        ScreenPassInputs& HistoryCoc(RenderGraphTextureHandle value) { historyCoc = value; return *this; }
        ScreenPassInputs& Real(RenderGraphTextureHandle value) { real = value; return *this; }
        ScreenPassInputs& Imaginary(RenderGraphTextureHandle value) { imaginary = value; return *this; }
        ScreenPassInputs& Blurred(RenderGraphTextureHandle value) { blurred = value; return *this; }
    };
}
