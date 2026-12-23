#pragma once
#include "Engine/Animation/GarmentMesh.h"
#include "Engine/Animation/SkeletalMeshPose.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace
{
    void TestGarmentMeshCases(const MIKU::MeshAsset& mesh, const std::filesystem::path& content, std::ostringstream& report)
    {
        using V = glm::vec3;
        using Index = std::uint32_t;
        const auto check = [](bool condition, const std::string& why) {
            if (!condition) { throw std::runtime_error(why); }
        };
        std::ifstream file(content / "Characters/Cinderella/Cinderella-Skeletal.secondarymotion");
        const auto doc = nlohmann::json::parse(file);
        MIKU::GarmentBinding binding;
        std::string error;
        using Role = MIKU::ClothRole;
        std::vector<MIKU::ClothSectionInfo> sections;
        check(MIKU::DescribeClothSections(mesh.info, doc, sections, error) && sections.size() == 4,
              "Missing cloth section descriptors");
        const auto sectionFor = [&](Role role, const std::string& label) {
            const auto it = std::find_if(sections.begin(), sections.end(),
                                         [role](const auto& part) { return part.role == role; });
            check(it != sections.end() &&
                  mesh.info.slots.at(mesh.info.sectionSlots.at(it->surface)).name == label &&
                  mesh.info.slots.at(mesh.info.sectionSlots.at(it->outline)).name == label + "Outline",
                  "Wrong section or outline for " + label);
            return *it;
        };
        const auto skirtPair = sectionFor(Role::Skirt, "Dress");
        const auto trainPair = sectionFor(Role::Train, "DressTrain");
        sectionFor(Role::Collider, "Skin");
        sectionFor(Role::Ornament, "GoldLeaves");
        {
            MIKU::MeshAssetInfo other;
            other.skeletonAsset = mesh.info.skeletonAsset;
            other.slots.resize(3);
            other.slots[0].name = "Collisions";
            other.slots[1].name = "Outer";
            other.slots[2].name = "Edge";
            other.sectionSlots = {2, 0, 1};
            auto renamed = doc;
            auto& config = renamed["clothMesh"];
            config["pinHeight"] = 1.f;
            config.erase("train");
            config["body"]["surface"] = "Collisions";
            config["body"].erase("outline");
            config["skirt"] = {{"surface", "Outer"}, {"outline", "Edge"}, {"pin", .021f}};
            check(MIKU::DescribeClothSections(other, renamed, sections, error) && sections.size() == 2 &&
                  sections[0].outline == UINT32_MAX && sections[1].surface == 2 && sections[1].outline == 0 &&
                  sections[1].defaults.pin == .021f, "Cloth sections assumed fixed slots or ignored group defaults");
            other.sectionSlots.push_back(1);
            check(!MIKU::DescribeClothSections(other, renamed, sections, error) && sections.empty() && !error.empty(),
                  "Editor accepted ambiguous cloth material");
        }
        const auto build = [&](MIKU::GarmentBinding& b, bool skirt, bool train) {
            if (!b.Bind(mesh,doc,skirt,train,error)) { throw std::runtime_error("Garment binding: " + error); }
        };
        build(binding,true,true);
        const auto& g = binding.Mesh();
        check(g.rest.size() >= 10000 && g.rest.size() <= 25000 && g.triangles.size() >= 18000 &&
              g.rest.size() == g.mobility.size() && g.rest.size() == g.panel.size() &&
              g.rest.size() == g.uv.size(), "Invalid dense garment arrays or sampling density");
        check(g.bodyRest.size() > 1000 && g.bodyTriangles.size() > 2000, "Missing skinned body collider");
        check(g.follow.size() == g.rest.size(), "Missing skirt/long train attachment profile");
        std::array<float,22> lowestFollow;
        lowestFollow.fill(1.f);
        for (size_t i = 0; i < g.rest.size(); ++i)
        {
            check(g.follow[i] > 0.f && g.follow[i] <= 1.f && (g.mobility[i] || g.follow[i] == 1.f),
                  "Unsupported cloth or weak waist pin");
            auto& low = lowestFollow.at(g.panel[i]);
            low = (std::min)(low, g.follow[i]);
        }
        check(std::count_if(lowestFollow.begin(),lowestFollow.begin()+12,[](float x){return x < 1.f;}) == 12 &&
              std::count_if(lowestFollow.begin()+12,lowestFollow.end(),[](float x){return x < .65f;}) == 8 &&
              std::count(lowestFollow.begin()+12,lowestFollow.end(),1.f) == 2,
              "Expected 12 skirt pieces, eight loose trains and two shorter knee flaps");
        auto original = doc;
        original.erase("clothFollow");
        MIKU::GarmentBinding alternate;
        check(alternate.Bind(mesh, original, true, true, error) && alternate.Mesh().follow.empty() &&
              alternate.Signature() != binding.Signature(), "Attachment profile did not invalidate old caches");
        original = doc;
        original["clothFollow"]["train"]["falloffMeters"] = 0.f;
        check(!alternate.Bind(mesh, original, true, true, error), "Invalid attachment radius accepted");

        std::array<unsigned,22> pins{}, free{};
        std::vector<unsigned> degree(g.rest.size());
        std::vector<float> lengths;
        for (auto t : g.triangles)
        {
            for (int k = 0; k < 3; ++k)
            {
                const auto a = t[k], b = t[(k+1)%3];
                check(a < g.rest.size() && b < g.rest.size() && g.panel[a] == g.panel[b], "Joined unrelated panels");
                ++degree[a];
                lengths.push_back(glm::distance(g.rest[a],g.rest[b]));
            }
            const auto n = glm::cross(g.rest[t.y]-g.rest[t.x],g.rest[t.z]-g.rest[t.x]);
            check(glm::length(n) > .000001f, "Collapsed cloth element");
        }
        for (size_t i = 0; i < g.rest.size(); ++i)
        {
            check(degree[i] && g.panel[i] < pins.size() && g.mobility[i] >= 0.f && g.mobility[i] <= 1.f,
                  "Malformed cloth point");
            if (!g.mobility[i]) { ++pins[g.panel[i]]; }
            if (g.mobility[i] == 1.f) { ++free[g.panel[i]]; }
        }
        for (size_t i = 0; i < pins.size(); ++i)
        { check(pins[i] > 1 && free[i] > 0, "Missing waist anchor or free hem"); }
        for (const auto t : g.bodyTriangles)
        { check(glm::all(glm::lessThan(t,glm::uvec3(static_cast<unsigned>(g.bodyRest.size())))), "Invalid body contact triangle"); }
        std::sort(lengths.begin(),lengths.end());
        check(lengths[lengths.size()/20] > .005f && lengths[lengths.size()*19/20] < .016f, "Unexpected garment edge lengths");

        MIKU::GarmentBinding front, rear, second;
        build(front,true,false);
        build(rear,false,true);
        build(second,true,true);
        check(binding.Signature() && binding.Signature() == second.Signature() &&
              front.Signature() != rear.Signature() && front.Signature() != binding.Signature() &&
              rear.Signature() != binding.Signature(), "Unstable garment cache identity");
        check(front.Mesh().panel.back() == 11 && rear.Mesh().panel.back() == 9 &&
              front.Mesh().rest.size() + rear.Mesh().rest.size() == g.rest.size(), "Incorrect panel partition");
        auto broken = doc;
        broken["train"]["outline"] = broken["train"]["surface"];
        check(!second.Bind(mesh,broken,false,true,error) && !error.empty() && second.Mesh().rest.empty() &&
              !second.Signature(), "Invalid outline accepted or stale garment retained");

        check(second.Bind(mesh,doc,true,true,error,true), "Full garment binding: " + error);
        const auto& pure = second.Mesh();
        check(second.ReplacementJoints().size() == 57 && second.Signature() != binding.Signature() &&
              pure.rest == g.rest && pure.bodyRest == g.bodyRest && pure.mobility == g.mobility,
              "Replacing the garment changed its rest shape, pins or collision mesh, or reused the Blend cache identity");
        for (size_t i = 0; i < pure.follow.size(); ++i)
        {
            check((pure.mobility[i] != 0.f || pure.follow[i] == 1.f) &&
                  (pure.mobility[i] != 1.f || pure.follow[i] == 0.f),
                  "Replace changed a waist attachment or left a spring on a free cloth point");
        }
        {
            MIKU::SecondaryMotionSettings controls;
            auto& tuning = controls.clothSections[trainPair.surface];
            tuning = trainPair.defaults;
            tuning.follow = .5f;
            tuning.mobility = .25f;
            for (bool replace : {false, true})
            {
                const auto& baseline = replace ? pure : g;
                check(alternate.Bind(mesh, doc, true, true, error, replace, &controls) &&
                      alternate.Signature() != (replace ? second : binding).Signature(),
                      "Section tuning did not invalidate the cloth cache");
                const auto& edited = alternate.Mesh();
                check(edited.rest == baseline.rest && edited.bodyRest == baseline.bodyRest &&
                      edited.follow.size() == baseline.follow.size(), "Section tuning changed sampling or colliders");
                for (size_t i = 0; i < edited.rest.size(); ++i)
                {
                    const bool rearPoint = i >= front.Mesh().rest.size();
                    check(edited.mobility[i] == baseline.mobility[i] * (rearPoint ? tuning.mobility : 1.f) &&
                          edited.follow[i] == baseline.follow[i] * (rearPoint ? tuning.follow : 1.f),
                          "Section scales leaked to another surface or restored a released Replace spring");
                }
            }
            tuning = trainPair.defaults;
            tuning.pin = .04f;
            tuning.free = .15f;
            check(alternate.Bind(mesh, doc, false, true, error, false, &controls) &&
                  std::count(alternate.Mesh().mobility.begin(), alternate.Mesh().mobility.end(), 0.f) >
                  std::count(rear.Mesh().mobility.begin(), rear.Mesh().mobility.end(), 0.f) &&
                  std::count(alternate.Mesh().mobility.begin(), alternate.Mesh().mobility.end(), 1.f) <
                  std::count(rear.Mesh().mobility.begin(), rear.Mesh().mobility.end(), 1.f),
                  "Custom attachment band did not change the train");
            auto custom = doc;
            custom["clothMesh"]["train"]["pin"] = tuning.pin;
            custom["clothMesh"]["train"]["free"] = tuning.free;
            const auto customKey = alternate.Signature();
            check(alternate.Bind(mesh, custom, false, true, error) && alternate.Signature() == customKey,
                  "Preset and instance section tuning diverged");
            tuning.free = tuning.pin;
            check(!alternate.Bind(mesh, doc, false, true, error, false, &controls),
                  "Invalid attachment band accepted");
            controls.clothSections.clear();
            controls.clothSections.emplace(skirtPair.outline, skirtPair.defaults);
            check(!alternate.Bind(mesh, doc, true, true, error, false, &controls),
                  "Outline accepted a separate physical domain");
            broken = doc;
            broken["clothMesh"]["jointPrefix"] = "missing_";
            check(!alternate.Bind(mesh, broken, true, false, error), "Ignored preset joint filter");
        }
        broken = doc;
        broken["clothReplace"]["roots"].erase(0);
        check(!second.Bind(mesh,broken,true,true,error,true) && error.find("coverage") != std::string::npos &&
              second.Mesh().rest.empty() && second.ReplacementJoints().empty(), "Partial replacement was accepted");

        const auto& skin = *mesh.skin;
        MIKU::GarmentFrame frame;
        binding.Sample(skin.referenceGlobals,frame);
        check(frame.targets == g.rest && frame.body == g.bodyRest, "Rest sampling disagrees with garment binding");
        auto moved = skin.referenceGlobals;
        const V shift(.062f,-.080f,.012f);
        for (auto& joint : moved) { joint[3] += glm::vec4(shift,0.f); }
        binding.Sample(moved,frame);
        for (size_t i = 0; i < g.rest.size(); ++i)
        { check(glm::distance(g.rest[i]+shift,frame.targets[i]) < .000002f,"Cloth detached from reference skeleton"); }
        for (size_t i = 0; i < g.bodyRest.size(); ++i)
        { check(glm::distance(g.bodyRest[i]+shift,frame.body[i]) < .000002f,"Body detached from reference skeleton"); }

        MIKU::SkeletalMeshPose pose;
        pose.asset = &mesh;
        pose.modelTransforms = skin.referenceGlobals;
        pose.vertices = skin.referenceVertices;
        pose.blockBounds = skin.referenceBounds;
        std::vector<V> offsets(g.rest.size(),V(0.f));
        std::vector<Index> dirty;
        binding.Apply(pose,offsets,dirty,1.f);
        check(dirty.empty() && pose.clothBlocks.empty(), "Rest garment dirtied the skinned mesh");
        for (size_t i = 0; i < g.rest.size(); ++i)
        {
            const V p = g.rest[i];
            offsets[i] = g.mobility[i]*V(.030f*std::sin(p.y*14.f), .005f*std::cos(p.x*33.f), .010f*std::cos(p.z*11.f));
        }
        binding.Apply(pose,offsets,dirty,0.f);
        check(dirty.empty() && pose.clothBlocks.empty(), "Hidden garment deformed the mesh");
        for (size_t i = 0; i < pose.vertices.size(); ++i)
        { check(pose.vertices[i].position == skin.referenceVertices[i].position, "Rest surface changed"); }
        binding.Apply(pose,offsets,dirty,1.f);
        check(!dirty.empty() && dirty == pose.clothBlocks && std::is_sorted(dirty.begin(),dirty.end()),
              "Missing vertex upload or restore block");

        std::map<std::array<float,3>,V> first;
        std::map<std::string,unsigned> counts;
        float split = 0.f;
        for (size_t s = 0; s < mesh.sections.size(); ++s)
        {
            const auto& section = mesh.sections[s];
            const auto& name = mesh.info.slots[mesh.info.sectionSlots[s]].name;
            for (Index i = section.firstVertex; i < section.firstVertex + section.vertexCount; ++i)
            {
                const auto& v = pose.vertices[i];
                const V p = skin.referenceVertices[i].position, d = v.position-p;
                if (d == V(0.f)) { continue; }
                check(name == "Dress" || name == "DressOutline" || name == "DressTrain" || name == "DressTrainOutline" ||
                      name == "GoldLeaves" || name == "GoldLeavesOutline",
                      "Unrelated material moved with garment");
                check(p.y < 1.07f && std::abs(p.x) < .40f &&
                      !(p.y < .24f && std::abs(p.x) < .14f && p.z > -.13f),
                      "Garment captured a bodice, shoulder strap, glove or boot");
                check(std::isfinite(glm::length(v.normal)) && std::isfinite(glm::length(v.tangent)) &&
                      glm::length(d) < .09f, "Invalid garment surface");
                ++counts[name];
                const auto block = i / MIKU::MeshSkinning::VerticesPerBlock;
                const auto bounds = pose.blockBounds[block];
                check(std::binary_search(dirty.begin(),dirty.end(),block) &&
                      glm::all(glm::greaterThanEqual(v.position,bounds.minimum)) &&
                      glm::all(glm::lessThanEqual(v.position,bounds.maximum)), "Garment escaped its bounds");
                const auto existing = first.emplace(std::array<float,3>{p.x,p.y,p.z},d);
                split = (std::max)(split,glm::distance(d,existing.first->second));
            }
        }
        check(counts["Dress"] > 5000 && counts["DressTrain"] > 10000 && counts["Dress"] == counts["DressOutline"] &&
              counts["DressTrain"] == counts["DressTrainOutline"] && counts["GoldLeaves"] > 1500 &&
              counts["GoldLeaves"] == counts["GoldLeavesOutline"] && split < .000001f, "Dense garment seam or outline split");

        // Measure the complete connected pieces, including distances across
        // different triangles on a link. The body trim stays on its own rig.
        unsigned links = 0, leaves = 0;
        for (size_t s = 0; s < mesh.sections.size(); ++s)
        {
            const auto& section = mesh.sections[s];
            const auto& name = mesh.info.slots[mesh.info.sectionSlots[s]].name;
            if (name != "Dress" && name != "GoldLeaves") { continue; }
            std::map<std::array<float,3>,Index> unique;
            std::map<Index,std::vector<Index>> edges;
            for (Index i = section.firstVertex; i < section.firstVertex+section.vertexCount; i+=3)
            {
                Index root = 0;
                for (Index j = i; j < i+3; ++j)
                {
                    const V p = skin.referenceVertices[j].position;
                    const auto id = unique.emplace(std::array<float,3>{p.x,p.y,p.z},j).first->second;
                    if (i == j) { root = id; }
                    else { edges[root].push_back(id); edges[id].push_back(root); }
                }
            }
            while (!edges.empty())
            {
                std::vector<Index> group{edges.begin()->first};
                for (size_t k = 0; k < group.size(); ++k)
                {
                    const auto it = edges.find(group[k]);
                    if (it == edges.end()) { continue; }
                    for (auto other : it->second) { if (edges.count(other)) { group.push_back(other); } }
                    edges.erase(it);
                }
                const auto a = group.front();
                if (skin.referenceVertices[a].position == pose.vertices[a].position) { continue; }
                std::sort(group.begin(),group.end());
                group.erase(std::unique(group.begin(),group.end()),group.end());
                if (name == "Dress" && group.size() != 16) { continue; }
                if (name == "Dress") { ++links; } else { ++leaves; }
                for (auto i : group)
                for (auto j : group)
                {
                    const float before = glm::distance(skin.referenceVertices[i].position,skin.referenceVertices[j].position);
                    const float after = glm::distance(pose.vertices[i].position,pose.vertices[j].position);
                    check(std::abs(after-before) < .000001f,"Metal ornament stretched under cloth motion");
                }
            }
        }
        check(links == 24 && leaves == 32,"Missing or incorrectly attached garment ornaments");
        skin.UpdateLocalPose({}, {}, pose.vertices,pose.blockBounds,dirty,nullptr,{}, {},&pose.clothBlocks);
        for (size_t i = 0; i < pose.vertices.size(); ++i)
        { check(pose.vertices[i].position == skin.referenceVertices[i].position, "Residual garment displacement after disable"); }
        for (bool skirt : {false, true})
        {
            binding.Apply(pose,offsets,dirty,1.f,skirt ? .5f : 0.f,skirt ? 0.f : .5f);
            unsigned visible = 0;
            for (size_t s = 0; s < mesh.sections.size(); ++s)
            {
                const auto& section = mesh.sections[s];
                const auto& name = mesh.info.slots[mesh.info.sectionSlots[s]].name;
                const auto channel = skirt ? "Dress" : "DressTrain";
                for (Index i = section.firstVertex; i < section.firstVertex + section.vertexCount; ++i)
                {
                    if (pose.vertices[i].position == skin.referenceVertices[i].position) { continue; }
                    check(name == channel || name == std::string(channel)+"Outline" ||
                          (!skirt && (name == "GoldLeaves" || name == "GoldLeavesOutline")),
                          "Garment weights affected the wrong group");
                    ++visible;
                }
            }
            check(visible > 5000, "Visible garment group did not deform");
            skin.UpdateLocalPose({}, {}, pose.vertices,pose.blockBounds,dirty,nullptr,{}, {},&pose.clothBlocks);
        }

        report << "Dense garment " << g.rest.size() << " points / " << g.triangles.size() << " faces, body "
               << g.bodyTriangles.size() << " faces, median edge " << lengths[lengths.size()/2]*1000.f
               << " mm, " << links << " links / " << leaves << " leaves, max split " << split*1000.f << " mm\n";
    }
}
