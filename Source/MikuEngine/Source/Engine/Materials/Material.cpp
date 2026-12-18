#include "mikupch.h"
#include "Material.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/AssetManagement/Importers/MaterialRenderState.h"
#include "Engine/AssetManagement/ShaderParameterJson.h"
#include <cmath>
#include <fstream>
#include <glm/gtc/type_ptr.hpp>

namespace MIKU
{
    const char* PostProcessStageName(PostProcessStage stage)
    {
        switch (stage)
        {
        case PostProcessStage::BeforeBloom: return "BeforeBloom";
        case PostProcessStage::BeforeTonemapping: return "BeforeTonemapping";
        case PostProcessStage::ReplacingTonemapper: return "ReplacingTonemapper";
        case PostProcessStage::AfterTonemapping: return "AfterTonemapping";
        }
        return "";
    }

    std::optional<Material> Material::Load(const std::filesystem::path& contentRoot, const std::string& key,
                                           std::string* error)
    {
        namespace fs = std::filesystem;
        if (error) { error->clear(); }
        const auto fail = [&](const std::string& message) -> std::optional<Material> {
            Log::Error("Cannot load material " + key + ": " + message, error);
            return std::nullopt;
        };
        if (key.empty() || !IsValidMaterialAssetKey(key)) { return fail("expected a Content-relative .mat key"); }
        std::error_code ec;
        const fs::path root = fs::canonical(contentRoot, ec);
        if (ec || contentRoot.empty()) { return fail("invalid Content root"); }
        const fs::path file = ResolveAssetFile(root, fs::u8path(key));
        if (file.empty()) { return fail("expected a file inside Content"); }
        std::ifstream input(file);
        if (!input) { return fail("cannot open file"); }
        const auto data = nlohmann::json::parse(input, nullptr, false);
        if (!data.is_object() || !data.contains("version") || !data["version"].is_number_integer() || data["version"] != 1)
        { return fail("expected a version 1 material"); }
        Material material;
        if (data.contains("domain"))
        {
            if (data["domain"] == "PostProcess") { material.domain = MaterialDomain::PostProcess; }
            else if (data["domain"] != "Surface") { return fail("invalid material domain"); }
        }
        for (auto field = data.begin(); field != data.end(); ++field)
        {
            const auto& name = field.key();
            if (name == "version" || name == "domain" || name == "shader" || name == "parameters") { continue; }
            if (material.domain == MaterialDomain::PostProcess)
            {
                if (name == "stage") { continue; }
            }
            else if (name == "baseColorFactor" || name == "alphaMode" || name == "alphaCutoff" ||
                     name == "doubleSided" || name == "renderState") { continue; }
            return fail("unexpected field for this material domain: " + name);
        }
        material.asset = key;
        if (!data.contains("shader") || !data["shader"].is_string()) { return fail("missing shader key"); }
        material.shader = data["shader"].get<std::string>();
        if (!IsValidShaderAssetKey(material.shader)) { return fail("invalid shader key " + material.shader); }
        if (data.contains("parameters") && !ReadShaderParameters(data["parameters"], material.parameters))
        { return fail("invalid material parameters"); }
        if (material.domain == MaterialDomain::PostProcess)
        {
            if (material.shader.empty()) { return fail("a post-process material requires a shader"); }
            if (!data.contains("stage")) { return material; }
            for (const auto stage : {PostProcessStage::BeforeBloom, PostProcessStage::BeforeTonemapping,
                                     PostProcessStage::ReplacingTonemapper, PostProcessStage::AfterTonemapping})
            {
                if (data["stage"] == PostProcessStageName(stage)) { material.stage = stage; return material; }
            }
            return fail("invalid post-process stage");
        }
        if (data.contains("baseColorFactor"))
        {
            ShaderParameterValue color;
            if (!ReadShaderParameterValue(data["baseColorFactor"], color) || color.type != ShaderParameterType::Float4)
            { return fail("expected four finite baseColorFactor components"); }
            material.baseColorFactor = glm::make_vec4(color.numbers.data());
        }

        auto& state = material.renderState;
        if (data.contains("alphaMode"))
        {
            const auto& mode = data["alphaMode"];
            if (mode == "MASK") { state.alphaMode = SurfaceBlendMode::Mask; }
            else if (mode == "BLEND") { state.alphaMode = SurfaceBlendMode::Blend; }
            else if (mode != "OPAQUE") { return fail("invalid alphaMode"); }
        }
        if (data.contains("alphaCutoff"))
        {
            const auto& cutoff = data["alphaCutoff"];
            if (!cutoff.is_number() || !std::isfinite(cutoff.get<float>()) || cutoff < 0)
            { return fail("invalid alphaCutoff"); }
            state.alphaCutoff = cutoff.get<float>();
        }
        if (data.contains("doubleSided") && !data["doubleSided"].is_boolean()) { return fail("invalid doubleSided"); }
        state.doubleSided = data.value("doubleSided", false);
        if (data.contains("renderState") && !ReadSurfaceRenderState(data["renderState"], state))
        { return fail("invalid renderState"); }
        return material;
    }
}
