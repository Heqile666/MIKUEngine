#pragma once
#include "Engine/Components/PostProcessSettings.h"
#include "Rendering/Renderer/Shadows/LightShadowSettings.h"
#include "Engine/Components/WorldEnvironmentSettings.h"
#include <nlohmann/json.hpp>
#include <cmath>
#include "Engine/AssetManagement/ShaderParameterJson.h"

namespace MIKU
{
    inline bool ReadRenderSetting(const nlohmann::json& object, const char* name, float& value, float minimum, float maximum)
    {
        if (!object.contains(name)) { return true; }
        const nlohmann::json& field = object[name];
        if (!field.is_number()) { return false; }
        const float number = field.get<float>();
        if (!std::isfinite(number) || number < minimum || number > maximum) { return false; }
        value = number;
        return true;
    }

    inline bool ReadRenderSetting(const nlohmann::json& object, const char* name, bool& value)
    {
        if (!object.contains(name)) { return true; }
        if (!object[name].is_boolean()) { return false; }
        value = object[name].get<bool>();
        return true;
    }

    inline bool ReadRenderSetting(const nlohmann::json& object, const char* name, glm::vec3& value)
    {
        if (!object.contains(name)) { return true; }
        const nlohmann::json& field = object[name];
        if (!field.is_array() || field.size() != 3) { return false; }
        for (std::size_t index = 0; index < 3; ++index)
        {
            if (!field[index].is_number()) { return false; }
            const float number = field[index].get<float>();
            if (!std::isfinite(number) || number < 0.0f || number > 64.0f) { return false; }
            value[static_cast<int>(index)] = number;
        }
        return true;
    }

    inline bool ReadWorldEnvironmentSettings(const nlohmann::json& data, WorldEnvironmentSettings& settings)
    {
        if (!data.is_object()) { return false; }
        for (auto entry = data.begin(); entry != data.end(); ++entry)
        {
            const std::string& key = entry.key();
            if (key != "sceneColor" && key != "clearColor" &&
                key != "separateTranslucency" && key != "additiveDistortion" &&
                key != "lightingModel" && key != "shadowParameters" && key != "lightingParameters" &&
                key != "lightingDownsample" && key != "worldToReference") { return false; }
        }
        if (data.contains("sceneColor"))
        {
            const auto& format = data["sceneColor"];
            if (format == "auto") { settings.sceneColor = SceneColorFormat::Automatic; }
            else if (format == "R11G11B10F") { settings.sceneColor = SceneColorFormat::R11G11B10Float; }
            else if (format == "RGBA16F") { settings.sceneColor = SceneColorFormat::RGBA16Float; }
            else { return false; }
        }
        if (data.contains("worldToReference"))
        {
            const auto& matrix = data["worldToReference"];
            if (!matrix.is_array() || matrix.size() != 16) { return false; }
            for (int i = 0; i < 16; ++i)
            {
                if (!matrix[i].is_number()) { return false; }
                const double value = matrix[i].get<double>();
                if (!std::isfinite(value) || std::abs(value) > 1e12) { return false; }
                settings.worldToReference[i / 4][i % 4] = value;
            }
            if (glm::transpose(settings.worldToReference)[3] != glm::dvec4(0, 0, 0, 1) ||
                std::abs(glm::determinant(settings.worldToReference)) < 1e-12) { return false; }
        }
        const auto model = data.find("lightingModel");
        if (model == data.end() || *model == "Default") { settings.SetLightingModel(LightingModel::Default); }
        else if (*model == "ContactShadows") { settings.SetLightingModel(LightingModel::ContactShadows); }
        else if (*model == "Studio") { settings.SetLightingModel(LightingModel::Studio); }
        else if (*model == "Silhouette") { settings.SetLightingModel(LightingModel::Silhouette); }
        else { return false; }
        if (settings.lightingModel == LightingModel::Default &&
            (data.contains("lightingDownsample") || data.contains("shadowParameters") || data.contains("lightingParameters")))
        { return false; }
        if (data.contains("lightingDownsample"))
        {
            const auto& value = data["lightingDownsample"];
            if (!value.is_number_integer() || value < 1 || value > 8) { return false; }
            settings.lightingDownsample = value.get<std::uint32_t>();
        }
        return (!data.contains("shadowParameters") || ReadShaderParameters(data["shadowParameters"], settings.shadowParameters)) &&
            (!data.contains("lightingParameters") || ReadShaderParameters(data["lightingParameters"], settings.lightingParameters)) &&
            ReadRenderSetting(data, "separateTranslucency", settings.separateTranslucency) &&
            ReadRenderSetting(data, "additiveDistortion", settings.additiveDistortion) &&
            ReadRenderSetting(data, "clearColor", settings.clearColor);
    }

    inline bool WriteWorldEnvironmentSettings(const WorldEnvironmentSettings& settings, nlohmann::json& data)
    {
        const auto& color = settings.clearColor;
        data = {{"clearColor", {color.x, color.y, color.z}}};
        if (settings.separateTranslucency) { data["separateTranslucency"] = true; }
        if (settings.additiveDistortion) { data["additiveDistortion"] = true; }
        switch (settings.sceneColor)
        {
        case SceneColorFormat::Automatic: break;
        case SceneColorFormat::R11G11B10Float: data["sceneColor"] = "R11G11B10F"; break;
        case SceneColorFormat::RGBA16Float: data["sceneColor"] = "RGBA16F"; break;
        default: return false;
        }
        if (settings.worldToReference != glm::dmat4(1.0))
        {
            auto& matrix = data["worldToReference"];
            for (int column = 0; column < 4; ++column)
            { for (int row = 0; row < 4; ++row) { matrix.push_back(settings.worldToReference[column][row]); } }
        }
        switch (settings.lightingModel)
        {
        case LightingModel::Default: break;
        case LightingModel::ContactShadows: data["lightingModel"] = "ContactShadows"; break;
        case LightingModel::Studio: data["lightingModel"] = "Studio"; break;
        case LightingModel::Silhouette: data["lightingModel"] = "Silhouette"; break;
        default: return false;
        }
        if (settings.lightingModel != LightingModel::Default) { data["lightingDownsample"] = settings.lightingDownsample; }
        if (!WriteShaderParameters(settings.shadowParameters, data, "shadowParameters") ||
            !WriteShaderParameters(settings.lightingParameters, data, "lightingParameters")) { return false; }
        WorldEnvironmentSettings checked;
        return ReadWorldEnvironmentSettings(data, checked);
    }

    inline bool ReadLightShadowSettings(const nlohmann::json& data, LightShadowSettings& settings)
    {
        if (!data.is_object()) { return false; }
        if (data.contains("shadowProjection"))
        {
            const nlohmann::json& projection = data["shadowProjection"];
            if (!projection.is_object() || !projection.contains("localToClip") || !projection.contains("atlasExtent") ||
                !projection.contains("viewport")) { return false; }
            const nlohmann::json& matrix = projection["localToClip"];
            const nlohmann::json& extent = projection["atlasExtent"];
            const nlohmann::json& viewport = projection["viewport"];
            if (!matrix.is_array() || matrix.size() != 16 || !extent.is_array() || extent.size() != 2 ||
                !viewport.is_array() || viewport.size() != 4) { return false; }
            SceneShadowProjection value;
            for (int index = 0; index < 16; ++index)
            {
                if (!matrix[index].is_number()) { return false; }
                const float number = matrix[index].get<float>();
                if (!std::isfinite(number)) { return false; }
                value.matrix[index / 4][index % 4] = number;
            }
            if (std::abs(glm::determinant(value.matrix)) < 1e-10f) { return false; }
            for (int index = 0; index < 2; ++index)
            {
                if (!extent[index].is_number_integer() || extent[index] < 1 || extent[index] > 8192) { return false; }
                value.atlasExtent[index] = extent[index].get<std::uint32_t>();
            }
            for (int index = 0; index < 4; ++index)
            {
                if (!viewport[index].is_number_integer() || viewport[index] < 0 || viewport[index] > 8192) { return false; }
                value.viewport[index] = viewport[index].get<std::uint32_t>();
            }
            if (!value.viewport.z || !value.viewport.w || value.viewport.x + value.viewport.z > value.atlasExtent.x ||
                value.viewport.y + value.viewport.w > value.atlasExtent.y ||
                !ReadRenderSetting(projection, "highPrecisionDepth", value.highPrecisionDepth) ||
                !ReadRenderSetting(projection, "twoSidedCasters", value.twoSidedCasters)) { return false; }
            if (projection.contains("filterScale"))
            {
                const auto& scale = projection["filterScale"];
                if (!scale.is_array() || scale.size() != 2) { return false; }
                for (int i = 0; i < 2; ++i)
                {
                    if (!scale[i].is_number() || scale[i] <= 0 || scale[i] > 16) { return false; }
                    value.filterScale[i] = scale[i].get<float>();
                }
            }
            if (projection.contains("casterDepthBias"))
            {
                const nlohmann::json& bias = projection["casterDepthBias"];
                if (!bias.is_number_integer() || bias < -65535 || bias > 65535) { return false; }
                value.casterDepthBias = bias.get<std::int32_t>();
            }
            if (projection.contains("referenceDirection"))
            {
                const nlohmann::json& direction = projection["referenceDirection"];
                if (!direction.is_array() || direction.size() != 3) { return false; }
                glm::vec3 reference;
                for (int axis = 0; axis < 3; ++axis)
                {
                    if (!direction[axis].is_number()) { return false; }
                    reference[axis] = direction[axis].get<float>();
                    if (!std::isfinite(reference[axis])) { return false; }
                }
                if (glm::dot(reference, reference) < 1e-8f) { return false; }
                value.referenceDirection = reference;
            }
            if (projection.contains("regions"))
            {
                const auto& regions = projection["regions"];
                if (!regions.is_array() || regions.size() > 31) { return false; }
                const auto overlaps = [](const glm::uvec4& a, const glm::uvec4& b) {
                    return a.x < b.x + b.z && b.x < a.x + a.z && a.y < b.y + b.w && b.y < a.y + a.w;
                };
                for (const auto& entry : regions)
                {
                    if (!entry.is_object() || !entry.contains("layer") || !entry.contains("center") ||
                        !entry.contains("size") || !entry.contains("viewport")) { return false; }
                    const auto& layer = entry["layer"];
                    const auto& center = entry["center"];
                    const auto& size = entry["size"];
                    const auto& rect = entry["viewport"];
                    DirectionalShadowRegion region;
                    if (!layer.is_number_integer() || layer < 1 || layer > 31 || !center.is_array() || center.size() != 3 ||
                        !size.is_array() || size.size() != 3 || !rect.is_array() || rect.size() != 4 ||
                        !ReadRenderSetting(entry, "rollDegrees", region.rollDegrees, -360.f, 360.f)) { return false; }
                    region.layer = layer.get<std::uint32_t>();
                    for (int i = 0; i < 3; ++i)
                    {
                        if (!center[i].is_number() || !size[i].is_number()) { return false; }
                        region.center[i] = center[i].get<float>();
                        region.size[i] = size[i].get<float>();
                        if (!std::isfinite(region.center[i]) || !std::isfinite(region.size[i]) || region.size[i] < 1e-5f) { return false; }
                    }
                    for (int i = 0; i < 4; ++i)
                    {
                        if (!rect[i].is_number_integer() || rect[i] < 0 || rect[i] > 8192) { return false; }
                        region.viewport[i] = rect[i].get<std::uint32_t>();
                    }
                    const auto& box = region.viewport;
                    if (!box.z || !box.w || box.x + box.z > value.atlasExtent.x || box.y + box.w > value.atlasExtent.y ||
                        overlaps(box, value.viewport)) { return false; }
                    for (const auto& previous : value.regions)
                    {
                        if (previous.layer == region.layer || overlaps(box, previous.viewport)) { return false; }
                    }
                    value.regions.push_back(region);
                }
            }
            settings.projection = value;
        }
        if (data.contains("shadowPriority"))
        {
            const auto& priority = data["shadowPriority"];
            if (!priority.is_number_integer() || priority < -32768 || priority > 32767) { return false; }
            settings.priority = priority.get<std::int32_t>();
        }
        if (data.contains("shadowResolution"))
        {
            const nlohmann::json& size = data["shadowResolution"];
            if (!size.is_number_integer() || size < 256 || size > 8192) { return false; }
            settings.resolution = size.get<std::uint32_t>();
        }
        if (data.contains("shadowBorderTexels"))
        {
            const auto& border = data["shadowBorderTexels"];
            if (!border.is_number_integer() || border < 0 || border > (settings.resolution - 1) / 2) { return false; }
            settings.borderTexels = border.get<std::uint32_t>();
        }
        return ReadRenderSetting(data, "receiverBias", settings.receiverBias, 0.0f, 0.1f) &&
            ReadRenderSetting(data, "shadowFilterRadius", settings.filterRadius, 0.f, 16.f) &&
            ReadRenderSetting(data, "shadowStrength", settings.strength, 0.0f, 1.0f);
    }

    inline void WriteLightShadowSettings(nlohmann::json& data, const LightShadowSettings& settings)
    {
        if (settings.priority) { data["shadowPriority"] = settings.priority; }
        data["shadowResolution"] = settings.resolution;
        if (settings.borderTexels) { data["shadowBorderTexels"] = settings.borderTexels; }
        data["receiverBias"] = settings.receiverBias;
        data["shadowStrength"] = settings.strength;
        if (settings.filterRadius != LightShadowSettings{}.filterRadius) { data["shadowFilterRadius"] = settings.filterRadius; }
        if (settings.projection)
        {
            const SceneShadowProjection& projection = *settings.projection;
            nlohmann::json matrix = nlohmann::json::array();
            for (int column = 0; column < 4; ++column)
            { for (int row = 0; row < 4; ++row) { matrix.push_back(projection.matrix[column][row]); } }
            data["shadowProjection"] = {{"localToClip", matrix}, {"atlasExtent", {projection.atlasExtent.x, projection.atlasExtent.y}},
                {"viewport", {projection.viewport.x, projection.viewport.y, projection.viewport.z, projection.viewport.w}},
                {"highPrecisionDepth", projection.highPrecisionDepth}, {"twoSidedCasters", projection.twoSidedCasters},
                {"casterDepthBias", projection.casterDepthBias},
                {"filterScale", {projection.filterScale.x, projection.filterScale.y}}};
            for (const auto& region : projection.regions)
            {
                const auto& rect = region.viewport;
                data["shadowProjection"]["regions"].push_back({
                    {"layer", region.layer}, {"rollDegrees", region.rollDegrees},
                    {"center", {region.center.x, region.center.y, region.center.z}},
                    {"size", {region.size.x, region.size.y, region.size.z}},
                    {"viewport", {rect.x, rect.y, rect.z, rect.w}}});
            }
            if (projection.referenceDirection)
            {
                const glm::vec3& direction = *projection.referenceDirection;
                data["shadowProjection"]["referenceDirection"] = {direction.x, direction.y, direction.z};
            }
        }
    }

    inline bool ReadPostProcessSettings(const nlohmann::json& data, PostProcessSettings& settings)
    {
        if (!data.is_object()) { return false; }
        settings = {};
        PostProcessSettings::VisitFields([&](const char* name, auto, auto bit) {
            if (data.contains(name)) { settings.explicitOverrides |= bit; }
        });
        if (data.contains("temporalAA") && !data["temporalAA"].is_null())
        {
            const nlohmann::json& field = data["temporalAA"];
            TemporalAASettings value;
            if (!field.is_object() || !ReadRenderSetting(field, "historyWeight", value.historyWeight, 0.0f, 0.99f) ||
                !ReadRenderSetting(field, "renderScale", value.renderScale, 0.25f, 1.0f) ||
                !ReadRenderSetting(field, "varianceGamma", value.varianceGamma, 0.5f, 4.0f) ||
                !ReadRenderSetting(field, "depthThreshold", value.depthThreshold, 0.0f, 1.0f)) { return false; }
            if (field.contains("sampleCount"))
            {
                const nlohmann::json& count = field["sampleCount"];
                if (!count.is_number_integer() || count < 2 || count > 64) { return false; }
                value.sampleCount = count.get<std::uint32_t>();
            }
            settings.temporalAA = value;
        }
        if (data.contains("farDepthOfField") && !data["farDepthOfField"].is_null())
        {
            const nlohmann::json& field = data["farDepthOfField"];
            FarDepthOfFieldSettings value;
            if (!field.is_object() || !ReadRenderSetting(field, "startDistance", value.startDistance, 0.0f, 1000000.0f) ||
                !ReadRenderSetting(field, "endDistance", value.endDistance, 0.0f, 1000000.0f) ||
                !ReadRenderSetting(field, "maxBlurRadius", value.maxBlurRadius, 0.0f, 128.0f) ||
                !ReadRenderSetting(field, "temporalWeight", value.temporalWeight, 0.0f, 0.99f) ||
                !ReadRenderSetting(field, "stabilizePackedHistory", value.stabilizePackedHistory) ||
                value.endDistance <= value.startDistance) { return false; }
            settings.farDepthOfField = value;
        }
        if (data.contains("postProcessShader") || data.contains("postProcessParameters")) { return false; }
        if (data.contains("postProcessMaterials"))
        {
            const auto& entries = data["postProcessMaterials"];
            if (!entries.is_array()) { return false; }
            for (const auto& item : entries)
            {
                if (!item.is_object() || !item.contains("material") || !item["material"].is_string()) { return false; }
                for (const auto& field : item.items())
                {
                    if (field.key() != "material" && field.key() != "blendWeight" && field.key() != "enabled") { return false; }
                }
                PostProcessMaterialEntry entry{item["material"].get<std::string>()};
                if (entry.material.empty() || !IsValidMaterialAssetKey(entry.material) ||
                    !ReadRenderSetting(item, "enabled", entry.enabled) ||
                    !ReadRenderSetting(item, "blendWeight", entry.blendWeight, 0.f, 1.f)) { return false; }
                settings.postProcessMaterials.push_back(std::move(entry));
            }
        }
        if (data.contains("bloomMipCount"))
        {
            const nlohmann::json& count = data["bloomMipCount"];
            if (!count.is_number_integer() || count < 1 || count > 12) { return false; }
            settings.bloomMipCount = count.get<std::uint32_t>();
        }
        return ReadRenderSetting(data, "toneMapping", settings.toneMapping) &&
            ReadRenderSetting(data, "antiAliasing", settings.antiAliasing) &&
            ReadRenderSetting(data, "exposure", settings.exposure, 0.01f, 32.0f) &&
            ReadRenderSetting(data, "bloomIntensity", settings.bloomIntensity, 0.0f, 8.0f) &&
            ReadRenderSetting(data, "bloomThreshold", settings.bloomThreshold, 0.0f, 64.0f) &&
            ReadRenderSetting(data, "bloomKnee", settings.bloomKnee, 0.0f, 1.0f) &&
            ReadRenderSetting(data, "bloomScatter", settings.bloomScatter, 0.0f, 1.0f) &&
            ReadRenderSetting(data, "outlineWidth", settings.outlineWidth, 0.0f, 8.0f) &&
            ReadRenderSetting(data, "outlineColor", settings.outlineColor) &&
            ReadRenderSetting(data, "outlineNormalThreshold", settings.outlineNormalThreshold, 0.01f, 2.0f) &&
            ReadRenderSetting(data, "outlineDepthThreshold", settings.outlineDepthThreshold, 0.000001f, 1.0f);
    }

    inline nlohmann::json WritePostProcessSettings(const PostProcessSettings& settings)
    {
        const glm::vec3& outline = settings.outlineColor;
        nlohmann::json data = {{"toneMapping", settings.toneMapping}, {"antiAliasing", settings.antiAliasing},
            {"exposure", settings.exposure}, {"bloomIntensity", settings.bloomIntensity}, {"bloomThreshold", settings.bloomThreshold},
            {"bloomKnee", settings.bloomKnee}, {"bloomScatter", settings.bloomScatter}, {"bloomMipCount", settings.bloomMipCount},
            {"outlineWidth", settings.outlineWidth}, {"outlineColor", {outline.x, outline.y, outline.z}},
            {"outlineNormalThreshold", settings.outlineNormalThreshold}, {"outlineDepthThreshold", settings.outlineDepthThreshold}};
        if (settings.farDepthOfField)
        {
            const FarDepthOfFieldSettings& field = *settings.farDepthOfField;
            data["farDepthOfField"] = {{"startDistance", field.startDistance}, {"endDistance", field.endDistance},
                {"maxBlurRadius", field.maxBlurRadius}, {"temporalWeight", field.temporalWeight},
                {"stabilizePackedHistory", field.stabilizePackedHistory}};
        }
        if (settings.temporalAA)
        {
            const TemporalAASettings& temporal = *settings.temporalAA;
            data["temporalAA"] = {{"historyWeight", temporal.historyWeight}, {"varianceGamma", temporal.varianceGamma},
                {"depthThreshold", temporal.depthThreshold}, {"sampleCount", temporal.sampleCount}};
            if (temporal.renderScale != 1.0f) { data["temporalAA"]["renderScale"] = temporal.renderScale; }
        }
        for (const auto& entry : settings.postProcessMaterials)
        {
            data["postProcessMaterials"].push_back({{"material", entry.material}, {"enabled", entry.enabled},
                                                    {"blendWeight", entry.blendWeight}});
        }
        const auto mask = settings.OverrideMask();
        PostProcessSettings::VisitFields([&](const char* name, auto, auto bit) {
            if (!(mask & bit)) { data.erase(name); }
            else if (!data.contains(name)) { data[name] = nullptr; } // Explicitly disabled optional effect.
        });
        return data;
    }
}
