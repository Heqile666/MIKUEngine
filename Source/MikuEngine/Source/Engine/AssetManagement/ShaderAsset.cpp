#include "mikupch.h"
#include "ShaderAsset.h"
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
        bool ReadContentPath(const nlohmann::json& value, std::filesystem::path& path)
        {
            const std::string* key = value.get_ptr<const std::string*>();
            if (!key || key->empty() || !IsValidMeshAssetKey(*key)) { return false; }
            path = std::filesystem::u8path(*key);
            return true;
        }

        bool ReadShaderSource(const nlohmann::json& value, std::filesystem::path& path)
        {
            const std::string* reference = value.get_ptr<const std::string*>();
            if (!reference || reference->empty() || reference->find_first_of("\\:*?\"<>|") != std::string::npos ||
                std::any_of(reference->begin(), reference->end(), [](unsigned char c) { return c < 32; })) { return false; }
            path = std::filesystem::u8path(*reference);
            return !path.has_root_path() && AssetFileExtensions::Equals(path.extension().u8string(), AssetFileExtensions::ShaderSource);
        }

        bool ReadCustomInputs(const nlohmann::json& values, SurfaceShaderInputs& inputs)
        {
            if (!values.is_array()) { return false; }
            for (const nlohmann::json& value : values)
            {
                if (value == "ramp" && !inputs.ramp) { inputs.ramp = true; }
                else if (value == "sphere" && !inputs.sphere) { inputs.sphere = true; }
                else { return false; }
            }
            return true;
        }

        bool ReadLegacyTextures(const nlohmann::json& data, ShaderAsset& asset)
        {
            LegacyShaderTextures& legacy = asset.legacy;
            if (data.contains("rampTexture") &&
                (!asset.inputs.ramp || !ReadContentPath(data["rampTexture"], legacy.rampTexture))) { return false; }
            if (!data.contains("sphereTexture") && !data.contains("sphereMode")) { return true; }
            if (!asset.inputs.sphere || !data.contains("sphereTexture") || !data.contains("sphereMode") ||
                !ReadContentPath(data["sphereTexture"], legacy.sphereTexture)) { return false; }
            if (data["sphereMode"] == "add") { legacy.sphereMode = SphereMapMode::Add; }
            else if (data["sphereMode"] == "multiply") { legacy.sphereMode = SphereMapMode::Multiply; }
            else { return false; }
            return true;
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
            if (IsShaderResourceParameter(*type)) { parameter.defaultValue.texture = DefaultShaderResource(*type); }
            if (value.contains("default"))
            {
                ShaderParameterValue parsed;
                if (!ReadShaderParameterValue(value["default"], parsed))
                { error = "invalid default for " + parameter.name; return false; }
                if (IsShaderResourceParameter(*type) && parsed.type == ShaderParameterType::Texture2D)
                { parsed.type = *type; }
                if (parsed.type != *type || (IsShaderResourceParameter(*type) && parsed.texture != DefaultShaderResource(*type)))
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
            asset.program = SurfaceProgram::Custom;
            asset.inputs = {};
            asset.source = file.filename();
            asset.entry = "PSMain";
            if (!LoadHlslSurfaceSource(file, asset.standalone.emplace(), asset.layout, error)) { return std::nullopt; }
            return asset;
        }
        std::ifstream input(file);
        const nlohmann::json data = input ? nlohmann::json::parse(input, nullptr, false) : nlohmann::json{};
        const auto fail = [&](const std::string& reason) -> std::optional<ShaderAsset> {
            Log::Error("Cannot load " + file.u8string() + ": " + reason, error);
            return std::nullopt;
        };
        if (!data.is_object() || !data.contains("version") || !data["version"].is_number_integer() ||
            (data["version"] != 1 && data["version"] != 2 && data["version"] != 3)) { return fail("expected shader version 1, 2 or 3"); }
        ShaderAsset asset;
        if (data["version"] == 3)
        {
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
            asset.program = SurfaceProgram::Custom;
            asset.inputs = {};
            return asset;
        }
        const bool legacy = data["version"] == 1;
        if (!legacy)
        {
            for (nlohmann::json::const_iterator field = data.begin(); field != data.end(); ++field)
            {
                const std::string& key = field.key();
                if (key != "version" && key != "program" && key != "pixelShader" && key != "inputs")
                { return fail("unknown shader program field: " + key); }
            }
        }
        if (data.contains("program") == data.contains("pixelShader"))
        { return fail("specify one of program or pixelShader"); }
        if (data.contains("program"))
        {
            const std::string* name = data["program"].get_ptr<const std::string*>();
            if (!name || name->empty()) { return fail("expected a built-in surface program name"); }
            const SurfaceProgramType* type = nullptr;
            for (const SurfaceProgramType& candidate : SurfaceProgramTypes)
            {
                if (candidate.key == *name) { type = &candidate; break; }
            }
            if (!type) { return fail("unknown surface program: " + *name); }
            if (!legacy && data.contains("inputs")) { return fail("built-in programs already declare their inputs"); }
            asset.program = type->program;
            asset.inputs = type->inputs;
        }
        else
        {
            asset.program = SurfaceProgram::Custom;
            if (!ReadContentPath(data["pixelShader"], asset.pixelShader)) { return fail("invalid pixelShader path"); }
            asset.inputs = {legacy, legacy};
            if (!legacy && data.contains("inputs") && !ReadCustomInputs(data["inputs"], asset.inputs))
            { return fail("expected an array of optional inputs: ramp, sphere (each at most once)"); }
        }
        if (legacy && !ReadLegacyTextures(data, asset)) { return fail("invalid legacy shader texture or blend mode"); }
        return asset;
    }
}
