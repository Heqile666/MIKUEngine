#pragma once
#include "Foundation/Log/Log.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Rendering/Shader/ShaderParameters.h"

namespace MIKU::ContentReferences
{
    template<typename Object, typename Visitor>
    bool VisitParameterTextures(Object& object, const char* field, Visitor&& visit, std::string& error)
    {
        if (!object.contains(field)) { return true; }
        Object& values = object[field];
        if (!values.is_object()) { return Log::Error("Expected a shader parameter object", &error); }
        using Iterator = decltype(values.begin());
        for (Iterator entry = values.begin(); entry != values.end(); ++entry)
        {
            const std::string* texture = entry->template get_ptr<const std::string*>();
            if (texture && !BuiltinShaderResourceType(*texture) && !visit(entry.key(), *entry)) { return false; }
        }
        return true;
    }


    // Collecting, renaming and copying a map must visit exactly the same asset keys.
    template<typename Object, typename Visitor>
    bool VisitMapAssets(Object& level, Visitor&& visit, std::string& error)
    {
        auto field = [&](Object& object, const char* name, bool shader = false) {
            if (!object.contains(name)) { return true; }
            auto* key = object[name].template get_ptr<const std::string*>();
            if (!key) { return Log::Error("Expected an asset key in " + std::string(name), &error); }
            return key->empty() || visit(object, name, shader);
        };
        auto parameters = [&](Object& object, const char* name) {
            return VisitParameterTextures(object, name, [&](const std::string& key, Object&) {
                return field(object[name], key.c_str());
            }, error);
        };
        auto program = [&](Object& owner, const char* name, const char* values) {
            return owner.is_object() && field(owner, name, true) && parameters(owner, values);
        };
        for (auto& actor : level.at("actors"))
        {
            auto& components = actor.at("components");
            if (components.contains("worldEnvironment"))
            {
                auto& environment = components["worldEnvironment"];
                for (const char* pass : {"shadingMask", "sceneLighting"})
                {
                    if (environment.contains(pass) && !program(environment[pass], "shader", "parameters")) { return false; }
                }
            }
            if (components.contains("postProcessVolume"))
            {
                auto& volume = components["postProcessVolume"];
                if (!volume.contains("settings")) { return Log::Error("Missing post-process settings", &error); }
                if (!program(volume["settings"], "postProcessShader", "postProcessParameters")) { return false; }
            }
            if (!components.contains("staticMesh") && !components.contains("skeletalMesh")) { continue; }
            auto& mesh = components[components.contains("skeletalMesh") ? "skeletalMesh" : "staticMesh"];
            if (mesh.contains("materialOverrides") || mesh.contains("materialTint") ||
                mesh.contains("shaderAsset") || mesh.contains("shaderParameters"))
            { return Log::Error("Cannot rewrite obsolete mesh settings. Use slotOverrides and meshTint", &error); }
            const auto asset = mesh.find("asset");
            const auto* key = asset == mesh.end() ? nullptr : asset->template get_ptr<const std::string*>();
            if (!key || key->empty() || !IsValidAssetKey(*key))
            { return Log::Error("Expected a Content-relative mesh asset", &error); }
            if (!field(mesh, "asset") ||
                (mesh.contains("animation") && !field(mesh["animation"], "clip"))) { return false; }
            if (!mesh.contains("slotOverrides")) { continue; }
            auto& slots = mesh["slotOverrides"];
            if (!slots.is_object()) { return Log::Error("Invalid mesh slot overrides", &error); }
            for (auto& slot : slots)
            {
                if (!program(slot, "shaderAsset", "shaderParameters") || !field(slot, "baseColorTexture")) { return false; }
            }
        }
        return true;
    }
}
