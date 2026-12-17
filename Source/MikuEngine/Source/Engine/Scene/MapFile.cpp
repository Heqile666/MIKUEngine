#include "mikupch.h"
#include "MapFile.h"
#include "MapJson.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "SceneSettingsJson.h"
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

        bool ReadEmitter(const Json& data, ParticleEmitter& value)
        {
            if (!data.is_object()) { return false; }
            const auto number = [&](const char* key, float& field) {
                return !data.contains(key) || ReadFloat(data[key], field);
            };
            const auto vector = [&](const char* key, glm::vec3& field) {
                return !data.contains(key) || ReadVector(data[key], field);
            };
            const auto integer = [&](const char* key, std::uint32_t& field) {
                if (!data.contains(key)) { return true; }
                if (!data[key].is_number_unsigned() || data[key].get<std::uint64_t>() > UINT32_MAX) { return false; }
                field = data[key].get<std::uint32_t>();
                return true;
            };
            if (data.contains("faceCamera"))
            {
                if (!data["faceCamera"].is_boolean()) { return false; }
                value.faceCamera = data["faceCamera"].get<bool>();
            }
            if (data.contains("preserveParticleOrder"))
            {
                if (!data["preserveParticleOrder"].is_boolean()) { return false; }
                value.preserveParticleOrder = data["preserveParticleOrder"].get<bool>();
            }
            return integer("particlesPerSource", value.particlesPerSource) && integer("seed", value.seed) &&
                number("lifetime", value.lifetime) && number("playbackRate", value.playbackRate) && number("startTime", value.startTime) &&
                vector("spawnExtent", value.spawnExtent) && vector("velocity", value.velocity) &&
                vector("velocitySpread", value.velocitySpread) && vector("acceleration", value.acceleration) &&
                number("startScale", value.startScale) && number("endScale", value.endScale) &&
                number("spinDegreesPerSecond", value.spinDegreesPerSecond) && number("fadeIn", value.fadeIn) &&
                number("fadeOut", value.fadeOut);
        }

        Json WriteEmitter(const ParticleEmitter& value)
        {
            return {{"particlesPerSource", value.particlesPerSource}, {"seed", value.seed}, {"faceCamera", value.faceCamera},
                    {"preserveParticleOrder", value.preserveParticleOrder},
                    {"lifetime", value.lifetime}, {"playbackRate", value.playbackRate}, {"startTime", value.startTime},
                    {"spawnExtent", WriteVector(value.spawnExtent)}, {"velocity", WriteVector(value.velocity)},
                    {"velocitySpread", WriteVector(value.velocitySpread)}, {"acceleration", WriteVector(value.acceleration)},
                    {"startScale", value.startScale}, {"endScale", value.endScale},
                    {"spinDegreesPerSecond", value.spinDegreesPerSecond}, {"fadeIn", value.fadeIn}, {"fadeOut", value.fadeOut}};
        }

        bool ReadTransform(const Json& data, TransformComponent& transform)
        {
            return ReadVector(Field(data, "position"), transform.position) &&
                ReadVector(Field(data, "rotationDegrees"), transform.rotationDegrees) &&
                ReadVector(Field(data, "scale"), transform.scale);
        }

        bool WriteTransform(const TransformComponent& transform, Json& data)
        {
            if (!glm::all(glm::isfinite(transform.position)) || !glm::all(glm::isfinite(transform.rotationDegrees)) ||
                !glm::all(glm::isfinite(transform.scale))) { return false; }
            data = {{"position", WriteVector(transform.position)}, {"rotationDegrees", WriteVector(transform.rotationDegrees)},
                    {"scale", WriteVector(transform.scale)}};
            return true;
        }

        bool NumericOnly(const ShaderParameterValues& values)
        {
            return std::none_of(values.begin(), values.end(), [](const auto& pair) { return IsShaderResourceParameter(pair.second.type); });
        }

        bool ReadMeshData(const Json& component, MeshComponent& mesh)
        {
            if (component.contains("primitiveData") &&
                (!ReadShaderParameters(component["primitiveData"], mesh.primitiveData) || !NumericOnly(mesh.primitiveData))) { return false; }
            if (component.contains("occlusionCapsules"))
            {
                const auto& shapes = component["occlusionCapsules"];
                if (!shapes.is_array()) { return false; }
                for (const auto& shape : shapes)
                {
                    auto& capsule = mesh.occlusionCapsules.emplace_back();
                    if (!shape.is_object() || !ReadVector(Field(shape, "start"), capsule.start) ||
                        !ReadVector(Field(shape, "end"), capsule.end) || !ReadFloat(Field(shape, "radius"), capsule.radius) ||
                        (shape.contains("range") && !ReadFloat(shape["range"], capsule.range)) ||
                        (shape.contains("strength") && !ReadFloat(shape["strength"], capsule.strength)) ||
                        !capsule.IsValid()) { return false; }
                }
            }
            if (!component.contains("instances")) { return true; }
            const auto& array = component["instances"];
            if (!array.is_array()) { return false; }
            for (const auto& row : array)
            {
                auto& instance = mesh.instances.emplace_back();
                if (!ReadTransform(Field(row, "transform"), instance.transform)) { return false; }
                if (row.contains("customData") &&
                    (!ReadShaderParameters(row["customData"], instance.customData) || !NumericOnly(instance.customData))) { return false; }
            }
            return true;
        }

        bool WriteMeshData(const MeshComponent& mesh, Json& component)
        {
            if (!NumericOnly(mesh.primitiveData) || !WriteShaderParameters(mesh.primitiveData, component, "primitiveData")) { return false; }
            for (const auto& capsule : mesh.occlusionCapsules)
            {
                if (!capsule.IsValid()) { return false; }
                component["occlusionCapsules"].push_back({{"start", WriteVector(capsule.start)}, {"end", WriteVector(capsule.end)},
                    {"radius", capsule.radius}, {"range", capsule.range}, {"strength", capsule.strength}});
            }
            for (const auto& instance : mesh.instances)
            {
                Json row;
                if (!WriteTransform(instance.transform, row["transform"]) || !NumericOnly(instance.customData) ||
                    !WriteShaderParameters(instance.customData, row, "customData")) { return false; }
                component["instances"].push_back(std::move(row));
            }
            return true;
        }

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

        const char* ReadSlotOverrides(const Json& slots, MeshComponent& mesh)
        {
            if (!slots.is_object()) { return "Expected slotOverrides to be an object keyed by mesh slot"; }
            for (Json::const_iterator entry = slots.begin(); entry != slots.end(); ++entry)
            {
                if (!ValidSlotName(entry.key()) || !entry->is_object()) { return "Invalid mesh slot name or override"; }
                MeshSlotOverrides overrides;
                for (Json::const_iterator field = entry->begin(); field != entry->end(); ++field)
                {
                    if (field.key() == "shaderAsset")
                    {
                        const std::string* key = field->get_ptr<const std::string*>();
                        if (!key || !IsValidShaderAssetKey(*key)) { return "Invalid mesh slot shader asset"; }
                        overrides.shaderAsset = *key;
                    }
                    else if (field.key() == "shaderParameters")
                    {
                        if (!ReadShaderParameters(*field, overrides.shaderParameters)) { return "Invalid slot shader parameters"; }
                    }
                    else if (field.key() == "baseColorTexture")
                    {
                        const auto* key = field->get_ptr<const std::string*>();
                        if (!key || !IsValidAssetKey(*key)) { return "Invalid base color texture"; }
                        overrides.baseColorTexture = *key;
                    }
                    else if (field.key() == "tint")
                    {
                        if (!ReadTint(*field, overrides.tint)) { return "Invalid mesh slot tint"; }
                    }
                    else if (field.key() == "visible")
                    {
                        if (!field->is_boolean()) { return "Invalid mesh slot visibility"; }
                        overrides.visible = field->get<bool>();
                    }
                    else { return "Unrecognized slot override field"; }
                }
                if (!overrides.IsDefault())
                { mesh.slotOverrides.emplace(entry.key(), std::move(overrides)); }
            }
            return nullptr;
        }

        const char* WriteSlotOverrides(const MeshComponent& mesh, Json& component)
        {
            for (const std::pair<const std::string, MeshSlotOverrides>& entry : mesh.slotOverrides)
            {
                if (!ValidSlotName(entry.first)) { return "Invalid mesh slot name"; }
                const MeshSlotOverrides& overrides = entry.second;
                if (!IsValidShaderAssetKey(overrides.shaderAsset)) { return "Invalid mesh slot shader asset"; }
                if (!ValidTint(overrides.tint)) { return "Invalid mesh slot tint"; }
                Json slot = Json::object();
                if (!WriteShaderParameters(overrides.shaderParameters, slot)) { return "Invalid slot shader parameters"; }
                if (overrides.baseColorTexture)
                {
                    if (!IsValidAssetKey(*overrides.baseColorTexture)) { return "Invalid base color texture"; }
                    slot["baseColorTexture"] = *overrides.baseColorTexture;
                }
                if (!overrides.shaderAsset.empty()) { slot["shaderAsset"] = overrides.shaderAsset; }
                if (!overrides.visible) { slot["visible"] = false; }
                if (overrides.tint != glm::vec4(1)) { slot["tint"] = {overrides.tint.r, overrides.tint.g, overrides.tint.b, overrides.tint.a}; }
                if (!slot.empty()) { component["slotOverrides"][entry.first] = std::move(slot); }
            }
            return nullptr;
        }

        bool ValidLight(const DirectionalLightComponent& light)
        {
            const float lengthSquared = glm::dot(light.direction, light.direction);
            return lengthSquared > 0.0f && std::isfinite(lengthSquared) && glm::all(glm::isfinite(light.color)) &&
                   glm::all(glm::greaterThanEqual(light.color, glm::vec3(0))) &&
                   light.intensity >= 0.0f && std::isfinite(light.intensity) && LightComponentJson::ValidResponse(light) &&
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

        bool ReadVolume(const Json& data, PostProcessVolumeComponent& volume)
        {
            return data.is_object() && ReadRenderSetting(data, "enabled", volume.enabled) &&
                ReadRenderSetting(data, "unbound", volume.unbound) &&
                (!data.contains("halfExtent") || (ReadVector(data["halfExtent"], volume.halfExtent) &&
                    glm::all(glm::greaterThan(volume.halfExtent, glm::vec3(0))))) &&
                ReadRenderSetting(data, "priority", volume.priority, -1e6f, 1e6f) &&
                ReadRenderSetting(data, "blendRadius", volume.blendRadius, 0.f, 1e6f) &&
                ReadRenderSetting(data, "blendWeight", volume.blendWeight, 0.f, 1.f) &&
                ReadPostProcessSettings(Field(data, "settings"), volume.settings);
        }

        template<class Light> bool ReadShadows(const Json& data, Light& light)
        {
            if constexpr (!std::is_same_v<Light, DirectionalLightComponent>)
            {
                if (data.contains("shadowProjection")) { return false; }
            }
            if constexpr (!std::is_same_v<Light, SpotLightComponent>)
            {
                if (data.contains("shadowBorderTexels")) { return false; }
            }
            return ReadRenderSetting(data, "castsShadow", light.castsShadow) && ReadLightShadowSettings(data, light.shadow) &&
                   (!std::is_same_v<Light, PointLightComponent> || light.shadow.resolution <= 4096);
        }

        template<class Light> bool WriteShadows(Json& data, const Light& light)
        {
            data["castsShadow"] = light.castsShadow;
            WriteLightShadowSettings(data, light.shadow);
            Light checked;
            return ReadShadows(data, checked);
        }

        // Validation errors are annotated with the entity index and scene path by the caller.
        const char* ReadActor(const Json& actor, EntityRegistry& world)
        {
            const Json& data = actor.at("components");
            const std::string* name = Field(actor, "name").get_ptr<const std::string*>();
            if (!name || name->empty()) { return "Missing or empty actor name"; }
            const Json& visibility = Field(actor, "visible");
            if (!visibility.is_boolean()) { return "Invalid visibility"; }
            const Json& transformData = Field(data, "transform");
            TransformComponent transform;
            if (!ReadTransform(transformData, transform)) { return "Invalid transform"; }

            const SceneEntity entity = world.CreateEntity(*name);
            if (entity == NullSceneEntity) { return "Cannot create entity"; }
            *world.TryGet<TransformComponent>(entity) = transform;
            world.TryGet<VisibilityComponent>(entity)->visible = visibility.get<bool>();
            if (data.contains("worldEnvironment") &&
                !ReadWorldEnvironmentSettings(data["worldEnvironment"], world.Add<WorldEnvironmentComponent>(entity).settings))
            { return "Invalid world environment"; }
            if (data.contains("postProcessVolume") &&
                !ReadVolume(data["postProcessVolume"], world.Add<PostProcessVolumeComponent>(entity)))
            { return "Invalid post-process volume"; }
            const bool skeletal = data.contains("skeletalMesh");
            if (data.contains("staticMesh") && skeletal) { return "An actor cannot have both static and skeletal meshes"; }
            if (data.contains("staticMesh") || skeletal)
            {
                const Json& component = data[skeletal ? "skeletalMesh" : "staticMesh"];
                if (!component.is_object()) { return "Expected a mesh component"; }
                if (component.contains("materialOverrides") || component.contains("materialTint") ||
                    component.contains("shaderAsset") || component.contains("shaderParameters"))
                { return "Obsolete mesh settings. Use slotOverrides and meshTint with direct shader references"; }
                MeshComponent& mesh = skeletal ? static_cast<MeshComponent&>(world.Add<SkeletalMeshComponent>(entity))
                                               : static_cast<MeshComponent&>(world.Add<StaticMeshComponent>(entity));
                const auto* key = Field(component, "asset").get_ptr<const std::string*>();
                if (!key || key->empty() || !IsValidAssetKey(*key)) { return "Expected a Content-relative mesh asset"; }
                mesh.asset = *key;
                if (!ReadMeshData(component, mesh)) { return "Invalid mesh inputs, occlusion capsules or instances"; }
                if (component.contains("particleEmitter") &&
                    (!ReadEmitter(component["particleEmitter"], mesh.particleEmitter.emplace()) ||
                     !mesh.particleEmitter->IsValid(mesh.InstanceCount()))) { return "Invalid particle emitter"; }
                if (component.contains("meshTint") && !ReadTint(component["meshTint"], mesh.meshTint))
                { return "Invalid mesh tint"; }
                for (const std::pair<const char*, bool*> flag : {std::pair<const char*, bool*>{"castsShadow", &mesh.castsShadow},
                                                                {"isSky", &mesh.isSky}, {"shadowOnly", &mesh.shadowOnly},
                                                                {"includeInSceneBounds", &mesh.includeInSceneBounds}})
                {
                    if (!component.contains(flag.first)) { continue; }
                    if (!component[flag.first].is_boolean()) { return "Expected a boolean mesh rendering flag"; }
                    *flag.second = component[flag.first].get<bool>();
                }
                if (component.contains("slotOverrides"))
                {
                    if (const char* issue = ReadSlotOverrides(component["slotOverrides"], mesh)) { return issue; }
                }
                const Json& section = Field(component, "sectionIndex");
                if (!component.contains("sectionIndex") || section == "all")
                {
                    mesh.sectionIndex = StaticMeshComponent::AllSections;
                }
                else
                {
                    if (!section.is_number_unsigned() || section.get<std::uint64_t>() >= MeshComponent::AllSections)
                    { return "Invalid mesh section index"; }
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
                if (component.contains("infiniteFarPlane"))
                {
                    if (!component["infiniteFarPlane"].is_boolean()) { return "Invalid camera far plane mode"; }
                    camera.infiniteFarPlane = component["infiniteFarPlane"].get<bool>();
                }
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
                    !LightComponentJson::ReadResponse(component, light) ||
                    !LightComponentJson::ReadShadowBias(component, light.shadowBias) ||
                    !ReadShadows(component, light) || !ValidLight(light)) { return "Invalid directional light"; }
                world.Add<DirectionalLightComponent>(entity) = light;
            }
            if (data.contains("pointLight"))
            {
                PointLightComponent light;
                if (!ReadLocalLight(data["pointLight"], light) || !ReadShadows(data["pointLight"], light)) { return "Invalid point light"; }
                world.Add<PointLightComponent>(entity) = light;
            }
            if (data.contains("spotLight"))
            {
                SpotLightComponent light;
                const Json& component = data["spotLight"];
                if (!ReadLocalLight(component, light) || !ReadShadows(component, light) || !ReadVector(Field(component, "direction"), light.direction) ||
                    !ReadFloat(Field(component, "angleDegrees"), light.angleDegrees)) { return "Invalid spot light"; }
                light.innerAngleDegrees = light.angleDegrees * .8f;
                if (!LightComponentJson::OptionalFloat(component, "innerAngleDegrees", light.innerAngleDegrees) || !ValidSpot(light))
                { return "Invalid spot light"; }
                world.Add<SpotLightComponent>(entity) = light;
            }
            return nullptr;
        }

        const char* WriteActor(const EntityRegistry& world, SceneEntity entity, Json& actor)
        {
            const std::string& name = world.TryGet<NameComponent>(entity)->name;
            if (name.empty()) { return "Entity name is empty"; }
            const TransformComponent& transform = *world.TryGet<TransformComponent>(entity);
            actor = {{"name", name}, {"visible", world.TryGet<VisibilityComponent>(entity)->visible}};
            Json& data = actor["components"];
            if (!WriteTransform(transform, data["transform"])) { return "Invalid transform"; }
            if (const MeshComponent* mesh = world.GetMesh(entity))
            {
                if (mesh->asset.empty() || !IsValidAssetKey(mesh->asset)) { return "Invalid project-relative mesh asset key"; }
                const SkeletalMeshComponent* rig = world.TryGet<SkeletalMeshComponent>(entity);
                Json& component = data[rig ? "skeletalMesh" : "staticMesh"];
                component = {{"asset", mesh->asset},
                    {"sectionIndex", mesh->sectionIndex == StaticMeshComponent::AllSections ? Json("all") : Json(mesh->sectionIndex)}};
                if (!mesh->castsShadow) { component["castsShadow"] = false; }
                if (mesh->isSky) { component["isSky"] = true; }
                if (mesh->shadowOnly) { component["shadowOnly"] = true; }
                if (!mesh->includeInSceneBounds) { component["includeInSceneBounds"] = false; }
                if (!WriteMeshData(*mesh, component)) { return "Invalid mesh inputs, occlusion capsules or instances"; }
                if (mesh->particleEmitter)
                {
                    if (!mesh->particleEmitter->IsValid(mesh->InstanceCount())) { return "Invalid particle emitter"; }
                    component["particleEmitter"] = WriteEmitter(*mesh->particleEmitter);
                }
                const glm::vec4& tint = mesh->meshTint;
                if (!ValidTint(tint)) { return "Invalid mesh tint"; }
                if (tint != glm::vec4(1)) { component["meshTint"] = {tint.r, tint.g, tint.b, tint.a}; }
                if (const char* issue = WriteSlotOverrides(*mesh, component)) { return issue; }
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
            if (const auto* environment = world.TryGet<WorldEnvironmentComponent>(entity))
            {
                if (!WriteWorldEnvironmentSettings(environment->settings, data["worldEnvironment"])) { return "Invalid world environment"; }
            }
            if (const auto* volume = world.TryGet<PostProcessVolumeComponent>(entity))
            {
                Json& record = data["postProcessVolume"];
                record = {{"enabled", volume->enabled}, {"unbound", volume->unbound}, {"halfExtent", WriteVector(volume->halfExtent)},
                          {"priority", volume->priority}, {"blendWeight", volume->blendWeight}, {"blendRadius", volume->blendRadius},
                          {"settings", WritePostProcessSettings(volume->settings)}};
                PostProcessVolumeComponent checked;
                if (!ReadVolume(record, checked) || !(checked.settings == volume->settings)) { return "Invalid post-process volume"; }
            }
            if (const CameraComponent* camera = world.TryGet<CameraComponent>(entity))
            {
                if (!camera->HasValidProjection()) { return "Invalid camera projection"; }
                data["camera"] = {{"verticalFovDegrees", camera->verticalFovDegrees}, {"nearClip", camera->nearClip},
                                  {"farClip", camera->farClip}};
                if (camera->infiniteFarPlane) { data["camera"]["infiniteFarPlane"] = true; }
                if (camera->projectionOffset != glm::vec2(0.0f))
                { data["camera"]["projectionOffset"] = {camera->projectionOffset.x, camera->projectionOffset.y}; }
            }
            if (const DirectionalLightComponent* light = world.TryGet<DirectionalLightComponent>(entity))
            {
                if (!ValidLight(*light)) { return "Invalid directional light"; }
                data["directionalLight"] = {{"direction", WriteVector(light->direction)}, {"color", WriteVector(light->color)},
                                            {"intensity", light->intensity}};
                LightComponentJson::WriteResponse(data["directionalLight"], *light);
                if (!WriteShadows(data["directionalLight"], *light)) { return "Invalid directional shadows"; }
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
                if (!WriteShadows(data["pointLight"], *light)) { return "Invalid point shadows"; }
            }
            if (const SpotLightComponent* light = world.TryGet<SpotLightComponent>(entity))
            {
                if (!ValidLocalLight(*light) || !ValidSpot(*light)) { return "Invalid spot light"; }
                data["spotLight"] = {{"color", WriteVector(light->color)}, {"intensity", light->intensity}, {"range", light->range},
                                     {"direction", WriteVector(light->direction)}, {"angleDegrees", light->angleDegrees}};
                data["spotLight"]["innerAngleDegrees"] = light->innerAngleDegrees;
                LightComponentJson::WriteLocalOptions(data["spotLight"], *light);
                if (!WriteShadows(data["spotLight"], *light)) { return "Invalid spot shadows"; }
            }
            return nullptr;
        }


    }

    bool SaveMap(const fs::path& path, const EntityRegistry& world, std::string* error)
    {
        if (error) { error->clear(); }
        if (!AssetFileExtensions::IsMap(path.extension().u8string()))
        { return Log::Error("Expected a .map file: " + path.u8string(), error); }
        Json document = {{"version", MapFileVersion}};
        Json& level = document["persistentLevel"];
        Json& settings = level["worldSettings"];
        settings["activeCamera"] = nullptr;
        Json& actors = level["actors"] = Json::array();
        std::unordered_map<SceneEntity, std::size_t> fileIndices;
        const std::vector<SceneEntity>& ordered = world.GetEntities();
        for (std::size_t index = 0; index < ordered.size(); ++index) { fileIndices.emplace(ordered[index], index); }
        for (SceneEntity entity : ordered)
        {
            Json record;
            if (const char* issue = WriteActor(world, entity, record))
            {
                return Log::Error(path.u8string() + ", actor " + std::to_string(actors.size()) + ": " + issue, error);
            }
            const SceneEntity parent = world.GetParent(entity);
            if (parent != NullSceneEntity)
            {
                const std::unordered_map<SceneEntity, std::size_t>::const_iterator it = fileIndices.find(parent);
                if (it == fileIndices.end()) { return Log::Error("Unknown entity parent in " + path.u8string(), error); }
                record["parent"] = it->second;
            }
            if (world.TryGet<FolderComponent>(entity)) { record["folder"] = true; }
            if (entity == world.GetActiveCamera()) { settings["activeCamera"] = actors.size(); }
            actors.push_back(std::move(record));
        }
        // nlohmann reports invalid UTF-8 in user-edited strings during encoding.
        try { return WriteTextFileAtomically(path, document.dump(2) + "\n", error); }
        catch (const Json::exception& ex) { return Log::Error("Cannot encode " + path.u8string() + ": " + ex.what(), error); }
    }

    bool LoadMap(const fs::path& path, EntityRegistry& world, std::string* error)
    {
        if (error) { error->clear(); }
        if (!AssetFileExtensions::IsMap(path.extension().u8string()))
        { return Log::Error("Expected a .map file: " + path.u8string(), error); }
        std::ifstream input(path, std::ios::binary);
        if (!input) { return Log::Error("Cannot open scene " + path.u8string(), error); }
        const Json document = Json::parse(input, nullptr, false);
        if (document.is_discarded()) { return Log::Error("Malformed map JSON in " + path.u8string(), error); }
        const Json* level = FindPersistentLevel(document);
        if (!level) { return Log::Error("Invalid persistent level or unsupported map version in " + path.u8string(), error); }
        const Json& actors = level->at("actors");
        const Json& settings = level->at("worldSettings");
        if (actors.size() > entt::entt_traits<SceneEntity>::entity_mask)
        { return Log::Error("Too many actors in " + path.u8string(), error); }
        EntityRegistry pending;
        for (std::size_t index = 0; index < actors.size(); ++index)
        {
            if (const char* issue = ReadActor(actors[index], pending))
            { return Log::Error(path.u8string() + ", actor " + std::to_string(index) + ": " + issue, error); }
        }
        // Resolve links in a second pass, since a parent can appear later in file order.
        for (std::size_t index = 0; index < actors.size(); ++index)
        {
            const Json& record = actors[index];
            const SceneEntity entity = pending.GetEntities()[index];
            if (record.contains("folder"))
            {
                if (!record["folder"].is_boolean()) { return Log::Error("Invalid folder flag in " + path.u8string(), error); }
                if (record["folder"].get<bool>()) { pending.Add<FolderComponent>(entity); }
            }
            if (record.contains("parent"))
            {
                const Json& parent = record["parent"];
                if (!parent.is_number_unsigned() || parent.get<std::uint64_t>() >= actors.size() ||
                    !pending.SetParent(entity, pending.GetEntities()[parent.get<std::size_t>()]))
                { return Log::Error("Invalid or cyclic parent in " + path.u8string(), error); }
            }
        }
        if (!settings.contains("activeCamera")) { return Log::Error("Missing activeCamera in " + path.u8string(), error); }
        const Json& active = settings["activeCamera"];
        if (!active.is_null() && (!active.is_number_unsigned() || active.get<std::uint64_t>() >= actors.size() ||
                                  !pending.SetActiveCamera(pending.GetEntities()[active.get<std::size_t>()])))
        { return Log::Error("Invalid active camera in " + path.u8string(), error); }
        world = std::move(pending);
        return true;
    }
}
