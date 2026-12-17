#pragma once
#include "Rendering/Shader/SurfaceState.h"
#include <nlohmann/json.hpp>

namespace MIKU
{
    inline bool ReadSurfaceBlendFactor(const nlohmann::json& value, SurfaceBlendFactor& result)
    {
        const std::string* text = value.get_ptr<const std::string*>();
        if (!text) { return false; }
        if (*text == "zero") { result = SurfaceBlendFactor::Zero; }
        else if (*text == "one") { result = SurfaceBlendFactor::One; }
        else if (*text == "srcColor") { result = SurfaceBlendFactor::SrcColor; }
        else if (*text == "oneMinusSrcColor") { result = SurfaceBlendFactor::OneMinusSrcColor; }
        else if (*text == "dstColor") { result = SurfaceBlendFactor::DstColor; }
        else if (*text == "oneMinusDstColor") { result = SurfaceBlendFactor::OneMinusDstColor; }
        else if (*text == "srcAlpha") { result = SurfaceBlendFactor::SrcAlpha; }
        else if (*text == "oneMinusSrcAlpha") { result = SurfaceBlendFactor::OneMinusSrcAlpha; }
        else if (*text == "dstAlpha") { result = SurfaceBlendFactor::DstAlpha; }
        else if (*text == "oneMinusDstAlpha") { result = SurfaceBlendFactor::OneMinusDstAlpha; }
        else { return false; }
        return true;
    }

    inline bool ReadSurfaceBlendEquation(const nlohmann::json& object, SurfaceBlendFactor& source,
                                        SurfaceBlendFactor& destination, SurfaceBlendOp& operation)
    {
        if (!object.is_object()) { return false; }
        if (object.contains("source") && !ReadSurfaceBlendFactor(object["source"], source)) { return false; }
        if (object.contains("destination") && !ReadSurfaceBlendFactor(object["destination"], destination)) { return false; }
        if (object.contains("operation"))
        {
            const std::string* text = object["operation"].get_ptr<const std::string*>();
            if (!text) { return false; }
            if (*text == "add") { operation = SurfaceBlendOp::Add; }
            else if (*text == "subtract") { operation = SurfaceBlendOp::Subtract; }
            else if (*text == "reverseSubtract") { operation = SurfaceBlendOp::ReverseSubtract; }
            else if (*text == "min") { operation = SurfaceBlendOp::Min; }
            else if (*text == "max") { operation = SurfaceBlendOp::Max; }
            else { return false; }
        }
        return true;
    }

    inline bool ReadSurfaceBlend(const nlohmann::json& object, SurfaceBlend& state)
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
            state.writeMask = mask.get<uint8>();
        }
        return true;
    }

    inline bool ReadSurfaceCompare(const nlohmann::json& value, SurfaceCompareOp& result)
    {
        const std::string* text = value.get_ptr<const std::string*>();
        if (!text) { return false; }
        if (*text == "never") { result = SurfaceCompareOp::Never; }
        else if (*text == "less") { result = SurfaceCompareOp::Less; }
        else if (*text == "lessOrEqual") { result = SurfaceCompareOp::LessOrEqual; }
        else if (*text == "equal") { result = SurfaceCompareOp::Equal; }
        else if (*text == "greater") { result = SurfaceCompareOp::Greater; }
        else if (*text == "greaterOrEqual") { result = SurfaceCompareOp::GreaterOrEqual; }
        else if (*text == "notEqual") { result = SurfaceCompareOp::NotEqual; }
        else if (*text == "always") { result = SurfaceCompareOp::Always; }
        else { return false; }
        return true;
    }

    inline bool ReadSurfaceStencilOp(const nlohmann::json& value, SurfaceStencilOp& result)
    {
        const std::string* text = value.get_ptr<const std::string*>();
        if (!text) { return false; }
        if (*text == "keep") { result = SurfaceStencilOp::Keep; }
        else if (*text == "zero") { result = SurfaceStencilOp::Zero; }
        else if (*text == "replace") { result = SurfaceStencilOp::Replace; }
        else if (*text == "increaseClamp") { result = SurfaceStencilOp::IncreaseAndClamp; }
        else if (*text == "decreaseClamp") { result = SurfaceStencilOp::DecreaseAndClamp; }
        else if (*text == "increaseWrap") { result = SurfaceStencilOp::IncreaseAndWrap; }
        else if (*text == "decreaseWrap") { result = SurfaceStencilOp::DecreaseAndWrap; }
        else if (*text == "invert") { result = SurfaceStencilOp::Invert; }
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

    inline bool ReadSurfaceDepthStencil(const nlohmann::json& object, SurfaceDepthStencil& state,
                                       uint8& reference)
    {
        state.depthCompareFunction = SurfaceCompareOp::GreaterOrEqual;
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
            if (stencil.contains("compare") && !ReadSurfaceCompare(stencil["compare"], state.stencilCompare)) { return false; }
            if (stencil.contains("pass") && !ReadSurfaceStencilOp(stencil["pass"], state.stencilPass)) { return false; }
            if (stencil.contains("fail") && !ReadSurfaceStencilOp(stencil["fail"], state.stencilFail)) { return false; }
            if (stencil.contains("depthFail") && !ReadSurfaceStencilOp(stencil["depthFail"], state.stencilDepthFail)) { return false; }
        }
        return true;
    }

    inline bool ReadSurfaceRenderState(const nlohmann::json& object, SurfaceRenderState& result)
    {
        if (!object.is_object()) { return false; }
        if (object.contains("blend"))
        {
            SurfaceBlend blend;
            if (!ReadSurfaceBlend(object["blend"], blend)) { return false; }
            result.colorBlend = blend;
        }
        auto readPriority = [&](const char* key, int32& value) {
            if (!object.contains(key)) { return true; }
            const auto& priority = object[key];
            if (!priority.is_number_integer() || priority < -32768 || priority > 32767) { return false; }
            value = priority.get<int32>();
            return true;
        };
        if (!readPriority("translucencySortPriority", result.translucencySortPriority) ||
            !readPriority("prepassPriority", result.prepassPriority) ||
            !readPriority("layerPriority", result.layerPriority) ||
            !ReadSurfaceByte(object, "layerStencilMask", result.layerStencilMask)) { return false; }
        auto readFlag = [&](const char* key, bool& value) {
            if (!object.contains(key)) { return true; }
            if (!object[key].is_boolean()) { return false; }
            value = object[key].get<bool>();
            return true;
        };
        if (object.contains("screenSpaceReflections"))
        {
            const auto& mode = object["screenSpaceReflections"];
            const bool hierarchical = mode == "hierarchical";
            if (!hierarchical && !mode.is_boolean()) { return false; }
            result.screenSpaceReflections = hierarchical || mode.get<bool>();
            result.hierarchicalReflections = hierarchical;
        }
        if (!readFlag("sampleSceneColor", result.sampleSceneColor) ||
            !readFlag("reflectTranslucency", result.reflectTranslucency) ||
            !readFlag("surfaceContact", result.surfaceContact) ||
            !readFlag("castsDirectionalShadow", result.castsDirectionalShadow) ||
            !readFlag("opaqueDirectionalShadow", result.opaqueDirectionalShadow) ||
            !readFlag("castsLocalShadow", result.castsLocalShadow) ||
            !readFlag("distortion", result.distortion) ||
            !readFlag("isolatedLayer", result.isolatedLayer) ||
            !readFlag("layerBase", result.layerBase) ||
            !readFlag("beforeFog", result.beforeFog) ||
            !readFlag("afterDepthOfField", result.afterDepthOfField)) { return false; }
        if (!ReadSurfaceByte(object, "directionalShadowLayer", result.directionalShadowLayer) ||
            result.directionalShadowLayer >= 32) { return false; }
        if (object.contains("directionalShadowDoubleSided"))
        {
            const auto& value = object["directionalShadowDoubleSided"];
            if (!value.is_boolean()) { return false; }
            result.directionalShadowDoubleSided = value.get<bool>();
        }
        if (object.contains("directionalShadowMask"))
        {
            const auto& mask = object["directionalShadowMask"];
            if (!mask.is_number_integer() || mask < 0 || mask > UINT32_MAX) { return false; }
            result.directionalShadowMask = mask.get<uint32>();
        }
        if (result.reflectTranslucency && (!result.screenSpaceReflections || result.alphaMode != SurfaceBlendMode::Blend))
        { return false; }
        if (result.isolatedLayer && (result.distortion || result.afterDepthOfField || result.screenSpaceReflections ||
            result.surfaceContact || result.sampleSceneColor)) { return false; }
        if (!result.isolatedLayer && (result.layerBase || result.layerStencilMask || result.layerPriority)) { return false; }
        if (result.beforeFog && (result.distortion || result.isolatedLayer || result.afterDepthOfField ||
                                 result.alphaMode != SurfaceBlendMode::Blend)) { return false; }
        if (result.afterDepthOfField && (result.distortion || result.alphaMode != SurfaceBlendMode::Blend)) { return false; }
        if (result.distortion && (result.screenSpaceReflections || result.surfaceContact || result.sampleSceneColor)) { return false; }
        if (object.contains("customDepth"))
        {
            const auto& field = object["customDepth"];
            SurfaceCustomDepth pass;
            pass.depthStencil.depthWriteEnable = true;
            pass.doubleSided = result.doubleSided;
            if (!field.is_object() || !ReadSurfaceDepthStencil(field, pass.depthStencil, pass.stencilReference) ||
                !ReadSurfaceByte(field, "priority", pass.priority)) { return false; }
            if (field.contains("doubleSided"))
            {
                if (!field["doubleSided"].is_boolean()) { return false; }
                pass.doubleSided = field["doubleSided"].get<bool>();
            }
            result.customDepth = pass;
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
                SurfaceDepthStencil state;
                uint8 reference = result.prepassStencilReference.value_or(0);
                if (!ReadSurfaceDepthStencil(prepass, state, reference)) { return false; }
                result.prepassDepthStencil = state;
                if (state.stencilTestEnable) { result.prepassStencilReference = reference; }
            }
        }
        if (object.contains("depthCompare") || object.contains("depthWrite") || object.contains("stencil"))
        {
            SurfaceDepthStencil state;
            if (!ReadSurfaceDepthStencil(object, state, result.stencilReference)) { return false; }
            result.depthStencil = state;
        }
        return true;
    }
}
