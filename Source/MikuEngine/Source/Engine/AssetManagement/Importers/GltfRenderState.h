#pragma once
#include "Rendering/Material/SurfaceRenderState.h"
#include <nlohmann/json.hpp>

namespace MIKU
{
    inline bool ReadSurfaceBlendFactor(const nlohmann::json& value, RenderBackendBlendFactor& result)
    {
        const std::string* text = value.get_ptr<const std::string*>();
        if (!text) { return false; }
        if (*text == "zero") { result = RenderBackendBlendFactor::Zero; }
        else if (*text == "one") { result = RenderBackendBlendFactor::One; }
        else if (*text == "srcColor") { result = RenderBackendBlendFactor::SrcColor; }
        else if (*text == "oneMinusSrcColor") { result = RenderBackendBlendFactor::OneMinusSrcColor; }
        else if (*text == "dstColor") { result = RenderBackendBlendFactor::DstColor; }
        else if (*text == "oneMinusDstColor") { result = RenderBackendBlendFactor::OneMinusDstColor; }
        else if (*text == "srcAlpha") { result = RenderBackendBlendFactor::SrcAlpha; }
        else if (*text == "oneMinusSrcAlpha") { result = RenderBackendBlendFactor::OneMinusSrcAlpha; }
        else if (*text == "dstAlpha") { result = RenderBackendBlendFactor::DstAlpha; }
        else if (*text == "oneMinusDstAlpha") { result = RenderBackendBlendFactor::OneMinusDstAlpha; }
        else { return false; }
        return true;
    }

    inline bool ReadSurfaceBlendEquation(const nlohmann::json& object, RenderBackendBlendFactor& source,
                                        RenderBackendBlendFactor& destination, RenderBackendBlendOp& operation)
    {
        if (!object.is_object()) { return false; }
        if (object.contains("source") && !ReadSurfaceBlendFactor(object["source"], source)) { return false; }
        if (object.contains("destination") && !ReadSurfaceBlendFactor(object["destination"], destination)) { return false; }
        if (object.contains("operation"))
        {
            const std::string* text = object["operation"].get_ptr<const std::string*>();
            if (!text) { return false; }
            if (*text == "add") { operation = RenderBackendBlendOp::Add; }
            else if (*text == "subtract") { operation = RenderBackendBlendOp::Subtract; }
            else if (*text == "reverseSubtract") { operation = RenderBackendBlendOp::ReverseSubtract; }
            else if (*text == "min") { operation = RenderBackendBlendOp::Min; }
            else if (*text == "max") { operation = RenderBackendBlendOp::Max; }
            else { return false; }
        }
        return true;
    }

    inline bool ReadSurfaceBlend(const nlohmann::json& object, RenderBackendColorBlendAttachmentState& state)
    {
        if (!object.is_object()) { return false; }
        if (object.contains("enabled"))
        {
            if (!object["enabled"].is_boolean()) { return false; }
            state.blendEnable = object["enabled"].get<bool>();
        }
        if (object.contains("color") && !ReadSurfaceBlendEquation(object["color"], state.srcColorBlendFactor,
            state.dstColorBlendFactor, state.colorBlendOp)) { return false; }
        if (object.contains("alpha") && !ReadSurfaceBlendEquation(object["alpha"], state.srcAlphaBlendFactor,
            state.dstAlphaBlendFactor, state.alphaBlendOp)) { return false; }
        if (object.contains("writeMask"))
        {
            const nlohmann::json& mask = object["writeMask"];
            if (!mask.is_number_integer() || mask < 0 || mask > 15) { return false; }
            state.writeMask = static_cast<RenderBackendColorComponentFlags>(mask.get<uint32>());
        }
        return true;
    }

    inline bool ReadSurfaceCompare(const nlohmann::json& value, RenderBackendCompareOp& result)
    {
        const std::string* text = value.get_ptr<const std::string*>();
        if (!text) { return false; }
        if (*text == "never") { result = RenderBackendCompareOp::Never; }
        else if (*text == "less") { result = RenderBackendCompareOp::Less; }
        else if (*text == "lessOrEqual") { result = RenderBackendCompareOp::LessOrEqual; }
        else if (*text == "equal") { result = RenderBackendCompareOp::Equal; }
        else if (*text == "greater") { result = RenderBackendCompareOp::Greater; }
        else if (*text == "greaterOrEqual") { result = RenderBackendCompareOp::GreaterOrEqual; }
        else if (*text == "notEqual") { result = RenderBackendCompareOp::NotEqual; }
        else if (*text == "always") { result = RenderBackendCompareOp::Always; }
        else { return false; }
        return true;
    }

    inline bool ReadSurfaceStencilOp(const nlohmann::json& value, RenderBackendStencilOp& result)
    {
        const std::string* text = value.get_ptr<const std::string*>();
        if (!text) { return false; }
        if (*text == "keep") { result = RenderBackendStencilOp::Keep; }
        else if (*text == "zero") { result = RenderBackendStencilOp::Zero; }
        else if (*text == "replace") { result = RenderBackendStencilOp::Replace; }
        else if (*text == "increaseClamp") { result = RenderBackendStencilOp::IncreaseAndClamp; }
        else if (*text == "decreaseClamp") { result = RenderBackendStencilOp::DecreaseAndClamp; }
        else if (*text == "increaseWrap") { result = RenderBackendStencilOp::IncreaseAndWrap; }
        else if (*text == "decreaseWrap") { result = RenderBackendStencilOp::DecreaseAndWrap; }
        else if (*text == "invert") { result = RenderBackendStencilOp::Invert; }
        else { return false; }
        return true;
    }

    inline bool ReadSurfaceByte(const nlohmann::json& object, const char* name, uint8& result)
    {
        if (!object.contains(name)) { return true; }
        const nlohmann::json& value = object[name];
        if (!value.is_number_integer() || value < 0 || value > 255) { return false; }
        result = value.get<uint8>();
        return true;
    }

    inline bool ReadSurfaceDepthStencil(const nlohmann::json& object, RenderBackendDepthStencilStateDescription& state,
                                       uint8& reference)
    {
        state.depthTestEnable = true;
        state.depthCompareFunction = RenderBackendCompareOp::GreaterOrEqual;
        if (object.contains("depthCompare") && !ReadSurfaceCompare(object["depthCompare"], state.depthCompareFunction)) { return false; }
        if (object.contains("depthWrite"))
        {
            if (!object["depthWrite"].is_boolean()) { return false; }
            state.depthWriteEnable = object["depthWrite"].get<bool>();
        }
        if (object.contains("stencil"))
        {
            const nlohmann::json& stencil = object["stencil"];
            if (!stencil.is_object()) { return false; }
            state.stencilTestEnable = true;
            if (!ReadSurfaceByte(stencil, "reference", reference) ||
                !ReadSurfaceByte(stencil, "readMask", state.stencilReadMask) ||
                !ReadSurfaceByte(stencil, "writeMask", state.stencilWriteMask)) { return false; }
            if (stencil.contains("compare") && !ReadSurfaceCompare(stencil["compare"], state.frontFaceStencilCompareFunction)) { return false; }
            if (stencil.contains("pass") && !ReadSurfaceStencilOp(stencil["pass"], state.frontFaceStencilPassOp)) { return false; }
            if (stencil.contains("fail") && !ReadSurfaceStencilOp(stencil["fail"], state.frontFaceStencilFailOp)) { return false; }
            if (stencil.contains("depthFail") && !ReadSurfaceStencilOp(stencil["depthFail"], state.frontFaceStencilDepthFailOp)) { return false; }
            state.backFaceStencilCompareFunction = state.frontFaceStencilCompareFunction;
            state.backFaceStencilPassOp = state.frontFaceStencilPassOp;
            state.backFaceStencilFailOp = state.frontFaceStencilFailOp;
            state.backFaceStencilDepthFailOp = state.frontFaceStencilDepthFailOp;
        }
        return true;
    }

    inline bool ReadSurfaceRenderState(const nlohmann::json& object, SurfaceRenderState& result)
    {
        if (!object.is_object()) { return false; }
        if (object.contains("blend"))
        {
            RenderBackendColorBlendAttachmentState blend;
            if (!ReadSurfaceBlend(object["blend"], blend)) { return false; }
            result.colorBlend = blend;
        }
        if (object.contains("translucencySortPriority"))
        {
            const nlohmann::json& priority = object["translucencySortPriority"];
            if (!priority.is_number_integer() || priority < -32768 || priority > 32767) { return false; }
            result.translucencySortPriority = priority.get<int32>();
        }
        if (object.contains("depthPrepass"))
        {
            if (!object["depthPrepass"].is_boolean()) { return false; }
            result.depthPrepass = object["depthPrepass"].get<bool>();
        }
        if (object.contains("prepassStencilReference"))
        {
            uint8 reference = 0;
            if (!ReadSurfaceByte(object, "prepassStencilReference", reference)) { return false; }
            result.prepassStencilReference = reference;
        }
        if (object.contains("prepass"))
        {
            const nlohmann::json& prepass = object["prepass"];
            if (!prepass.is_object()) { return false; }
            if (prepass.contains("normalWrite"))
            {
                if (!prepass["normalWrite"].is_boolean()) { return false; }
                result.prepassNormalWrite = prepass["normalWrite"].get<bool>();
            }
            if (prepass.contains("depthCompare") || prepass.contains("depthWrite") || prepass.contains("stencil"))
            {
                RenderBackendDepthStencilStateDescription state;
                uint8 reference = result.prepassStencilReference.value_or(0);
                if (!ReadSurfaceDepthStencil(prepass, state, reference)) { return false; }
                result.prepassDepthStencil = state;
                if (state.stencilTestEnable) { result.prepassStencilReference = reference; }
            }
        }
        if (object.contains("depthCompare") || object.contains("depthWrite") || object.contains("stencil"))
        {
            RenderBackendDepthStencilStateDescription state;
            if (!ReadSurfaceDepthStencil(object, state, result.stencilReference)) { return false; }
            result.depthStencil = state;
        }
        return true;
    }
}
