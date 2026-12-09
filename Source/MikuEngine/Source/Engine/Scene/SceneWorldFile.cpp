#include "mikupch.h"
#include "SceneWorldFile.h"
#include "SceneRenderSettingsJson.h"
#include "LightComponentJson.h"
#include "Engine/AssetManagement/ShaderParameterJson.h"
#include "Foundation/Log/Log.h"
#include "Foundation/Mathematics/MathUtility.h"
#include <nlohmann/json.hpp>
#include "Foundation/IO/TextFile.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <unordered_map>

namespace MIKU
{
    namespace fs = std::filesystem;
    using Json = nlohmann::json;

    namespace
    {
        const Json& Field(const Json& object, const char* name)
        {
            static const Json missing;
            const Json::const_iterator it = object.find(name);
            return it == object.end() ? missing : *it;
        }

        bool ReadFloat(const Json& data, float& value)
        {
            if (!data.is_number()) { return false; }
            value = data.get<float>();
            return std::isfinite(value);
        }

        bool ReadVector(const Json& data, glm::vec3& value)
        {
            return data.is_array() && data.size() == 3 &&
                   ReadFloat(data[0], value.x) && ReadFloat(data[1], value.y) && ReadFloat(data[2], value.z);
        }

        Json WriteVector(const glm::vec3& value) { return {value.x, value.y, value.z}; }

        bool ValidTint(const glm::vec4& tint)
        {
            return glm::all(glm::greaterThanEqual(tint, glm::vec4(0))) && glm::all(glm::lessThanEqual(tint, glm::vec4(1)));
        }

        bool ReadTint(const Json& data, glm::vec4& tint)
        {
            if (!data.is_array() || data.size() != 4) { return false; }
            for (int channel = 0; channel < 4; ++channel)
            {
                if (!ReadFloat(data[channel], tint[channel])) { return false; }
            }
            return ValidTint(tint);
        }

        bool ValidSlotName(const std::string& name)
        {
            return name.find_first_not_of(' ') != std::string::npos &&
                   std::none_of(name.begin(), name.end(), [](unsigned char ch) { return ch < 32 || ch == 127; });
        }

        struct TextureChannelField
        {
            MeshTextureChannel channel;
            const char* name;
        };
        constexpr TextureChannelField TextureChannels[] = {
            {MeshTextureChannel::BaseColor, "baseColor"},
            {MeshTextureChannel::ToonRamp, "toonRamp"},
            {MeshTextureChannel::SphereMap, "sphereMap"}
        };

        bool ReadSlotTextures(const Json& object, MeshMaterialOverride& material)
        {
            if (!object.is_object()) { return false; }
            for (const TextureChannelField& field : TextureChannels)
            {
                const Json::const_iterator value = object.find(field.name);
                if (value == object.end()) { continue; }
                const std::string* key = value->get_ptr<const std::string*>();
                if (!key || !IsValidMeshAssetKey(*key)) { return false; }
                material.textures.emplace(field.channel, *key);
            }
            return material.textures.size() == object.size();
        }

        bool WriteSlotTextures(const MeshMaterialOverride& material, Json& slot)
        {
            if (material.textures.empty()) { return true; }
            Json textures = Json::object();
            for (const TextureChannelField& field : TextureChannels)
            {
                const std::map<MeshTextureChannel, std::string>::const_iterator value = material.textures.find(field.channel);
                if (value == material.textures.end()) { continue; }
                if (!IsValidMeshAssetKey(value->second)) { return false; }
                textures[field.name] = value->second;
            }
            if (textures.size() != material.textures.size()) { return false; }
            slot["textures"] = std::move(textures);
            return true;
        }

        const char* ReadMaterialOverrides(const Json& slots, MeshComponent& mesh)
        {
            if (!slots.is_object()) { return "Expected materialOverrides to be an object keyed by material slot"; }
            for (Json::const_iterator entry = slots.begin(); entry != slots.end(); ++entry)
            {
                if (!ValidSlotName(entry.key()) || !entry->is_object()) { return "Invalid material slot name or override"; }
                MeshMaterialOverride material;
                for (Json::const_iterator field = entry->begin(); field != entry->end(); ++field)
                {
                    if (field.key() == "shaderAsset")
                    {
                        const std::string* key = field->get_ptr<const std::string*>();
                        if (!key || !IsValidShaderAssetKey(*key)) { return "Invalid material slot shader asset"; }
                        material.shaderAsset = *key;
                    }
                    else if (field.key() == "shaderParameters")
                    {
                        if (!ReadShaderParameters(*field, material.shaderParameters)) { return "Invalid slot shader parameters"; }
                    }
                    else if (field.key() == "textures")
                    {
                        if (!ReadSlotTextures(*field, material)) { return "Invalid material slot texture overrides"; }
                    }
                    else if (field.key() == "tint")
                    {
                        if (!ReadTint(*field, material.tint)) { return "Invalid material slot tint"; }
                    }
                    else if (field.key() == "visible")
                    {
                        if (!field->is_boolean()) { return "Invalid material slot visibility"; }
                        material.visible = field->get<bool>();
                    }
                    else { return "Unrecognized material override field"; }
                }
                if (!material.IsDefault())
                { mesh.materialOverrides.emplace(entry.key(), std::move(material)); }
            }
            return nullptr;
        }

        const char* WriteMaterialOverrides(const MeshComponent& mesh, Json& component)
        {
            for (const std::pair<const std::string, MeshMaterialOverride>& entry : mesh.materialOverrides)
            {
                if (!ValidSlotName(entry.first)) { return "Invalid material slot name"; }
                const MeshMaterialOverride& material = entry.second;
                if (!IsValidShaderAssetKey(material.shaderAsset)) { return "Invalid material slot shader asset"; }
                if (!ValidTint(material.tint)) { return "Invalid material slot tint"; }
                Json slot = Json::object();
                if (!WriteShaderParameters(material.shaderParameters, slot)) { return "Invalid slot shader parameters"; }
                if (!WriteSlotTextures(material, slot)) { return "Invalid material slot texture overrides"; }
                if (!material.shaderAsset.empty()) { slot["shaderAsset"] = material.shaderAsset; }
                if (!material.visible) { slot["visible"] = false; }
                if (material.tint != glm::vec4(1)) { slot["tint"] = {material.tint.r, material.tint.g, material.tint.b, material.tint.a}; }
                if (!slot.empty()) { component["materialOverrides"][entry.first] = std::move(slot); }
            }
            return nullptr;
        }

        bool ValidLight(const DirectionalLightComponent& light)
        {
            const float lengthSquared = glm::dot(light.direction, light.direction);
            return lengthSquared > 0.0f && std::isfinite(lengthSquared) && glm::all(glm::isfinite(light.color)) &&
                   glm::all(glm::greaterThanEqual(light.color, glm::vec3(0))) &&
                   light.intensity >= 0.0f && std::isfinite(light.intensity) && LightComponentJson::ValidShading(light.shading) &&
                   LightComponentJson::ValidShadowBias(light.shadowBias);
        }

        template<class Light> bool ValidLocalLight(const Light& light)
        {
            return glm::all(glm::isfinite(light.color)) && glm::all(glm::greaterThanEqual(light.color, glm::vec3(0))) &&
                   std::isfinite(light.intensity) && light.intensity >= 0 && std::isfinite(light.range) && light.range > 0 &&
                   LightComponentJson::ValidLocalOptions(light);
        }

        template<class Light> bool ReadLocalLight(const Json& component, Light& light)
        {
            return ReadVector(Field(component, "color"), light.color) && ReadFloat(Field(component, "intensity"), light.intensity) &&
                   ReadFloat(Field(component, "range"), light.range) && LightComponentJson::ReadLocalOptions(component, light) && ValidLocalLight(light);
        }

        bool ValidSpot(const SpotLightComponent& light)
        {
            const float length = glm::dot(light.direction, light.direction);
            return length > 0.0f && std::isfinite(length) && light.angleDegrees > 0.0f && light.angleDegrees < 90.0f &&
                std::isfinite(light.innerAngleDegrees) && light.innerAngleDegrees >= 0 && light.innerAngleDegrees <= light.angleDegrees;
        }

        // Validation errors are annotated with the entity index and scene path by the caller.
        const char* ReadEntity(const Json& data, EntityRegistry& world, std::size_t meshSectionCount)
        {
            const std::string* name = Field(data, "name").get_ptr<const std::string*>();
            if (!name || name->empty()) { return "Missing or empty entity name"; }
            const Json& visibility = Field(data, "visible");
            if (!visibility.is_boolean()) { return "Invalid visibility"; }
            const Json& transformData = Field(data, "transform");
            TransformComponent transform;
            if (!ReadVector(Field(transformData, "position"), transform.position) ||
                !ReadVector(Field(transformData, "rotationDegrees"), transform.rotationDegrees) ||
                !ReadVector(Field(transformData, "scale"), transform.scale)) { return "Invalid transform"; }

            const SceneEntity entity = world.CreateEntity(*name);
            if (entity == NullSceneEntity) { return "Cannot create entity"; }
            *world.TryGet<TransformComponent>(entity) = transform;
            world.TryGet<VisibilityComponent>(entity)->visible = visibility.get<bool>();
            const bool skeletal = data.contains("skeletalMesh");
            if (data.contains("meshRenderer") && skeletal) { return "An entity cannot have both static and skeletal meshes"; }
            if (data.contains("meshRenderer") || skeletal)
            {
                const Json& component = data[skeletal ? "skeletalMesh" : "meshRenderer"];
                if (!component.is_object()) { return "Expected a meshRenderer object"; }
                MeshComponent& mesh = skeletal ? static_cast<MeshComponent&>(world.Add<SkeletalMeshComponent>(entity))
                                               : static_cast<MeshComponent&>(world.Add<StaticMeshComponent>(entity));
                if (component.contains("asset"))
                {
                    const std::string* key = component["asset"].get_ptr<const std::string*>();
                    if (!key || !IsValidMeshAssetKey(*key)) { return "Invalid project-relative mesh asset key"; }
                    mesh.asset = *key;
                }
                if (component.contains("shaderAsset"))
                {
                    const std::string* key = component["shaderAsset"].get_ptr<const std::string*>();
                    if (!key || !IsValidShaderAssetKey(*key)) { return "Invalid project-relative shader asset key"; }
                    mesh.shaderAsset = *key;
                }
                if (component.contains("shaderParameters") && !ReadShaderParameters(component["shaderParameters"], mesh.shaderParameters))
                { return "Invalid mesh shader parameters"; }
                if (component.contains("materialTint") && !ReadTint(component["materialTint"], mesh.materialTint))
                { return "Invalid material tint"; }
                for (const std::pair<const char*, bool*> flag : {std::pair<const char*, bool*>{"castsShadow", &mesh.castsShadow},
                                                                {"isSky", &mesh.isSky}, {"includeInSceneBounds", &mesh.includeInSceneBounds}})
                {
                    if (!component.contains(flag.first)) { continue; }
                    if (!component[flag.first].is_boolean()) { return "Expected a boolean mesh rendering flag"; }
                    *flag.second = component[flag.first].get<bool>();
                }
                if (component.contains("materialOverrides"))
                {
                    if (const char* issue = ReadMaterialOverrides(component["materialOverrides"], mesh)) { return issue; }
                }
                const Json& section = Field(component, "sectionIndex");
                if (!component.contains("sectionIndex") || section == "all")
                {
                    if (mesh.asset.empty() && meshSectionCount == 0) { return "Startup mesh has no sections"; }
                    mesh.sectionIndex = StaticMeshComponent::AllSections;
                }
                else
                {
                    const std::size_t limit = mesh.asset.empty() ? Math::Min(meshSectionCount, std::size_t(StaticMeshComponent::AllSections))
                                                                 : std::size_t(StaticMeshComponent::AllSections);
                    if (!section.is_number_unsigned() || section.get<std::uint64_t>() >= limit) { return "Invalid mesh section index"; }
                    mesh.sectionIndex = section.get<std::uint32_t>();
                }
                if (component.contains("animation"))
                {
                    const Json& animation = component["animation"];
                    if (!skeletal || !animation.is_object()) { return "Expected an animation on a skeletal mesh"; }
                    const std::string* clip = Field(animation, "clip").get_ptr<const std::string*>();
                    if (!clip || (!clip->empty() && !IsValidAnimationAssetKey(*clip))) { return "Invalid animation clip path"; }
                    SkeletalMeshComponent& rig = *world.TryGet<SkeletalMeshComponent>(entity);
                    rig.animationClip = *clip;
                    if (animation.contains("loop"))
                    {
                        if (!animation["loop"].is_boolean()) { return "Expected boolean animation loop"; }
                        rig.animationLoop = animation["loop"].get<bool>();
                    }
                    if (animation.contains("autoPlay"))
                    {
                        if (!animation["autoPlay"].is_boolean()) { return "Expected boolean animation autoPlay"; }
                        rig.animationAutoPlay = animation["autoPlay"].get<bool>();
                    }
                }
                if (component.contains("boneRotations"))
                {
                    if (!skeletal || !component["boneRotations"].is_object()) { return "Expected skeletal boneRotations keyed by bone name"; }
                    SkeletalMeshComponent& rig = *world.TryGet<SkeletalMeshComponent>(entity);
                    const Json& rotations = component["boneRotations"];
                    for (Json::const_iterator entry = rotations.begin(); entry != rotations.end(); ++entry)
                    {
                        glm::vec3 angles;
                        if (!ValidSlotName(entry.key()) || !ReadVector(*entry, angles)) { return "Invalid bone name or rotation"; }
                        if (angles != glm::vec3(0.f)) { rig.boneRotations.emplace(entry.key(), angles); }
                    }
                }
            }
            if (data.contains("camera"))
            {
                const Json& component = data["camera"];
                CameraComponent camera;
                if (component.contains("projectionOffset"))
                {
                    const Json& offset = component["projectionOffset"];
                    if (!offset.is_array() || offset.size() != 2 || !ReadFloat(offset[0], camera.projectionOffset.x) ||
                        !ReadFloat(offset[1], camera.projectionOffset.y)) { return "Invalid camera projection offset"; }
                }
                if (!ReadFloat(Field(component, "verticalFovDegrees"), camera.verticalFovDegrees) ||
                    !ReadFloat(Field(component, "nearClip"), camera.nearClip) ||
                    !ReadFloat(Field(component, "farClip"), camera.farClip) ||
                    !camera.HasValidProjection()) { return "Invalid camera projection"; }
                world.Add<CameraComponent>(entity) = camera;
            }
            if (data.contains("directionalLight"))
            {
                const Json& component = data["directionalLight"];
                DirectionalLightComponent light;
                if (!ReadVector(Field(component, "direction"), light.direction) || !ReadVector(Field(component, "color"), light.color) ||
                    !ReadFloat(Field(component, "intensity"), light.intensity) ||
                    !LightComponentJson::ReadShading(component, light.shading) ||
                    !LightComponentJson::ReadShadowBias(component, light.shadowBias) ||
                    !LightComponentJson::OptionalBool(component, "castsShadow", light.castsShadow) || !ValidLight(light)) { return "Invalid directional light"; }
                world.Add<DirectionalLightComponent>(entity) = light;
            }
            if (data.contains("pointLight"))
            {
                PointLightComponent light;
                if (!ReadLocalLight(data["pointLight"], light)) { return "Invalid point light"; }
                world.Add<PointLightComponent>(entity) = light;
            }
            if (data.contains("spotLight"))
            {
                SpotLightComponent light;
                const Json& component = data["spotLight"];
                if (!ReadLocalLight(component, light) || !ReadVector(Field(component, "direction"), light.direction) ||
                    !ReadFloat(Field(component, "angleDegrees"), light.angleDegrees)) { return "Invalid spot light"; }
                light.innerAngleDegrees = light.angleDegrees * .8f;
                if (!LightComponentJson::OptionalFloat(component, "innerAngleDegrees", light.innerAngleDegrees) || !ValidSpot(light))
                { return "Invalid spot light"; }
                world.Add<SpotLightComponent>(entity) = light;
            }
            return nullptr;
        }

        const char* WriteEntity(const EntityRegistry& world, SceneEntity entity, std::string_view defaultMeshAsset, Json& data)
        {
            const std::string& name = world.TryGet<NameComponent>(entity)->name;
            if (name.empty()) { return "Entity name is empty"; }
            const TransformComponent& transform = *world.TryGet<TransformComponent>(entity);
            if (!glm::all(glm::isfinite(transform.position)) || !glm::all(glm::isfinite(transform.rotationDegrees)) ||
                !glm::all(glm::isfinite(transform.scale))) { return "Invalid transform"; }
            data = {{"name", name}, {"visible", world.TryGet<VisibilityComponent>(entity)->visible},
                    {"transform", {{"position", WriteVector(transform.position)}, {"rotationDegrees", WriteVector(transform.rotationDegrees)},
                                   {"scale", WriteVector(transform.scale)}}}};
            if (const MeshComponent* mesh = world.GetMesh(entity))
            {
                if (!IsValidMeshAssetKey(mesh->asset)) { return "Invalid project-relative mesh asset key"; }
                if (!IsValidShaderAssetKey(mesh->shaderAsset)) { return "Invalid project-relative shader asset key"; }
                const SkeletalMeshComponent* rig = world.TryGet<SkeletalMeshComponent>(entity);
                Json& component = data[rig ? "skeletalMesh" : "meshRenderer"];
                component = {{"asset", mesh->asset.empty() ? std::string(defaultMeshAsset) : mesh->asset},
                    {"sectionIndex", mesh->sectionIndex == StaticMeshComponent::AllSections ? Json("all") : Json(mesh->sectionIndex)}};
                if (!mesh->shaderAsset.empty()) { component["shaderAsset"] = mesh->shaderAsset; }
                if (!mesh->castsShadow) { component["castsShadow"] = false; }
                if (mesh->isSky) { component["isSky"] = true; }
                if (!mesh->includeInSceneBounds) { component["includeInSceneBounds"] = false; }
                if (!WriteShaderParameters(mesh->shaderParameters, component)) { return "Invalid mesh shader parameters"; }
                const glm::vec4& tint = mesh->materialTint;
                if (!ValidTint(tint)) { return "Invalid material tint"; }
                if (tint != glm::vec4(1)) { component["materialTint"] = {tint.r, tint.g, tint.b, tint.a}; }
                if (const char* issue = WriteMaterialOverrides(*mesh, component)) { return issue; }
                if (rig)
                {
                    if (!rig->animationClip.empty() || rig->animationAutoPlay || !rig->animationLoop)
                    {
                        if (!rig->animationClip.empty() && !IsValidAnimationAssetKey(rig->animationClip))
                        { return "Invalid animation clip path"; }
                        component["animation"] = {{"clip", rig->animationClip}, {"loop", rig->animationLoop},
                                                  {"autoPlay", rig->animationAutoPlay}};
                    }
                    for (const std::pair<const std::string, glm::vec3>& entry : rig->boneRotations)
                    {
                        if (!ValidSlotName(entry.first) || !glm::all(glm::isfinite(entry.second))) { return "Invalid bone name or rotation"; }
                        if (entry.second != glm::vec3(0.f)) { component["boneRotations"][entry.first] = WriteVector(entry.second); }
                    }
                }
            }
            if (const CameraComponent* camera = world.TryGet<CameraComponent>(entity))
            {
                if (!camera->HasValidProjection()) { return "Invalid camera projection"; }
                data["camera"] = {{"verticalFovDegrees", camera->verticalFovDegrees}, {"nearClip", camera->nearClip},
                                  {"farClip", camera->farClip}};
                if (camera->projectionOffset != glm::vec2(0.0f))
                { data["camera"]["projectionOffset"] = {camera->projectionOffset.x, camera->projectionOffset.y}; }
            }
            if (const DirectionalLightComponent* light = world.TryGet<DirectionalLightComponent>(entity))
            {
                if (!ValidLight(*light)) { return "Invalid directional light"; }
                data["directionalLight"] = {{"direction", WriteVector(light->direction)}, {"color", WriteVector(light->color)},
                                            {"intensity", light->intensity}};
                LightComponentJson::WriteShading(data["directionalLight"], light->shading);
                if (!light->castsShadow) { data["directionalLight"]["castsShadow"] = false; }
                if (light->shadowBias)
                {
                    const LightShadowBias& bias = *light->shadowBias;
                    data["directionalLight"]["shadowBias"] = {{"slope", bias.slope}, {"normal", bias.normal}, {"depth", bias.depth}};
                }
            }
            if (const PointLightComponent* light = world.TryGet<PointLightComponent>(entity))
            {
                if (!ValidLocalLight(*light)) { return "Invalid point light"; }
                data["pointLight"] = {{"color", WriteVector(light->color)}, {"intensity", light->intensity}, {"range", light->range}};
                LightComponentJson::WriteLocalOptions(data["pointLight"], *light);
            }
            if (const SpotLightComponent* light = world.TryGet<SpotLightComponent>(entity))
            {
                if (!ValidLocalLight(*light) || !ValidSpot(*light)) { return "Invalid spot light"; }
                data["spotLight"] = {{"color", WriteVector(light->color)}, {"intensity", light->intensity}, {"range", light->range},
                                     {"direction", WriteVector(light->direction)}, {"angleDegrees", light->angleDegrees}};
                data["spotLight"]["innerAngleDegrees"] = light->innerAngleDegrees;
                LightComponentJson::WriteLocalOptions(data["spotLight"], *light);
            }
            return nullptr;
        }


    }

    bool SaveSceneWorld(const fs::path& path, const EntityRegistry& world, std::string_view defaultMeshAsset, std::string* error)
    {
        if (error) { error->clear(); }
        if (!IsValidMeshAssetKey(std::string(defaultMeshAsset))) { return Log::Error("Invalid default mesh key in " + path.u8string(), error); }
        Json document = {{"version", 2}, {"activeCamera", nullptr}, {"entities", Json::array()}};
        document["renderSettings"] = WriteSceneRenderSettings(world.GetRenderSettings());
        SceneRenderSettings checkedSettings;
        if (!ReadSceneRenderSettings(document["renderSettings"], checkedSettings))
        { return Log::Error("Invalid scene render settings in " + path.u8string(), error); }
        Json& entities = document["entities"];
        std::unordered_map<SceneEntity, std::size_t> fileIndices;
        const std::vector<SceneEntity>& ordered = world.GetEntities();
        for (std::size_t index = 0; index < ordered.size(); ++index) { fileIndices.emplace(ordered[index], index); }
        for (SceneEntity entity : ordered)
        {
            Json record;
            if (const char* issue = WriteEntity(world, entity, defaultMeshAsset, record))
            {
                return Log::Error(path.u8string() + ", entity " + std::to_string(entities.size()) + ": " + issue, error);
            }
            const SceneEntity parent = world.GetParent(entity);
            if (parent != NullSceneEntity)
            {
                const std::unordered_map<SceneEntity, std::size_t>::const_iterator it = fileIndices.find(parent);
                if (it == fileIndices.end()) { return Log::Error("Unknown entity parent in " + path.u8string(), error); }
                record["parent"] = it->second;
            }
            if (world.TryGet<FolderComponent>(entity)) { record["folder"] = true; }
            if (entity == world.GetActiveCamera()) { document["activeCamera"] = entities.size(); }
            entities.push_back(std::move(record));
        }
        // nlohmann reports invalid UTF-8 in user-edited strings during encoding.
        try { return WriteTextFileAtomically(path, document.dump(2) + "\n", error); }
        catch (const Json::exception& ex) { return Log::Error("Cannot encode " + path.u8string() + ": " + ex.what(), error); }
    }

    bool LoadSceneWorld(const fs::path& path, EntityRegistry& world, std::size_t meshSectionCount, std::string* error)
    {
        if (error) { error->clear(); }
        std::ifstream input(path, std::ios::binary);
        if (!input) { return Log::Error("Cannot open scene " + path.u8string(), error); }
        const Json document = Json::parse(input, nullptr, false);
        if (document.is_discarded()) { return Log::Error("Malformed scene JSON in " + path.u8string(), error); }
        const Json& version = Field(document, "version");
        if (!version.is_number_integer() || (version != 1 && version != 2)) { return Log::Error("Unsupported scene version in " + path.u8string(), error); }
        const Json& entities = Field(document, "entities");
        if (!entities.is_array() || entities.size() > entt::entt_traits<SceneEntity>::entity_mask)
        { return Log::Error("Invalid entity list in " + path.u8string(), error); }
        EntityRegistry pending;
        if (document.contains("renderSettings") && !ReadSceneRenderSettings(document["renderSettings"], pending.GetRenderSettings()))
        { return Log::Error("Invalid render settings in " + path.u8string(), error); }
        for (std::size_t index = 0; index < entities.size(); ++index)
        {
            if (const char* issue = ReadEntity(entities[index], pending, meshSectionCount))
            { return Log::Error(path.u8string() + ", entity " + std::to_string(index) + ": " + issue, error); }
        }
        // Resolve links in a second pass, since a parent can appear later in file order.
        for (std::size_t index = 0; index < entities.size(); ++index)
        {
            const Json& record = entities[index];
            const SceneEntity entity = pending.GetEntities()[index];
            if (record.contains("folder"))
            {
                if (!record["folder"].is_boolean()) { return Log::Error("Invalid folder flag in " + path.u8string(), error); }
                if (record["folder"].get<bool>()) { pending.Add<FolderComponent>(entity); }
            }
            if (record.contains("parent"))
            {
                const Json& parent = record["parent"];
                if (!parent.is_number_unsigned() || parent.get<std::uint64_t>() >= entities.size() ||
                    !pending.SetParent(entity, pending.GetEntities()[parent.get<std::size_t>()]))
                { return Log::Error("Invalid or cyclic parent in " + path.u8string(), error); }
            }
        }
        if (!document.contains("activeCamera")) { return Log::Error("Missing activeCamera in " + path.u8string(), error); }
        const Json& active = document["activeCamera"];
        if (!active.is_null() && (!active.is_number_unsigned() || active.get<std::uint64_t>() >= entities.size() ||
                                  !pending.SetActiveCamera(pending.GetEntities()[active.get<std::size_t>()])))
        { return Log::Error("Invalid active camera in " + path.u8string(), error); }
        world = std::move(pending);
        return true;
    }
}
