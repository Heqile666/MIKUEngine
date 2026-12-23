#include "mikupch.h"
#include "MapFile.h"
#include "Engine/Animation/ClothProperties.h"
#include "MapJson.h"
#include "Engine/AssetManagement/AssetFileExtensions.h"
#include "SceneSettingsJson.h"
#include "LightComponentJson.h"
#include "Engine/AssetManagement/ShaderParameterJson.h"
#include "Foundation/Log/Log.h"
#include "Foundation/Mathematics/MathUtility.h"
#include <nlohmann/json.hpp>
#include "Foundation/IO/TextFile.h"
#include "Foundation/Hash/Sha256.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <set>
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

        bool ReadSectionIndex(const Json& entry, std::uint32_t& index, const char* key = "section")
        {
            const auto& id = Field(entry, key);
            if (!id.is_number_unsigned() || id.get<std::uint64_t>() >= MeshComponent::AllSections) { return false; }
            index = id.get<std::uint32_t>();
            return true;
        }

        // An outline belongs to exactly one surface and cannot itself own settings.
        bool ClaimPhysicsSections(std::set<std::uint32_t>& used, std::uint32_t section, std::uint32_t outline)
        {
            return section != MeshComponent::AllSections && used.insert(section).second &&
                   (outline == MeshComponent::AllSections || used.insert(outline).second);
        }

        // A tiny sparse run can imply a large dense channel. Bound expansion
        // across the persistent level, loaded sublevels and recovery snapshots.
        struct PaintBudget
        {
            std::size_t remaining = 32u * 1024u * 1024u; // 128 MiB of floats
            bool Take(std::size_t count)
            {
                if (count > remaining) { return false; }
                remaining -= count;
                return true;
            }
        };

        // Each contiguous run is [first corner, value, ...]. Gaps inherit.
        template<class Channel>
        bool ValidPaintRuns(const Json& runs, const Channel& channel, std::size_t count)
        {
            if (!runs.is_array() || runs.empty()) { return false; }
            std::size_t next = 0;
            for (const auto& run : runs)
            {
                if (!run.is_array() || run.size() < 2 || !run[0].is_number_unsigned()) { return false; }
                const auto first = run[0].get<std::uint64_t>();
                if (first < next || first >= count || run.size() - 1 > count - first) { return false; }
                next = static_cast<std::size_t>(first) + run.size() - 1;
                for (std::size_t i = 1; i < run.size(); ++i)
                {
                    float v;
                    if (!ReadFloat(run[i], v) || run[i].get<double>() < 0 || !channel.Accepts(v)) { return false; }
                }
            }
            return true;
        }

        template<class Paint, class Specs>
        bool ReadPaint(const Json& entries, std::map<std::uint32_t, Paint>& paints, PaintBudget& budget, const Specs& specs)
        {
            // Check every run and the combined cost before expanding the first channel.
            if (!entries.is_array()) { return false; }
            for (const auto& entry : entries)
            {
                std::uint32_t section, count;
                const auto* id = Field(entry, "topology").get_ptr<const std::string*>();
                if (!entry.is_object() || !ReadSectionIndex(entry, section) || !id || id->size() != 16 ||
                    !ReadSectionIndex(entry, count, "vertexCount") || !count || count % 3 != 0 ||
                    count > MaxClothPaintVertices) { return false; }
                std::uint64_t topology = 0;
                const auto end = id->data() + id->size();
                const auto parsed = std::from_chars(id->data(), end, topology, 16);
                if (parsed.ec != std::errc{} || parsed.ptr != end || !topology) { return false; }
                auto [it, inserted] = paints.try_emplace(section);
                if (!inserted) { return false; }
                it->second.topology = topology;
                std::size_t metadata = 3;
                if constexpr (std::is_same_v<Paint, PhysicsPaint>)
                {
                    const auto& name = Field(entry, "kind");
                    const auto kind = std::find(std::begin(PhysicsKindNames), std::end(PhysicsKindNames), name);
                    if (kind == std::end(PhysicsKindNames)) { return false; }
                    it->second.kind = static_cast<PhysicsKind>(kind - std::begin(PhysicsKindNames));
                    ++metadata;
                }
                std::size_t channels = 0;
                for (const auto& channel : specs)
                {
                    if (!entry.contains(channel.name)) { continue; }
                    if constexpr (std::is_same_v<Paint, PhysicsPaint>)
                    { if (!channel.Applies(it->second.kind)) { return false; } }
                    if (!budget.Take(count) || !ValidPaintRuns(entry[channel.name], channel, count)) { return false; }
                    ++channels;
                }
                if (!channels || entry.size() != metadata + channels) { return false; }
            }
            for (const auto& entry : entries)
            {
                auto& paint = paints.at(entry["section"].get<std::uint32_t>());
                for (const auto& channel : specs)
                {
                    if (!entry.contains(channel.name)) { continue; }
                    auto& data = paint.*channel.values;
                    data.assign(entry["vertexCount"].get<std::size_t>(), ClothPaint::Unpainted);
                    for (const auto& run : entry[channel.name])
                    {
                        auto index = run[0].get<std::size_t>();
                        for (std::size_t i = 1; i < run.size(); ++i) { data[index++] = run[i].get<float>(); }
                    }
                }
            }
            return true;
        }

        template<class Paint, class Specs>
        Json WritePaint(std::uint32_t section, const Paint& paint, const Specs& specs)
        {
            // Quoted hex survives tools that use doubles for all JSON numbers.
            std::string id(16, '0');
            for (std::size_t i = 0; i < id.size(); ++i)
            { id[15 - i] = "0123456789abcdef"[(paint.topology >> (4 * i)) & 15]; }
            Json entry{{"section", section}, {"topology", id}, {"vertexCount", paint.VertexCount()}};
            if constexpr (std::is_same_v<Paint, PhysicsPaint>)
            { entry["kind"] = PhysicsKindNames[static_cast<unsigned>(paint.kind)]; }
            for (const auto& channel : specs)
            {
                const auto& data = paint.*channel.values;
                std::size_t i = 0;
                while (i < data.size())
                {
                    if (data[i] == ClothPaint::Unpainted) { ++i; continue; }
                    Json run = Json::array({i});
                    do { run.push_back(data[i++]); } while (i < data.size() && data[i] != ClothPaint::Unpainted);
                    entry[channel.name].push_back(std::move(run));
                }
            }
            return entry;
        }

        bool ValidSecondaryMotion(const SecondaryMotionSettings& value, PaintBudget* budget = nullptr)
        {
            if (value.enabled && value.asset.empty() && !value.chainDynamics && !value.HasSoftPaint()) { return false; }
            if (!value.asset.empty() && (!IsValidAssetKey(value.asset) ||
                AssetFileExtensions::Extension(fs::u8path(value.asset)) != AssetFileExtensions::SecondaryMotion))
            { return false; }
            ClothProperties material;
            if (!value.collision.Valid() || !ApplyClothOverrides(value.clothOverrides, material)) { return false; }
            for (const auto& [section, tuning] : value.clothSections)
            {
                if (section == MeshComponent::AllSections || !ValidClothSectionTuning(tuning)) { return false; }
            }
            for (const auto& [section, paint] : value.clothPaint)
            {
                if (section == MeshComponent::AllSections || !ValidClothPaint(paint)) { return false; }
                for (const auto& channel : ClothPaintChannels)
                {
                    if (budget && !budget->Take((paint.*channel.values).size())) { return false; }
                }
            }
            for (const auto& [section, paint] : value.physicsPaint)
            {
                if (section == MeshComponent::AllSections || !ValidPhysicsPaint(paint)) { return false; }
                for (const auto& channel : PhysicsPaintChannels)
                { if (budget && !budget->Take((paint.*channel.values).size())) { return false; } }
            }
            return value.quality >= MotionQuality::Auto && value.quality <= MotionQuality::Far &&
                   value.solver >= MotionSolver::Legacy && value.solver <= MotionSolver::VBD &&
                   value.garment >= GarmentMode::Proxy && value.garment <= GarmentMode::Baked &&
                   value.garmentDrive >= GarmentDrive::Groups && value.garmentDrive <= GarmentDrive::Replace &&
                   value.fabric >= GarmentFabric::Satin && value.fabric <= GarmentFabric::Denim &&
                   ValidHairSettings(value.hairPhysics) && ValidMotionTuning(value.hair) &&
                   ValidMotionTuning(value.chest) && ValidMotionTuning(value.thigh) &&
                   ValidMotionTuning(value.skirt) && ValidMotionTuning(value.train) && value.train.mode != MotionMode::Replace;
        }

        bool ReadMotionTuning(const Json& data, MotionTuning& value)
        {
            if (!data.is_object()) { return false; }
            for (auto it = data.begin(); it != data.end(); ++it)
            {
                if (it.key() == "enabled" && it->is_boolean()) { value.enabled = it->get<bool>(); }
                else if (it.key() == "mode" && it->is_string())
                {
                    if (!ParseMotionMode(it->get_ref<const std::string&>(), value.mode)) { return false; }
                }
                else if (it.key() == "weight") { if (!ReadFloat(*it, value.weight)) { return false; } }
                else if (it.key() == "frequency") { if (!ReadFloat(*it, value.frequency)) { return false; } }
                else if (it.key() == "damping") { if (!ReadFloat(*it, value.damping)) { return false; } }
                else if (it.key() == "gain") { if (!ReadFloat(*it, value.gain)) { return false; } }
                else if (it.key() == "limits") { if (!ReadVector(*it, value.limits)) { return false; } }
                else { return false; }
            }
            return true;
        }

        template<class T, size_t N>
        bool ReadMotionChoice(const Json& data, const char* const (&names)[N], T& value)
        {
            if (!data.is_string()) { return false; }
            const auto choice = std::find(std::begin(names), std::end(names), data.get_ref<const std::string&>());
            if (choice == std::end(names)) { return false; }
            value = static_cast<T>(choice - std::begin(names));
            return true;
        }

        bool ReadHairSettings(const Json& data, HairSettings& h)
        {
            if (!data.is_object()) { return false; }
            for (auto it = data.begin(); it != data.end(); ++it)
            {
                if (it.key() == "solver") { if (!ReadMotionChoice(*it, HairSolverNames, h.solver)) { return false; } }
                else if (it.key() == "gravityScale") { if (!ReadFloat(*it, h.gravityScale)) { return false; } }
                else if (it.key() == "motionAir") { if (!ReadFloat(*it, h.motionAir)) { return false; } }
                else if (it.key() == "drag") { if (!ReadFloat(*it, h.drag)) { return false; } }
                else if (it.key() == "twist") { if (!ReadFloat(*it, h.twist)) { return false; } }
                else if (it.key() == "selfCollision" && it->is_boolean()) { h.selfCollision = it->get<bool>(); }
                else if (it.key() == "surfaceCollision" && it->is_boolean()) { h.surfaceCollision = it->get<bool>(); }
                else if (it.key() == "surfaceGap") { if (!ReadFloat(*it,h.surfaceGap)) { return false; } }
                else if (it.key() == "cohesion") { if (!ReadFloat(*it, h.cohesion)) { return false; } }
                else if (it.key() == "shapeMemory") { if (!ReadFloat(*it, h.shapeMemory)) { return false; } }
                else if (it.key() == "friction") { if (!ReadFloat(*it, h.friction)) { return false; } }
                else if (it.key() == "responseTime") { if (!ReadFloat(*it, h.responseTime)) { return false; } }
                else if (it.key() == "constraintScale") { if (!ReadFloat(*it, h.constraintScale)) { return false; } }
                else if (it.key() == "sheetStrength") { if (!ReadFloat(*it, h.sheetStrength)) { return false; } }
                else if (it.key() == "shearDamping") { if (!ReadFloat(*it, h.shearDamping)) { return false; } }
                else if (it.key() == "flowShelter") { if (!ReadFloat(*it, h.flowShelter)) { return false; } }
                else if (it.key() == "flowLift") { if (!ReadFloat(*it, h.flowLift)) { return false; } }
                else { return false; }
            }
            return ValidHairSettings(h);
        }

        bool ReadClothCollision(const Json& data, ClothCollisionSettings& c)
        {
            if (!data.is_object()) { return false; }
            for (auto it = data.begin(); it != data.end(); ++it)
            {
                if (it.key() == "target") { if (!ReadSectionIndex(data, c.target, "target")) { return false; } }
                else if (it.key() == "iterations") { if (!ReadSectionIndex(data, c.iterations, "iterations")) { return false; } }
                else if (it.key() == "continuous" && it->is_boolean()) { c.continuous = it->get<bool>(); }
                else if (it.key() == "selfCollision" && it->is_boolean()) { c.selfCollision = it->get<bool>(); }
                else if (it.key() == "recovery") { if (!ReadFloat(*it, c.recovery)) { return false; } }
                else if (it.key() == "distance") { if (!ReadFloat(*it, c.distance)) { return false; } }
                else { return false; }
            }
            return c.Valid();
        }

        const char* ReadSecondaryMotion(const Json& data, SecondaryMotionSettings& value, PaintBudget& budget)
        {
            constexpr auto invalid = "Invalid secondaryMotion configuration on skeletal mesh";
            if (!data.is_object()) { return invalid; }
            for (auto it = data.begin(); it != data.end(); ++it)
            {
                if (it.key() == "asset" && it->is_string()) { value.asset = it->get<std::string>(); }
                else if (it.key() == "enabled" && it->is_boolean()) { value.enabled = it->get<bool>(); }
                else if (it.key() == "debug" && it->is_boolean()) { value.debug = it->get<bool>(); }
                else if (it.key() == "collisionDebug" && it->is_boolean()) { value.collisionDebug = it->get<bool>(); }
                else if (it.key() == "collision")
                {
                    if (!ReadClothCollision(*it, value.collision)) { return "Invalid secondaryMotion.collision settings"; }
                }
                else if (it.key() == "quality")
                {
                    if (!ReadMotionChoice(*it, MotionQualityNames, value.quality))
                    { return "Expected secondaryMotion.quality to be Auto, Near, Medium or Far"; }
                }
                else if (it.key() == "solver")
                {
                    if (!ReadMotionChoice(*it, MotionSolverNames, value.solver))
                    { return "Expected secondaryMotion.solver to be Legacy, XPBD or VBD"; }
                }
                else if (it.key() == "garment")
                {
                    if (!ReadMotionChoice(*it, GarmentModeNames, value.garment))
                    { return "Expected secondaryMotion.garment to be Proxy, Realtime or Baked"; }
                }
                else if (it.key() == "garmentDrive")
                {
                    if (!ReadMotionChoice(*it, GarmentDriveNames, value.garmentDrive))
                    { return "Expected secondaryMotion.garmentDrive to be Groups or Replace"; }
                }
                else if (it.key() == "fabric")
                {
                    if (!ReadMotionChoice(*it, GarmentFabricNames, value.fabric))
                    { return "Expected secondaryMotion.fabric to be Satin, Chiffon or Denim"; }
                }
                else if (it.key() == "clothOverrides" && it->is_object())
                {
                    for (auto field = it->begin(); field != it->end(); ++field)
                    {
                        if (!ReadFloat(*field, value.clothOverrides[field.key()])) { return invalid; }
                    }
                }
                else if (it.key() == "clothSections" && it->is_array())
                {
                    for (const auto& entry : *it)
                    {
                        std::uint32_t index;
                        ClothSectionTuning tuning;
                        if (!entry.is_object() || entry.size() != 5 || !ReadSectionIndex(entry, index) ||
                            !ReadFloat(Field(entry, "pin"), tuning.pin) || !ReadFloat(Field(entry, "free"), tuning.free) ||
                            !ReadFloat(Field(entry, "follow"), tuning.follow) || !ReadFloat(Field(entry, "mobility"), tuning.mobility) ||
                            !value.clothSections.emplace(index, tuning).second)
                        { return "Invalid or duplicate secondaryMotion.clothSections entry"; }
                    }
                }
                else if (it.key() == "clothPaint")
                {
                    if (!ReadPaint(*it, value.clothPaint, budget, ClothPaintChannels)) { return "Invalid or oversized secondaryMotion.clothPaint"; }
                }
                else if (it.key() == "physicsPaint")
                {
                    if (!ReadPaint(*it, value.physicsPaint, budget, PhysicsPaintChannels)) { return "Invalid secondaryMotion.physicsPaint"; }
                }
                else if (it.key() == "chainDynamics" && it->is_boolean()) { value.chainDynamics = it->get<bool>(); }
                else if (it.key() == "fittedTissue" && it->is_boolean()) { value.fittedTissue = it->get<bool>(); }
                else if (it.key() == "hair") { if (!ReadMotionTuning(*it, value.hair)) { return invalid; } }
                else if (it.key() == "hairPhysics")
                {
                    if (!ReadHairSettings(*it, value.hairPhysics)) { return "Invalid secondaryMotion.hairPhysics settings"; }
                }
                else if (it.key() == "chest") { if (!ReadMotionTuning(*it, value.chest)) { return invalid; } }
                else if (it.key() == "thigh") { if (!ReadMotionTuning(*it, value.thigh)) { return invalid; } }
                else if (it.key() == "skirt") { if (!ReadMotionTuning(*it, value.skirt)) { return invalid; } }
                else if (it.key() == "train") { if (!ReadMotionTuning(*it, value.train)) { return invalid; } }
                else { return invalid; }
            }
            return ValidSecondaryMotion(value) ? nullptr : invalid;
        }

        Json WriteMotionTuning(const MotionTuning& value)
        {
            return {{"enabled", value.enabled}, {"mode", MotionModeNames[static_cast<unsigned>(value.mode)]},
                    {"weight", value.weight}, {"frequency", value.frequency}, {"damping", value.damping},
                    {"gain", value.gain}, {"limits", WriteVector(value.limits)}};
        }

        Json WriteSecondaryMotion(const SecondaryMotionSettings& value)
        {
            Json data{{"asset", value.asset}, {"enabled", value.enabled}, {"debug", value.debug}};
            const SecondaryMotionSettings defaults;
            if (value.quality != defaults.quality) { data["quality"] = MotionQualityNames[static_cast<unsigned>(value.quality)]; }
            if (value.solver != defaults.solver) { data["solver"] = MotionSolverNames[static_cast<unsigned>(value.solver)]; }
            if (value.garment != defaults.garment) { data["garment"] = GarmentModeNames[static_cast<unsigned>(value.garment)]; }
            if (value.garmentDrive != defaults.garmentDrive)
            { data["garmentDrive"] = GarmentDriveNames[static_cast<unsigned>(value.garmentDrive)]; }
            if (value.fabric != defaults.fabric) { data["fabric"] = GarmentFabricNames[static_cast<unsigned>(value.fabric)]; }
            if (!value.clothOverrides.empty()) { data["clothOverrides"] = value.clothOverrides; }
            if (value.collisionDebug) { data["collisionDebug"] = true; }
            const auto& c = value.collision;
            if (!(c == defaults.collision))
            {
                auto& output = data["collision"];
                if (c.target != defaults.collision.target) { output["target"] = c.target; }
                if (c.continuous != defaults.collision.continuous) { output["continuous"] = c.continuous; }
                if (c.selfCollision != defaults.collision.selfCollision) { output["selfCollision"] = c.selfCollision; }
                if (c.iterations != defaults.collision.iterations) { output["iterations"] = c.iterations; }
                if (c.recovery != defaults.collision.recovery) { output["recovery"] = c.recovery; }
                if (c.distance != defaults.collision.distance) { output["distance"] = c.distance; }
            }
            for (const auto& [section, tuning] : value.clothSections)
            {
                data["clothSections"].push_back({{"section", section}, {"pin", tuning.pin}, {"free", tuning.free},
                                                  {"follow", tuning.follow}, {"mobility", tuning.mobility}});
            }
            for (const auto& [section, paint] : value.clothPaint)
            {
                data["clothPaint"].push_back(WritePaint(section, paint, ClothPaintChannels));
            }
            for (const auto& [section, paint] : value.physicsPaint)
            { data["physicsPaint"].push_back(WritePaint(section, paint, PhysicsPaintChannels)); }
            if (value.chainDynamics) { data["chainDynamics"] = true; }
            if (value.fittedTissue) { data["fittedTissue"] = true; }
            if (!(value.hair == defaults.hair)) { data["hair"] = WriteMotionTuning(value.hair); }
            const auto& h = value.hairPhysics;
            if (!(h == defaults.hairPhysics))
            {
                auto& output = data["hairPhysics"];
                output["solver"] = HairSolverNames[static_cast<unsigned>(h.solver)];
                if (h.gravityScale != defaults.hairPhysics.gravityScale) { output["gravityScale"] = h.gravityScale; }
                if (h.motionAir != defaults.hairPhysics.motionAir) { output["motionAir"] = h.motionAir; }
                if (h.drag != defaults.hairPhysics.drag) { output["drag"] = h.drag; }
                if (h.twist != defaults.hairPhysics.twist) { output["twist"] = h.twist; }
                if (h.selfCollision != defaults.hairPhysics.selfCollision) { output["selfCollision"] = h.selfCollision; }
                if (h.surfaceCollision != defaults.hairPhysics.surfaceCollision) { output["surfaceCollision"] = h.surfaceCollision; }
                if (h.surfaceGap != defaults.hairPhysics.surfaceGap) { output["surfaceGap"] = h.surfaceGap; }
                if (h.cohesion != defaults.hairPhysics.cohesion) { output["cohesion"] = h.cohesion; }
                if (h.shapeMemory != defaults.hairPhysics.shapeMemory) { output["shapeMemory"] = h.shapeMemory; }
                if (h.friction != defaults.hairPhysics.friction) { output["friction"] = h.friction; }
                if (h.responseTime != defaults.hairPhysics.responseTime) { output["responseTime"] = h.responseTime; }
                if (h.constraintScale != defaults.hairPhysics.constraintScale) { output["constraintScale"] = h.constraintScale; }
                if (h.sheetStrength != defaults.hairPhysics.sheetStrength) { output["sheetStrength"] = h.sheetStrength; }
                if (h.shearDamping != defaults.hairPhysics.shearDamping) { output["shearDamping"] = h.shearDamping; }
                if (h.flowShelter != defaults.hairPhysics.flowShelter) { output["flowShelter"] = h.flowShelter; }
                if (h.flowLift != defaults.hairPhysics.flowLift) { output["flowLift"] = h.flowLift; }
            }
            if (!(value.chest == defaults.chest)) { data["chest"] = WriteMotionTuning(value.chest); }
            if (!(value.thigh == defaults.thigh)) { data["thigh"] = WriteMotionTuning(value.thigh); }
            if (!(value.skirt == defaults.skirt)) { data["skirt"] = WriteMotionTuning(value.skirt); }
            if (!(value.train == defaults.train)) { data["train"] = WriteMotionTuning(value.train); }
            return data;
        }

        bool ReadEmitter(const Json& data, ParticleEmitterComponent& value)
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

        Json WriteEmitter(const ParticleEmitterComponent& value)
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

        struct BoneInputField
        {
            const char* name;
            std::map<std::string, std::string> SkeletalMeshComponent::*bindings;
        };
        constexpr BoneInputField BoneInputFields[] = {
            {"boneRotationInputs", &SkeletalMeshComponent::boneRotationInputs},
            {"bonePositionInputs", &SkeletalMeshComponent::bonePositionInputs}
        };

        const char* ReadSlotOverrides(const Json& slots, MeshComponent& mesh)
        {
            if (!slots.is_object()) { return "Expected slotOverrides to be an object keyed by mesh slot"; }
            for (Json::const_iterator entry = slots.begin(); entry != slots.end(); ++entry)
            {
                if (!ValidSlotName(entry.key()) || !entry->is_object()) { return "Invalid mesh slot name or override"; }
                MeshSlotOverrides overrides;
                for (Json::const_iterator field = entry->begin(); field != entry->end(); ++field)
                {
                    if (field.key() == "materialAsset")
                    {
                        const auto* key = field->get_ptr<const std::string*>();
                        if (!key || !IsValidMaterialAssetKey(*key)) { return "Invalid mesh slot material asset"; }
                        overrides.materialAsset = *key;
                    }
                    else if (field.key() == "shaderAsset")
                    {
                        const std::string* key = field->get_ptr<const std::string*>();
                        if (!key || !IsValidShaderAssetKey(*key)) { return "Invalid mesh slot shader asset"; }
                        overrides.shaderAsset = *key;
                    }
                    else if (field.key() == "shaderParameters")
                    {
                        if (!ReadShaderParameters(*field, overrides.shaderParameters)) { return "Invalid slot shader parameters"; }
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
                if (!IsValidMaterialAssetKey(overrides.materialAsset)) { return "Invalid mesh slot material asset"; }
                if (!IsValidShaderAssetKey(overrides.shaderAsset)) { return "Invalid mesh slot shader asset"; }
                if (!ValidTint(overrides.tint)) { return "Invalid mesh slot tint"; }
                Json slot = Json::object();
                if (!WriteShaderParameters(overrides.shaderParameters, slot)) { return "Invalid slot shader parameters"; }
                if (!overrides.materialAsset.empty()) { slot["materialAsset"] = overrides.materialAsset; }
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

        bool CheckFields(const Json& object, std::initializer_list<std::string_view> known, const char* scope, std::string* error)
        {
            if (!object.is_object()) { return Log::Error(std::string("Expected object for ") + scope, error); }
            for (auto it = object.begin(); it != object.end(); ++it)
            {
                if (std::find(known.begin(), known.end(), it.key()) == known.end())
                { return Log::Error(std::string("Unsupported field in ") + scope + ": " + it.key(), error); }
            }
            return true;
        }

        // Validation errors are annotated with the entity index and scene path by the caller.
        const char* ReadEntity(const Json& record, EntityRegistry& world, PaintBudget& budget)
        {
            const Json& data = record.at("components");
            const std::string* name = Field(record, "name").get_ptr<const std::string*>();
            if (!name || name->empty()) { return "Missing or empty entity name"; }
            const Json& visibility = Field(record, "visible");
            if (!visibility.is_boolean()) { return "Invalid visibility"; }
            const Json& transformData = Field(data, "transform");
            TransformComponent transform;
            if (!ReadTransform(transformData, transform)) { return "Invalid transform"; }

            const SceneEntity entity = world.CreateEntity(*name);
            if (entity == NullSceneEntity) { return "Cannot create entity"; }
            *world.TryGet<TransformComponent>(entity) = transform;
            world.TryGet<VisibilityComponent>(entity)->visible = visibility.get<bool>();
            if (data.contains("audioSource"))
            {
                const auto& audio = data["audioSource"];
                if (!audio.is_object()) { return "Expected an audio source"; }
                auto& source = world.Add<AudioSourceComponent>(entity);
                for (const auto& [key, value] : audio.items())
                {
                    if (key == "library" && value.is_string()) { source.library = value.get<std::string>(); }
                    else if (key == "clip" && value.is_string()) { source.clip = value.get<std::string>(); }
                    else if (key == "volume" && value.is_number()) { source.volume = value.get<float>(); }
                    else if (key == "loop" && value.is_boolean()) { source.loop = value.get<bool>(); }
                    else if (key == "autoplay" && value.is_boolean()) { source.autoplay = value.get<bool>(); }
                    else { return "Invalid audio source field"; }
                }
                if (!source.IsValid()) { return "Invalid audio source"; }
            }
            if (data.contains("worldEnvironment") &&
                !ReadWorldEnvironmentSettings(data["worldEnvironment"], world.Add<WorldEnvironmentComponent>(entity).settings))
            { return "Invalid world environment"; }
            if (data.contains("postProcessVolume") &&
                !ReadVolume(data["postProcessVolume"], world.Add<PostProcessVolumeComponent>(entity)))
            { return "Invalid post-process volume"; }
            const bool skeletal = data.contains("skeletalMesh");
            if (data.contains("staticMesh") && skeletal) { return "An entity cannot have both static and skeletal meshes"; }
            if (data.contains("staticMesh") || skeletal)
            {
                const Json& component = data[skeletal ? "skeletalMesh" : "staticMesh"];
                if (!component.is_object()) { return "Expected a mesh component"; }
                if (component.contains("materialOverrides") || component.contains("materialTint") ||
                    component.contains("shaderAsset") || component.contains("shaderParameters"))
                { return "Obsolete mesh settings. Use slotOverrides and meshTint with material references"; }
                MeshComponent& mesh = skeletal ? static_cast<MeshComponent&>(world.Add<SkeletalMeshComponent>(entity))
                                               : static_cast<MeshComponent&>(world.Add<StaticMeshComponent>(entity));
                const auto* key = Field(component, "asset").get_ptr<const std::string*>();
                if (!key || key->empty() || !IsValidAssetKey(*key)) { return "Expected a Content-relative mesh asset"; }
                mesh.asset = *key;
                if (!ReadMeshData(component, mesh)) { return "Invalid mesh inputs, occlusion capsules or instances"; }
                if (component.contains("particleEmitter")) { return "particleEmitter must be a separate component"; }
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
                if (component.contains("secondaryMotion"))
                {
                    if (!skeletal) { return "secondaryMotion requires a skeletal mesh"; }
                    auto& settings = world.TryGet<SkeletalMeshComponent>(entity)->secondaryMotion;
                    if (const char* issue = ReadSecondaryMotion(component["secondaryMotion"], settings, budget)) { return issue; }
                }
                if (component.contains("sectionPhysics"))
                {
                    const auto& entries = component["sectionPhysics"];
                    if (!skeletal || !entries.is_array()) { return "Expected sectionPhysics array on a skeletal mesh"; }
                    auto& overrides = world.TryGet<SkeletalMeshComponent>(entity)->sectionPhysics;
                    std::set<std::uint32_t> used;
                    for (const auto& entry : entries)
                    {
                        std::uint32_t index;
                        SectionPhysicsSettings physics;
                        const bool linked = entry.contains("outline");
                        if (!entry.is_object() || entry.size() != (linked ? 3u : 2u) || !entry.contains("settings") ||
                            !ReadSectionIndex(entry, index) || (linked && !ReadSectionIndex(entry, physics.outline, "outline")) ||
                            !ClaimPhysicsSections(used, index, physics.outline))
                        { return "Invalid or overlapping sectionPhysics entry"; }
                        if (const char* issue = ReadSecondaryMotion(entry["settings"], physics.settings, budget)) { return issue; }
                        overrides.emplace(index, std::move(physics));
                    }
                }
                if (component.contains("animationOnlySections"))
                {
                    const auto& sections = component["animationOnlySections"];
                    if (!skeletal || !sections.is_array()) { return "Expected animationOnlySections array on a skeletal mesh"; }
                    auto& indices = world.TryGet<SkeletalMeshComponent>(entity)->animationOnlySections;
                    for (const auto& index : sections)
                    {
                        if (!index.is_number_unsigned() || index.get<std::uint64_t>() >= MeshComponent::AllSections)
                        { return "Invalid animationOnlySections index"; }
                        indices.insert(index.get<std::uint32_t>());
                    }
                }
                if (component.contains("sectionMotionWeights"))
                {
                    const auto& entries = component["sectionMotionWeights"];
                    if (!skeletal || !entries.is_array()) { return "Expected sectionMotionWeights array on a skeletal mesh"; }
                    auto& weights = world.TryGet<SkeletalMeshComponent>(entity)->sectionMotionWeights;
                    for (const auto& entry : entries)
                    {
                        std::uint32_t index;
                        float weight;
                        if (!entry.is_object() || entry.size() != 2 || !ReadSectionIndex(entry, index) ||
                            !ReadFloat(Field(entry, "weight"), weight) || weight < 0.f || weight > 1.f ||
                            !weights.emplace(index, weight).second)
                        { return "Invalid or duplicate sectionMotionWeights entry"; }
                    }
                }
                if (component.contains("followParentPose"))
                {
                    if (!skeletal || !component["followParentPose"].is_boolean())
                    { return "Expected boolean followParentPose on a skeletal mesh"; }
                    world.TryGet<SkeletalMeshComponent>(entity)->followParentPose = component["followParentPose"].get<bool>();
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
                for (const auto& [field, bindings] : BoneInputFields)
                {
                    if (!component.contains(field)) { continue; }
                    const auto& inputs = component[field];
                    if (!skeletal || !inputs.is_object()) { return "Expected bone inputs on a skeletal mesh"; }
                    auto& rig = *world.TryGet<SkeletalMeshComponent>(entity);
                    for (auto entry = inputs.begin(); entry != inputs.end(); ++entry)
                    {
                        const auto* bone = entry->get_ptr<const std::string*>();
                        if (!IsShaderParameterName(entry.key()) || !bone || !ValidSlotName(*bone))
                        { return "Invalid bone input or bone name"; }
                        if (rig.boneRotationInputs.count(entry.key()) || rig.bonePositionInputs.count(entry.key()))
                        { return "Duplicate bone input name"; }
                        (rig.*bindings).emplace(entry.key(), *bone);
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
            if (data.contains("particleEmitter"))
            {
                const MeshComponent* mesh = world.GetMesh(entity);
                if (!mesh) { return "A particle emitter requires a mesh"; }
                auto& emitter = world.Add<ParticleEmitterComponent>(entity);
                if (!ReadEmitter(data["particleEmitter"], emitter) || !emitter.IsValid(mesh->InstanceCount()))
                { return "Invalid particle emitter"; }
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

        const char* WriteEntity(const EntityRegistry& world, SceneEntity entity, Json& record, PaintBudget& budget)
        {
            const std::string& name = world.TryGet<NameComponent>(entity)->name;
            if (name.empty()) { return "Entity name is empty"; }
            const TransformComponent& transform = *world.TryGet<TransformComponent>(entity);
            record = {{"name", name}, {"visible", world.TryGet<VisibilityComponent>(entity)->visible}};
            Json& data = record["components"];
            if (!WriteTransform(transform, data["transform"])) { return "Invalid transform"; }
            if (const auto* audio = world.TryGet<AudioSourceComponent>(entity))
            {
                if (!audio->IsValid()) { return "Invalid audio source"; }
                data["audioSource"] = {{"library", audio->library}, {"clip", audio->clip}, {"volume", audio->volume},
                                       {"loop", audio->loop}, {"autoplay", audio->autoplay}};
            }
            const MeshComponent* mesh = world.GetMesh(entity);
            if (const auto* emitter = world.TryGet<ParticleEmitterComponent>(entity))
            {
                if (!mesh || !emitter->IsValid(mesh->InstanceCount())) { return "Invalid particle emitter or missing mesh"; }
                data["particleEmitter"] = WriteEmitter(*emitter);
            }
            if (mesh)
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
                const glm::vec4& tint = mesh->meshTint;
                if (!ValidTint(tint)) { return "Invalid mesh tint"; }
                if (tint != glm::vec4(1)) { component["meshTint"] = {tint.r, tint.g, tint.b, tint.a}; }
                if (const char* issue = WriteSlotOverrides(*mesh, component)) { return issue; }
                if (rig)
                {
                    if (rig->followParentPose) { component["followParentPose"] = true; }
                    if (!(rig->secondaryMotion == SecondaryMotionSettings{}))
                    {
                        if (!ValidSecondaryMotion(rig->secondaryMotion, &budget)) { return "Invalid secondaryMotion configuration"; }
                        component["secondaryMotion"] = WriteSecondaryMotion(rig->secondaryMotion);
                    }
                    std::set<std::uint32_t> used;
                    for (const auto& [section, physics] : rig->sectionPhysics)
                    {
                        if (!ClaimPhysicsSections(used, section, physics.outline) || !ValidSecondaryMotion(physics.settings, &budget))
                        { return "Invalid or overlapping sectionPhysics entry"; }
                        Json entry{{"section", section}, {"settings", WriteSecondaryMotion(physics.settings)}};
                        if (physics.outline != MeshComponent::AllSections) { entry["outline"] = physics.outline; }
                        component["sectionPhysics"].push_back(std::move(entry));
                    }
                    if (!rig->animationOnlySections.empty())
                    {
                        if (rig->animationOnlySections.count(MeshComponent::AllSections))
                        { return "Invalid animationOnlySections index"; }
                        component["animationOnlySections"] = rig->animationOnlySections;
                    }
                    for (const auto& [section, weight] : rig->sectionMotionWeights)
                    {
                        if (section == MeshComponent::AllSections || !(weight >= 0.f && weight <= 1.f))
                        { return "Invalid sectionMotionWeights entry"; }
                        component["sectionMotionWeights"].push_back({{"section", section}, {"weight", weight}});
                    }
                    if (!rig->animationClip.empty() || rig->animationAutoPlay || !rig->animationLoop)
                    {
                        if (!rig->animationClip.empty() && !IsValidAnimationAssetKey(rig->animationClip))
                        { return "Invalid animation clip path"; }
                        component["animation"] = {{"clip", rig->animationClip}, {"loop", rig->animationLoop},
                                                  {"autoPlay", rig->animationAutoPlay}};
                    }
                    for (const auto& [field, bindings] : BoneInputFields)
                    {
                        for (const auto& [input, bone] : rig->*bindings)
                        {
                            if (!IsShaderParameterName(input) || !ValidSlotName(bone)) { return "Invalid bone input or bone name"; }
                            if (rig->boneRotationInputs.count(input) && rig->bonePositionInputs.count(input))
                            { return "Duplicate bone input name"; }
                            component[field][input] = bone;
                        }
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
                Json& volumeData = data["postProcessVolume"];
                volumeData = {{"enabled", volume->enabled}, {"unbound", volume->unbound}, {"halfExtent", WriteVector(volume->halfExtent)},
                          {"priority", volume->priority}, {"blendWeight", volume->blendWeight}, {"blendRadius", volume->blendRadius},
                          {"settings", WritePostProcessSettings(volume->settings)}};
                PostProcessVolumeComponent checked;
                if (!ReadVolume(volumeData, checked) || !(checked.settings == volume->settings)) { return "Invalid post-process volume"; }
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

    static bool EncodeLevel(const EntityRegistry& world, const Level& source, Json& document, std::string* error, PaintBudget& budget)
    {
        document = {{"version", MapFileVersion}};
        if (!source.GetUserData().empty()) { document["userData"] = Json::parse(source.GetUserData()); }
        Json& level = document["persistentLevel"];
        Json& settings = level["worldSettings"];
        settings["activeCamera"] = nullptr;
        Json& entities = level["entities"] = Json::array();
        std::unordered_map<SceneEntity, std::size_t> fileIndices;
        const std::vector<SceneEntity>& ordered = source.GetEntities();
        for (std::size_t index = 0; index < ordered.size(); ++index) { fileIndices.emplace(ordered[index], index); }
        for (SceneEntity entity : ordered)
        {
            Json record;
            if (const char* issue = WriteEntity(world, entity, record, budget))
            {
                return Log::Error("Level " + std::to_string(source.GetId()) + ", entity " + std::to_string(entities.size()) + ": " + issue, error);
            }
            const SceneEntity parent = world.GetParent(entity);
            if (parent != NullSceneEntity)
            {
                const std::unordered_map<SceneEntity, std::size_t>::const_iterator it = fileIndices.find(parent);
                if (it == fileIndices.end()) { return Log::Error("Entity parent belongs to another level", error); }
                record["parent"] = it->second;
            }
            if (world.TryGet<FolderComponent>(entity)) { record["folder"] = true; }
            if (entity == source.GetWorldSettings().activeCamera) { settings["activeCamera"] = entities.size(); }
            entities.push_back(std::move(record));
        }
        return true;
    }

    static bool DecodeLevel(const fs::path& path, const Json& document, EntityRegistry& pending, std::string* error, PaintBudget& budget)
    {
        if (!CheckFields(document, {"version", "persistentLevel", "streamingLevels", "userData"}, "map", error)) { return false; }
        if (document.contains("userData")) { pending.SetMapMetadata(document["userData"].dump()); }
        const Json* level = FindPersistentLevel(document);
        if (!level) { return Log::Error("Invalid persistent level or unsupported map version in " + path.u8string(), error); }
        if (!CheckFields(*level, {"entities", "worldSettings"}, "level", error)) { return false; }
        const Json& entities = level->at("entities");
        const Json& settings = level->at("worldSettings");
        if (entities.size() > entt::entt_traits<SceneEntity>::entity_mask)
        { return Log::Error("Too many entities in " + path.u8string(), error); }
        for (std::size_t index = 0; index < entities.size(); ++index)
        {
            if (!CheckFields(entities[index], {"name", "visible", "folder", "parent", "components"}, "entity", error) ||
                !CheckFields(entities[index].at("components"), {"transform", "staticMesh", "skeletalMesh", "worldEnvironment",
                    "particleEmitter", "audioSource", "postProcessVolume", "camera", "directionalLight", "pointLight", "spotLight"}, "components", error)) { return false; }
            if (const char* issue = ReadEntity(entities[index], pending, budget))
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
        if (!settings.contains("activeCamera")) { return Log::Error("Missing activeCamera in " + path.u8string(), error); }
        const Json& active = settings["activeCamera"];
        if (!active.is_null() && (!active.is_number_unsigned() || active.get<std::uint64_t>() >= entities.size() ||
                                  !pending.SetActiveCamera(pending.GetEntities()[active.get<std::size_t>()])))
        { return Log::Error("Invalid active camera in " + path.u8string(), error); }
        Json normalized;
        PaintBudget normalizedBudget;
        if (!EncodeLevel(pending, *pending.GetLevel(PersistentLevelId), normalized, error, normalizedBudget)) { return false; }
        pending.GetLevel(PersistentLevelId)->MarkSaved(Sha256({normalized.dump()}));
        return true;
    }

    static bool ReadDocument(const fs::path& path, Json& document, std::string* error)
    {
        std::ifstream input(path, std::ios::binary);
        if (!input) { return Log::Error("Cannot open map " + path.u8string(), error); }
        document = Json::parse(input, nullptr, false);
        if (document.is_discarded()) { return Log::Error("Malformed map JSON in " + path.u8string(), error); }
        return true;
    }

    static bool ReadReference(const Json& data, LevelStreaming& entry, std::string* error)
    {
        if (!CheckFields(data, {"map", "loaded", "visible", "alwaysLoaded", "volumes", "snapshot", "revision"},
                         "streaming level", error)) { return false; }
        if (!Field(data, "map").is_string() || !Field(data, "alwaysLoaded").is_boolean() ||
            !Field(data, "loaded").is_boolean() || !Field(data, "visible").is_boolean())
        { return Log::Error("Invalid streaming level reference", error); }
        entry.map = data["map"].get<std::string>();
        entry.alwaysLoaded = data["alwaysLoaded"].get<bool>();
        entry.loaded = data["loaded"].get<bool>();
        entry.visible = data["visible"].get<bool>();
        if (entry.map.empty() || !IsValidAssetKey(entry.map) || !AssetFileExtensions::IsMap(fs::u8path(entry.map).extension().u8string()) ||
            (!entry.loaded && (entry.visible || entry.alwaysLoaded)))
        { return Log::Error("Invalid streaming level path or state: " + entry.map, error); }
        if (data.contains("volumes"))
        {
            if (!data["volumes"].is_array()) { return Log::Error("Expected an array of streaming volumes", error); }
            for (const auto& item : data["volumes"])
            {
                LevelStreamingVolume volume;
                if (!CheckFields(item, {"center", "halfExtent"}, "streaming volume", error) ||
                    !ReadVector(Field(item, "center"), volume.center) || !ReadVector(Field(item, "halfExtent"), volume.halfExtent) ||
                    !volume.IsValid()) { return Log::Error("Invalid streaming volume for " + entry.map, error); }
                entry.volumes.push_back(volume);
            }
        }
        return true;
    }

    static bool ValidateTarget(const fs::path& path, const fs::path& root, const std::string& key,
                               std::vector<fs::path>& seen, std::string* error)
    {
        const auto target = ResolveAssetFile(root, fs::u8path(key));
        if (target.empty() || !AssetFileExtensions::IsMap(target.extension().u8string()))
        { return Log::Error("Missing or invalid streaming map: " + key, error); }
        std::error_code ec;
        if (fs::equivalent(path, target, ec)) { return Log::Error("A map cannot stream itself: " + key, error); }
        for (const auto& other : seen)
        {
            if (fs::equivalent(other, target, ec)) { return Log::Error("Duplicate streaming map: " + key, error); }
        }
        seen.push_back(target);
        return true;
    }

    bool LoadMap(const fs::path& path, EntityRegistry& candidate, std::string* error, const fs::path& root, bool recovery)
    try
    {
        if (error) { error->clear(); }
        if (candidate.IsWorldRegistry()) { return Log::Error("Use World::OpenMap to replace a live world", error); }
        if (!AssetFileExtensions::IsMap(path.extension().u8string()))
        { return Log::Error("Expected a .map file: " + path.u8string(), error); }
        EntityRegistry pending;
        Json document;
        PaintBudget budget;
        if (!ReadDocument(path, document, error) || !DecodeLevel(path, document, pending, error, budget)) { return false; }
        if (document.contains("streamingLevels"))
        {
            const auto& levels = document["streamingLevels"];
            if (!levels.is_array() || root.empty()) { return Log::Error("Expected a list of sublevels and a project Content root", error); }
            std::vector<fs::path> seen;
            for (const auto& data : levels)
            {
                LevelStreaming entry;
                if (!ReadReference(data, entry, error) || !ValidateTarget(path, root, entry.map, seen, error)) { return false; }
                EntityRegistry child;
                const bool load = entry.loaded;
                if (data.contains("snapshot") || data.contains("revision"))
                {
                    if (!recovery || !load || !data.contains("snapshot") || !Field(data, "revision").is_string())
                    { return Log::Error("Invalid recovery record for " + entry.map, error); }
                }
                if (load)
                {
                    Json package;
                    if (data.contains("snapshot")) { package = data["snapshot"]; }
                    else if (!ReadDocument(seen.back(), package, error)) { return false; }
                    if (package.contains("streamingLevels")) { return Log::Error("Nested streaming maps are not supported: " + entry.map, error); }
                    if (!DecodeLevel(seen.back(), package, child, error, budget)) { return false; }
                    if (data.contains("revision")) { child.GetLevel(PersistentLevelId)->MarkSaved(data["revision"].get<std::string>()); }
                }
                if (!pending.AddLevelReference(std::move(entry), load ? &child : nullptr, error)) { return false; }
            }
        }
        candidate = std::move(pending);
        return true;
    }
    catch (const Json::exception& ex) { return Log::Error("Cannot read " + path.u8string() + ": " + ex.what(), error); }

    bool IsLevelSaved(const EntityRegistry& world, LevelId id, std::string* error)
    try
    {
        const auto* level = world.GetLevel(id);
        if (!level) { return true; }
        Json document;
        PaintBudget budget;
        if (!EncodeLevel(world, *level, document, error, budget)) { return false; }
        if (level->SavedRevision().empty() || Sha256({document.dump()}) != level->SavedRevision())
        { return Log::Error("Save changes to the sublevel before unloading or removing it.", error); }
        return true;
    }
    catch (const Json::exception& ex) { return Log::Error(ex.what(), error); }

    bool SaveMap(const fs::path& path, const EntityRegistry& world, std::string* error)
    {
        if (!world.GetStreamingLevels().empty()) { return Log::Error("Use SaveWorldMap to save referenced maps", error); }
        return SaveWorldMap(path, world, {}, error);
    }

    bool SaveWorldMap(const fs::path& path, const EntityRegistry& world, const fs::path& root, std::string* error, bool recovery)
    try
    {
        if (error) { error->clear(); }
        if (!AssetFileExtensions::IsMap(path.extension().u8string()))
        { return Log::Error("Expected a .map file: " + path.u8string(), error); }
        Json document;
        PaintBudget budget;
        if (!EncodeLevel(world, *world.GetLevel(PersistentLevelId), document, error, budget)) { return false; }
        struct Change
        {
            fs::path path;
            const Level* level;
            std::string previous, bytes, revision;
        };
        std::vector<Change> changes;
        std::vector<fs::path> seen;
        for (const auto& entry : world.GetStreamingLevels())
        {
            if (!ValidateTarget(path, root, entry.map, seen, error)) { return false; }
            Json item = {{"map", entry.map}, {"alwaysLoaded", entry.alwaysLoaded},
                         {"loaded", entry.loaded}, {"visible", entry.visible}};
            for (const auto& volume : entry.volumes)
            {
                if (!volume.IsValid()) { return Log::Error("Invalid streaming volume: " + entry.map, error); }
                item["volumes"].push_back({{"center", WriteVector(volume.center)}, {"halfExtent", WriteVector(volume.halfExtent)}});
            }
            if (const auto* level = entry.GetLoadedLevel())
            {
                Json child;
                if (!EncodeLevel(world, *level, child, error, budget)) { return false; }
                const auto hash = Sha256({child.dump()});
                if (hash.empty()) { return Log::Error("Cannot hash " + entry.map, error); }
                if (recovery)
                {
                    item["snapshot"] = std::move(child);
                    item["revision"] = level->SavedRevision();
                }
                else if (hash != level->SavedRevision())
                {
                    // Check the independently editable package before publishing any file.
                    const auto& file = seen.back();
                    std::ifstream in(file, std::ios::binary);
                    const std::string previous((std::istreambuf_iterator<char>(in)), {});
                    EntityRegistry disk;
                    const Json original = Json::parse(previous, nullptr, false);
                    PaintBudget diskBudget;
                    if (!in || original.contains("streamingLevels") || !DecodeLevel(file, original, disk, error, diskBudget) ||
                        disk.GetLevel(PersistentLevelId)->SavedRevision() != level->SavedRevision())
                    { return Log::Error("Sublevel has changed on disk. Reload before saving: " + entry.map, error); }
                    changes.push_back({file, level, previous, child.dump(2) + "\n", hash});
                }
            }
            document["version"] = StreamingMapVersion;
            document["streamingLevels"].push_back(std::move(item));
        }
        const auto bytes = document.dump(2) + "\n";
        size_t written = 0;
        for (; written < changes.size(); ++written)
        {
            if (!WriteTextFileAtomically(changes[written].path, changes[written].bytes, error)) { break; }
        }
        if (written == changes.size() && WriteTextFileAtomically(path, bytes, error))
        {
            for (auto& change : changes) { change.level->MarkSaved(std::move(change.revision)); }
            return true;
        }
        while (written)
        {
            const auto& change = changes[--written];
            std::string failure;
            if (!WriteTextFileAtomically(change.path, change.previous, &failure) && error)
            { *error += " Rollback failed: " + failure; }
        }
        return false;
    }
    catch (const Json::exception& ex) { return Log::Error("Cannot encode " + path.u8string() + ": " + ex.what(), error); }
}
