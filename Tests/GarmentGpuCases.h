#pragma once
#include "Engine/Animation/GarmentGpu.h"
#include "GarmentPaintCases.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace
{
    void TestGarmentGpuCases(std::ostringstream& report)
    {
        using namespace MIKU;
        using V = glm::vec3;
        const auto require = [](bool ok, const std::string& what)
        {
            if (!ok) { throw std::runtime_error("GPU garment: " + what); }
        };

        // Three identical free coupons. One falls onto the skin, one onto
        // a pinned part of the same garment, and one has no obstacle.
        GarmentMesh mesh;
        constexpr unsigned N = 11, S = N*N;
        const auto sheet = [&](float x, float y, bool fixed, bool skin, unsigned panel)
        {
            auto& positions = skin ? mesh.bodyRest : mesh.rest;
            auto& triangles = skin ? mesh.bodyTriangles : mesh.triangles;
            for (unsigned row=0; row<N; ++row)
            for (unsigned col=0; col<N; ++col)
            {
                const auto i = static_cast<unsigned>(positions.size());
                positions.emplace_back(x+.01f*col,y,.01f*row);
                if (!skin)
                {
                    mesh.uv.emplace_back(col,row);
                    mesh.mobility.push_back(fixed ? 0.f : 1.f);
                    mesh.panel.push_back(panel);
                }
                if (!row || !col) { continue; }
                triangles.emplace_back(i-N-1,i-1,i-N);
                triangles.emplace_back(i-1,i,i-N);
            }
        };
        sheet(0.f,.62f,false,false,0);
        sheet(.25f,.62f,false,false,1);
        sheet(.5f,.62f,false,false,2);
        sheet(.25f,.60f,true,false,1);
        sheet(0.f,.60f,true,true,0);
        GarmentGpu gpu;
        std::string error;
        const auto bind = [&]
        {
            const bool ok = gpu.Bind(mesh,error);
            require(ok,error);
        };
        bind();
        GarmentFrame frame;
        frame.targets = mesh.rest;
        frame.body = mesh.bodyRest;
        std::vector<V> output;
        GarmentStats stats;
        const auto step = [&](float dt)
        {
            frame.dt = dt;
            const bool ok = gpu.Step(frame,output,stats,error);
            require(ok,error);
            require(output.size() == mesh.rest.size() && std::isfinite(stats.residual),"invalid readback");
            for (size_t i=0; i<output.size(); ++i)
            {
                const float shift = glm::distance(output[i],frame.targets[i]);
                require(shift <= frame.material.limit+.00001f,"non-finite or unbounded particle");
                require(mesh.mobility[i] || shift < .000001f,"fixed cloth moved");
            }
        };
        step(0.f);
        require(output == frame.targets && !stats.iterations,"initial seed");
        unsigned body = 0, self = 0;
        float minBody = 1.f, minSelf = 1.f;
        constexpr float dt = 1.f/120.f;
        for (unsigned k=0; k<90; ++k)
        {
            step(dt);
            require(stats.iterations>0,"no local sweeps");
            body = (std::max)(body,stats.bodyContacts);
            self = (std::max)(self,stats.selfContacts);
            minBody = (std::min)(minBody,output[S/2].y-.60f);
            minSelf = (std::min)(minSelf,output[S+S/2].y-.60f);
        }
        const float control = output[2*S+S/2].y-.60f;
        report << "GPU cloth min body/self gap and free control (mm) " << minBody*1000 << '/'
               << minSelf*1000 << '/' << control*1000 << ", contacts " << body << '/' << self << '\n';
        require(body && self && control < -.004f, "missing unopposed drop or contacts");
        require(minBody>.001f && minBody<.004f && minSelf>.001f && minSelf<.004f,
                "collider gap does not match thickness");
        // The animated target stays at .62 m while the body surface rises
        // through it. Clamping the body projection to target would tunnel.
        float clearance = 1.f;
        for (unsigned k = 0; k < 30; ++k)
        {
            for (auto& point : frame.body) { point.y += .002f; }
            step(dt);
            clearance = (std::min)(clearance, output[S/2].y - frame.body[S/2].y);
        }
        report << "GPU moving collider clearance (mm) " << clearance * 1000.f << '\n';
        require(clearance > .001f && clearance < .005f, "body projection stopped at the skin target");
        step(0.f);
        require(output==frame.targets && !stats.bodyContacts && !stats.selfContacts,"stale history after reset");

        // A moving body exercises previous-body uploads as well as persistent
        // particle history. Compare full readback to 60 and 30 Hz publication.
        const auto batch = [&](unsigned count, bool defer) {
            frame.body = mesh.bodyRest;
            step(0.f);
            for (unsigned k=1; k<=count; ++k)
            {
                for (auto& point : frame.body) { point.y += .024f/count; }
                if (!defer || k==count) { step(dt); continue; }
                frame.dt = dt;
                const bool ok = gpu.Step(frame,output,stats,error,false,GarmentGpu::Output::Defer);
                require(ok,error);
                require(!stats.iterations && output==frame.targets,"intermediate step published a pose");
            }
        };
        for (unsigned count : {2u,4u})
        {
            batch(count,false);
            const auto reference = output;
            batch(count,true);
            float delta = 0.f;
            for (size_t i=0; i<output.size(); ++i)
            { delta = (std::max)(delta,glm::distance(output[i],reference[i])); }
            report << "GPU cloth " << count << " substeps, final readback delta (mm) " << delta*1000.f << '\n';
            require(delta<.00001f && stats.bodyContacts,"deferred readback changed cloth or lost contact");
        }

        // Reuse the same topology and compare the unsupported coupon against
        // the one over pinned cloth. Disabling self contact must leave the
        // body grid and its response intact.
        frame.body = mesh.bodyRest;
        frame.collision.selfCollision = false;
        step(0.f);
        for (unsigned k=0; k<90; ++k)
        {
            step(dt);
            require(!stats.selfContacts,"self contact reported while disabled");
        }
        const float selfOff = output[S+S/2].y - .60f;
        require(selfOff < -.004f && std::abs(selfOff-control)<.0002f && output[S/2].y > .601f,
                "self collision switch changed body contact or retained the pinned obstacle");
        report << "GPU self off clearance / free control (mm) " << selfOff*1000 << '/' << control*1000 << '\n';

        // Two independently skinned panels squeeze a free sheet at a
        // corner. Neither plane alone can protect the centre particle.
        mesh = {};
        sheet(0.f,.620f,false,false,0);
        sheet(0.f,.616f,true,false,1);
        sheet(0.f,.616f,true,false,2);
        for (unsigned i=2*S; i<3*S; ++i)
        {
            auto& v=mesh.rest[i];
            v={.046f,.57f+v.x,v.z};
        }
        frame = {};
        frame.gravity = {};
        frame.targets = mesh.rest;
        bind();
        step(0.f);
        for (unsigned k=0; k<6; ++k)
        {
            for (unsigned i=0; i<S; ++i)
            {
                frame.targets[S+i].y+=.0005f;
                frame.targets[2*S+i].x+=.0005f;
            }
            step(dt);
        }
        const V corner=output[S/2];
        report << "GPU stacked panels X/Y clearance (mm) " << 1000*(corner.x-.049f) << '/'
               << 1000*(corner.y-.619f) << '\n';
        require(corner.x>.0505f && corner.y>.6205f && stats.selfContacts,
                "one of two independent panels lost contact");

        // A rising body crosses two separate, untethered sheets in one tick.
        // The initial 4 mm gap becomes 22 mm of penetration at prediction,
        // beyond the 3 mm shell + 12 mm endpoint search. Only the second
        // sheet has a painted travel limit, deliberately too short to escape.
        mesh = {};
        sheet(0.f,.62f,false,false,0);
        sheet(.25f,.62f,false,false,1);
        constexpr float travel = .006f;
        mesh.maxDistance.assign(S,-1.f);
        mesh.maxDistance.resize(2*S,travel);
        mesh.bodyRest = {{-.1f,.616f,-.1f},{-.1f,.616f,.5f},{.8f,.616f,-.1f}};
        mesh.bodyTriangles = {{0,1,2}};
        frame = {};
        frame.gravity = {};
        frame.targets = mesh.rest;
        frame.body = mesh.bodyRest;
        bind();
        step(0.f);
        for (auto& point : frame.body) { point.y += .026f; }
        step(dt);
        const float fastGap = output[S/2].y - frame.body.front().y;
        float cappedTravel = 0.f;
        for (unsigned i=S; i<2*S; ++i)
        { cappedTravel = (std::max)(cappedTravel,glm::distance(output[i],frame.targets[i])); }
        report << "GPU fast collider free gap / limited travel (mm) " << fastGap*1000.f << '/'
               << cappedTravel*1000.f << '\n';
        require(cappedTravel <= travel+.00001f, "fast body projection exceeded painted travel");
        require(fastGap > 0.f, "fast moving body tunneled through free cloth");

        // Identical starting state for every setting. The discrete solver
        // should catch the smaller rise, but miss the fast crossing.
        const auto rise = [&](float distance) {
            frame.body = mesh.bodyRest;
            step(0.f);
            for (auto& p : frame.body) { p.y += distance; }
            step(dt);
            require(stats.iterations == frame.collision.iterations*2, "wrong collision sweep count");
            return output[S/2].y - frame.targets[S/2].y;
        };
        frame.collision.continuous = false;
        const float discrete = rise(.026f);
        require(std::abs(discrete)<.0001f && rise(.010f)>.006f, "discrete body collision switch ignored");
        frame.collision.continuous = true;
        frame.collision.recovery = 0.f;
        const float none = rise(.026f);
        require(std::abs(none)<.0001f && stats.bodyContacts, "zero recovery moved cloth or lost diagnostics");
        frame.collision.recovery = .5f;
        frame.collision.iterations = 1;
        const float half = rise(.026f);
        frame.collision.iterations = 32;
        const float many = rise(.026f);
        report << "GPU 50% recovery travel (1/32 iterations, mm) " << half*1000 << '/' << many*1000 << '\n';
        require(half>.010f && half<.016f && many>.010f && many<.016f, "partial recovery compounded over sweeps");
        frame.collision = {};
        const float full = rise(.026f);
        require(full>.022f && std::abs(full-(fastGap+.022f))<.0001f, "restoring contact defaults failed");
        report << "GPU fast body travel discrete, 0%, 50% (1/32 iterations), 100% (mm) "
               << discrete*1000 << ", " << none*1000 << ", " << half*1000 << '/' << many*1000 << ", " << full*1000 << '\n';

        // A 14 mm finger passes completely through the sheet in one tick.
        // Keep the last constant-buffer element active and the leg present.
        const auto finger = [&](bool continuous, float mu) {
            frame.collision.continuous = continuous;
            frame.body = mesh.bodyRest;
            frame.touches.assign(64,GarmentFrame::Touch{{2,2,2},{2,2,2},.005f,0.f});
            auto& c = frame.touches.back();
            c = {{.05f,.594f,-.02f},{.05f,.594f,.12f},.007f,mu};
            step(0.f);
            c.a += V(0,.044f,.005f);
            c.b += V(0,.044f,.005f);
            step(dt);
            const float lift = output[S/2].y - frame.targets[S/2].y;
            if (continuous) { require(stats.bodyContacts>0, "no swept finger contact"); }
            frame.touches.clear();
            step(dt);
            return glm::vec2(lift,output[S/2].z-frame.targets[S/2].z);
        };
        const auto missed = finger(false,0.f);
        const auto smooth = finger(true,0.f);
        const auto grip = finger(true,.6f);
        report << "GPU touch lift (discrete/swept), friction drag (mm) " << missed.x*1000
               << '/' << smooth.x*1000 << ", " << (grip.y-smooth.y)*1000 << '\n';
        require(std::abs(missed.x)<.0001f && smooth.x>.027f && smooth.x<.031f,
                "moving capsule CCD or clearance failed");
        require(grip.y>smooth.y+.0001f,"moving capsule did not transfer tangential velocity");

        // Two independent panels, with a narrow finger on one side and a
        // wider handle on the other. Both cross the cloth between samples.
        // The opposite axial slides change friction without changing the
        // normal clearance. Check each centre, not the combined hit count.
        mesh = {};
        frame = {};
        frame.gravity = {};
        sheet(-.175f,.62f,false,false,0);
        sheet( .075f,.62f,false,false,1);
        frame.targets = mesh.rest;
        bind();
        constexpr float radii[] = {.007f,.012f};
        constexpr unsigned left = 1, right = 2, both = left | right;
        const auto sweep = [&](unsigned active, float direction, float mu, bool continuous) {
            frame.collision.continuous = continuous;
            for (unsigned i=0; i<2; ++i)
            {
                if (!(active & (1u<<i))) { continue; }
                const float x = frame.targets[i*S+S/2].x;
                frame.touches.push_back({{x,.594f,-.02f},{x,.594f,.12f},radii[i],mu});
            }
            step(0.f);
            for (auto& c : frame.touches)
            {
                const V motion(0,.044f,direction*(c.a.x<0 ? .005f : -.005f));
                c.a+=motion;
                c.b+=motion;
            }
            step(dt);
            std::array<glm::vec2,2> result{};
            for (unsigned i=0; i<2; ++i)
            {
                const auto k=i*S+S/2;
                result[i].x=output[k].y-frame.targets[k].y;
                const float expected=continuous && (active & (1u<<i)) ?
                    .018f+radii[i]+frame.material.thickness : 0.f;
                require(std::abs(result[i].x-expected)<.0002f,
                        i ? "right swept contact missing or leaked" : "left swept contact missing or leaked");
            }
            // Friction changes the velocity at commit. Read the following
            // displacement with both capsules removed, ruling out a second push.
            frame.touches.clear();
            step(dt);
            require(!stats.bodyContacts,"detached touch retained a GPU contact");
            for (unsigned i=0; i<2; ++i)
            {
                const auto k=i*S+S/2;
                result[i].y=output[k].z-frame.targets[k].z;
            }
            return result;
        };
        sweep(both,1.f,.6f,false);
        const auto leftOnly=sweep(left,1.f,.6f,true);
        const auto rightOnly=sweep(right,1.f,.6f,true);
        const auto frictionless=sweep(both,1.f,0.f,true);
        const auto paired=sweep(both,1.f,.6f,true);
        const auto reversed=sweep(both,-1.f,.6f,true);
        for (unsigned i=0; i<2; ++i)
        {
            const auto& solo=i ? rightOnly : leftOnly;
            const float sign=i ? -1.f : 1.f;
            const float forward=paired[i].y-frictionless[i].y;
            const float backward=reversed[i].y-frictionless[i].y;
            report << "GPU cloth " << (i ? "right" : "left") << " solo/paired lift, signed drag +/- (mm) "
                   << solo[i].x*1000 << '/' << paired[i].x*1000 << ", "
                   << forward*1000 << '/' << backward*1000 << '\n';
            require(std::abs(solo[1-i].y)<.0001f && glm::distance(solo[i],paired[i])<.0001f,
                    "opposite capsule altered independent cloth contact");
            require(sign*forward>.0001f && sign*backward<-.0001f,
                    "opposed or reversed capsule friction lost its direction");
        }

        // A hanging panel is lifted and stopped. It must bend, settle, and
        // respond to the moving root even when skin targets stay constant.
        mesh = {};
        sheet(0.f,.70f,false,false,0);
        for (unsigned i=0; i<S; ++i)
        {
            auto& p = mesh.rest[i];
            p.y -= p.z;
            p.z = 0;
            if (i<N) { mesh.mobility[i] = 0.f; }
        }
        frame.targets = mesh.rest;
        frame.body.clear();
        frame.gravity = {};
        bind();
        step(0.f);
        float peak = 0.f, settled = 0.f;
        for (unsigned k=0; k<180; ++k)
        {
            frame.previousToCurrent[3].z = k<12 ? -.002f : 0.f;
            step(dt);
            const float displacement = std::abs(output[S-N/2-1].z);
            peak = (std::max)(peak,displacement);
            if (k>160) { settled = (std::max)(settled,displacement); }
        }
        report << "GPU cloth moving-root deflection/settled (mm) " << peak*1000 << '/' << settled*1000 << '\n';
        require(peak>.002f && settled<.001f,"missing moving-root response or unstable rest");
        // Separate persistent aerodynamic loading from the starting impulse.
        // Compare translation through still air with the equivalent headwind
        // on a stationary sheet and air moving with the attachment.
        const auto cruise = [&](float rootSpeed, float airSpeed) {
            frame = {};
            frame.targets=mesh.rest;
            frame.gravity=V(0.f);
            frame.material.damping=0.f;
            frame.material.motionAir=1.f;
            frame.airVelocity.z=airSpeed;
            bind();
            step(0.f);
            float mean=0.f;
            for (unsigned k=0; k<144; ++k)
            {
                frame.previousToCurrent[3].z=-rootSpeed*dt;
                step(dt);
                if (k>=96) { mean+=output[S-N/2-1].z/48.f; }
            }
            return mean;
        };
        const float moving=cruise(2.f,0.f), headwind=cruise(0.f,-2.f), matched=cruise(2.f,2.f);
        report << "GPU steady moving / headwind / matched air (mm) "
               << moving*1000 << '/' << headwind*1000 << '/' << matched*1000 << '\n';
        require(moving<-.001f && std::abs(moving-headwind)<.001f && std::abs(matched)<.001f,
                "motion through air should depend on relative velocity");
        frame.airVelocity=V(0.f);
        frame.previousToCurrent=glm::mat4(1.f);
        step(0.f);
        frame.previousToCurrent[0][0]=std::numeric_limits<float>::infinity();
        require(!gpu.Step(frame,output,stats,error) && output.empty() && !error.empty(),
                "invalid transform was accepted");
        frame.previousToCurrent=glm::mat4(1.f);
        bind();
        step(0.f);
        frame.targets.pop_back();
        require(!gpu.Step(frame,output,stats,error) && !error.empty(), "invalid input was accepted");
        mesh.triangles.front().x=S;
        require(!gpu.Bind(mesh,error) && !error.empty(), "invalid topology was accepted");
        TestGarmentPaint(gpu, "GPU", report);
    }
}
