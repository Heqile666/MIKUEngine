#pragma once
#include "Engine/Animation/SkeletalMeshPose.h"
#include "Engine/Animation/TrainCloth.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <ostream>
#include <stdexcept>

namespace MIKU
{
    inline void TestTrainClothSolver(const MeshAsset& mesh, std::ostream& report, MotionSolver solver)
    {
        report << "TrainCloth solver " << MotionSolverNames[static_cast<unsigned>(solver)] << "\n";
        const auto require = [](bool ok, const char* reason)
        {
            if (!ok) { throw std::runtime_error(reason); }
        };
        std::ifstream file(mesh.contentRoot / "Characters/Cinderella/Cinderella-Skeletal.secondarymotion");
        const auto config = nlohmann::json::parse(file).at("train");
        auto tuning = SecondaryMotionSettings{}.train;
        tuning.enabled = true;
        TrainCloth cloth;
        const auto reject = [&](const nlohmann::json& bad)
        {
            bool rejected = false;
            try { cloth.Bind(mesh, bad, tuning, solver); }
            catch (const std::exception&) { rejected = true; }
            require(rejected && !cloth.Active(), "Invalid cloth topology was accepted");
        };
        auto bad = config;
        bad["signature"] = 0u;
        reject(bad);
        bad = config;
        bad["panels"][0]["rows"][0][0] = bad["panels"][0]["rows"][0][1];
        reject(bad);
        bad = config;
        bad["outline"] = bad["surface"];
        reject(bad);
        bad = config;
        bad["floorHeight"] = "invalid";
        reject(bad);

        auto legacy = config;
        for (auto& panel : legacy["panels"]) { panel.erase("midpoints"); }
        cloth.Bind(mesh, legacy, tuning, solver);
        require(cloth.NodeCount() == 285, "Three-column cloth presets must remain valid");
        bad = config;
        bad["panels"][0]["midpoints"] = nlohmann::json::array();
        reject(bad);
        cloth.Bind(mesh, config, tuning, solver);
        require(cloth.NodeCount() == 403, "Unexpected DressTrain proxy size");
        const auto& skin = *mesh.skin;
        bool skirt = false;
        for (std::uint32_t i = 0; i < skin.skeleton.bones.size(); ++i)
        {
            if (!cloth.InfluencedBy(i)) { continue; }
            const auto& name = skin.skeleton.bones[i].name;
            require(name != "hand_r" && name != "foot_l", "Non-cloth island was included");
            skirt |= name.find("dyn_skirt") == 0;
        }
        require(skirt, "Cloth has no skirt influences");

        constexpr float dt = 1.f / 120.f;
        SecondaryMotionDebug debug;
        const auto step = [&](float x, float seconds)
        {
            debug.segments.clear();
            cloth.Step(skin.referenceGlobals, glm::translate(glm::mat4(1.f), glm::vec3(x, 0.f, 0.f)), seconds, {}, &debug);
        };
        step(0.f, 0.f);
        step(0.f, dt);
        const auto rest = debug.segments;
        require(!rest.empty(), "Missing proxy constraints");
        SkeletalMeshPose pose;
        pose.asset = &mesh;
        pose.vertices = skin.referenceVertices;
        pose.blockBounds = skin.referenceBounds;
        std::vector<std::uint32_t> dirty;
        cloth.Apply(pose, dirty, 1.f);
        require(dirty.empty(), "Static train deformed without motion");
        float peak = 0, residual = 0;
        for (int i = 1; i <= 360; ++i)
        {
            const float x = (std::min)(i, 30) * dt;
            step(x, dt);
            require(debug.segments.size() == rest.size(), "Train lost constraints");
            residual = 0;
            for (size_t j = 0; j < rest.size(); ++j)
            {
                const auto& link = debug.segments[j];
                const auto delta = glm::vec3(x, 0, 0);
                const float movement = (std::max)(glm::distance(link.a, rest[j].a + delta),
                                                  glm::distance(link.b, rest[j].b + delta));
                require(std::isfinite(movement) && movement <= tuning.limits.x + .00001f, "Unbounded train displacement");
                if (j == 0) { require(movement < 1.e-5f, "Pinned train edge moved"); }
                residual = (std::max)(residual, movement);
            }
            peak = (std::max)(peak, residual);
            if (i != 36) { continue; }
            cloth.Apply(pose, dirty, 1.f);
            require(!dirty.empty() && dirty.size() < skin.blocks.size() && dirty == pose.clothBlocks,
                    "Incorrect train dirty block union");
            const auto restore = dirty;
            for (const auto iBlock : restore)
            {
                const auto block = skin.blocks[iBlock];
                const auto& box = pose.blockBounds[iBlock];
                for (size_t v = block.first; v < block.first + block.count; ++v)
                {
                    const auto& vertex = pose.vertices[v];
                    require(glm::all(glm::greaterThanEqual(vertex.position, box.minimum)) &&
                            glm::all(glm::lessThanEqual(vertex.position, box.maximum)) &&
                            std::isfinite(glm::length(vertex.normal)) && std::isfinite(glm::length(vertex.tangent)) &&
                            vertex.tangent.w == skin.referenceVertices[v].tangent.w, "Invalid cloth basis or bounds");
                }
            }
            skin.UpdateLocalPose({}, {}, pose.vertices, pose.blockBounds, dirty, nullptr, {}, {}, &pose.clothBlocks);
            require(dirty == restore, "Previous cloth blocks were not restored");
            for (const auto iBlock : restore)
            {
                const auto block = skin.blocks[iBlock];
                for (size_t v = block.first; v < block.first + block.count; ++v)
                {
                    const auto& a = pose.vertices[v];
                    const auto& b = skin.referenceVertices[v];
                    require(a.position == b.position && a.normal == b.normal && a.tangent == b.tangent,
                            "Cloth offset leaked into the next skinning pass");
                }
            }
        }
        require(peak > .0001f && residual < .0002f, "Proxy failed to respond or settle after stop");
        report << "Cinderella proxy: " << cloth.NodeCount() << " nodes, " << rest.size()
               << " distance links, 1 m/s stop peak/residual (mm)=" << peak * 1000.f << "/" << residual * 1000.f
               << ", restored blocks=" << dirty.size() << ", invalid topology checks OK\n";

        // Lift the reference dress by 14 cm and return with zero endpoint velocity.
        // Subtract the anchor path to isolate the cloth motion from the jump.
        tuning.frequency = 2.1f;
        tuning.damping = .36f;
        tuning.gain = 1.25f;
        tuning.limits = {.13f, .008f, .025f};
        cloth.Bind(mesh, config, tuning, solver);
        step(0.f, 0.f);
        float lag = 0.f, lift = 0.f, rebound = 0.f, lateral = 0.f;
        float opening = 0.f, closing = 0.f;
        // In each proxy row take the central particle (end of its horizontal
        // edge). Each new row adds one vertical per column and three links
        // per cell. Verify the indexing against the vertical links below.
        struct StripSample
        {
            size_t top, mid, tip;
            float midPeak = 0.f, tipPeak = 0.f, bendPeak = 0.f;
            int midTime = 0, tipTime = 0;
        };
        std::vector<StripSample> strips;
        size_t firstEdge = 0;
        for (const auto& panel : config.at("panels"))
        {
            const size_t rows = panel.at("rows").size(), cols = panel.contains("midpoints") ? 5 : 3;
            const size_t stride = 4 * cols - 3;
            const auto centerEdge = [&](size_t row) {
                return firstEdge + (row ? cols - 1 + (row - 1) * stride + 1 + 4 * (cols / 2 - 1) : cols / 2 - 1);
            };
            for (size_t row = 1; row < rows; ++row)
            {
                const auto vertical = centerEdge(row) + 1;
                require(vertical < rest.size() && rest[vertical].a == rest[centerEdge(row - 1)].b &&
                        rest[vertical].b == rest[centerEdge(row)].b, "Cloth debug links lost strip centerline");
            }
            strips.push_back({centerEdge(0), centerEdge(rows / 2), centerEdge(rows - 1)});
            firstEdge += cols - 1 + (rows - 1) * stride;
        }
        require(strips.size() == 10 && firstEdge == rest.size(), "Missing cloth shape samples");
        // Distance from the middle to the waist-to-hem chord is invariant
        // under rigid motion. Subtract the original fold before comparing.
        const auto bow = [](const auto& links, const StripSample& strip) {
            const auto top = links[strip.top].b;
            const auto chord = links[strip.tip].b - top;
            return glm::length(glm::cross(links[strip.mid].b - top, glm::normalize(chord)));
        };
        for (int i = 1; i <= 400; ++i)
        {
            const float y = i < 60 ? .07f * (1.f - std::cos(i * (6.2831853f / 60.f))) : 0.f;
            const glm::vec3 travel{0.f, y, 0.f};
            debug.segments.clear();
            cloth.Step(skin.referenceGlobals, glm::translate(glm::mat4(1.f), travel), dt, {}, &debug);
            require(debug.segments.size() == rest.size(), "Jump lost cloth constraints");
            for (auto& strip : strips)
            {
                if (i > 120) { break; }
                const float bend = std::abs(bow(debug.segments, strip) - bow(rest, strip));
                require(std::isfinite(bend), "Invalid cloth chord");
                strip.bendPeak = (std::max)(strip.bendPeak, bend);
                if (i < 20 || i > 85) { continue; }
                const auto tip = rest[strip.tip].b;
                const auto outward = glm::normalize(glm::vec3(tip.x, 0.f, tip.z));
                const float mid = glm::dot(debug.segments[strip.mid].b - rest[strip.mid].b, outward);
                const float hemOut = glm::dot(debug.segments[strip.tip].b - tip, outward);
                if (mid > strip.midPeak) { strip.midPeak = mid; strip.midTime = i; }
                if (hemOut > strip.tipPeak) { strip.tipPeak = hemOut; strip.tipTime = i; }
            }
            residual = 0.f;
            float radialSum = 0.f;
            size_t samples = 0;
            for (size_t j = 0; j < rest.size(); ++j)
            {
                const auto change = debug.segments[j].a - (rest[j].a + travel);
                const float distance = glm::length(change);
                require(std::isfinite(distance) && distance <= tuning.limits.x + .00001f, "Unbounded jump response");
                if (j == 0) { require(distance < .00001f, "Jump displaced pinned waist"); }
                if (rest[j].a.y >= .4f) { continue; }
                const glm::vec2 radial(rest[j].a.x, rest[j].a.z);
                if (glm::length(radial) > .05f)
                {
                    radialSum += glm::dot(glm::normalize(radial), glm::vec2(change.x, change.z));
                    ++samples;
                }
                if (i <= 20) { lag = (std::max)(lag, -change.y); }
                if (i > 20 && i < 60) { lift = (std::max)(lift, change.y); }
                if (i > 65 && i < 120) { rebound = (std::max)(rebound, distance); }
                lateral = (std::max)(lateral, glm::length(glm::vec2(change.x, change.z)));
                residual = (std::max)(residual, distance);
            }
            require(samples != 0, "Missing dress hem samples");
            const float flare = radialSum / float(samples);
            if (i > 20 && i <= 70) { opening = (std::max)(opening, flare); }
            if (i > 70 && i < 130) { closing = (std::max)(closing, opening - flare); }
        }
        report << "DressTrain 14 cm hop: hem lag/lift/rebound/lateral/residual (mm)="
               << lag * 1000.f << "/" << lift * 1000.f << "/" << rebound * 1000.f << "/"
               << lateral * 1000.f << "/" << residual * 1000.f
               << ", mean flare/recovery (mm)=" << opening * 1000.f << "/" << closing * 1000.f << "\n";
        require(lag > .002f && lift > .006f && rebound > .002f && lateral > .002f,
                "Hem must lag, lift, flare and continue swinging after landing");
        require(residual < .0003f, "Hem failed to settle after jumping");
        require(opening > .010f && closing > .005f, "Hem must open radially under compression and recover");
        float meanBow = 0.f, meanDelay = 0.f;
        int lagging = 0, sampled = 0;
        for (const auto& strip : strips)
        {
            meanBow += strip.bendPeak / float(strips.size());
            if (!strip.midTime || !strip.tipTime) { continue; }
            meanDelay += float(strip.tipTime - strip.midTime) * dt;
            lagging += strip.tipTime > strip.midTime ? 1 : 0;
            ++sampled;
        }
        require(sampled > 0, "No outward cloth peaks");
        report << "DressTrain shape: mean peak added bow (mm)=" << meanBow * 1000.f
               << ", mean tip delay (ms)=" << meanDelay * 1000.f / float(sampled)
               << ", lagging panels=" << lagging << "/" << sampled << "\n";
        require(meanBow > .001f && sampled >= 8, "Dress panels lost curvature or radial response");
        if (solver != MotionSolver::Legacy)
        {
            require(meanBow > .025f && meanDelay / float(sampled) > .035f && lagging >= 8,
                    "Thin-shell panels lost the bend or propagation of the outward wave");
        }

        // A support plane directly below one hem particle must stop penetration
        // while the fabric continues to slide sideways across it.
        const size_t hem = std::min_element(rest.begin(), rest.end(), [](const auto& a, const auto& b) {
            return a.a.y < b.a.y;
        }) - rest.begin();
        const auto center = rest[hem].a - glm::vec3(0.f, .05f, 0.f);
        const auto local = glm::vec3(glm::inverse(skin.referenceGlobals[0]) * glm::vec4(center, 1.f));
        const std::vector<MotionCollider> support{{0, 0, local, local, .05f - tuning.limits.y, 2}};
        step(0.f, 0.f);
        float slide = 0.f;
        float reaction = 0.f;
        for (int i = 1; i <= 24; ++i)
        {
            const auto travel = glm::vec3(.6f, 1.f, 0.f) * (.5f * 9.81f * dt * dt * float(i * i));
            debug.segments.clear();
            cloth.Step(skin.referenceGlobals, glm::translate(glm::mat4(1.f), travel), dt, support, &debug);
            require(debug.segments.size() == rest.size(), "Contact lost cloth constraints");
            const auto change = debug.segments[hem].a - rest[hem].a - travel;
            if (solver == MotionSolver::Legacy) { require(change.y > -.00005f, "Hem penetrated support plane"); }
            else
            {
                const auto position = debug.segments[hem].a - travel;
                require(glm::distance(position, center) >= .04995f, "Hem penetrated support sphere");
            }
            const auto impulse = cloth.ContactReaction(0);
            require(std::isfinite(glm::length(impulse)), "Non-finite capsule reaction");
            reaction = (std::max)(reaction, -impulse.y);
            if (debug.segments[hem].hit) { slide = (std::max)(slide, std::abs(change.x)); }
        }
        require(slide > .001f, "Contact pinned the hem instead of allowing it to slide");
        require(reaction > 1.e-7f && cloth.ContactReaction(UINT32_MAX) == glm::vec3{},
                "Missing or misdirected cloth contact reaction");
        step(0.f, 0.f);
        require(cloth.ContactReaction(0) == glm::vec3{}, "Seek kept a stale capsule reaction");
        report << "DressTrain contact: tangential travel (mm)=" << slide * 1000.f
               << ", reaction (mm)=" << reaction * 1000.f << "\n";
        if (solver != MotionSolver::Legacy)
        {
            auto fitted = support;
            fitted.front().radius += .008f;
            const glm::mat4 identity(1.f);
            cloth.Step(skin.referenceGlobals, identity, 0.f, fitted, nullptr);
            for (int i = 0; i < 10; ++i)
            {
                cloth.Step(skin.referenceGlobals, identity, dt, fitted, nullptr);
                require(glm::length(cloth.ContactReaction(0)) < .00001f,
                        "Pre-existing capsule overlap applied pressure at rest");
            }
            const auto move = glm::vec3(glm::inverse(skin.referenceGlobals[0]) * glm::vec4(0.f, .002f, 0.f, 0.f));
            fitted.front().offsetA += move;
            fitted.front().offsetB += move;
            debug.segments.clear();
            cloth.Step(skin.referenceGlobals, identity, dt, fitted, &debug);
            require(debug.segments.size() == rest.size() && debug.segments[hem].a.y >= rest[hem].a.y + .0019f &&
                    cloth.ContactReaction(0).y < -.00005f, "Moving contact did not react after fitting");
            report << "DressTrain moving capsule: 8 mm initial overlap at rest, 2 mm push, reaction (mm)="
                   << -cloth.ContactReaction(0).y * 1000.f << "\n";
        }

        // Seek directly to a pose whose hanging hem would penetrate the floor.
        // Check detail corners on the reset frame, before any time has passed.
        auto grounded = config;
        const float floor = rest[hem].a.y + .035f;
        grounded["floorHeight"] = floor;
        cloth.Bind(mesh, grounded, tuning, solver);
        step(0.f, 0.f);
        cloth.Apply(pose, dirty, 1.f);
        size_t lifted = 0;
        for (const auto block : pose.clothBlocks)
        {
            const auto range = skin.blocks[block];
            for (size_t v = range.first; v < range.first + range.count; ++v)
            {
                const auto& before = skin.referenceVertices[v].position;
                const auto& after = pose.vertices[v].position;
                if (before.y >= floor || after == before) { continue; }
                require(after.y >= floor - 1.e-5f && glm::distance(before, after) < tuning.limits.x + 1.e-5f,
                        "Seeded hem contact failed to support the rendered detail");
                ++lifted;
            }
        }
        require(lifted > 0, "Seeded floor did not affect the hem");
        step(0.f, dt);
        require(debug.segments.size() == rest.size() && debug.segments[hem].a.y >= floor - 1.e-5f &&
                debug.segments[hem].a.y < floor + .012f, "Seeded floor contact injected an impulse");
        for (int i = 0; i < 60; ++i) { step(0.f, dt); }
        require(debug.segments[hem].a.y >= floor - 1.e-5f, "Hem fell through the local floor");
        report << "DressTrain local floor: " << lifted << " supported detail corners on seek\n";
    }

    inline void TestTrainClothCases(const MeshAsset& mesh, std::ostream& report)
    {
        for (const auto solver : {MotionSolver::Legacy, MotionSolver::XPBD, MotionSolver::VBD})
        { TestTrainClothSolver(mesh, report, solver); }
    }
}
