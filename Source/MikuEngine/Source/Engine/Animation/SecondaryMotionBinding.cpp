#include "mikupch.h"
#include "SecondaryMotionBinding.h"
#include "HairBinding.h"
#include "HairTip.h"
#include "HairObstacles.h"
#include "TriangleProjection.h"
#include "SkeletalMeshPose.h"
#include "Engine/Components/Components.h"
#include <execution>
#include <numeric>
#include <cfloat>
#include "GarmentMesh.h"
#include "Engine/AssetManagement/AssetKey.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include "Foundation/Log/Log.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <set>
#include <stdexcept>
#include <unordered_map>

namespace MIKU
{
    #include "HairSurface.inl"
    void SecondaryMotionBinding::ResolveHair(SkeletalMeshPose& pose,const SkeletalMeshComponent& component,
                                             std::uint32_t owner,float fade,std::vector<std::uint32_t>& dirty) const
    {
        if (hairSurface) { hairSurface->Resolve(pose,component,owner,fade,dirty,hairObjects.get()); }
    }
    bool SecondaryMotionBinding::HasHairFollower(const MeshAsset& asset) const
    {
        if (!hairSurface || !hairSurface->contacts) { return false; }
        for (const auto& panel:hairSurface->panels)
        {
            for (const auto& e:panel.envelopes) for (const auto& slot:e.followerSlots)
            { if (asset.info.FindSlot(slot)) { return true; } }
        }
        return false;
    }

    // A separate mesh can follow the same skeleton but have different
    // vertices, weights and topology. The leader's per-vertex corrections
    // do not propagate through the skeleton. Project the opted-in draws
    // against the same garment envelope, in the shared mesh frame.
    void SecondaryMotionBinding::ResolveHairFollower(SkeletalMeshPose& pose,float fade,
                                                      std::vector<std::uint32_t>& dirty) const
    {
        if (!hairSurface || !pose.asset || !(fade>0.f)) { return; }
        const auto& mesh=*pose.asset;
        for (const auto& panel:hairSurface->panels)
        {
            for (const auto& field:panel.fields)
            {
                const auto& slots=field.source.followerSlots;
                if (slots.empty()) { continue; }
                for (size_t k=0;k<mesh.sections.size();++k)
                {
                    const auto& name=mesh.info.slots[mesh.info.sectionSlots[k]].name;
                    if (std::find(slots.begin(),slots.end(),name)==slots.end()) { continue; }
                    const auto& part=mesh.sections[k];
                    hairSurface->ProjectLayer(pose,part.firstVertex,part.vertexCount,field,fade,dirty);
                }
            }
        }
    }

    void SecondaryMotionBinding::SyncHairLayers(SkeletalMeshPose& pose,const SkeletalMeshComponent& component,
                                                std::uint32_t owner,std::vector<std::uint32_t>& dirty) const
    {
        if (hairSurface) { hairSurface->Sync(pose,component,owner,dirty); }
    }

    namespace
    {
        using Json = nlohmann::json;
        using Index = std::uint32_t;

        void Require(bool valid, const std::string& message)
        {
            if (!valid) { throw std::runtime_error(message); }
        }

        glm::vec3 ReadOffset(const Json& item, const char* key)
        {
            if (!item.contains(key)) { return {}; }
            const auto& v = item.at(key);
            Require(v.is_array() && v.size() == 3, "expected a 3D offset");
            glm::vec3 result;
            for (int i = 0; i < 3; ++i)
            {
                result[i] = v.at(i).get<float>();
                Require(std::isfinite(result[i]), "non-finite offset");
            }
            return result;
        }

        Index ReadMask(const Json& item)
        {
            if (!item.contains("mask")) { return 1; }
            const auto& mask = item.at("mask");
            Require(mask.is_number_unsigned() && mask.get<std::uint64_t>() <= UINT32_MAX, "invalid collision mask");
            return mask.get<Index>();
        }

        void ClipMode(const Json& entry, const char* key, MotionTuning& tuning)
        {
            if (!entry.contains(key)) { return; }
            MotionMode mode;
            Require(ParseMotionMode(entry.at(key).get<std::string>(), mode), "invalid clip mode");
            if (tuning.mode == MotionMode::Auto) { tuning.mode = mode; }
        }
    }

    void SectionPhysicsProfile::Load(const MeshAssetInfo& info, const Json& preset, const SecondaryMotionSettings& settings)
    {
        *this = {};
        if (!DescribeClothSections(info, preset, sections, error)) { return; }
        try
        {
            Require(settings.fabric >= GarmentFabric::Satin && settings.fabric <= GarmentFabric::Denim,
                    "Invalid cloth fabric");
            const auto& materials = preset.at("clothMaterials");
            auto values = materials.at("shared");
            values.update(materials.at(GarmentFabricNames[static_cast<unsigned>(settings.fabric)]));
            size_t recognized = 0;
            for (const auto& property : ClothFields)
            {
                if (property.optional && !values.contains(property.key)) { continue; }
                const auto& value = values.at(property.key);
                Require(value.is_number() && property.Accepts(value.get<float>()),
                        std::string("Invalid cloth material property ") + property.key);
                defaults.*property.field = value.get<float>();
                ++recognized;
            }
            Require(values.size() == recognized, "Unknown cloth material properties");
            material = defaults;
            Require(ApplyClothOverrides(settings.clothOverrides, material), "Invalid cloth material override");
            if (preset.contains("fittedPanel") && settings.garment == GarmentMode::Realtime)
            {
                std::vector<PanelPart> parts;
                for (const auto& item : preset.at("fittedPanel"))
                {
                    const auto slot = info.FindSlot(item.at("surface").get<std::string>());
                    const auto part = std::find_if(sections.begin(), sections.end(), [&](const auto& p) {
                        return slot && p.role != ClothRole::Collider && p.surface < info.sectionSlots.size() &&
                               info.sectionSlots[p.surface] == *slot;
                    });
                    if (part == sections.end()) { return; } // Different mesh using the same skeleton.
                    PanelPart dst{part->surface,part->outline,item.at("triangleCount").get<Index>(),{}};
                    dst.strap = item.value("strap",false);
                    for (const auto& span : item.at("ranges"))
                    {
                        const auto first = span.at(0).get<Index>(), end = span.at(1).get<Index>();
                        Require(first < end && end <= dst.triangleCount &&
                                (dst.ranges.empty() || dst.ranges.back().second <= first), "Invalid fitted cloth range");
                        dst.ranges.emplace_back(first,end);
                    }
                    Require(!dst.ranges.empty(), "Empty fitted cloth part");
                    parts.push_back(std::move(dst));
                }
                fittedPanel = std::move(parts);
            }
        }
        catch (const std::exception& e) { error = e.what(); }
    }

    bool BuildHairPaintLayout(const MeshAsset& mesh, std::uint32_t surface, const SecondaryMotionSettings& settings,
                              std::vector<float>& pins)
    {
        if (!mesh.skin || surface >= mesh.sections.size()) { return false; }
        const auto& section = mesh.sections[surface];
        pins.assign(section.vertexCount, -1.f);
        if (settings.asset.empty()) { return false; }
        // Preview the editable guide domain even when this clip has hair keys
        // or the component is temporarily muted. No simulation is advanced.
        SecondaryMotionSettings preview;
        preview.asset = settings.asset;
        preview.hairPhysics = settings.hairPhysics;
        preview.enabled = true;
        preview.hair.mode = MotionMode::Blend;
        preview.skirt.enabled = preview.train.enabled = preview.chest.enabled = preview.thigh.enabled = false;
        SecondaryMotionBinding binding;
        SecondaryMotionDebug debug;
        binding.Load(mesh, preview, {}, nullptr, debug, surface);
        if (binding.rig.chains.empty()) { return false; }
        const auto guide = HairGuides(*mesh.skin, binding.rig);
        bool any = false;
        for (Index i = 0; i < section.vertexCount; ++i)
        {
            const auto& w = mesh.skin->influences[section.firstVertex + i];
            for (int j = 0; j < 4; ++j)
            {
                if (w.weights[j] <= 0.f || guide[w.joints[j]] == UINT32_MAX) { continue; }
                pins[i] = 0.f;
                any = true;
                break;
            }
        }
        return any;
    }

    const SectionPhysicsProfile& SecondaryMotionBinding::InspectSections(const MeshAsset& mesh)
    {
        // Resolve only for the inspector, once per binding. Include children driven
        // indirectly by a parent joint and ignore zero-weight padding influences.
        if (!profile.groups.empty() || jointGroups.empty()) { return profile; }
        const auto& skin = *mesh.skin;
        for (const auto joint : skin.evaluationOrder)
        {
            const auto parent = skin.skeleton.bones[joint].parent;
            if (parent >= 0) { jointGroups[joint] |= jointGroups[parent]; }
        }
        for (const auto& section : mesh.sections)
        {
            unsigned groups = 0;
            for (auto i = section.firstVertex; i < section.firstVertex + section.vertexCount; ++i)
            {
                const auto& w = skin.influences[i];
                for (unsigned j = 0; j < 4; ++j)
                { if (w.weights[j] > 0.f) { groups |= jointGroups[w.joints[j]]; } }
            }
            profile.groups.push_back(groups);
        }
        return profile;
    }

    void SecondaryMotionBinding::Load(const MeshAsset& mesh, const SecondaryMotionSettings& settings,
                                     const std::string& clipKey, const CompiledAnimation* clip, SecondaryMotionDebug& debug,
                                     std::uint32_t section)
    {
        const auto warn = [&](const std::string& reason)
        {
            debug.groups.push_back(reason);
            MIKU_CORE_WARN("Secondary motion '{}': {}", settings.asset, reason);
        };
        *this = {};
        debug = {};
        try
        {
            const auto path = std::filesystem::u8path(settings.asset);
            Require(IsValidAssetKey(settings.asset) && AssetFileExtensions::Extension(path) == AssetFileExtensions::SecondaryMotion,
                    "invalid preset path");
            std::ifstream file(ResolveAssetFile(mesh.contentRoot, path), std::ios::binary);
            Require(bool(file), "cannot open preset in Content");
            const auto doc = Json::parse(file);
            Require(doc.at("version") == 1, "unsupported preset version");
            Require(!mesh.info.skeletonAsset.empty() && doc.at("skeleton") == mesh.info.skeletonAsset, "skeleton mismatch");
            profile.Load(mesh.info, doc, settings);
            // An inactive mesh may still need the surface/outline pair for inspector edits.
            if (!settings.enabled) { return; }

            SecondaryMotionSettings controls = settings;
            // A local hair or body edit can inherit Realtime or Baked from the
            // character. Only allocate a dense solver for draws it can deform.
            const bool clothTarget = section == UINT32_MAX || profile.sections.empty() ||
                std::any_of(profile.sections.begin(), profile.sections.end(), [&](const ClothSectionInfo& part) {
                    return part.role != ClothRole::Collider && (part.surface == section || part.outline == section);
                });
            if (!clothTarget && settings.garment != GarmentMode::Proxy)
            {
                controls.skirt.enabled = controls.train.enabled = false;
                garmentError = "This section is not a garment surface or attachment.";
            }
            if (doc.contains("clips"))
            {
                Require(doc.at("clips").is_array(), "invalid clips");
                std::set<std::string> seen;
                for (const auto& entry : doc.at("clips"))
                {
                    auto key = entry.at("clip").get<std::string>();
                    Require(IsValidAnimationAssetKey(key) && seen.insert(key).second, "invalid or repeated clip");
                    if (key != clipKey) { continue; }
                    ClipMode(entry, "hair", controls.hair);
                    ClipMode(entry, "chest", controls.chest);
                    ClipMode(entry, "thigh", controls.thigh);
                    ClipMode(entry, "skirt", controls.skirt);
                    ClipMode(entry, "train", controls.train);
                }
            }
            const auto& bones = mesh.skin->skeleton.bones;
            std::unordered_map<std::string, Index> index;
            for (Index i = 0; i < bones.size(); ++i) { index.emplace(bones[i].name, i); }
            const auto joint = [&](const Json& field)
            {
                const auto name = field.get<std::string>();
                auto it = index.find(name);
                Require(it != index.end(), "unknown joint " + name);
                return it->second;
            };
            std::vector<bool> authored(bones.size()), claimed(bones.size());
            jointGroups.resize(bones.size());
            if (clip) { for (const auto i : clip->TargetBoneIndices()) { authored.at(i) = true; } }

            // A bad chain must not disable independent chains or the underlying animation.
            const auto each = [&](const char* key, auto read)
            {
                if (!doc.contains(key)) { return; }
                const auto& array = doc.at(key);
                Require(array.is_array(), std::string("invalid ") + key);
                for (std::size_t i = 0; i < array.size(); ++i)
                {
                    try { read(array[i]); }
                    catch (const std::exception& e) { warn(std::string(key) + "[" + std::to_string(i) + "]: " + e.what()); }
                }
            };
            const auto activate = [&](const Json& item, MotionTuning& tuning, const std::vector<Index>& controlled,
                                      SectionPhysicsProfile::Group group)
            {
                const float weight = item.value("weight", 1.f);
                Require(weight >= 0 && weight <= 1 && ValidMotionTuning(tuning), "invalid tuning");
                tuning.weight *= weight;
                bool keyed = false;
                std::set<Index> unique;
                for (auto i : controlled)
                {
                    Require(!claimed[i] && unique.insert(i).second, "duplicate controller for " + bones[i].name);
                    keyed |= authored[i];
                }
                for (auto i : controlled) { claimed[i] = true; }
                // Guard joints can mute conflicting keys, but they don't drive a spring.
                if (group == SectionPhysicsProfile::Chest || group == SectionPhysicsProfile::Thigh)
                { jointGroups[controlled.front()] |= group; }
                else { for (auto i : controlled) { jointGroups[i] |= group; } }
                const bool enabled = tuning.enabled && tuning.weight > 0 && tuning.mode != MotionMode::Animation &&
                                     !(tuning.mode == MotionMode::Auto && keyed);
                if (enabled && tuning.mode == MotionMode::Replace)
                {
                    replaced.insert(replaced.end(), controlled.begin(), controlled.end());
                    if (group == SectionPhysicsProfile::Hair)
                    { hairReplaced.insert(hairReplaced.end(), controlled.begin(), controlled.end()); }
                }
                debug.groups.push_back(bones[controlled.front()].name + (keyed ? " [keyed] " : " ") +
                                       (enabled ? MotionModeNames[static_cast<unsigned>(tuning.mode)] : "Animation"));
                return enabled;
            };

            const auto collider = [&](const Json& item)
            {
                const auto a = joint(item.at("a"));
                const auto b = item.contains("b") ? joint(item.at("b")) : a;
                const float r = item.at("radius").get<float>();
                Require(r > 0 && r <= 10, "invalid radius");
                auto u = ReadOffset(item, "offsetA");
                auto v = item.contains("b") || item.contains("offsetB") ? ReadOffset(item, "offsetB") : u;
                return MotionCollider{a, b, u, v, r, ReadMask(item)};
            };
            each("colliders", [&](const Json& item) { rig.colliders.push_back(collider(item)); });
            if (controls.hairPhysics.solver!=HairSolver::Legacy)
            { each("hairColliders", [&](const Json& item) { rig.hairColliders.push_back(collider(item)); }); }
            each("contactColliders", [&](const Json& item)
            {
                const MotionTouch touch{collider(item), item.value("friction", .32f), item.value("lining", 0.f)};
                Require(touch.friction >= 0 && touch.friction <= 2.f && touch.lining >= 0 && touch.lining <= .05f,
                        "invalid contact friction or lining");
                if (item.contains("attachment"))
                {
                    const auto key = item.at("attachment").get<std::string>();
                    Require(IsValidAssetKey(key), "invalid contact attachment");
                    attachments[key].touches.push_back(touch);
                    return;
                }
                rig.touches.push_back(touch);
                if (touch.shape.mask && controls.hairPhysics.solver != HairSolver::Legacy)
                { rig.hairColliders.push_back(touch.shape); }
            });
            each("chains", [&](const Json& item)
            {
                MotionChain chain;
                chain.tuning = controls.hair;
                chain.mask = ReadMask(item);
                const auto& joints = item.at("joints");
                Require(joints.is_array() && joints.size() >= 2, "expected a root and tip");
                for (const auto& name : joints)
                {
                    const auto i = joint(name);
                    if (!chain.joints.empty())
                    {
                        Require(bones[i].parent == static_cast<int>(chain.joints.back()), "broken chain at " + bones[i].name);
                        Require(glm::length(glm::vec3(bones[i].localBind[3])) > 1e-6f, "zero length at " + bones[i].name);
                    }
                    chain.joints.push_back(i);
                }
                if (activate(item, chain.tuning, chain.joints, SectionPhysicsProfile::Hair))
                { rig.chains.push_back(std::move(chain)); }
            });
            // Additional guides are opt-in by subtree. Preserve explicit chains
            // and leave the scalp attachment animated. Each joint has one owner.
            if (controls.hairPhysics.solver != HairSolver::Legacy)
            {
                each("hairRoots", [&](const Json& item) {
                    const auto root = joint(item.at("anchor"));
                    const auto mask = ReadMask(item);
                    std::vector<std::vector<Index>> children(bones.size());
                    std::vector<bool> inside(bones.size());
                    inside[root] = true;
                    for (const auto i : mesh.skin->evaluationOrder)
                    {
                        const int p = bones[i].parent;
                        if (p < 0 || !inside[p]) { continue; }
                        inside[i] = true;
                        // Count the real branches before checking ownership.
                        // A preset may already own all but one child of a fork.
                        // That last child must not steer its siblings' pivot.
                        children[p].push_back(i);
                    }
                    std::vector<Index> singletons;
                    for (const auto i : mesh.skin->evaluationOrder)
                    {
                        if (!inside[i] || i == root || claimed[i]) { continue; }
                        MotionChain chain;
                        chain.mask = mask;
                        chain.tuning = controls.hair;
                        chain.joints.push_back(i);
                        while (children[chain.joints.back()].size() == 1)
                        {
                            const auto child=children[chain.joints.back()].front();
                            if (claimed[child] || glm::length(glm::vec3(bones[child].localBind[3]))<=1.e-6f) { break; }
                            chain.joints.push_back(child);
                        }
                        if (chain.joints.size()==1) { singletons.push_back(i); continue; }
                        if (activate(item,chain.tuning,chain.joints,SectionPhysicsProfile::Hair))
                        { rig.chains.push_back(std::move(chain)); }
                    }
                    if (!controls.hair.enabled || controls.hair.mode==MotionMode::Animation) { return; }
                    for (const auto& tip : BuildHairTips(*mesh.skin,singletons))
                    {
                        MotionChain chain;
                        chain.joints.push_back(tip.joint);
                        chain.virtualTip=tip.offset;
                        chain.mask=mask;
                        chain.tuning=controls.hair;
                        if (activate(item,chain.tuning,chain.joints,SectionPhysicsProfile::Hair))
                        { rig.chains.push_back(std::move(chain)); }
                    }
                });
                // Hybrid accounts for the supported length in the inertia and
                // angular budget of each fork. Do not shorten its cone twice.
                if (controls.hairPhysics.solver==HairSolver::Hybrid)
                { BindHairForks(*mesh.skin,rig.chains); }
                else { LimitHairGuideLevers(*mesh.skin,rig.chains); }
            }
            if (!rig.chains.empty() && !settings.physicsPaint.empty())
            {
                if (!BindHairPaint(mesh, settings, section, rig, hairMask, hairWeights))
                { warn("Ignored hair paint for a different topology. Clear stale paint on the section."); }
            }
            if (!rig.chains.empty() && IsLiveHair(controls.hairPhysics.solver) && controls.hairPhysics.surfaceCollision)
            { hairObjects=std::make_shared<HairObstacles>(); }
            if (!rig.chains.empty() && doc.contains("hairSurface") &&
                (controls.hairPhysics.solver!=HairSolver::Legacy || !hairWeights.empty() || !hairMask.empty()))
            {
                try { hairSurface=std::make_shared<HairSurface>(mesh,doc.at("hairSurface"),controls,rig,section); }
                catch (const std::exception& e) { warn(std::string("Hair surface: ")+e.what()); }
            }
            each("springs", [&](const Json& item)
            {
                const auto& group = item.at("group");
                Require(group == "thigh" || group == "chest", "unknown spring group");
                const bool thigh = group == "thigh";
                MotionSpring spring{joint(item.at("write")), joint(item.at("sample")),
                    joint(item.at("axisStart")), joint(item.at("axisEnd")), joint(item.at("sideStart")),
                    joint(item.at("sideEnd")), thigh, thigh ? controls.thigh : controls.chest};
                Require(spring.axisStart != spring.axisEnd && spring.sideStart != spring.sideEnd, "invalid spring axes");
                std::vector<Index> controlled{spring.write};
                if (spring.write != spring.sample)
                {
                    Require(bones[spring.sample].parent == static_cast<int>(spring.write), "sample must be a child of the driven joint");
                    controlled.push_back(spring.sample);
                }
                if (item.contains("guards"))
                {
                    Require(item.at("guards").is_array(), "invalid guards");
                    for (const auto& name : item.at("guards"))
                    {
                        const auto guard = joint(name);
                        // A guard can be a helper upstream of the driven joint (e.g. a
                        // two-bone thigh chain) or a descendant. Never mute unrelated tracks.
                        int ancestor = bones[guard].parent;
                        while (ancestor >= 0 && ancestor != static_cast<int>(spring.write))
                        { ancestor = bones[ancestor].parent; }
                        Require(ancestor >= 0 || bones[spring.write].parent == static_cast<int>(guard),
                                "unrelated guard " + bones[guard].name);
                        controlled.push_back(guard);
                    }
                }
                if (activate(item, spring.tuning, controlled, thigh ? SectionPhysicsProfile::Thigh : SectionPhysicsProfile::Chest))
                { rig.springs.push_back(spring); }
            });
            const bool denseGarment = clothTarget && settings.garment != GarmentMode::Proxy;
            const bool replaceAll = denseGarment && settings.garmentDrive == GarmentDrive::Replace;
            if (!replaceAll && doc.contains("train") && controls.train.enabled && controls.train.weight > 0.f &&
                controls.train.mode != MotionMode::Animation)
            {
                try
                {
                    Require(ValidMotionTuning(controls.train) && controls.train.mode != MotionMode::Replace,
                            "a train proxy requires the underlying skinned pose");
                    train.Bind(mesh, doc.at("train"), controls.train, controls.solver);
                    debug.trainNodes = static_cast<unsigned>(train.NodeCount());
                }
                catch (const std::exception& e) { train = {}; warn(std::string("train: ") + e.what()); }
            }
            if (!replaceAll && doc.contains("skirt"))
            {
                try
                {
                    SkirtRig net;
                    net.tuning = controls.skirt;
                    net.Load(doc.at("skirt"), *mesh.skin);
                    Require(!net.joints.empty(), "empty skirt network");
                    if (train.Active())
                    {
                        for (auto i : net.joints)
                        { Require(!train.InfluencedBy(i), "skirt overlaps the active cloth proxy"); }
                    }
                    if (activate(doc.at("skirt"), net.tuning, net.joints, SectionPhysicsProfile::Skirt))
                    {
                        skirt = std::move(net);
                        debug.skirtColumns = skirt.columns;
                    }
                }
                catch (const std::exception& e) { warn(std::string("skirt: ") + e.what()); }
            }
            if (denseGarment)
            {
                // Group mode keeps its legacy proxy fallback. Full Replace is atomic:
                // if either dense group cannot bind, leave all of its keys untouched.
                if (!replaceAll && skirt.joints.empty() && !train.Active())
                { garmentError = "No active skirt or train. Check the preset and animation tracks."; }
                else
                {
                    auto dense = std::make_shared<GarmentBinding>();
                    try
                    {
                        Require(profile.error.empty(), profile.error);
                        if (dense->Bind(mesh, doc, replaceAll || !skirt.joints.empty(),
                                        replaceAll || train.Active(), garmentError, replaceAll, &settings))
                        {
                            if (replaceAll)
                            {
                                const auto& joints = dense->ReplacementJoints();
                                for (const auto i : joints)
                                {
                                    Require(!claimed[i], "clothReplace overlaps another motion group at " + bones[i].name);
                                }
                                for (const auto& collider : rig.colliders)
                                {
                                    Require(!std::binary_search(joints.begin(), joints.end(), collider.a) &&
                                            !std::binary_search(joints.begin(), joints.end(), collider.b),
                                            "clothReplace overlaps a body collider");
                                }
                                garmentReplaced = joints;
                                replaced.insert(replaced.end(), joints.begin(), joints.end());
                                debug.groups.push_back("Full garment Replace: " + std::to_string(joints.size()) + " joints");
                            }
                            // Playback must apply the same mask as the offline sampler,
                            // including when the regular motion solver is paused.
                            else if (skirt.tuning.mode == MotionMode::Replace) { garmentReplaced = skirt.joints; }
                            garment = std::move(dense);
                            profile.skirtBound = replaceAll || !skirt.joints.empty();
                            profile.trainBound = replaceAll || train.Active();
                            skirt = {};
                            train = {};
                            debug.skirtColumns = debug.trainNodes = 0;
                            debug.groups.push_back("Dense garment " + std::to_string(garment->Mesh().rest.size()) + " nodes");
                        }
                    }
                    catch (const std::exception& e) { garmentError = e.what(); }
                    if (!garment)
                    {
                        garmentError = (replaceAll ? "Keeping garment animation. " : "Using proxy. ") + garmentError;
                        warn(garmentError);
                    }
                }
            }
            if (train.Active()) { debug.groups.push_back("Train [near] " + std::to_string(debug.trainNodes) + " nodes"); }
            // Retain long silhouette chains at medium distance. Preserve the order of ties.
            std::stable_sort(rig.chains.begin(), rig.chains.end(), [](const auto& a, const auto& b)
            { return a.joints.size() > b.joints.size(); });
            mediumChains = static_cast<unsigned>((rig.chains.size() + 1) / 2);
            nearOnly.resize(bones.size());
            for (size_t i = mediumChains; i < rig.chains.size(); ++i)
            { for (auto jointIndex : rig.chains[i].joints) { nearOnly[jointIndex] = true; } }
            debug.activeChains = static_cast<unsigned>(rig.chains.size());
            debug.activeSprings = static_cast<unsigned>(rig.springs.size());
        }
        catch (const std::exception& e)
        {
            *this = {};
            debug = {};
            warn(e.what());
        }
    }
}
