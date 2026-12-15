#include "mikupch.h"
#include "ShaderAsset.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/ShaderParameterJson.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Foundation/Log/Log.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <cmath>

namespace MIKU
{
    namespace
    {
        bool ReadShaderSource(const nlohmann::json& value, std::filesystem::path& path)
        {
            const std::string* reference = value.get_ptr<const std::string*>();
            if (!reference || reference->empty() || reference->find_first_of("\\:*?\"<>|") != std::string::npos ||
                std::any_of(reference->begin(), reference->end(), [](unsigned char c) { return c < 32; })) { return false; }
            path = std::filesystem::u8path(*reference);
            return !path.has_root_path() && AssetFileExtensions::Equals(path.extension().u8string(), AssetFileExtensions::ShaderSource);
        }

        bool ReadFiniteFloat(const nlohmann::json& value, float& number)
        {
            if (!value.is_number()) { return false; }
            number = value.get<float>();
            return std::isfinite(number);
        }

        bool ReadParameter(const nlohmann::json& value, ShaderParameterLayout& layout, std::string& error)
        {
            if (!value.is_object()) { error = "expected a shader parameter object"; return false; }
            for (nlohmann::json::const_iterator field = value.begin(); field != value.end(); ++field)
            {
                if (field.key() != "name" && field.key() != "type" && field.key() != "default" &&
                    field.key() != "range" && field.key() != "color")
                { error = "unknown parameter field: " + field.key(); return false; }
            }
            if (!value.contains("name") || !value["name"].is_string() || !value.contains("type") || !value["type"].is_string())
            { error = "expected parameter name and type"; return false; }
            ShaderParameter parameter;
            parameter.name = value["name"].get<std::string>();
            if (!IsShaderParameterName(parameter.name) || layout.Find(parameter.name))
            { error = "expected a unique HLSL identifier for parameter: " + parameter.name; return false; }
            const std::optional<ShaderParameterType> type = ParseShaderParameterType(value["type"].get_ref<const std::string&>());
            if (!type) { error = "unknown parameter type for " + parameter.name; return false; }
            parameter.defaultValue.type = *type;
            if (IsShaderResourceParameter(*type)) { parameter.defaultValue.resourceKey = DefaultShaderResource(*type); }
            if (value.contains("default"))
            {
                ShaderParameterValue parsed;
                if (!ReadShaderParameterValue(value["default"], parsed))
                { error = "invalid default for " + parameter.name; return false; }
                if (parsed.type != *type || (IsShaderResourceParameter(*type) && parsed.resourceKey != DefaultShaderResource(*type)))
                { error = "invalid default for " + parameter.name; return false; }
                parameter.defaultValue = std::move(parsed);
            }
            if (value.contains("range"))
            {
                const nlohmann::json& limits = value["range"];
                std::array<float, 2> range{};
                if (IsShaderResourceParameter(*type) || !limits.is_array() || limits.size() != 2 ||
                    !ReadFiniteFloat(limits[0], range[0]) || !ReadFiniteFloat(limits[1], range[1]) || range[0] >= range[1])
                { error = "invalid numeric range for " + parameter.name; return false; }
                parameter.range = range;
            }
            if (value.contains("color"))
            {
                if (!value["color"].is_boolean() || (*type != ShaderParameterType::Float3 && *type != ShaderParameterType::Float4))
                { error = "color requires float3 or float4: " + parameter.name; return false; }
                parameter.color = value["color"].get<bool>();
            }
            if (!layout.Append(std::move(parameter))) { error = "shader parameter layout is too large"; return false; }
            return true;
        }
    }

    std::optional<ShaderAsset> ShaderAsset::Load(const std::filesystem::path& file, std::string* error)
    {
        if (error) { error->clear(); }
        if (AssetFileExtensions::Equals(file.extension().u8string(), AssetFileExtensions::ShaderSource))
        {
            ShaderAsset asset;
            asset.source = file.filename();
            asset.entry = "PSMain";
            const auto project = ProjectDescriptor::FindOwner(file);
            const auto& root = project ? project->contentDirectory : file.parent_path();
            if (!LoadHlslSource(file, root, asset.standalone.emplace(), asset.layout, error)) { return std::nullopt; }
            asset.target = asset.standalone->target;
            return asset;
        }
        std::ifstream input(file);
        const nlohmann::json data = input ? nlohmann::json::parse(input, nullptr, false) : nlohmann::json{};
        const auto fail = [&](const std::string& reason) -> std::optional<ShaderAsset> {
            Log::Error("Cannot load " + file.u8string() + ": " + reason, error);
            return std::nullopt;
        };
        if (!data.is_object() || !data.contains("version") || !data["version"].is_number_integer() ||
            data["version"] != 3) { return fail("expected a version 3 HLSL source descriptor"); }
        ShaderAsset asset;
        for (nlohmann::json::const_iterator field = data.begin(); field != data.end(); ++field)
        {
            if (field.key() != "version" && field.key() != "source" && field.key() != "entry" && field.key() != "parameters")
            { return fail("unknown surface shader field: " + field.key()); }
        }
        if (!data.contains("source") || !ReadShaderSource(data["source"], asset.source))
        { return fail("expected a descriptor-relative .hlsl source"); }
        if (data.contains("entry") && !data["entry"].is_string()) { return fail("expected a pixel shader entry point"); }
        asset.entry = data.value("entry", "PSMain");
        if (!IsShaderParameterName(asset.entry)) { return fail("invalid HLSL entry point"); }
        if (!data.contains("parameters") || !data["parameters"].is_array()) { return fail("expected a parameters array"); }
        for (const nlohmann::json& value : data["parameters"])
        {
            std::string detail;
            if (!ReadParameter(value, asset.layout, detail)) { return fail(detail); }
        }
        return asset;
    }
}
