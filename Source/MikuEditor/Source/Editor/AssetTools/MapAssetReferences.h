#pragma once
#include "Foundation/Log/Log.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/Serialization/MapJson.h"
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


    template<typename Object, typename Visitor>
    bool VisitMaterialAssets(Object& document, Visitor&& visit, std::string& error)
    {
        if (!document.is_object() || !document.contains("shader"))
        { return Log::Error("Expected a material with a shader key", &error); }
        if (!visit(document, "shader", true)) { return false; }
        return VisitParameterTextures(document, "parameters", [&](const std::string& key, auto&) {
            return visit(document.at("parameters"), key.c_str(), false);
        }, error);
    }

    template<typename Object, typename Visitor>
    bool VisitMotionAssets(Object& document, Visitor&& visit, std::string& error)
    {
        if (!document.is_object() || !document.contains("version") || document["version"] != 1)
        { return Log::Error("Unsupported secondary motion preset version", &error); }
        const auto* skeleton = document.contains("skeleton") ? document["skeleton"].template get_ptr<const std::string*>() : nullptr;
        if (!skeleton || !IsValidAssetKey(*skeleton) ||
            AssetFileExtensions::Extension(std::filesystem::u8path(*skeleton)) != AssetFileExtensions::Skeleton)
        { return Log::Error("Expected a skeleton in the secondary motion preset", &error); }
        if (!visit(document, "skeleton", false)) { return false; }
        if (!document.contains("clips")) { return true; }
        if (!document["clips"].is_array()) { return Log::Error("Expected an array of motion overrides", &error); }
        for (auto& item : document["clips"])
        {
            const auto* clip = item.contains("clip") ? item["clip"].template get_ptr<const std::string*>() : nullptr;
            if (!clip || clip->empty() || !IsValidAnimationAssetKey(*clip))
            { return Log::Error("Expected a clip key in the secondary motion preset", &error); }
            if (!visit(item, "clip", false)) { return false; }
        }
        return true;
    }

    template<typename Object, typename Visitor>
    bool VisitVoiceFiles(Object& document, Visitor&& visit, std::string& error)
    {
        if (!document.contains("clips") || !document["clips"].is_array() || document["clips"].empty())
        { return Log::Error("Expected a voice library with clips", &error); }
        for (auto& clip : document["clips"])
        {
            const auto field = clip.find("file");
            auto* key = field == clip.end() ? nullptr : field->template get_ptr<const std::string*>();
            if (!key || !IsValidAssetKey(*key) ||
                AssetFileExtensions::Extension(std::filesystem::u8path(*key)) != AssetFileExtensions::Wave)
            { return Log::Error("Expected a Content-relative WAV in the voice library", &error); }
            if (!visit(clip, "file", false)) { return false; }
        }
        return true;
    }

    // Collecting, renaming and copying a map must visit exactly the same asset keys.
    template<typename Object, typename Visitor>
    bool VisitMapAssets(Object& document, const std::filesystem::path& file, Visitor&& visit, std::string& error)
    {
        auto* level = FindPersistentLevel(document);
        if (!level) { return Log::Error("Invalid map in " + file.u8string(), &error); }
        // Unloaded and hidden levels still depend on their map files.
        const auto streams = document.find("streamingLevels");
        if (streams != document.end())
        {
            if (!streams->is_array()) { return Log::Error("Invalid streamingLevels in " + file.u8string(), &error); }
            for (auto& stream : *streams)
            {
                const auto map = stream.find("map");
                const auto* key = map == stream.end() ? nullptr : map->template get_ptr<const std::string*>();
                if (!key || !IsValidAssetKey(*key) ||
                    !AssetFileExtensions::IsMap(AssetFileExtensions::Extension(std::filesystem::u8path(*key))))
                { return Log::Error("Expected a Content-relative streaming level .map in " + file.u8string(), &error); }
                if (!visit(stream, "map", false)) { return false; }
            }
        }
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
        for (auto& entity : level->at("entities"))
        {
            auto& components = entity.at("components");
            if (components.contains("audioSource") && !field(components["audioSource"], "library")) { return false; }
            if (components.contains("worldEnvironment"))
            {
                auto& environment = components["worldEnvironment"];
                if (!parameters(environment, "shadowParameters") || !parameters(environment, "lightingParameters")) { return false; }
            }
            if (components.contains("postProcessVolume"))
            {
                auto& volume = components["postProcessVolume"];
                if (!volume.contains("settings")) { return Log::Error("Missing post-process settings", &error); }
                auto& settings = volume["settings"];
                if (settings.contains("postProcessMaterials"))
                {
                    auto& list = settings["postProcessMaterials"];
                    if (!list.is_array()) { return Log::Error("Invalid post-process materials", &error); }
                    for (auto& item : list)
                    {
                        if (!item.is_object() || !item.contains("material") || !field(item, "material")) { return false; }
                    }
                }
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
                (mesh.contains("secondaryMotion") && !field(mesh["secondaryMotion"], "asset")) ||
                (mesh.contains("animation") && !field(mesh["animation"], "clip"))) { return false; }
            if (mesh.contains("sectionPhysics"))
            {
                auto& entries = mesh["sectionPhysics"];
                if (!entries.is_array()) { return Log::Error("Invalid sectionPhysics array", &error); }
                for (auto& entry : entries)
                {
                    if (!entry.contains("settings") || !entry["settings"].is_object())
                    { return Log::Error("Missing sectionPhysics settings", &error); }
                    if (!field(entry["settings"], "asset")) { return false; }
                }
            }
            if (!mesh.contains("slotOverrides")) { continue; }
            auto& slots = mesh["slotOverrides"];
            if (!slots.is_object()) { return Log::Error("Invalid mesh slot overrides", &error); }
            for (auto& slot : slots)
            {
                if (!field(slot, "materialAsset") || !program(slot, "shaderAsset", "shaderParameters")) { return false; }
            }
        }
        return true;
    }
}
