#pragma once
#include "Engine/Animation/GarmentOffline.h"
#include "GarmentPaintCases.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <stdexcept>

namespace
{
    void TestGarmentOfflineCases(std::ostringstream& report)
    {
        using namespace MIKU;
        using Vec = glm::vec3;
        using Points = std::vector<Vec>;
        const auto check = [](bool ok, const char* message) {
            if (!ok) { throw std::runtime_error(message); }
        };
        GarmentOffline solver;
        GarmentStats stats;
        Points solved;
        std::string error;
        const auto bind = [&](const GarmentMesh& mesh) {
            if (!solver.Bind(mesh, error)) { throw std::runtime_error(error); }
        };
        const auto step = [&](const GarmentFrame& frame) {
            if (!solver.Step(frame, solved, stats, error)) { throw std::runtime_error(error); }
            check(solved.size() == frame.targets.size() && std::isfinite(stats.residual),
                  "Offline garment returned invalid statistics or a partial frame");
            for (const auto& p : solved)
            { check(std::isfinite(glm::dot(p, p)), "Non-finite offline garment vertex"); }
        };

        // Endpoints are 70 mm from the original cloth on opposite sides. An
        // end-of-step overlap test alone misses this moving obstacle entirely.
        // The two skinny triangles form a + in projection: only edges can hit.
        for (const bool self : {false, true})
        for (const bool edges : {false, true})
        {
            GarmentMesh mesh;
            mesh.rest = edges ? Points{{-.1f,1,-.01f},{-.1f,1,.01f},{.1f,1,0}}
                              : Points{{-.05f,1,0},{.05f,1,0},{0,1,.1f}};
            mesh.mobility = {1, 1, 1};
            mesh.triangles = {{0, 1, 2}};
            const Points wall = edges ? Points{{-.01f,.93f,-.1f},{.01f,.93f,-.1f},{0,.93f,.1f}}
                                      : Points{{-.4f,.93f,-.2f},{.4f,.93f,-.2f},{0,.93f,.5f}};
            if (self)
            {
                mesh.rest.insert(mesh.rest.end(), wall.begin(), wall.end());
                mesh.mobility.insert(mesh.mobility.end(), 3, 0.f);
                mesh.panel.assign(6, 0); // self-contact must work within one panel
                mesh.triangles.push_back({3, 4, 5});
            }
            else
            {
                mesh.bodyRest = wall;
                mesh.bodyTriangles = {{0, 1, 2}};
            }
            bind(mesh);
            GarmentFrame frame;
            frame.targets = mesh.rest;
            frame.body = mesh.bodyRest;
            frame.gravity = Vec(0.f);
            step(frame);
            frame.dt = 1.f / 120.f;
            auto& moving = self ? frame.targets : frame.body;
            for (size_t i = moving.size() - 3; i < moving.size(); ++i) { moving[i].y += .14f; }
            step(frame);
            const auto hits = self ? stats.selfContacts : stats.bodyContacts;
            check(hits && !(self ? stats.bodyContacts : stats.selfContacts), "Missed or misclassified swept contact");
            float height = (std::min)({solved[0].y, solved[1].y, solved[2].y});
            if (edges)
            {
                height = .5f * ((std::min)(solved[0].y, solved[1].y) + solved[2].y);
            }
            check(height > 1.0701f, "A swept primitive crossed the moving obstacle");
            if (self)
            {
                for (int i = 3; i < 6; ++i) { check(solved[i] == frame.targets[i], "Offline cloth moved a pin"); }
            }
            report << "Offline " << (self ? "self" : "body") << (edges ? " edge-edge" : " point-face")
                   << " CCD pairs " << hits << " centre clearance mm " << (height - 1.07f) * 1000.f << '\n';
            frame.dt = 0.f;
            step(frame);
            check(solved == frame.targets && !stats.selfContacts && !stats.bodyContacts && !stats.iterations,
                  "Offline reset left contacts or deformation");

            // Replay the same impact from rest. Disabling swept contact must
            // still detect a final overlap, for both primitive types.
            const auto impact = [&](ClothCollisionSettings settings, float dy) {
                GarmentFrame probe;
                probe.targets = mesh.rest;
                probe.body = mesh.bodyRest;
                probe.gravity = Vec(0.f);
                probe.collision = settings;
                step(probe);
                auto& surface = self ? probe.targets : probe.body;
                for (auto i = surface.size() - 3; i < surface.size(); ++i) { surface[i].y += dy; }
                probe.dt = 1.f / 120.f;
                step(probe);
                return self ? stats.selfContacts : stats.bodyContacts;
            };
            ClothCollisionSettings discrete;
            discrete.continuous = false;
            check(!impact(discrete, .14f), "Offline discrete detection still swept the obstacle");
            check(impact(discrete, .068f) > 0, "Offline discrete detection missed a final overlap");
            ClothCollisionSettings bodyOnly;
            bodyOnly.selfCollision = false;
            check((impact(bodyOnly, .14f) != 0) == !self, "Offline self-contact switch affected the wrong pairs");
            ClothCollisionSettings response;
            response.recovery = 0.f;
            check(impact(response, .14f) > 0, "Zero recovery lost offline contact diagnostics");
            for (int i = 0; i < 3; ++i)
            { check(glm::distance(solved[i], mesh.rest[i]) < 1.e-5f, "Zero recovery still moved the cloth"); }
            if (!edges)
            {
                response.recovery = .5f;
                response.iterations = 32;
                impact(response, .14f);
                const float half = .5f * (.07f + frame.material.thickness);
                check(std::abs(solved[0].y - 1.f - half) < .001f, "Offline contact recovery compounded over sweeps");
            }
            if (edges)
            {
                // Stop 7 mm short. The default 3 mm boxes cannot overlap,
                // but the 12 mm paint must catch the crossing edge interiors.
                mesh.thickness.assign(mesh.rest.size(), -1.f);
                std::fill_n(mesh.thickness.end()-3, 3, .012f);
                bind(mesh);
                frame.targets = mesh.rest;
                frame.body = mesh.bodyRest;
                step(frame);
                for (size_t i = moving.size() - 3; i < moving.size(); ++i) { moving[i].y += .063f; }
                frame.dt = 1.f / 120.f;
                step(frame);
                check((self ? stats.selfContacts : stats.bodyContacts) &&
                      .5f * ((std::min)(solved[0].y, solved[1].y) + solved[2].y) > 1.002f,
                      "Offline edge-edge detection missed the painted thickness");
            }
        }

        // A V-shaped trough lifts a single corner of a vertical sheet.
        // The two contact normals have a negative dot product, so resolving
        // either plane leaves some residual penetration on the other.
        {
            GarmentMesh mesh;
            mesh.rest = {{0,1,0},{0,1.2f,.1f},{0,1.2f,-.1f}};
            mesh.mobility = {1,1,1};
            mesh.triangles = {{0,1,2}};
            mesh.bodyRest = {{0,.93f,-.5f},{0,.93f,.5f},{.4f,1.73f,0},{-.4f,1.73f,0}};
            mesh.bodyTriangles = {{0,1,2},{1,0,3}};
            bind(mesh);
            const auto lift = [&](unsigned iterations) {
                GarmentFrame frame;
                frame.collision.iterations = iterations;
                frame.gravity = Vec(0.f);
                frame.material.warp = frame.material.weft = frame.material.shear = 0.f;
                frame.material.density = 2.f;
                frame.material.friction = 0.f;
                frame.targets = mesh.rest;
                frame.body = mesh.bodyRest;
                step(frame);
                for (auto& p : frame.body) { p.y += .14f; }
                frame.dt = 1.f / 120.f;
                step(frame);
                check(stats.bodyContacts >= 2, "Offline solver missed a side of the trough");
                // Minimum signed distance to the two planes y = y0 +/- 2x.
                return (solved[0].y - frame.body[0].y - 2.f * std::abs(solved[0].x)) / std::sqrt(5.f);
            };
            const float low = lift(1), high = lift(32);
            report << "Offline corner clearance mm at 1/32 iterations " << low * 1000.f << '/' << high * 1000.f << '\n';
            check(high > low + 1.e-4f && high > 0.f && std::abs(high - GarmentMaterial{}.thickness) < 1.e-5f,
                  "Offline collision iterations did not improve contact convergence");
        }

        // Isolate pressure and one-sided chord support from material strain
        // and animation tracking. Only the painted zero-distance point pins.
        {
            GarmentMesh mesh;
            mesh.rest = {{0,1,0},{.1f,1,0},{0,1,.1f}};
            mesh.mobility = {1,1,1};
            mesh.follow = {0,0,0};
            mesh.maxDistance = {0,-1,-1};
            mesh.triangles = {{0,1,2}};
            bind(mesh);
            const auto predict = [&](float span, float support, float air, float separation = 0.f) {
                GarmentFrame frame;
                frame.targets = mesh.rest;
                frame.targets[1].x = span;
                frame.body = mesh.bodyRest;
                frame.gravity = Vec(0.f);
                frame.airVelocity = Vec(2.f, 2.f, 0.f);
                frame.material.warp = frame.material.weft = frame.material.shear = 0.f;
                frame.material.foldSupport = support;
                frame.material.motionAir = air;
                step(frame);
                // Move the unpainted target independently. Follow is zero.
                if (mesh.maxDistance[1] < 0.f) { frame.targets[1] = mesh.rest[1]; }
                for (auto& p : frame.body) { p.y -= separation; }
                frame.dt = 1.f / 120.f;
                step(frame);
                check(solved[0] == mesh.rest[0], "Offline air or chord support displaced a painted pin");
                return solved[1];
            };
            const auto folded = predict(.04f, 0.f, 0.f);
            const auto supported = predict(.04f, .8f, 0.f);
            const auto free = predict(.09f, .8f, 0.f);
            const auto lifted = predict(.09f, .8f, 1.f);
            // Reverse the chord without shortening it enough to trigger the
            // radial term. Only the unilateral axial support can unfold it.
            const auto reversed = predict(-.09f, 0.f, 0.f);
            const auto recovering = predict(-.09f, .8f, 0.f);
            check(std::abs(reversed.x + .09f) < 1.e-6f && recovering.x > reversed.x + .005f && recovering.x < 0.f,
                  "Offline axial support failed to recover a reversed chord smoothly");
            check(std::abs(folded.x - .04f) < 1.e-6f && supported.x > folded.x + .001f && supported.x < .08f,
                  "Offline fold support failed to extend a shortened chord smoothly");
            check(glm::distance(free, Vec(.09f,1,0)) < 1.e-6f && lifted.y > free.y + .0001f,
                  "Offline free hem tracked the clip or ignored relative airflow");
            check(lifted.x > free.x + .00005f, "Offline cloth ignored tangential wind");
            // The skinned triangle centroid is 25 mm below the test point.
            // Moving the skin away must restore both components of airflow.
            mesh.bodyRest = {{-.1f,.975f,-.1f},{.28f,.975f,-.1f},{.09f,.975f,.2f}};
            mesh.bodyTriangles = {{0,1,2}};
            mesh.backstops.resize(3);
            mesh.backstops[1] = {0, Vec(1.f / 3.f), .1f};
            bind(mesh);
            const auto sheltered = predict(.09f, .8f, 1.f);
            const auto exposed = predict(.09f, .8f, 1.f, .1f);
            check(glm::distance(exposed, lifted) < 1.e-6f && sheltered.y > free.y &&
                  sheltered.y < .5f * (free.y + lifted.y) && sheltered.x < .5f * (free.x + lifted.x),
                  "Offline airflow did not follow the skinned shelter patch");
            mesh.maxDistance[1] = .0005f;
            bind(mesh);
            const auto limited = predict(.04f, .8f, 1.f);
            check(glm::distance(limited, folded) <= .000501f, "Offline prediction exceeded painted travel");
            mesh.backstops[1].face = 1;
            check(!solver.Bind(mesh, error), "Offline solver accepted an invalid shelter face");
            report << "Offline chord extension / air lift mm " << (supported.x - folded.x) * 1000.f << '/'
                   << (lifted.y - free.y) * 1000.f << '\n';
        }

        // Turning the UV warp by 90 degrees must exchange the loaded yarn.
        // Keep the world-space geometry, mass and material unchanged.
        const auto elongation = [&](bool verticalWarp) {
            GarmentMesh mesh;
            mesh.rest = {{0,1,0},{.1f,1,0},{0,.9f,0}};
            mesh.triangles = {{0,1,2}};
            mesh.mobility = {0,0,1};
            mesh.uv = {{0,0},{1,0},{0,1}};
            if (!verticalWarp) { std::swap(mesh.uv[1], mesh.uv[2]); }
            bind(mesh);
            GarmentFrame frame;
            frame.targets = mesh.rest;
            frame.material.warp = 10.f;
            frame.material.weft = 800.f;
            frame.material.frequency = 0.f;
            step(frame);
            frame.dt = 1.f / 120.f;
            unsigned iterations = 0;
            for (int i = 0; i < 16; ++i) { step(frame); iterations += stats.iterations; }
            check(iterations && solved[0] == mesh.rest[0] && solved[1] == mesh.rest[1],
                  "PCG did not run or failed to eliminate the fixed boundary");
            const auto result = mesh.rest[2].y - solved[2].y;
            frame.dt = 0.f;
            step(frame);
            frame.dt = 1.f / 120.f;
            for (int i = 0; i < 16; ++i) { step(frame); }
            check(result == mesh.rest[2].y - solved[2].y, "Non-repeatable offline solve after reset");
            return result;
        };
        const float warp = elongation(true), weft = elongation(false);
        check(warp > .0002f && weft >= 0.f && warp > 8.f * weft, "Offline cloth ignored material orientation");
        report << "Offline warp/weft extension mm " << warp * 1000.f << '/' << weft * 1000.f << '\n';

        const auto drop = [&](float stiffness) {
            GarmentMesh mesh;
            mesh.rest = {{-.05f,1,0},{.05f,1,0},{0,1,.1f},{0,1,-.1f}};
            mesh.triangles = {{0,1,2},{1,0,3}};
            mesh.mobility = {0,0,0,1};
            bind(mesh);
            GarmentFrame frame;
            frame.targets = mesh.rest;
            frame.material.bending = stiffness;
            frame.material.frequency = 0.f;
            step(frame);
            frame.dt = 1.f / 120.f;
            for (int i = 0; i < 8; ++i) { step(frame); }
            return mesh.rest[3].y - solved[3].y;
        };
        const float soft = drop(.00001f), stiff = drop(.02f);
        check(soft > .01f && stiff >= 0.f && soft > 3.f * stiff, "Dihedral bending failed to support the fold");
        report << "Offline hinge drop mm " << soft * 1000.f << '/' << stiff * 1000.f << '\n';
        TestGarmentPaint(solver, "Offline", report);
    }
}
