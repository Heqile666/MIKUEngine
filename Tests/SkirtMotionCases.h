#pragma once
#include "Engine/Animation/SecondaryMotionBinding.h"
#include "Engine/AssetManagement/MeshAsset.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <glm/gtc/matrix_transform.hpp>
#include <ostream>
#include <set>
#include <stdexcept>

namespace MIKU
{
    inline void TestCinderellaSkirtCases(const MeshAsset& mesh, std::ostream& report)
    {
        const auto check = [](bool ok, const char* why)
        { if (!ok) { throw std::runtime_error(why); } };
        const auto& skin = *mesh.skin;
        SecondaryMotionSettings controls;
        controls.asset = "Characters/Cinderella/Cinderella-Skeletal.secondarymotion";
        controls.enabled = controls.train.enabled = true;
        controls.skirt.frequency = 2.45f;
        controls.skirt.damping = .45f;
        controls.skirt.gain = .77f;
        SecondaryMotionBinding binding;
        SecondaryMotionDebug debug;

        // Isolate one existing distal track to exercise Auto protection past
        // the old two-row grid. No key is created or written to disk.
        AnimationClip authored;
        const std::string key = "Characters/Cinderella/Animations/Showcase.anim";
        check(authored.Load(mesh.contentRoot / key), "Missing Cinderella skirt test clip");
        auto& tracks = authored.tracks;
        tracks.erase(std::remove_if(tracks.begin(), tracks.end(), [](const BoneTrack& track) {
            return track.bone != "dyn_skirt7_04_f";
        }), tracks.end());
        const auto clip = CompiledAnimation::Build(authored, mesh.info.boneNames);
        check(clip && tracks.size() == 1, "Missing authored final skirt joint");
        binding.Load(mesh, controls, key, clip.get(), debug);
        check(debug.skirtColumns == 0 && debug.trainNodes, "Auto must protect the keyed hem independently");
        binding.Load(mesh, controls, "", nullptr, debug);
        const auto& rig = binding.skirt;
        check(debug.trainNodes && rig.columns == 9 && rig.joints.size() == 25 && rig.nodes.size() == 30,
              "Cinderella skirt lost a strip or overlaps the train");
        for (const auto joint : rig.joints)
        { check(!binding.train.InfluencedBy(joint), "Cinderella skirt owns a train bone"); }
        const auto count = [&](SkirtRig::Kind kind) {
            return std::count_if(rig.edges.begin(), rig.edges.end(),
                                 [kind](const SkirtRig::Edge& edge) { return edge.kind == kind; });
        };
        check(count(SkirtRig::Kind::Stretch) == 21 && count(SkirtRig::Kind::Bend) == 12 &&
              count(SkirtRig::Kind::Horizontal) == 2 && count(SkirtRig::Kind::Shear) == 4,
              "Unexpected seams or degrees of freedom on the Cinderella skirt");
        std::ifstream file(mesh.contentRoot / controls.asset);
        const auto preset = nlohmann::json::parse(file).at("skirt");
        const auto invalid = [&](nlohmann::json altered) {
            SkirtRig broken;
            try { broken.Load(altered, skin); } catch (const std::exception&) { return true; }
            return false;
        };
        auto malformed = preset;
        malformed["rows"][2][3] = nullptr;
        check(invalid(malformed), "Allowed a gap in a skirt column");
        malformed = preset;
        malformed["links"][1].push_back(4u);
        check(invalid(malformed), "Allowed a seam to a missing skirt particle");
        malformed = preset;
        malformed["rows"][4][4]["tip"] = {0, 0, 0};
        check(invalid(malformed), "Accepted a zero-length hem");

        // A vertical root excursion alone must produce relative joint motion
        // below the waist, including on the weighted final bone of each strip.
        std::vector<glm::mat4> globals;
        skin.ComputeGlobals(skin.ComposePose({}, {}, false), globals);
        std::vector<BonePose> offsets(globals.size());
        for (unsigned iterations : {2u, 5u})
        {
            SkirtMotionSolver solver;
            std::vector<float> peak(rig.nodes.size());
            float stopped = 0.f;
            for (int frame = 0; frame <= 480; ++frame)
            {
                const float t = float((std::min)(frame, 60)) / 60.f;
                const float y = .09f * (1.f - std::cos(glm::two_pi<float>() * t));
                const auto transform = glm::translate(glm::mat4(1.f), glm::vec3(0.f, y, 0.f));
                std::fill(offsets.begin(), offsets.end(), BonePose{});
                solver.Step(rig, binding.rig.colliders, skin, globals, transform,
                            frame ? 1.f / 120.f : 0.f, iterations, offsets, nullptr);
                for (std::size_t i = rig.columns; i < rig.nodes.size(); ++i)
                {
                    const auto& node = rig.nodes[i];
                    const auto joint = rig.nodes[node.parent].joint;
                    const auto q = offsets[joint].rotation;
                    const float angle = 2.f * std::atan2(glm::length(glm::vec3(q.x, q.y, q.z)), std::abs(q.w));
                    check(std::isfinite(angle) && angle <= rig.tuning.limits.x + .0001f, "Invalid skirt rotation");
                    peak[i] = (std::max)(peak[i], angle);
                    if (frame > 456) { stopped = (std::max)(stopped, angle); }
                }
            }
            float weakest = 10.f;
            for (std::size_t i = rig.columns; i < rig.nodes.size(); ++i)
            {
                if (rig.nodes[i].row >= 2) { weakest = (std::min)(weakest, peak[i]); }
            }
            report << "Cinderella skirt " << iterations << " iterations, minimum peak distal bend (deg)="
                   << glm::degrees(weakest) << ", settled (deg)=" << glm::degrees(stopped) << '\n';
            check(weakest > .003f && stopped < .002f, "Cinderella skirt stayed rigid or did not settle");
        }
    }

    // Count intersecting garment triangles once, even when they cross several skin triangles.
    // Exclude coplanar faces, edge contacts, outlines and cloth-to-cloth contacts.
    inline void TestSkirtSurfaces(const MeshAsset& mesh, const SecondaryMotionBinding& binding, std::ostream& report)
    {
        using V = glm::vec3;
        struct Face { unsigned first; float weight; };
        struct Triangle { V p[3], lo, hi; float weight; };
        struct Result { unsigned crossed = 0, strong = 0; };
        const auto& skin = *mesh.skin;
        const auto& rig = binding.skirt;
        const auto n = skin.skeleton.bones.size();
        std::vector<bool> skirt(n), leg(n);
        for (const auto i : rig.joints) { skirt[i] = true; }
        for (std::size_t i = 0; i < n; ++i)
        {
            const auto& name = skin.skeleton.bones[i].name;
            leg[i] = name.find("足") != std::string::npos || name.find("ひざ") != std::string::npos;
        }
        std::vector<Face> cloth, body;
        for (std::size_t s = 0; s < mesh.sections.size(); ++s)
        {
            const auto& section = mesh.sections[s];
            if (section.outlineOnly) { continue; }
            const bool skinSlot = mesh.info.slots[mesh.info.sectionSlots[s]].name == "Body";
            for (unsigned i = section.firstVertex; i + 2 < section.firstVertex + section.vertexCount; i += 3)
            {
                float a = 0.f, b = 0.f;
                for (unsigned k = i; k < i + 3; ++k)
                {
                    const auto& influences = skin.influences[k];
                    for (int slot = 0; slot < 4; ++slot)
                    {
                        const float w = influences.weights[slot] / 3.f;
                        if (w <= 0.f) { continue; }
                        if (skirt[influences.joints[slot]]) { a += w; }
                        if (leg[influences.joints[slot]]) { b += w; }
                    }
                }
                if (a > 0.f) { cloth.push_back({i, a}); }
                else if (b > 0.f && skinSlot) { body.push_back({i, b}); }
            }
        }
        if (cloth.empty() || body.empty()) { throw std::runtime_error("Missing skirt or leg surface"); }
        std::set<std::array<float, 3>> bodyPoints;
        const auto point = [&](unsigned i) {
            const auto p = skin.referenceVertices[i].position;
            return std::array<float, 3>{p.x, p.y, p.z};
        };
        for (auto f : body) { for (unsigned k = 0; k < 3; ++k) { bodyPoints.insert(point(f.first + k)); } }
        for (auto f : cloth)
        {
            for (unsigned k = 0; k < 3; ++k)
            { if (bodyPoints.count(point(f.first + k))) { throw std::runtime_error("Shared skirt/skin corner"); } }
        }

        const auto pierces = [](const Triangle& t, V a, V b) {
            const V e = t.p[1] - t.p[0], f = t.p[2] - t.p[0], d = b - a, p = glm::cross(d, f);
            const float det = glm::dot(e, p);
            if (std::abs(det) < 1.e-14f) { return false; }
            const V offset = a - t.p[0], h = glm::cross(offset, e);
            const float u = glm::dot(offset, p) / det, v = glm::dot(d, h) / det, x = glm::dot(f, h) / det;
            return u > 1.e-5f && v > 1.e-5f && u + v < 1.f - 1.e-5f && x > 1.e-5f && x < 1.f - 1.e-5f;
        };
        const auto crosses = [&](const Triangle& t, const Triangle& s) {
            if (glm::any(glm::lessThan(t.hi, s.lo)) || glm::any(glm::lessThan(s.hi, t.lo))) { return false; }
            for (int k = 0; k < 3; ++k)
            {
                if (pierces(t, s.p[k], s.p[(k + 1) % 3]) || pierces(s, t.p[k], t.p[(k + 1) % 3])) { return true; }
            }
            return false;
        };
        std::vector<BonePose> previous;
        std::vector<SceneVertex> vertices;
        std::vector<MeshSkinning::Bounds> bounds;
        std::vector<std::uint32_t> dirty;
        const auto measure = [&](const std::vector<BonePose>& pose) {
            skin.UpdateLocalPose(previous, pose, vertices, bounds, dirty);
            previous = pose;
            const auto triangle = [&](Face face) {
                const unsigned i = face.first;
                const V a = vertices[i].position, b = vertices[i + 1].position, c = vertices[i + 2].position;
                return Triangle{{a, b, c}, glm::min(glm::min(a, b), c), glm::max(glm::max(a, b), c), face.weight};
            };
            std::vector<Triangle> legs;
            for (const auto f : body) { legs.push_back(triangle(f)); }
            Result result;
            for (const auto f : cloth)
            {
                const auto t = triangle(f);
                bool hit = false;
                for (const auto& s : legs)
                {
                    if (!crosses(t, s)) { continue; }
                    hit = true;
                    if (s.weight >= .5f && t.weight >= .5f) { ++result.strong; break; }
                }
                if (hit) { ++result.crossed; }
            }
            return result;
        };
        report << "PMX triangles, skirt=" << cloth.size() << " body leg=" << body.size() << " shared corners=0\n";
        for (bool wave : {false, true})
        {
            const std::string name = wave ? "Wave" : "WeightShift";
            AnimationClip raw;
            if (!raw.Load(mesh.contentRoot / "Animations" / (name + ".anim"))) { throw std::runtime_error(name); }
            const auto clip = CompiledAnimation::Build(raw, mesh.info.boneNames);
            if (!clip) { throw std::runtime_error("Cannot bind skirt test animation"); }
            AnimationSampler sampler;
            SkirtMotionSolver solver;
            std::vector<BonePose> sampled, offsets(n);
            std::vector<glm::mat4> globals;
            for (int step = 0; step <= (wave ? 36 : 120); ++step)
            {
                if (!sampler.Sample(*clip, step / 120.f, sampled)) { throw std::runtime_error("Cannot sample skirt clip"); }
                auto local = skin.ComposePose(sampled, {}, clip->HasBakedConstraints());
                skin.ComputeGlobals(local, globals);
                std::fill(offsets.begin(), offsets.end(), BonePose{});
                solver.Step(rig, binding.rig.colliders, skin, globals, glm::mat4(1.f), step ? 1.f / 120.f : 0.f, 5, offsets, nullptr);
                if (step != 36 && (wave || (step != 2 && step != 60 && step != 84 && step != 96 && step != 120))) { continue; }
                const auto original = measure(local);
                const float weight = (std::min)(1.f, step / 12.f);
                for (const auto i : rig.joints)
                { local[i].rotation *= glm::slerp(glm::quat(1.f, 0.f, 0.f, 0.f), offsets[i].rotation, weight); }
                const auto solved = measure(local);
                report << name << " step " << step << " skin crossings off/on=" << original.crossed << '/' << solved.crossed
                       << " strong=" << original.strong << '/' << solved.strong << '\n';
                if (solved.strong || (wave ? solved.crossed != original.crossed : solved.crossed >= original.crossed))
                { throw std::runtime_error("Skirt/leg intersection regression"); }
            }
        }
    }

    // Uses real PMX bind transforms and colliders, independent of a view or renderer.
    inline void TestSkirtMotionCases(const MeshAsset& mesh, std::ostream& report)
    {
        const auto check = [](bool ok, const char* what)
        { if (!ok) { throw std::runtime_error(what); } };
        const auto& skin = *mesh.skin;
        SecondaryMotionSettings controls;
        controls.asset = "Characters/BreathYou/BreathYou-Skeletal.secondarymotion";
        controls.enabled = true;
        SecondaryMotionBinding binding;
        SecondaryMotionDebug debug;
        binding.Load(mesh, controls, "", nullptr, debug);
        const auto& rig = binding.skirt;
        const auto& colliders = binding.rig.colliders;
        check(rig.columns == 16 && rig.joints.size() == 80, "Missing PMX skirt columns or endpoints");
        using Kind = SkirtRig::Kind;
        const auto count = [](const SkirtRig& net, Kind kind)
        {
            return std::count_if(net.edges.begin(), net.edges.end(),
                                 [kind](const SkirtRig::Edge& edge) { return edge.kind == kind; });
        };
        check(count(rig, Kind::Stretch) == 64 && count(rig, Kind::Horizontal) == 64 &&
              count(rig, Kind::Shear) == 128 && count(rig, Kind::Bend) == 48, "Broken PMX skirt network");
        check(std::count_if(colliders.begin(), colliders.end(), [&](const MotionCollider& c) { return (c.mask & rig.mask) != 0; }) == 6,
              "Missing PMX hip and leg capsules");

        // A split in the hem must also remove both diagonal braces across it.
        std::ifstream file(mesh.contentRoot / controls.asset);
        auto preset = nlohmann::json::parse(file).at("skirt");
        preset.at("links").back().erase(15);
        SkirtRig split;
        split.Load(preset, skin);
        check(count(split, Kind::Horizontal) == 63 && count(split, Kind::Shear) == 126,
              "Open skirt seam was stitched shut");
        preset.at("rows").back().front() = preset.at("rows").front().front();
        bool rejected = false;
        try { split.Load(preset, skin); } catch (const std::exception&) { rejected = true; }
        check(rejected, "Accepted a skirt with repeated joints");
        TestSkirtSurfaces(mesh, binding, report);

        for (unsigned iterations : {5u, 2u})
        {
            SkirtMotionSolver solver;
            std::vector<BonePose> offsets(skin.skeleton.bones.size());
            std::vector<glm::mat4> globals, result;
            float maxDelta = 0.f, maxStretch = 0.f, maxPenetration = 0.f, settled = 0.f;
            bool contact = false;
            const auto width = rig.columns;
            for (int step = 0; step <= 540; ++step)
            {
                const float t = step < 240 ? float(step) / 240.f : 0.f;
                const float cycle = std::sin(glm::two_pi<float>() * t);
                auto local = skin.ComposePose({}, {{"左足", {-28.f * cycle, 0, 0}}, {"左ひざ", {45.f * cycle, 0, 0}}}, false);
                skin.ComputeGlobals(local, globals);
                const glm::mat4 transform = glm::rotate(glm::mat4(1.f), 1.5f * cycle, glm::vec3(0, 1, 0));
                std::fill(offsets.begin(), offsets.end(), BonePose{});
                debug.segments.clear();
                solver.Step(rig, colliders, skin, globals, transform, step ? 1.f / 120.f : 0.f, iterations, offsets, &debug);
                for (const auto joint : rig.joints) { local[joint].rotation *= offsets[joint].rotation; }
                skin.ComputeGlobals(local, result);
                if (step)
                {
                    check(debug.segments.size() == 128, "Missing vertical or horizontal skirt guides");
                    for (const auto& segment : debug.segments) { contact |= segment.hit; }
                }
                for (std::size_t i = 0; i < rig.joints.size(); ++i)
                {
                    const auto j = rig.joints[i];
                    const float delta = glm::distance(result[j][3], globals[j][3]);
                    check(std::isfinite(delta), "Non-finite skirt pose");
                    if (!step || i < width) { check(delta < .000001f, "Moved pinned waist or initial pose"); }
                    if (i < width) { continue; }
                    maxDelta = (std::max)(maxDelta, delta);
                    if (step >= 515) { settled = (std::max)(settled, delta); }
                    const auto parent = rig.joints[i - width];
                    maxStretch = (std::max)(maxStretch, std::abs(glm::distance(result[parent][3], result[j][3]) -
                                                                glm::distance(globals[parent][3], globals[j][3])));
                    const glm::vec3 tip(result[j][3]);
                    for (const auto& c : colliders)
                    {
                        if (!(c.mask & rig.mask)) { continue; }
                        const glm::vec3 a(globals[c.a] * glm::vec4(c.offsetA, 1.f));
                        const glm::vec3 b(globals[c.b] * glm::vec4(c.offsetB, 1.f));
                        const glm::vec3 line = b - a;
                        const float u = glm::clamp(glm::dot(tip - a, line) / (std::max)(glm::dot(line, line), 1.e-12f), 0.f, 1.f);
                        maxPenetration = (std::max)(maxPenetration, c.radius + rig.tuning.limits.y - glm::distance(tip, a + u * line));
                    }
                }
            }
            check(contact && maxDelta > .01f && maxDelta < .1f && maxStretch < .00001f &&
                  settled < .00025f && maxPenetration < .0002f, "Skirt constraints or stopping response failed");
            report << "Skirt " << iterations << " iterations, knee + turn (mm), peak=" << maxDelta * 1000.f
                   << ", max bone stretch=" << maxStretch * 1000.f << ", max capsule penetration="
                   << maxPenetration * 1000.f << ", stopped=" << settled * 1000.f << '\n';
        }
    }
}
