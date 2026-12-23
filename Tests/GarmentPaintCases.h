#pragma once
#include "Engine/Animation/GarmentData.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace
{
    // Identical isolated samples for both solvers. Disable yarn forces so
    // neighbouring points can reach different travel and contact limits.
    template<class Solver>
    void TestGarmentPaint(Solver& solver, const char* name, std::ostringstream& report)
    {
        using namespace MIKU;
        const auto check = [&](bool ok, const std::string& why) {
            if (!ok) { throw std::runtime_error(std::string(name) + " cloth paint: " + why); }
        };
        GarmentMesh mesh;
        for (unsigned panel = 0; panel < 4; ++panel)
        {
            const float x = float(panel);
            mesh.rest.insert(mesh.rest.end(), {{x,.62f,0.f}, {x,.62f,.09f}, {x+.09f,.62f,0.f}});
            mesh.panel.insert(mesh.panel.end(), 3, panel);
            mesh.mobility.insert(mesh.mobility.end(), 3, 1.f);
            mesh.triangles.emplace_back(3*panel, 3*panel+1, 3*panel+2);
        }
        mesh.mobility[7] = .5f;
        mesh.bodyRest = {{-.2f,.60f,-.2f},{-.2f,.60f,.45f},{.45f,.60f,-.2f}};
        mesh.bodyTriangles = {{0,1,2}};
        for (const auto& p : mesh.bodyRest) { mesh.rest.push_back(p + glm::vec3(1.f,0.f,0.f)); }
        mesh.panel.insert(mesh.panel.end(), 3, 4);
        mesh.mobility.insert(mesh.mobility.end(), 3, 0.f);
        mesh.triangles.emplace_back(12,13,14);

        GarmentFrame frame;
        frame.targets = mesh.rest;
        frame.body = mesh.bodyRest;
        auto& m = frame.material;
        m.warp = m.weft = m.shear = m.bending = m.frequency = 0.f;
        m.floor = .594f;
        GarmentStats stats;
        std::vector<glm::vec3> solved;
        std::string error;
        const auto drop = [&] {
            check(solver.Bind(mesh, error), error);
            unsigned body = 0, self = 0;
            for (int k = 0; k <= 36; ++k)
            {
                frame.dt = k ? 1.f/120.f : 0.f;
                check(solver.Step(frame, solved, stats, error), error);
                body += stats.bodyContacts;
                self += stats.selfContacts;
                if (!mesh.maxDistance.empty() && mesh.maxDistance[8] == 0.f)
                {
                    check(solved[8] == frame.targets[8] && glm::distance(solved[6], frame.targets[6]) <= .00401f &&
                          glm::distance(solved[7], frame.targets[7]) <= .00201f, "exceeded painted travel or moved a pin");
                }
            }
            check(body && self, "missing body or self contact");
        };
        drop();
        const auto baseline = solved;
        mesh.maxDistance.assign(mesh.rest.size(), -1.f);
        mesh.thickness.assign(mesh.rest.size(), -1.f);
        drop();
        for (size_t i = 0; i < solved.size(); ++i)
        { check(glm::distance(solved[i], baseline[i]) < 1.e-5f, "inherit sentinel changed unpainted motion"); }

        std::fill_n(mesh.thickness.begin(), 3, .011f); // Falling onto the body.
        std::fill_n(mesh.thickness.begin()+12, 3, .014f); // A pinned sheet under unpainted cloth.
        mesh.maxDistance[6] = mesh.maxDistance[7] = .004f;
        mesh.maxDistance[8] = 0.f;
        mesh.thickness[9] = .013f;
        mesh.thickness[11] = .001f;
        drop();
        check(std::abs(solved[0].y-.611f) < .001f && std::abs(solved[3].y-.614f) < .001f,
              "body or self collision ignored the painted gap");
        check(std::abs(solved[6].y-.616f) < .0001f && std::abs(solved[7].y-.618f) < .0001f,
              "travel mask lost mobility scaling");
        check(std::abs(solved[9].y-.607f) < .0001f && std::abs(solved[10].y-.597f) < .0001f &&
              std::abs(solved[11].y-.595f) < .0001f, "floor lost local thickness or material fallback");
        report << name << " paint body/self gap mm " << (solved[0].y-.60f)*1000.f << '/'
               << (solved[3].y-.60f)*1000.f << ", travel mm " << (.62f-solved[6].y)*1000.f << '/'
               << (.62f-solved[7].y)*1000.f << '/' << (.62f-solved[8].y)*1000.f << '\n';
        for (auto* values : {&mesh.maxDistance, &mesh.thickness})
        {
            const auto original = *values;
            values->pop_back();
            check(!solver.Bind(mesh, error) && !error.empty(), "accepted incomplete paint channel");
            *values = original;
            for (float invalid : {-.01f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity(),
                                  values == &mesh.maxDistance ? .481f : .051f})
            {
                values->front() = invalid;
                check(!solver.Bind(mesh, error) && !error.empty(), "accepted invalid paint value");
            }
            *values = original;
        }
        mesh.thickness[0] = 0.f;
        check(!solver.Bind(mesh, error) && !error.empty(), "accepted zero cloth thickness");
    }
}
